#pragma once

#include <SDL3/SDL.h>
#include <stdbool.h>

bool renderer_init(SDL_Window *window);
void renderer_clear(void);
void renderer_present(void);
void renderer_destroy(void);

const char *renderer_get_driver_name(void);
SDL_Window *renderer_get_window(void);

SDL_Texture *renderer_create_texture_from_surface(SDL_Surface *surface);

void renderer_draw_line(float x1, float y1, float x2, float y2);
void renderer_draw_rect(const SDL_FRect *rect, bool filled);
bool renderer_texture(SDL_Texture *texture, const SDL_FRect *srcrect, const SDL_FRect *dstrect);
void renderer_set_blend(SDL_BlendMode blend);
void renderer_get_draw_color(unsigned char *r, unsigned char *g, unsigned char *b, unsigned char *a);
void renderer_set_draw_color(unsigned char r, unsigned char g, unsigned char b, unsigned char a);

SDL_Surface *renderer_read_pixels(void);

bool window_is_scaled_down(void);
void renderer_set_logical_presentation(void);
void renderer_window_to_logical(float window_x, float window_y, float *x, float *y);
void renderer_convert_event(SDL_Event *ev);
