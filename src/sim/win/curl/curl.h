// (win.h) libcurl's easy interface, for a GET, on WinINet
#pragma once
#include <stddef.h>
#include <stdint.h>
struct CURL;
typedef int64_t curl_off_t;
struct curl_slist;
enum CURLcode { CURLE_OK,
                CURLE_FAILED };
enum CURLoption { CURLOPT_URL,
                  CURLOPT_FOLLOWLOCATION,
                  CURLOPT_USERAGENT,
                  CURLOPT_WRITEFUNCTION,
                  CURLOPT_WRITEDATA,
                  CURLOPT_HEADERFUNCTION,
                  CURLOPT_HEADERDATA,
                  CURLOPT_XFERINFOFUNCTION,
                  CURLOPT_XFERINFODATA,
                  CURLOPT_NOPROGRESS,
                  CURLOPT_HTTPHEADER };
enum CURLINFO { CURLINFO_RESPONSE_CODE };
CURL* curl_easy_init();
CURLcode curl_easy_setopt(CURL* c, CURLoption o, ...);
CURLcode curl_easy_perform(CURL* c);
CURLcode curl_easy_getinfo(CURL* c, CURLINFO what, long* out);
const char* curl_easy_strerror(CURLcode r);
void curl_easy_cleanup(CURL* c);
curl_slist* curl_slist_append(curl_slist* l, const char* s);
void curl_slist_free_all(curl_slist* l);
