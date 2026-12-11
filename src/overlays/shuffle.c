#include "board.h"
#include "color.h"
#include "consts.h"
#include "draw.h"
#include "gamestate.h"
#include "gui/button.h"
#include "input.h"
#include "overlay.h"
#include "text.h"
#include <SDL3/SDL.h>
#include <stdio.h>

static Button yes_button, no_button;

void shuffle_init(void) {
	BUTTON(yes_button, RECT(0, 0, 70, 25), "Yes");
	BUTTON(no_button, RECT(0, 0, 70, 25), "No");
}

bool shuffle_event(const SDL_Event *ev) {
	if (button_event(ev, &yes_button)) {
		gamestate_clear();
		game.dirty = true;
		board_shuffle_animated(&game.board, 1);

		if (!current_gamemode().unlimited_shuffles)
			game.shuffles--;

		overlay_hide();
		return true;
	}

	if (button_event(ev, &no_button) || is_escaping(ev)) {
		overlay_hide();
		return true;
	}

	return false;
}

void shuffle_update(void) {
	yes_button._disabled = game.board.anim.animating;
}

void shuffle_draw(void) {
	SDL_FRect bg_rect = {23 * 20, 40, 9 * 20, 20 * 5.5};
	draw_set_color(CLR_BACKGROUND_2);
	draw_fill_rect(&bg_rect);

	SDL_FRect text_rect = {bg_rect.x, bg_rect.y, bg_rect.w, 20*2};
	text_draw_shadow_centered("Shuffle?", &text_rect, 2);

	SDL_FPoint score_pos = { bg_rect.x + 10, bg_rect.y + 20*2 };

	if (current_gamemode().unlimited_shuffles) {
		text_draw_shadow("Unlimited shuffles", score_pos.x, score_pos.y, 1.5);
	} else {
		text_draw_shadow("Shuffles left:", score_pos.x, score_pos.y, 1.5);
		FMT_STRING(scoretext, 128, "%d", game.shuffles);
		score_pos.x += 130;
		text_draw_shadow(scoretext, score_pos.x, score_pos.y, 1.5);
	}

	float btn_x = bg_rect.x + CENTER(bg_rect.w, yes_button.rect.w);

	yes_button.rect.x = bg_rect.x + 10;
	yes_button.rect.y = bg_rect.y + 20 * 3.5;

	button(&yes_button);

	no_button.rect.x = bg_rect.x + 100;
	no_button.rect.y = bg_rect.y + 20 * 3.5;

	button(&no_button);
}

Overlay shuffle_overlay = {
	"shuffle",
	shuffle_init,
	shuffle_event,
	shuffle_update,
	shuffle_draw
};
