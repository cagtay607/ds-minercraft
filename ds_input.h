/*
 * MinerCraft DS - kontrol katmani (libnds)
 *
 *   D-Pad       : yuru (yukari 2 kez = kos)
 *   Dokunmatik  : surukle = bakis | alttaki hotbar'a dokun = slot sec
 *   L           : blok koy / etkilesim (basili tut = tekrar)
 *   R           : kir / saldir (basili tut)
 *   Y           : envanter     X : comel     B : zipla     A : esya at
 *   START       : menu         SELECT : bakis hassasiyeti (1..8)
 */
#ifndef DS_INPUT_H
#define DS_INPUT_H
#include <nds.h>

#define HOTBAR_SLOTS 9
#define HOTBAR_X0    16     /* konsol sutun 2 */
#define HOTBAR_SLOT_W 24    /* 3 karakter */
#define HOTBAR_Y     168    /* konsol satir 21 */

typedef struct {
    int fwd, side;            /* -1, 0, 1 */
    int lookDX, lookDY;       /* bu karedeki surukleme (piksel) */
    int place, placeHeld;     /* L: kenar / basili */
    int breakHeld;            /* R */
    int inventory;            /* Y kenar */
    int crouch;               /* X basili */
    int jump;                 /* B basili */
    int back;                 /* B kenar (menulerde geri) */
    int drop;                 /* A kenar (menulerde onay) */
    int menu;                 /* START kenar */
    int select;               /* SELECT kenar */
    int up, down;             /* D-Pad kenar (menu gezinme) */
    int sprint;
    int hotbarSelect;         /* -1 ya da 0..8 */
    int tap, tapX, tapY;      /* yeni dokunus */
} DSInput;

static inline void ds_input_poll(DSInput *in)
{
    static touchPosition prev;
    static int touching = 0, dragging = 0;
    static int sprintOn = 0, lastUp = -100, frame = 0;
    u32 down, held;

    scanKeys();
    down = keysDown();
    held = keysHeld();
    frame++;

    in->fwd  = (held & KEY_UP)    ? 1 : (held & KEY_DOWN) ? -1 : 0;
    in->side = (held & KEY_RIGHT) ? 1 : (held & KEY_LEFT) ? -1 : 0;

    if (down & KEY_UP) {
        if (frame - lastUp < 15) sprintOn = 1;
        lastUp = frame;
    }
    if (!(held & KEY_UP)) sprintOn = 0;
    in->sprint = sprintOn;

    in->place     = (down & KEY_L) != 0;
    in->placeHeld = (held & KEY_L) != 0;
    in->breakHeld = (held & KEY_R) != 0;
    in->inventory = (down & KEY_Y) != 0;
    in->crouch    = (held & KEY_X) != 0;
    in->jump      = (held & KEY_B) != 0;
    in->back      = (down & KEY_B) != 0;
    in->drop      = (down & KEY_A) != 0;
    in->menu      = (down & KEY_START) != 0;
    in->select    = (down & KEY_SELECT) != 0;
    in->up        = (down & KEY_UP) != 0;
    in->down      = (down & KEY_DOWN) != 0;

    in->lookDX = in->lookDY = 0;
    in->hotbarSelect = -1;
    in->tap = 0;

    if (down & KEY_TOUCH) {
        touchPosition t;
        touchRead(&t);
        touching = 1;
        in->tap = 1; in->tapX = t.px; in->tapY = t.py;
        dragging = (t.py < HOTBAR_Y);
        if (!dragging && t.px >= HOTBAR_X0) {
            int s = (t.px - HOTBAR_X0) / HOTBAR_SLOT_W;
            if (s < HOTBAR_SLOTS) in->hotbarSelect = s;
        }
        prev = t;
    } else if ((held & KEY_TOUCH) && touching) {
        if (dragging) {
            touchPosition t;
            touchRead(&t);
            in->lookDX = t.px - prev.px;
            in->lookDY = t.py - prev.py;
            prev = t;
        }
    } else {
        touching = dragging = 0;
    }
}
#endif
