// The simulator on Windows (win.h): sha256 (bcrypt), the disk's space, HTTPS (WinINet), and its window (GDI)
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
// (after windows.h)
#include <bcrypt.h>
#include <mmsystem.h>
#include <stdarg.h>
#include <wininet.h>

#include <deque>
#include <string>
#include <vector>

#include "CommonCrypto/CommonDigest.h"
#include "SDL.h"
#include "curl/curl.h"
#include "sys/mount.h"

// sleeps of 1 ms, not Windows' usual 16: the pretend USB takes as long as a real one
static MMRESULT fine = timeBeginPeriod(1);

// ------------------------------------------------------------------------------------------- sha256 ---
int CC_SHA256_Init(CC_SHA256_CTX* c) {
  c->alg = c->hash = 0;
  return !BCryptOpenAlgorithmProvider((BCRYPT_ALG_HANDLE*)&c->alg, BCRYPT_SHA256_ALGORITHM, 0, 0) &&
         !BCryptCreateHash(c->alg, (BCRYPT_HASH_HANDLE*)&c->hash, 0, 0, 0, 0, 0);
}

int CC_SHA256_Update(CC_SHA256_CTX* c, const void* p, CC_LONG n) {
  return !BCryptHashData(c->hash, (PUCHAR)p, n, 0);
}

int CC_SHA256_Final(uint8_t* sum, CC_SHA256_CTX* c) {
  bool ok = !BCryptFinishHash(c->hash, sum, 32, 0);
  BCryptDestroyHash(c->hash);
  BCryptCloseAlgorithmProvider(c->alg, 0);
  return ok;
}

uint8_t* CC_SHA256(const void* p, CC_LONG n, uint8_t* sum) {
  CC_SHA256_CTX c;
  CC_SHA256_Init(&c);
  CC_SHA256_Update(&c, p, n);
  CC_SHA256_Final(sum, &c);
  return sum;
}

// -------------------------------------------------------------------------------------------- disk ---
int statfs(const char* path, struct statfs* s) {
  ULARGE_INTEGER avail, total;
  if (!GetDiskFreeSpaceExA(path, &avail, &total, 0)) {
    return -1;
  }
  s->f_bsize = 4096;
  s->f_blocks = total.QuadPart / 4096;
  s->f_bavail = avail.QuadPart / 4096;
  return 0;
}

// ------------------------------------------------------------------------------------------- https ---
typedef size_t (*DataFn)(char*, size_t, size_t, void*);
typedef int (*ProgressFn)(void*, curl_off_t, curl_off_t, curl_off_t, curl_off_t);
struct curl_slist {
  std::string headers;
};
struct CURL {
  std::string url, agent;
  DataFn write = 0, header = 0;
  void *writeTo = 0, *headerTo = 0, *progressTo = 0;
  ProgressFn progress = 0;
  curl_slist* headers = 0;
  long status = 0;
};

CURL* curl_easy_init() {
  return new CURL;
}

void curl_easy_cleanup(CURL* c) {
  delete c;
}

CURLcode curl_easy_setopt(CURL* c, CURLoption o, ...) {
  va_list a;
  va_start(a, o);
  switch (o) {
    case CURLOPT_URL:
      c->url = va_arg(a, const char*);
      break;
    case CURLOPT_USERAGENT:
      c->agent = va_arg(a, const char*);
      break;
    case CURLOPT_WRITEFUNCTION:
      c->write = va_arg(a, DataFn);
      break;
    case CURLOPT_WRITEDATA:
      c->writeTo = va_arg(a, void*);
      break;
    case CURLOPT_HEADERFUNCTION:
      c->header = va_arg(a, DataFn);
      break;
    case CURLOPT_HEADERDATA:
      c->headerTo = va_arg(a, void*);
      break;
    case CURLOPT_XFERINFOFUNCTION:
      c->progress = va_arg(a, ProgressFn);
      break;
    case CURLOPT_XFERINFODATA:
      c->progressTo = va_arg(a, void*);
      break;
    case CURLOPT_HTTPHEADER:
      c->headers = va_arg(a, curl_slist*);
      break;
    case CURLOPT_FOLLOWLOCATION:  // (WinINet does)
    case CURLOPT_NOPROGRESS:
      break;
  }
  va_end(a);
  return CURLE_OK;
}

CURLcode curl_easy_perform(CURL* c) {
  HINTERNET net = InternetOpenA(c->agent.c_str(), INTERNET_OPEN_TYPE_PRECONFIG, 0, 0, 0);
  std::string h = c->headers ? c->headers->headers : "";
  HINTERNET u = InternetOpenUrlA(net, c->url.c_str(), h.empty() ? 0 : h.c_str(), (DWORD)h.size(),
                                 INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_NO_UI, 0);
  bool ok = u != 0;
  if (ok) {
    DWORD v = 0, n = sizeof v, total = 0;
    ok = HttpQueryInfoA(u, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER, &v, &n, 0);
    c->status = (long)v;
    n = sizeof total;
    HttpQueryInfoA(u, HTTP_QUERY_CONTENT_LENGTH | HTTP_QUERY_FLAG_NUMBER, &total, &n, 0);
    char etag[256];
    n = sizeof etag;
    if (c->header && HttpQueryInfoA(u, HTTP_QUERY_ETAG, etag, &n, 0)) {
      std::string line = "ETag: " + std::string(etag, n) + "\r\n";
      c->header(&line[0], 1, line.size(), c->headerTo);
    }
    std::vector<char> buf(32768);
    curl_off_t got = 0;
    for (DWORD k = 0; ok && (ok = InternetReadFile(u, buf.data(), (DWORD)buf.size(), &k)) && k;) {
      ok = c->write(buf.data(), 1, k, c->writeTo) == k;
      got += k;
      if (c->progress) {
        c->progress(c->progressTo, total, got, 0, 0);
      }
    }
    ok = ok && (!total || got == total || c->status != 200);
    InternetCloseHandle(u);
  }
  InternetCloseHandle(net);
  return ok ? CURLE_OK : CURLE_FAILED;
}

CURLcode curl_easy_getinfo(CURL* c, CURLINFO, long* out) {
  *out = c->status;
  return CURLE_OK;
}

const char* curl_easy_strerror(CURLcode) {
  return "no answer";
}

curl_slist* curl_slist_append(curl_slist* l, const char* s) {
  l = l ? l : new curl_slist;
  l->headers += std::string(s) + "\r\n";
  return l;
}

void curl_slist_free_all(curl_slist* l) {
  delete l;
}

// ------------------------------------------------------------------------------------------ window ---
static HWND window;
static std::deque<SDL_Event> events;
static std::vector<uint8_t> picture;  // RGB565, bottom-up rows are asked for with a negative height
static int picW, picH;

static void paint(HDC dc) {
  if (picture.empty()) {
    return;
  }
  struct {
    BITMAPINFOHEADER h;
    DWORD masks[3];
  } b = {{sizeof(BITMAPINFOHEADER), picW, -picH, 1, 16, BI_BITFIELDS, 0, 0, 0, 0, 0}, {0xF800, 0x07E0, 0x001F}};
  RECT r;
  GetClientRect(window, &r);
  StretchDIBits(dc, 0, 0, r.right, r.bottom, 0, 0, picW, picH, picture.data(), (BITMAPINFO*)&b, DIB_RGB_COLORS, SRCCOPY);
}

static LRESULT CALLBACK onMessage(HWND w, UINT m, WPARAM a, LPARAM b) {
  SDL_Event e = {};
  e.motion.x = e.button.x = (short)LOWORD(b);
  e.motion.y = e.button.y = (short)HIWORD(b);
  switch (m) {
    case WM_CLOSE:
      e.type = SDL_QUIT;
      break;
    case WM_MOUSEMOVE:
      e.type = SDL_MOUSEMOTION;
      break;
    case WM_LBUTTONDOWN:
      SetCapture(w);
      e.type = SDL_MOUSEBUTTONDOWN;
      break;
    case WM_LBUTTONUP:
      ReleaseCapture();
      e.type = SDL_MOUSEBUTTONUP;
      break;
    case WM_PAINT: {
      PAINTSTRUCT p;
      paint(BeginPaint(w, &p));
      EndPaint(w, &p);
      return 0;
    }
    default:
      return DefWindowProcA(w, m, a, b);
  }
  events.push_back(e);
  return 0;
}

int SDL_Init(int) {
  return 0;
}

void SDL_Quit() {
  DestroyWindow(window);
}

SDL_Window* SDL_CreateWindow(const char* title, int, int, int w, int h, int) {
  WNDCLASSA c = {};
  c.lpfnWndProc = onMessage;
  c.hInstance = GetModuleHandleA(0);
  c.hCursor = LoadCursor(0, IDC_ARROW);
  c.lpszClassName = "fm1buddy";
  RegisterClassA(&c);
  DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
  RECT r = {0, 0, w, h};
  AdjustWindowRect(&r, style, FALSE);
  window = CreateWindowA("fm1buddy", title, style | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left,
                         r.bottom - r.top, 0, 0, c.hInstance, 0);
  return (SDL_Window*)window;
}

SDL_Renderer* SDL_CreateRenderer(SDL_Window* w, int, int) {
  return (SDL_Renderer*)w;
}

SDL_Texture* SDL_CreateTexture(SDL_Renderer* r, int, int, int w, int h) {
  picW = w, picH = h;
  return (SDL_Texture*)r;
}

int SDL_PollEvent(SDL_Event* e) {
  MSG m;
  while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) {
    TranslateMessage(&m);
    DispatchMessageA(&m);
  }
  if (events.empty()) {
    return 0;
  }
  *e = events.front();
  events.pop_front();
  return 1;
}

int SDL_UpdateTexture(SDL_Texture*, const SDL_Rect*, const void* pixels, int pitch) {
  picture.assign((const uint8_t*)pixels, (const uint8_t*)pixels + pitch * picH);
  return 0;
}

int SDL_RenderClear(SDL_Renderer*) {
  return 0;
}

int SDL_RenderCopy(SDL_Renderer*, SDL_Texture*, const SDL_Rect*, const SDL_Rect*) {
  return 0;
}

void SDL_RenderPresent(SDL_Renderer*) {
  HDC dc = GetDC(window);
  paint(dc);
  ReleaseDC(window, dc);
}
#endif
