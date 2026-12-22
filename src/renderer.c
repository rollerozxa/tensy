#include "renderer.h"
#include "consts.h"
#include "gamesettings.h"
#include "media/textures.h"
#include <SDL3/SDL.h>

static SDL_Renderer *renderer;

bool renderer_init(SDL_Window *window) {
	renderer = SDL_CreateRenderer(window, NULL);

#ifdef SDL_PLATFORM_MACOS
	if (strcmp(SDL_GetRendererName(renderer), "opengl") == 0)
		textures_force_nearest(true);
#endif

	renderer_set_logical_presentation();

	SDL_SetRenderVSync(renderer, 1);

	return true;
}

void renderer_clear(void) {
	SDL_RenderClear(renderer);
}

void renderer_present(void) {
	SDL_RenderPresent(renderer);
}

void renderer_destroy(void) {
	SDL_DestroyRenderer(renderer);
}

const char *renderer_get_driver_name(void) {
	return SDL_GetRendererName(renderer);
}

SDL_Window *renderer_get_window(void) {
	return SDL_GetRenderWindow(renderer);
}

SDL_Texture *renderer_create_texture_from_surface(SDL_Surface *surface) {
	SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
	return texture;
}

void renderer_draw_line(float x1, float y1, float x2, float y2) {
	SDL_RenderLine(renderer, x1, y1, x2, y2);
}

void renderer_draw_rect(const SDL_FRect *rect, bool filled) {
	if (filled)
		SDL_RenderFillRect(renderer, rect);
	else
		SDL_RenderRect(renderer, rect);
}

bool renderer_texture(SDL_Texture *texture, const SDL_FRect *srcrect, const SDL_FRect *dstrect) {
	return SDL_RenderTexture(renderer, texture, srcrect, dstrect);
}

void renderer_set_blend(SDL_BlendMode blend) {
	SDL_SetRenderDrawBlendMode(renderer, blend);
}

void renderer_get_draw_color(unsigned char *r, unsigned char *g, unsigned char *b, unsigned char *a) {
	SDL_GetRenderDrawColor(renderer, r, g, b, a);
}

void renderer_set_draw_color(unsigned char r, unsigned char g, unsigned char b, unsigned char a) {
	SDL_SetRenderDrawColor(renderer, r, g, b, a);
}

SDL_Surface *renderer_read_pixels(void) {
	int w, h;
	SDL_GetCurrentRenderOutputSize(renderer, &w, &h);
	SDL_Surface *surface = SDL_RenderReadPixels(renderer, NULL);
	return surface;
}

bool window_is_scaled_down(void) {
	SDL_Point res = {0};
	SDL_Window *window = SDL_GetRenderWindow(renderer);
	SDL_GetWindowSizeInPixels(window, &res.x, &res.y);

	return res.x < WINDOW_W || res.y < WINDOW_H;
}

#ifndef SUPPORTS_PIXEL_PERFECT
#define SUPPORTS_PIXEL_PERFECT 0
#endif

void renderer_set_logical_presentation(void) {
	bool integer_scale = SUPPORTS_PIXEL_PERFECT && settings_getflag(FLAG_PIXEL_PERFECT) && !window_is_scaled_down();

	int presentation_mode = integer_scale ? SDL_LOGICAL_PRESENTATION_INTEGER_SCALE : SDL_LOGICAL_PRESENTATION_LETTERBOX;
	SDL_SetRenderLogicalPresentation(renderer, SCREEN_W, SCREEN_H, presentation_mode);
}

void renderer_window_to_logical(float window_x, float window_y, float *x, float *y) {
	SDL_RenderCoordinatesFromWindow(renderer, window_x, window_y, x, y);
}

void renderer_convert_event(SDL_Event *ev) {
	SDL_ConvertEventToRenderCoordinates(renderer, ev);
}
