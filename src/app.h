#pragma once

#include <SDL3/SDL.h>

void AppInit(SDL_Window *window);
void AppEvent(SDL_Event *ev);
void AppUpdate(void);
void AppDraw(void);
void AppQuit(void);
