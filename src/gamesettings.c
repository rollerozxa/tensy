#include "gamesettings.h"
#include "fileio.h"

#define DEFAULT_FLAGS \
	  (1ULL << FLAG_SOUND) \
	+ (1ULL << FLAG_MUSIC)

static Settings settings_data = {0};

static bool dirty = false;

Settings *settings(void) {
	return &settings_data;
}

void settings_markdirty(void) {
	dirty = true;
}

bool settings_getflag(SettingFlags flag) {
	return settings_data.flags & (1ULL << flag);
}

void settings_toggleflag(SettingFlags flag) {
	dirty = true;
	settings_data.flags = settings_data.flags ^ (1ULL << flag);
}

static const uint8_t LATEST_VER = 2;

static char settings_file[512];

static float time_elapsed = 0.f;
void settings_savetimer(float dt) {
	time_elapsed += dt;
	settings_data.playtime += dt;

	// Autosave every 15 minutes if nothing changed, or every minute if something important did.
	if ((dirty && time_elapsed > 60.f) || time_elapsed > 15.f*60.f) {
		time_elapsed = 0.f;
		dirty = false;
		settings_save();
	}
}

void settings_init_defaults(void) {
	memset(&settings_data, 0, sizeof(settings_data));
	settings_data.flags = DEFAULT_FLAGS;
	settings_data.boardsize_choice = 2; // Default to big board size
}

bool settings_load(void) {
	fileio_pref_path(settings_file, sizeof(settings_file), "settings.dat");

	SDL_IOStream *io = SDL_IOFromFile(settings_file, "rb");
	if (!io)
		return false;

	uint8_t filever;
	READ_BYTE(filever);
	if (filever > LATEST_VER) {
		SDL_CloseIO(io);
		return false; // uhh
	}

	READ_UINT(settings_data.flags);
	READ_DOUBLE(settings_data.playtime);
	READ_LONG(settings_data.numbers_removed);
	READ_LONG(settings_data.total_accumulated_score);
	READ_STRING(settings_data.last_username, 12);
	settings_data.last_username[12] = '\0';

	for (int i = 0; i < 9; ++i)
		READ_UINT(settings_data.numbers[i]);

	if (filever >= 2)
		READ_BYTE(settings_data.boardsize_choice);

	SDL_CloseIO(io);

	return true;
}

bool settings_save(void) {
	SDL_IOStream *io = SDL_IOFromFile(settings_file, "wb");
	if (!io)
		return false;

	WRITE_BYTE(LATEST_VER);
	WRITE_UINT(settings_data.flags);
	WRITE_DOUBLE(settings_data.playtime);
	WRITE_LONG(settings_data.numbers_removed);
	WRITE_LONG(settings_data.total_accumulated_score);
	WRITE_STRING(settings_data.last_username, 12);

	for (int i = 0; i < 9; ++i)
		WRITE_UINT(settings_data.numbers[i]);

	WRITE_BYTE(settings_data.boardsize_choice);

	SDL_CloseIO(io);

	return true;
}

void settings_clear(void) {
	settings_init_defaults();
	settings_save();
}
