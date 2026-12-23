#pragma once
#include "poker.h"
/* Pictures and fonts packed by tools/gen_assets.py from art/ */
struct image { short w, h; const u8 *px, *a; const u32 *pal; };     /* a: alpha plane or 0 */
struct patch { short x, y; struct image im; };
struct glyph { u32 at; u8 w, h; signed char x, y; u8 adv; };
struct font { short height, ascent, cap; const struct glyph *g; };
extern const u8 blob[];
extern const struct image img_room[VENUES], img_table[VENUES], img_title[8], img_back_t;
extern const struct image img_card_l[53], img_card_m[53], img_card_s[53];   /* [52] is the back */
extern const struct image img_person[CHARS], img_thumb[CHARS], img_mini[CHARS];
extern const struct patch img_face[CHARS][FACES];
extern const struct font font_small, font_mid, font_bold, font_big;
