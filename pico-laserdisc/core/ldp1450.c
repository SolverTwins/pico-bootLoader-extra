/* Sony LDP-1450. The commands and their answers follow Hypseus' ldp1000.cpp
 * (GPL-2.0-or-later, Matt Ownby and others). */
#include "ldp1450.h"

#include <string.h>

#include "game.h"

enum { M_NONE, M_SEARCH, M_REPEAT, M_TIMES };
enum { T_NONE, T_START, T_X, T_Y, T_SIZE, T_LINE, T_CHARS, T_WINDOW };

void ldp1450_reset(ldp1450_t *s, ldplayer_t *ldp)
{
    memset(s, 0, sizeof(*s));
    s->ldp = ldp;
    ldp_play(ldp); /* it starts by itself */
}

static void push(ldp1450_t *s, uint8_t v)
{
    s->out[s->head++ & 63] = v;
}

static void search(ldp1450_t *s, uint32_t f)
{
    if (ldp_search(s->ldp, f))
        s->searching = 1;
    else
        push(s, 2);
}

static void enter(ldp1450_t *s)
{
    const uint32_t n = s->number;
    const int had = s->digits;
    s->number = 0;
    s->digits = 0;
    switch (s->mode)
    {
    case M_SEARCH:
        s->mode = M_NONE;
        s->repeat_to = 0;
        if (s->aborting)
            s->queued = n;
        else if (!s->searching)
            search(s, n);
        break;
    case M_REPEAT:
        s->repeat_from = s->ldp->frame;
        s->repeat_to = n;
        s->mode = M_TIMES;
        break;
    case M_TIMES:
        s->repeats = !had ? 1 : n ? (int32_t)n : -1;
        ldp_play(s->ldp);
        s->mode = M_NONE;
        break;
    default:
        break;
    }
}

static void text(ldp1450_t *s, uint8_t v)
{
    switch (s->text)
    {
    case T_START:
        s->text = v == 0 ? T_X : v == 1 ? T_LINE : v == 2 ? T_WINDOW : T_NONE;
        break;
    case T_X:
        s->x = v;
        s->text = T_Y;
        break;
    case T_Y:
        s->y = v;
        s->text = T_SIZE;
        break;
    case T_SIZE:
        s->size = v;
        s->text = T_NONE;
        ld_overlay_serial++;
        ld_log("text x", s->x);
        ld_log("text y", s->y);
        ld_log("text size", v);
        break;
    case T_LINE: /* 0, 10 or 20 */
        s->line = v / 10 < 3 ? v / 10 : 0;
        s->len = 0;
        s->text = T_CHARS;
        break;
    case T_CHARS:
        if (v != 0x1a)
        {
            if (s->len < sizeof(s->buf))
                s->buf[s->len++] = v;
            break;
        }
        {
            /* the three lines are one memory of 32 characters or more */
            int blank = 0;
            for (int i = 0; i < s->len; i++)
                blank += s->buf[i] == ' ';
            if (blank > 20)
                memset(s->str, 0, sizeof(s->str));
            else
            {
                char *d = s->str[s->line];
                memset(d, 0, sizeof(s->str[0]));
                for (int i = 0, k = 0; i < s->len && k < (int)sizeof(s->str[0]) - 1; i++)
                    if (s->buf[i] >= 0x20 || s->buf[i] == 0x13)
                        d[k++] = (char)s->buf[i];
            }
            ld_overlay_serial++;
            ld_log("text line", s->line);
        }
        s->text = T_NONE;
        break;
    default: /* the window: not known what it does */
        s->text = T_NONE;
        break;
    }
}

void ldp1450_write(ldp1450_t *s, uint8_t v)
{
    ldplayer_t *l = s->ldp;
    if (s->text)
    {
        text(s, v);
        return;
    }
    ld_log("ldp", v);
    if (v >= '0' && v <= '9')
    {
        if (s->digits < 5)
        {
            s->number = s->number * 10 + v - '0';
            s->digits++;
        }
        s->wait = 1;
        push(s, 0x0a);
        return;
    }
    switch (v)
    {
    case 0x24: l->audio1 = l->audio2 = false; break;
    case 0x25: l->audio1 = l->audio2 = true; break;
    case 0x3a:
        s->repeat_to = 0;
        ldp_play(l);
        s->wait = 3;
        push(s, 0x0a);
        break;
    case 0x40:
        s->wait = 3;
        push(s, 0x0a);
        enter(s);
        break;
    case 0x43:
        s->mode = M_SEARCH;
        s->number = 0;
        s->digits = 0;
        s->wait = 3;
        push(s, 0x0a);
        break;
    case 0x44:
        s->mode = M_REPEAT;
        push(s, 0x0a);
        break;
    case 0x46: l->audio1 = true; push(s, 0x0a); break;
    case 0x47: l->audio1 = false; push(s, 0x0a); break;
    case 0x48: l->audio2 = true; push(s, 0x0a); break;
    case 0x49: l->audio2 = false; push(s, 0x0a); break;
    case 0x4f:
        s->repeat_to = 0;
        ldp_pause(l);
        push(s, 0x0a);
        break;
    case 0x56: /* clear, also a search under way */
        s->mode = M_NONE;
        s->number = 0;
        s->digits = 0;
        if (s->searching)
        {
            s->searching = 0;
            s->aborting = 1;
        }
        s->wait = 4;
        push(s, 0x0a);
        break;
    case 0x60:
    {
        const uint32_t f = l->frame;
        for (uint32_t d = 10000; d; d /= 10)
            push(s, (uint8_t)('0' + f / d % 10));
        break;
    }
    case 0x67:
        push(s, 0x80);
        push(s, 0);
        push(s, 0x10);
        push(s, 0);
        push(s, ldp_state(l) == LDP_PLAYING ? 0x01 : 0x20);
        break;
    case 0x80: s->text = T_START; break;
    case 0x81:
    case 0x82:
        s->shown = v == 0x81;
        ld_overlay_serial++;
        break;
    case 0x00: case 0x01: case 0x02: case 0x0a: case 0x14: case 0x1a:
    case 0x27: case 0x28: case 0x29: case 0x55: case 0x62: case 0x6e:
        break;
    default:
        push(s, 0x0a);
        break;
    }
}

int ldp1450_read(ldp1450_t *s)
{
    ldplayer_t *l = s->ldp;
    if (s->searching || s->aborting)
    {
        if (ldp_state(l) != LDP_SEARCHING)
        {
            if (s->searching)
                push(s, 1);
            s->searching = s->aborting = 0;
            if (s->queued)
                search(s, s->queued);
            s->queued = 0;
        }
    }
    else if (s->repeat_to && s->repeats && l->frame >= s->repeat_to)
    {
        if (s->repeats > 0)
            s->repeats--;
        if (s->repeats)
        {
            ldp_pause(l);
            ldp_search(l, s->repeat_from);
            s->got = 1; /* and play on from there */
        }
        else
        {
            ldp_pause(l);
            s->repeat_to = 0;
        }
        push(s, 1);
    }
    else if (s->got && ldp_state(l) == LDP_PAUSED)
    {
        s->got = 0;
        ldp_play(l);
    }
    if (s->wait)
    {
        s->wait--;
        return -1;
    }
    return s->head != s->tail ? s->out[s->tail++ & 63] : -1;
}
