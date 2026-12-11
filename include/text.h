#ifndef TEXT_H
#define TEXT_H

/*
 * src/game/text.c (frontend): text*: textPrint, textQueueAdd/Draw/Reap,
 * textLoadFonts
 */

#include "types.h"
#include "PR/sp.h"

/* textSetFont's two fonts: "bigfinal.bmp" (capitals) and "helpfnt3.bmp". */
enum TextFont {
    TEXT_FONT_BIG,
    TEXT_FONT_HELP
};

/* textPrint's last argument: left at x, or centred on it (and raised by
 * twelve times the y scale). */
enum TextAlign {
    TEXT_ALIGN_LEFT,
    TEXT_ALIGN_CENTER
};

/* TextEntry.state: textQueueDraw draws a NEW entry once and marks it DRAWN;
 * textQueueReap frees the DRAWN ones. */
enum TextState {
    TEXT_STATE_NEW = 1,
    TEXT_STATE_DRAWN = 2
};

/* A queued line of text (text.c): what textPrint queues and
 * returns, a node of the circular list headed at gTextQueue (the first two
 * members are the links), the text, a position, two scales, a colour, a
 * state (textQueueDraw draws entries in state 1 once and promotes them to 2,
 * and skips those in 2). Four files had it, identically, as Entry; the name
 * is five other records' too. */
struct TextEntry {
    /* 0x00 */ struct TextEntry *next;
    /* 0x04 */ struct TextEntry *prev;
    /* 0x08 */ u8  text[0x40];
    /* 0x48 */ s32 x;
    /* 0x4C */ s32 y;
    /* 0x50 */ f32 scaleX;
    /* 0x54 */ f32 scaleY;
    /* 0x58 */ u8  r;
    /* 0x59 */ u8  g;
    /* 0x5A */ u8  b;
    /* 0x5B */ u8  a;
    /* 0x5C */ s32 state;
    /* 0x60 */ struct FontInfo *font;   /* the font current when it was queued */
}; /* 0x64 */

void textSetFont(u8 font);
void textLoadFonts(void);
void textQueueInit(void);
s16 textWidth(u8 *str, f32 scale, f32 scaleY);
void textQueueRemove(TextEntry *node);
void textQueueReap(void);
void textQueueClear(void);
void textQueueDraw(void);
TextEntry *textPrint(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, u8 *text, u8 centered);
void textEncodeLarge(u8 *str);

/* The sprite every string is laid out into and drawn as (screen.c). */
extern Sprite gTextSprite;
extern f32 gTextScale;

#endif /* TEXT_H */
