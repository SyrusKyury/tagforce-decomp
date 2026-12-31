// @range 0x0880597C-0x08807460
// @rodata 0x0880B460-0x0880B484
/* Password screen scenes: intro message, keypad input (8 digits), digit reveal and lookup
   (card_id_from_password), card found (name typed out, card added to the collection), not found,
   quit. Messages come from strTbl_<lang>.bin and are typed out one glyph every 2 frames. */
#include "libpassword.h"
#ifndef __MWERKS__
#include "host_pointer.h"
/* a text or a picture waits for the player: circle, cross or a click anywhere */
#define ANY_BUTTON ((pad_get()->b.trig & 0x6000) || host_pointer_advance())
#else
#define ANY_BUTTON pad_get()->b.trig & 0x6000
#endif
#ifndef __MWERKS__
#include "host_ehf.h"

#define KEYS (KEY_ENTER + 1)
#define LIT(key) ((key) * 30 + 8)      /* a frame of the animation in which the key is lit */

static int key_box[KEYS][4];           /* x, y, w, h of the light of a key; w 0: not known */
static int key_reach[KEYS];            /* half of the way to the next key, twice as the distances below */

static int far_apart(int a, int b) { return a > b ? a - b : b - a; }

/* The keys are drawn by an animation, 30 frames for each: the first shows the keypad at rest, the others light the key up, so the
   difference is the place of the key. A part that blinks on its own is different too, but it also does so while other keys are lit. */
static void find_keys(void *ehf)
{
    int key, i, x, y, bases[5];

    for (key = 0; key < KEYS; key++) {
        bases[0] = key * 30;
        for (i = 1; i < 5; i++)
            bases[i] = LIT((key + 3 * i) % KEYS);
        if (!ehf_frame_own_box(ehf, LIT(key), bases, 5, key_box[key]) && !ehf_frame_box(ehf, LIT(key), key * 30, key_box[key]))
            key_box[key][2] = 0;
    }
    for (key = 0; key < KEYS; key++) {
        key_reach[key] = 0;
        for (i = 0; i < KEYS; i++) {
            if (i == key || key_box[i][2] == 0)
                continue;
            x = far_apart(2 * key_box[key][0] + key_box[key][2], 2 * key_box[i][0] + key_box[i][2]);
            y = far_apart(2 * key_box[key][1] + key_box[key][3], 2 * key_box[i][1] + key_box[i][3]);
            if (y > x)
                x = y;
            if (key_reach[key] == 0 || x / 2 < key_reach[key])
                key_reach[key] = x / 2;
        }
    }
}

/* The key under the pointer, or -1. Only a part of a key may light up, so a key reaches half of the way to the next one. Where two
   lights overlap, the key counts whose middle is nearer, measured in its own size: the enter key can be wider than the others. */
static int key_under_pointer(void)
{
    static void *asked;                /* the animation that the places were taken from */
    void *ehf = res_get(RES_KEYPAD);
    int key, best = -1, distance, nearest = 0, dx, dy;

    if (ehf == 0 || !host_pointer()->inside)
        return -1;
    if (asked != ehf) {
        asked = ehf;
        find_keys(ehf);
    }
    for (key = 0; key < KEYS; key++) {
        int *box = key_box[key];

        if (box[2] == 0)
            continue;
        dx = far_apart(2 * host_pointer()->x + 1, 2 * box[0] + box[2]);
        dy = far_apart(2 * host_pointer()->y + 1, 2 * box[1] + box[3]);
        if (!host_pointer_in(box[0], box[1], box[2], box[3]) && (dx > key_reach[key] || dy > key_reach[key]))
            continue;
        dx = dx * 256 / box[2];
        dy = dy * 256 / box[3];
        distance = dx > dy ? dx : dy;
        if (best < 0 || distance < nearest) {
            best = key;
            nearest = distance;
        }
    }
    return best;
}

/* The keypad: hovering moves the cursor, a click presses the key. With 8 digits only enter, clear and back are left. */
static PadState *keypad_mouse(PadState *pad)
{
    static PadState with_mouse;
    KeyCursor *c = &pw.cur;
    int key = key_under_pointer(), click;

    if (key < 0)
        return pad;
    if (pw.ndigits >= 8 && key < KEY_CLEAR) {
        host_pointer_hint(HOST_HINT_REFUSED);
        return pad;
    }
    host_pointer_hint(HOST_HINT_CLICKABLE);
    click = host_pointer_take(HOST_POINTER_LEFT);
    if (!click && !host_pointer()->moved)
        return pad;
    if (key == KEY_ENTER) {
        c->row = 0;
    } else if (key == 0 || key >= KEY_CLEAR) {
        c->row = 1;
        c->col = key == 0 ? 1 : key == KEY_CLEAR ? 0 : 2;
    } else {
        c->row = (key - 1) / 3 + 2;
        c->col = (key - 1) % 3;
    }
    if (!click)
        return pad;
    with_mouse = *pad;
    with_mouse.b.trig |= region_pick_value(0);
    return &with_mouse;
}

/* A question on the monitor: a click on the text is the accept button that the text names. */
static int message_clicked(void)
{
    if (!host_pointer_in(25, 78, 280, 161))
        return 0;
    host_pointer_hint(HOST_HINT_CLICKABLE);
    return host_pointer_take(HOST_POINTER_LEFT);
}
#define ACCEPTED ((pad_get()->b.trig & region_pick_value(0)) || message_clicked())
#else
#define ACCEPTED pad_get()->b.trig & region_pick_value(0)
#endif


void keypad_reset(void)
{
    pw.ndigits = 0;
    pw.cur.anim = 3;
    key_select(0);
    digits_refresh();
}

/* typed digits, then the blinking cursor tube, then blank tubes */
void digits_refresh(void)
{
    int i;
    unsigned char n;

    for (i = 0; i < 8; i++) {
        n = pw.ndigits;
        if (i < n)
            digit_set_anim(i, pw.digits[i]);
        else if (i == n)
            digit_set_anim(n, GLYPH_CURSOR);
        else
            digit_set_anim(i, GLYPH_BLANK);
    }
}

/* scene 1: intro message; keys flash at random while it types out */
void st_intro(void)
{
    RandSeed *r;

    switch (pw.step) {
    case 0:
        wcscpy(pw.text, table_get_entry(res_get(RES_STRINGS), 1));
        pw.text_len = wtext_count_tags(pw.text);
        pw.text_pos = 0;
        pw.typing = 1;
        pw.timer = 0;
        pw.step = 1;
        rand3_seeds[rand3_slot].lcg = 3;
        break;
    case 1:
        if (ANY_BUTTON) {
            pw.text_pos = pw.text_len;
            digits_refresh();
            pw.cur.anim = 0;
            key_set_anim(key_at(pw.cur.col, pw.cur.row), 0);
            pw.scene = 2;
            bgm_stop(0x627E);
            pw.timer = 0;
            pw.text_skip = 1;
            pw.typing = 0;
        } else {
            if (!pw.text_skip) {
                r = &rand3_seeds[rand3_slot];
                r->lcg *= 0x41C64E6D;
                r->lcg += 0x3039;
                key_set_anim((int)(r->lcg >> 16 & 0x7FFF) % 12, 2);
            }
            if (++pw.timer >= 2) {
                if (++pw.text_pos >= pw.text_len) {
                    digits_refresh();
                    pw.cur.anim = 0;
                    key_set_anim(key_at(pw.cur.col, pw.cur.row), 0);
                    pw.scene = 2;
                    bgm_stop(0x627E);
                    pw.text_skip = 1;
                    pw.typing = 0;
                }
                pw.timer = 0;
            }
        }
        break;
    }
}


/* scene 2: keypad. Circle/cross (region dependent) press the key under the cursor or quit,
   square deletes, the d-pad moves (only the enter row once 8 digits are typed) */
void st_input(void)
{
    PadState *pad;
    KeyCursor *c;
    unsigned char key;
    unsigned int trig;
    int ok;
    int i;
    KeyCursor prev;

    pad = pad_get();
    c = &pw.cur;
    key = key_at(c->col, c->row);
    memcpy(&prev, c, 2);
#ifndef __MWERKS__
    pad = keypad_mouse(pad);
    key = key_at(c->col, c->row);
#endif
    if (c->anim == 1) {
        if (key_anim_done()) {
            c->anim = 0;
            key_set_anim(key, 0);
        }
    }
    trig = pad->b.trig;
    if (trig & region_pick_value(0)) {
        ok = 1;
        switch (key) {
        case KEY_ENTER:
            for (i = 0; i < 8; i++)
                digit_set_anim(i, GLYPH_CURSOR);
            pw.step = 0;
            pw.timer = 0;
            pw.scene = 3;
            se_play(0x6282);
            break;
        case KEY_BACK:
            if (pw.ndigits == 0) {
                ok = 0;
                break;
            }
            digit_set_anim(pw.ndigits, GLYPH_BLANK);
            pw.ndigits--;
            digit_set_anim(pw.ndigits, GLYPH_CURSOR);
            se_play(0x6281);
            break;
        case KEY_CLEAR:
            if (pw.ndigits == 0) {
                ok = 0;
                break;
            }
            pw.ndigits = 0;
            digit_set_anim(0, GLYPH_CURSOR);
            for (i = 1; i < 8; i++)
                digit_set_anim(i, GLYPH_BLANK);
            se_play(0x6280);
            break;
        default:
            digit_set_anim(pw.ndigits, key);
            pw.digits[pw.ndigits++] = key;
            digit_set_anim(pw.ndigits, GLYPH_CURSOR);
            se_play(0x627F);
            if (pw.ndigits >= 8) {
                c->row = 0;
                c->col = c->col & 0xFE;
            }
            break;
        }
        if (ok) {
            c->anim = 1;
            key_set_anim(key, 1);
            return;
        }
    } else if (trig & region_pick_value(1)) {
        pw.step = 0;
        pw.timer = 0;
        pw.scene = 6;
        key_set_anim(key, 3);
    } else if (trig & 0x8000) {
        if (pw.ndigits > 0) {
            c->anim = 1;
            key_set_anim(KEY_BACK, 1);
            if (pw.ndigits >= 8 && key == KEY_ENTER)
                key_select(0);
            digit_set_anim(pw.ndigits, GLYPH_BLANK);
            pw.ndigits--;
            digit_set_anim(pw.ndigits, GLYPH_CURSOR);
            return;
        }
    } else {
        trig = pad->b.rep;
        if (trig & 0x10) {
            if (pw.ndigits >= 8)
                c->row = (c->row + 1) & 1;
            else if (c->row == 4)
                c->row = 1;
            else
                c->row++;
        } else if (trig & 0x40) {
            if (pw.ndigits >= 8)
                c->row = (c->row + 1) & 1;
            else if (c->row == 1)
                c->row = 4;
            else
                c->row--;
        } else if (trig & 0x80) {
            if (pw.ndigits >= 8) {
                if (c->row == 1)
                    c->col = (c->col + 2) & 3;
            } else {
                c->col = (c->col + 2) % 3;
            }
        } else if (trig & 0x20) {
            if (pw.ndigits >= 8) {
                if (c->row == 1)
                    c->col = (c->col + 2) & 3;
            } else {
                c->col = (c->col + 1) % 3;
            }
        }
    }
    if (prev.col != c->col || prev.row != c->row) {
        key = key_at(c->col, c->row);
        c->anim = 0;
        key_set_anim(key, c->anim);
    }
}

/* scene 3: the digits light up one by one, then the password is looked up; a card is accepted
   if its id is in range, flag31 is set and it is not one of the excluded ids */
void st_check(void)
{
    KeyCursor *c = &pw.cur;
    int pass;
    int id;
    int i;

    if (c->anim == 1 && key_anim_done()) {
        c->anim = 0;
        key_set_anim(0, 3);
    }
    switch (pw.step) {
    case 0:
        if (++pw.timer >= 30) {
            wcscpy(pw.text, table_get_entry(res_get(RES_STRINGS), 12));
            pw.text_len = wtext_count_tags(pw.text);
            pw.text_pos = 0;
            pw.timer = 0;
            pw.step = 1;
            pw.typing = 1;
            se_play(0x6283);
        }
        break;
    case 1:
        if (ANY_BUTTON) {
            pw.text_pos = pw.text_len;
            pw.step++;
            pw.timer = 0;
            pw.typing = 0;
        } else if (++pw.timer >= 2) {
            if (++pw.text_pos >= pw.text_len) {
                pw.step++;
                pw.typing = 0;
            }
            pw.timer = 0;
        }
        break;
    case 2 ... 9:   /* light the digits one by one */
        if (++pw.timer >= 20) {
            digit_set_anim(pw.step - 2, pw.digits[pw.step - 2]);
            pw.step++;
            pw.timer = 0;
        }
        break;
    case 10:
        bgm_stop(0x6283);
        pass = 0;
        for (i = 0; i < 8; i++) {
            pass *= 10;
            pass += pw.digits[i];
        }
        id = card_id_from_password(pass);
#ifndef __MWERKS__
        if (id >= 0xFA7 && id < 8192 && card_get_flag31(id) && !card_is_forbidden(id)) {
#else
        if (id >= 0xFA7 && id <= 0x1B2D && card_get_flag31(id) && !card_is_forbidden(id)) {
#endif
            pw.card_id = id;
            cip_read_card(pw.cip, id, inv_get_hi(id));
            pw.scene = 4;
        } else {
            pw.scene = 5;
        }
        pw.password = pass;
        pw.step = 0;
        pw.timer = 0;
        break;
    }
}

/* scene 4: "password <n>" message, the card name typed out, the card image, then the second message
   and the help lines; the card goes into the collection (inv_set_bit0) */
int st_found(void)
{
    unsigned short msg[0x400];
    unsigned short name[0x400];
    int i;
    unsigned short ch;

    switch (pw.step) {
    case 0:
        if (++pw.timer >= 30) {
            wsprintf(msg, table_get_entry(res_get(RES_STRINGS), 3), pw.password);
            wcscpy(pw.text, msg);
            pw.text_len = wtext_count_tags(pw.text);
            pw.text_pos = 0;
            pw.timer = 0;
            pw.step = 1;
            pw.typing = 1;
        }
        break;
    case 1:
        if (++pw.timer >= 2) {
            if (++pw.text_pos >= pw.text_len) {
                pw.step = 2;
                wtext_strip_tags(name, card_get_name(pw.card_id));
                wsprintf(pw.name_full, table_get_entry(res_get(RES_STRINGS), 2), name);
                memset(pw.name_shown, 0, sizeof(pw.name_shown));
                pw.name_pos = 0;
                se_play(0x6284);
            }
            pw.timer = 0;
        }
        break;
    case 2:
        if (++pw.timer >= 2) {
            i = pw.name_pos;
            ch = pw.name_full[i];
            if (ch != 0) {
                pw.name_shown[i] = ch;
                pw.name_pos++;
                if (ch == '$') {   /* a 4-glyph tag: copied whole */
                    memcpy(&pw.name_shown[i + 1], &pw.name_full[i + 1], 6);
                    pw.name_pos += 3;
                }
            } else {
                pw.step = 3;
                pw.typing = 0;
            }
            pw.timer = 0;
        }
        break;
    case 3:
        if (++pw.timer >= 60) {
            pw.step = 4;
            pw.timer = 0;
            se_play(0x6286);
        }
        break;
    case 4:
        pw.timer++;
        if (pw.timer > 120 && ((ANY_BUTTON) || pw.timer > 600)) {
            inv_set_bit0(pw.card_id);
            pw.step = 5;
            pw.timer = 0;
        }
        break;
    case 5:
        if (++pw.timer >= 120) {
            wcscpy(pw.text2, table_get_entry(res_get(RES_STRINGS), 4));
            pw.text_len = wtext_count_tags(pw.text2);
            pw.text2_pos = 0;
            pw.step = 6;
            pw.timer = 0;
            pw.typing = 1;
        }
        break;
    case 6:
        if (ANY_BUTTON) {
            pw.text2_pos = pw.text_len;
            pw.step = 7;
            pw.typing = 0;
            pw.timer = 0;
        } else if (++pw.timer >= 2) {
            if (++pw.text2_pos >= pw.text_len) {
                pw.step = 7;
                pw.typing = 0;
            }
            pw.timer = 0;
        }
        break;
    case 7:
        if (pad_get()->b.trig & region_pick_value(1))
            return 1;
        if (ACCEPTED) {
            pw.timer = 0;
            pw.step = 8;
        }
        break;
    case 8:
        if (++pw.timer >= 30) {
            pw.text_pos = 0;
            pw.timer = 0;
            pw.step = 0;
            pw.scene = 1;
            keypad_reset();
            memset(pw.text, 0, sizeof(pw.text));
        }
        break;
    }
    return 0;
}

/* scene 5: no card for this password */
int st_not_found(void)
{
    unsigned short msg[0x400];

    switch (pw.step) {
    case 0:
        if (++pw.timer >= 30) {
            wsprintf(msg, table_get_entry(res_get(RES_STRINGS), 10), pw.password);
            wcscpy(pw.text, msg);
            pw.text_len = wtext_count_tags(pw.text);
            pw.text_pos = 0;
            pw.timer = 0;
            pw.step = 1;
            pw.typing = 1;
        }
        break;
    case 1:
        if (++pw.timer >= 2) {
            if (++pw.text_pos >= pw.text_len) {
                pw.step = 2;
                wcscpy(pw.text2, table_get_entry(res_get(RES_STRINGS), 11));
                pw.text_len = wtext_count_tags(pw.text2);
                pw.text2_pos = 0;
                se_play(0x6285);
            }
            pw.timer = 0;
        }
        break;
    case 2:
        if (ANY_BUTTON) {
            pw.text2_pos = pw.text_len;
            pw.step = 3;
            pw.timer = 0;
            pw.typing = 0;
        }
        if (++pw.timer >= 2) {
            if (++pw.text2_pos >= pw.text_len) {
                pw.step = 3;
                pw.typing = 0;
            }
            pw.timer = 0;
        }
        break;
    case 3:
        if (pad_get()->b.trig & region_pick_value(1))
            return 1;
        if (ACCEPTED) {
            pw.timer = 0;
            pw.step = 4;
        }
        break;
    case 4:
        if (++pw.timer >= 30) {
            pw.text_pos = 0;
            pw.timer = 0;
            pw.step = 0;
            pw.scene = 1;
            keypad_reset();
            memset(pw.text, 0, sizeof(pw.text));
        }
        break;
    }
    return 0;
}

/* scene 6: quit confirmation */
int st_quit(void)
{
    switch (pw.step) {
    case 0:
        if (++pw.timer >= 30) {
            wcscpy(pw.text, table_get_entry(res_get(RES_STRINGS), 9));
            pw.text_len = wtext_count_tags(pw.text);
            pw.text_pos = 0;
            pw.timer = 0;
            pw.step = 1;
            pw.typing = 1;
        }
        break;
    case 1:
        if (ANY_BUTTON) {
            pw.text_pos = pw.text_len;
            pw.step = 2;
            pw.timer = 0;
            pw.typing = 0;
        } else if (++pw.timer >= 2) {
            if (++pw.text_pos >= pw.text_len) {
                pw.step = 2;
                pw.typing = 0;
            }
            pw.timer = 0;
        }
        break;
    case 2:
        if (ACCEPTED)
            return 1;
        if (pad_get()->b.trig & region_pick_value(1)) {
            pw.timer = 0;
            pw.step = 3;
        }
        break;
    case 3:
        if (++pw.timer >= 30) {
            pw.text_pos = 0;
            pw.timer = 0;
            pw.step = 0;
            pw.scene = 1;
            digits_refresh();
            memset(pw.text, 0, sizeof(pw.text));
        }
        break;
    }
    return 0;
}
