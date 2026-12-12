#include "color.h"
#include "consts.h"
#include "draw.h"
#include "gamemode.h"
#include "gamesettings.h"
#include "gamestate.h"
#include "gui/button.h"
#include "gui/textinput.h"
#include "highscores.h"
#include "input.h"
#include "overlay.h"
#include "scene.h"
#include "text.h"
#include <SDL3/SDL.h>

static Button exit_button;
static TextInput name_input;

void success_init(void) {
	BUTTON(exit_button, RECT(0, 0, 150, 40), "Return");
	if (game.mode != GM_Puzzle) {
		TEXTINPUT(name_input, RECT(0, 0, 200, 40), "Player");
		name_input.max_length = 12;

		if (settings()->last_username[0] != '\0')
			textinput_settext(&name_input, settings()->last_username);
	}
}

bool success_event(const SDL_Event *ev) {
	if (button_event(ev, &exit_button) || is_escaping(ev)) {
		overlay_hide();
		if (game.mode == GM_Puzzle) {
			if (game.testplaying_puzzle)
				scene_switch("puzzle_editor");
			else
				scene_switch("puzzle_select");
		} else {
			highscore_register(game, name_input.buffer);
			SDL_strlcpy(settings()->last_username, name_input.buffer, sizeof(settings()->last_username));
			overlay_hide();
			scene_switch("selectmode");
		}
		return true;
	}

	if (game.mode != GM_Puzzle)
		textinput_event(ev, &name_input);

	return false;
}

void success_draw(void) {
	draw_translucent_overlay();

	SDL_FRect bg_rect = draw_centered_fill_rect(
		POINT(20 * 10, 20 * 12),
		CLR_BACKGROUND_2);

	SDL_FRect text_rect = {bg_rect.x, bg_rect.y, bg_rect.w, 20*2};
	text_draw_shadow_centered("You did it!", &text_rect, 2);

	SDL_FPoint score_pos = { bg_rect.x + 20, bg_rect.y + 20*2.5 };

	text_draw_shadow("Final score:", score_pos.x, score_pos.y, 1.5);
	FMT_STRING(scoretext, 128, "%d", game.score);
	score_pos.y += 25;
	text_draw_shadow(scoretext, score_pos.x, score_pos.y, 1.5);

	if (game.mode != GM_Puzzle) {
		score_pos.y += 30;
		text_draw_shadow("Your name:", score_pos.x, score_pos.y, 1.5);

		name_input.rect.x = bg_rect.x + 20;
		name_input.rect.y = score_pos.y + 20;
		name_input.rect.w = bg_rect.w - 40;
		textinput(&name_input);
	}

	exit_button.rect.x = bg_rect.x + CENTER(bg_rect.w, exit_button.rect.w);
	exit_button.rect.y = bg_rect.y + 20*9;

	button(&exit_button);
}

Overlay success_overlay = {
	"success",
	success_init,
	success_event,
	NULL,
	success_draw
};
