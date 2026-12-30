#pragma once

void tooltip_show(const char *text);
void tooltip_show_scale(const char *text, int scale);
const char *tooltip_get_text(void);
void tooltip_hide(void);
void tooltip_draw(void);
