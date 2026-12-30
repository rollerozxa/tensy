#include "color.h"
#include "consts.h"
#include "draw.h"
#include "font.h"
#include "gamestate.h"
#include "gui/button.h"
#include "input.h"
#include "media/sound.h"
#include "mouse.h"
#include "overlay.h"
#include "puzzles.h"
#include "renderer.h"
#include "scene.h"
#include "text.h"
#include "toast.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_W 32
#define MAX_H 32

static Button btn_new, btn_open, btn_save, btn_play, btn_help;

static Puzzle puzzle = {NULL, 3.0f, 10, 8};

static bool editor_dirty = false;

static SDL_Point sel = {0, 0};

void puzzle_editor_reset_board(void) {
	if (puzzle.board != NULL) {
		for (int y = 0; y < MAX_H; y++)
			free(puzzle.board[y]);
		free(puzzle.board);
		puzzle.board = NULL;
	}

	puzzle.board = malloc(sizeof(char *) * MAX_H);
	for (int y = 0; y < MAX_H; y++) {
		puzzle.board[y] = malloc(sizeof(char) * MAX_W);
		for (int x = 0; x < MAX_W; x++)
			puzzle.board[y][x] = 0;
	}

	puzzle.width = 10;
	puzzle.height = 8;

	editor_dirty = false;
	btn_play._disabled = true;
}

static bool puzzle_editor_board_empty(void) {
	for (int y = 0; y < puzzle.height; y++) {
		for (int x = 0; x < puzzle.width; x++) {
			if (puzzle.board[y][x] != 0)
				return false;
		}
	}

	return true;
}

static void puzzle_editor_init(void) {
	int x = 20;
	BUTTON(btn_new, RECT(x, 10, 90, 30), "New");
	x += 100;
	BUTTON(btn_open, RECT(x, 10, 90, 30), "Open");
	x += 100;
	BUTTON(btn_save, RECT(x, 10, 90, 30), "Save");
	x += 100;
	BUTTON(btn_play, RECT(x, 10, 90, 30), "Play");
	x += 100;
	BUTTON(btn_help, RECT(x, 10, 90, 30), "Help");

	if (puzzle.board == NULL)
		puzzle_editor_reset_board();

	sel = (SDL_Point){0, 0};

#if defined(SDL_PLATFORM_VITA)
	btn_open._disabled = true;
	btn_save.tooltip = "Loading not supported on this platform";
#endif
#if defined(SDL_PLATFORM_VITA) || defined(SDL_PLATFORM_EMSCRIPTEN)
	btn_save._disabled = true;
	btn_save.tooltip = "Saving not supported on this platform";
#endif
}

static void SDLCALL save_puzzle_level_cb(void *userdata, const char * const *filelist, int filter) {
	if (!filelist || !*filelist)
		return;

	const char *path = *filelist;
	char *newpath = NULL;

#ifndef SDL_PLATFORM_ANDROID
	// If path does not end with ".tpz", append it
	const char *ext = SDL_strrchr(path, '.');
	if (!ext || SDL_strcasecmp(ext, ".tpz") != 0) {
		SDL_asprintf(&newpath, "%s.tpz", path);
	}
#endif

	SDL_IOStream *stream = SDL_IOFromFile(newpath ? newpath : path, "w");
	if (!stream) {
		toast_show("Couldn't open file for writing", 3);
		sound_play(SND_CLICK);
		SDL_free(newpath);
		return;
	}

	SDL_IOprintf(stream, "1\n%d\n%d\n%d\n", puzzle.width, puzzle.height, (int)(puzzle.boardsize * 10));

	for (int y = 0; y < puzzle.height; y++) {
		// build row into small buffer then write
		char rowbuf[64];
		int p = 0;
		for (int x = 0; x < puzzle.width; x++) {
			int v = puzzle.board[y][x];
			if (v == 0) v = '0';
			rowbuf[p++] = (char)v;
			if (p >= (int)sizeof(rowbuf) - 2) break;
		}
		rowbuf[p++] = '\n';
		SDL_WriteIO(stream, rowbuf, (size_t)p);
	}

	SDL_FlushIO(stream);
	SDL_CloseIO(stream);
	SDL_free(newpath);

	sound_play(SND_WOOZY);
	toast_show("Board saved", 3);
}

static int read_line_from_io(SDL_IOStream *stream, char *buf, int maxlen) {
	size_t r = 0;
	int i = 0;

	while (i < maxlen - 1) {
		char c;
		r = SDL_ReadIO(stream, &c, 1);
		if (r == 0)
			break;

		buf[i++] = c;
		if (c == '\n')
			break;
	}

	if (i == 0 && r == 0)
		return -1;

	buf[i] = '\0';
	return i;
}

static void SDLCALL open_puzzle_level_cb(void *userdata, const char * const *filelist, int filter) {
	if (!filelist || !*filelist)
		return;

	const char *path = *filelist;

	SDL_IOStream *stream = SDL_IOFromFile(path, "r");
	if (!stream)
		return;

	char line[64];

#define READ_LINE() \
	if (read_line_from_io(stream, line, sizeof(line)) <= 0) { \
		SDL_CloseIO(stream); \
		return; \
	}

	puzzle_editor_init();

	READ_LINE();
	int ver = atoi(line);

	if (ver > 1) {
		toast_show("Unsupported puzzle file version", 3);
		SDL_CloseIO(stream);
		return;
	}

	READ_LINE();
	int w = atoi(line);

	READ_LINE();
	int h = atoi(line);

	READ_LINE();
	int cellsize = atoi(line);

	if (w <= 0 || h <= 0 || w > MAX_W || h > MAX_H) {
		toast_show("Invalid puzzle dimensions", 3);
		SDL_CloseIO(stream);
		return;
	}

	for (int y = 0; y < h; y++) {
		READ_LINE();
		for (int x = 0; x < w; x++) {
			puzzle.board[y][x] = line[x];

			if (line[x] == '0')
				puzzle.board[y][x] = 0;
		}
	}

	SDL_CloseIO(stream);

	puzzle.width = w;
	puzzle.height = h;
	puzzle.boardsize = (float)cellsize / 10;
	sel = (SDL_Point){0, 0};

	// In case we load an empty puzzle
	btn_play._disabled = puzzle_editor_board_empty();

	sound_play(SND_WOOZY);
	toast_show("Board loaded", 3);
}

static void save_or_open_puzzle_level(bool save) {
	static const SDL_DialogFileFilter filters[] = {
		{ "Tensy puzzle", "tpz" },
		{ "All files", "*" }
	};

	if (save)
		SDL_ShowSaveFileDialog(save_puzzle_level_cb,
			NULL, renderer_get_window(),
			filters, SDL_arraysize(filters),
			SDL_GetBasePath());
	else
		SDL_ShowOpenFileDialog(open_puzzle_level_cb,
			NULL, renderer_get_window(),
			filters, SDL_arraysize(filters),
			SDL_GetBasePath(), false);
}

#define CELL 10.0f * puzzle.boardsize

static bool puzzle_set_cell(int x, int y, char value) {
	puzzle.board[y][x] = value;
	editor_dirty = true;
	btn_play._disabled = puzzle_editor_board_empty();

	// Ergonomics
	return true;
}

static bool puzzle_editor_event(const SDL_Event *ev) {
	if (overlay_exists())
		return false;

	if (is_escaping(ev)) {
		if (editor_dirty)
			overlay_switch("puzzle_editor_exit");
		else
			scene_switch("selectmode");

		return true;
	}

	if (button_event(ev, &btn_new)) {
		puzzle_editor_reset_board();
		sel = (SDL_Point){0, 0};
		return true;
	}

	if (button_event(ev, &btn_open)) {
		save_or_open_puzzle_level(false);
		return true;
	}

	if (button_event(ev, &btn_save)) {
		save_or_open_puzzle_level(true);
		return true;
	}

	if (button_event(ev, &btn_play)) {
		game.puzzle_id = -1;
		game.puzzle = &puzzle;
		game.testplaying_puzzle = true;
		scene_switch("game");
		return true;
	}

	if (button_event(ev, &btn_help)) {
		overlay_switch("puzzle_editor_help");
		return true;
	}

	switch (ev->type) {

	case SDL_EVENT_MOUSE_BUTTON_DOWN: {}
		SDL_FPoint mouse;
		mouse_get_state_scaled(&mouse);

		// center grid
		float grid_w = puzzle.width * CELL;
		float grid_h = puzzle.height * CELL;
		float gx = (SCREEN_W - grid_w) / 2.0f;
		float gy = (SCREEN_H - grid_h) / 2.0f;
		if (SDL_PointInRectFloat(&POINT(mouse.x, mouse.y), &RECT(gx, gy, grid_w, grid_h))) {
			int cx = (int)((mouse.x - gx) / (CELL));
			int cy = (int)((mouse.y - gy) / (CELL));
			if (cx >= 0 && cx < puzzle.width && cy >= 0 && cy < puzzle.height)
				sel = (SDL_Point){cx, cy};

			return true;
		}
		break;

	case SDL_EVENT_KEY_DOWN: {}
		SDL_Keycode key = ev->key.key;
		SDL_Keymod mods = SDL_GetModState();

		// Ctrl+S to save puzzle file
		if ((mods & SDL_KMOD_CTRL) && (key == SDLK_S)) {
			save_or_open_puzzle_level(true);
			return true;
		}

		// Ctrl+O to open a puzzle file
		if ((mods & SDL_KMOD_CTRL) && (key == SDLK_O)) {
			save_or_open_puzzle_level(false);
			return true;
		}

		// Page up/down with SHIFT change size by 0.5
		if (key == SDLK_PAGEUP) {
			puzzle.boardsize += 0.5f;
			puzzle.boardsize = SDL_min(puzzle.boardsize, 4.0f);
		}
		if (key == SDLK_PAGEDOWN) {
			puzzle.boardsize -= 0.5f;
			puzzle.boardsize = SDL_max(puzzle.boardsize, 1.0f);
		}

		// Arrow keys
		if (key == SDLK_UP || key == SDLK_DOWN || key == SDLK_LEFT || key == SDLK_RIGHT) {
			if (mods & SDL_KMOD_SHIFT) {
				// resize integer steps
				if (key == SDLK_LEFT)  puzzle.width--;
				if (key == SDLK_RIGHT) puzzle.width++;
				if (key == SDLK_UP)    puzzle.height--;
				if (key == SDLK_DOWN)  puzzle.height++;

				puzzle.width = SDL_clamp(puzzle.width, 1, MAX_W);
				puzzle.height = SDL_clamp(puzzle.height, 1, MAX_H);
			} else {
				// move selector
				if (key == SDLK_LEFT)  sel.x--;
				if (key == SDLK_RIGHT) sel.x++;
				if (key == SDLK_UP)    sel.y--;
				if (key == SDLK_DOWN)  sel.y++;
			}

			sel.x = SDL_clamp(sel.x, 0, puzzle.width - 1);
			sel.y = SDL_clamp(sel.y, 0, puzzle.height - 1);

			return true;
		}

		// Number input (0-9)
		if (key == SDLK_0)
			return puzzle_set_cell(sel.x, sel.y, 0);

		if (key >= SDLK_1 && key <= SDLK_9) {
			char v = key - SDLK_0 + '0';
			return puzzle_set_cell(sel.x, sel.y, v);
		}

		// Keypad
		switch (key) {
		case SDLK_KP_0: return puzzle_set_cell(sel.x, sel.y, 0);
		case SDLK_KP_1: return puzzle_set_cell(sel.x, sel.y, '1');
		case SDLK_KP_2: return puzzle_set_cell(sel.x, sel.y, '2');
		case SDLK_KP_3: return puzzle_set_cell(sel.x, sel.y, '3');
		case SDLK_KP_4: return puzzle_set_cell(sel.x, sel.y, '4');
		case SDLK_KP_5: return puzzle_set_cell(sel.x, sel.y, '5');
		case SDLK_KP_6: return puzzle_set_cell(sel.x, sel.y, '6');
		case SDLK_KP_7: return puzzle_set_cell(sel.x, sel.y, '7');
		case SDLK_KP_8: return puzzle_set_cell(sel.x, sel.y, '8');
		case SDLK_KP_9: return puzzle_set_cell(sel.x, sel.y, '9');
		}

		break;
	}

	return false;
}

static void puzzle_editor_update(float dt) {

}

static void puzzle_editor_draw(void) {
	//text_draw_shadow("Puzzle Editor", 10, 10, 3);

	float grid_w = puzzle.width * CELL;
	float grid_h = puzzle.height * CELL;
	float gx = (SCREEN_W - grid_w) / 2.0f;
	float gy = (SCREEN_H - grid_h) / 2.0f;

	// background
	draw_set_color(0xA0A0A0);
	draw_fill_rect(&RECT(gx-4, gy-4, grid_w+8, grid_h+8));

	for (int y = 0; y < puzzle.height; y++) {
		for (int x = 0; x < puzzle.width; x++) {
			SDL_FRect cellrect = RECT(gx + x*CELL+1, gy + y*CELL+1, CELL-2, CELL-2);
			draw_set_color((x == sel.x && y == sel.y) ? 0x303080 : 0x303030);
			draw_fill_rect(&cellrect);

			char v = puzzle.board[y][x];
			if (v == 0)
				continue;

			font_set_color(color_numbers((int)(v - '0')));
			font_draw_char_shadow(v, cellrect.x + puzzle.boardsize, cellrect.y - 2, puzzle.boardsize);
		}
	}

	button(&btn_new);
	button(&btn_open);
	button(&btn_save);
	button(&btn_play);
	button(&btn_help);
}

Scene puzzle_editor_scene = {
	"puzzle_editor",
	puzzle_editor_init,
	puzzle_editor_event,
	puzzle_editor_update,
	puzzle_editor_draw,
	CLR_BACKGROUND_1
};
