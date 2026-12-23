// (win.h) SDL2, as much of it as the simulator's window uses: one window, one RGB565 picture, the mouse
#pragma once
#include <stdint.h>
struct SDL_Window;
struct SDL_Renderer;
struct SDL_Texture;
struct SDL_Rect;
#define SDL_INIT_VIDEO 0
#define SDL_WINDOWPOS_CENTERED 0
#define SDL_RENDERER_ACCELERATED 0
#define SDL_RENDERER_PRESENTVSYNC 0
#define SDL_PIXELFORMAT_RGB565 0
#define SDL_TEXTUREACCESS_STREAMING 0
enum { SDL_QUIT = 1,
       SDL_MOUSEMOTION,
       SDL_MOUSEBUTTONDOWN,
       SDL_MOUSEBUTTONUP };
struct SDL_Event {
  int type;
  struct {
    int x, y;
  } motion, button;
};
int SDL_Init(int);
void SDL_Quit();
SDL_Window* SDL_CreateWindow(const char* title, int, int, int w, int h, int);
SDL_Renderer* SDL_CreateRenderer(SDL_Window*, int, int);
SDL_Texture* SDL_CreateTexture(SDL_Renderer*, int, int, int w, int h);
int SDL_PollEvent(SDL_Event* e);
int SDL_UpdateTexture(SDL_Texture*, const SDL_Rect*, const void* pixels, int pitch);
int SDL_RenderClear(SDL_Renderer*);
int SDL_RenderCopy(SDL_Renderer*, SDL_Texture*, const SDL_Rect*, const SDL_Rect*);
void SDL_RenderPresent(SDL_Renderer*);
