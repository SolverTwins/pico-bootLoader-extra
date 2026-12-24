/* The input ports: built from the driver's lists, read from the pads. */
#include "emu.h"
#include "mm_internal.h"

static void look();
static u32 s_pads; static bool s_vblank_used;

static bool same(const char *a, const char *b) { return !strcmp(a, b); }
void input_builder::start(const char *tag)
{
	port = new (mm_alloc(sizeof(ioport_port), MM_HOT)) ioport_port; port->m_tag = *tag == ':' ? tag + 1 : tag; port->m_dev = dev;
	ioport_port **p = &g_machine->m_ports; while (*p) p = &(*p)->m_next; *p = port; f = nullptr;
}
void input_builder::modify(const char *tag)
{ for (port = g_machine->m_ports; port; port = port->m_next) if (same(port->m_tag, *tag == ':' ? tag + 1 : tag)) return; start(tag); }
input_builder &input_builder::bit(u32 mask, u32 def, int type)
{
	/* a new field takes its bits from those there (PORT_MODIFY) */
	for (ioport_field **p = &port->m_fields; *p;) { ioport_field *o = *p; if (!o->condtag && (o->mask & mask) && !f) { o->mask &= ~mask; if (!o->mask) { *p = o->next; continue; } } else if (!o->condtag && (o->mask & mask)) { bool cond = false; (void)cond; } p = &o->next; }
	f = new (mm_alloc(sizeof(ioport_field), MM_HOT)) ioport_field; f->mask = mask; f->def = def & mask; f->value = f->def; f->type = u8(type); f->port = port; s = nullptr;
	ioport_field **p = &port->m_fields; while (*p) p = &(*p)->next; *p = f; return *this;
}
input_builder &input_builder::dip(u32 mask, u32 def, const char *name, int type) { bit(mask, def, type); f->name = name; return *this; }
void input_builder::setting(u32 v, const char *name)
{ ioport_setting *n = static_cast<ioport_setting *>(mm_alloc(sizeof(ioport_setting), MM_COLD)); n->name = name; n->value = v; ioport_setting **p = &f->settings; while (*p) p = &(*p)->next; *p = n; f->count++; s = n; }

/* A mask given twice in a modified port: the later field has it. */
void mm_ports_done()
{
	s_pads = 0; look();
	for (ioport_port *p = g_machine->m_ports; p; p = p->m_next)
	{
		for (ioport_field *a = p->m_fields; a; a = a->next) for (ioport_field *b = a->next; b; b = b->next) if (!a->condtag && !b->condtag) { a->mask &= ~b->mask; a->def &= a->mask; a->value &= a->mask; }
		for (ioport_field *a = p->m_fields; a; a = a->next) if (a->condtag) p->m_dynamic = true;
		p->update(0);
	}
}
template <class T> static bool cond(const T &f)
{
	if (!f.condtag) return true;
	for (ioport_port *p = g_machine->m_ports; p; p = p->m_next) if (same(p->m_tag, f.condtag))
	{ u32 v = 0; for (ioport_field *g = p->m_fields; g; g = g->next) if (!g->condtag) v |= g->value; v &= f.condmask; return f.condop == EQUALS ? v == f.condval : v != f.condval; }
	return true;
}
static bool pressed(ioport_field &f, u32 pads)
{
	const u32 p = f.player == 0 ? pads & 0xffff : f.player == 1 ? pads >> 16 : 0; const u32 p1 = pads & 0xffff, p2 = pads >> 16;
	switch (f.type)
	{
	case IPT_JOYSTICK_UP: case IPT_JOYSTICKLEFT_UP: return p & MM_UP; case IPT_JOYSTICK_DOWN: case IPT_JOYSTICKLEFT_DOWN: return p & MM_DOWN;
	case IPT_JOYSTICK_LEFT: case IPT_JOYSTICKLEFT_LEFT: return p & MM_LEFT; case IPT_JOYSTICK_RIGHT: case IPT_JOYSTICKLEFT_RIGHT: return p & MM_RIGHT;
	/* a second stick is the face buttons, as they lie on the pad: B1 left, B2 down, B3 right, B4 up */
	case IPT_JOYSTICKRIGHT_LEFT: return p & MM_B1; case IPT_JOYSTICKRIGHT_DOWN: return p & MM_B2; case IPT_JOYSTICKRIGHT_RIGHT: return p & MM_B3; case IPT_JOYSTICKRIGHT_UP: return p & MM_B4;
	case IPT_BUTTON1: return p & MM_B1; case IPT_BUTTON2: return p & MM_B2; case IPT_BUTTON3: return p & MM_B3; case IPT_BUTTON4: return p & MM_B4;
	case IPT_START1: return p1 & MM_START; case IPT_START2: return p2 & MM_START; case IPT_COIN1: return p1 & MM_COIN; case IPT_COIN2: return p2 & MM_COIN; case IPT_SERVICE1: return p1 & MM_SERVICE;
	case IPT_BUTTON5: return p & MM_B5; case IPT_BUTTON6: return p & MM_B6;
	default: return false;
	}
}
/* a dial beside a joystick: turned with the shoulder buttons, and with the face buttons that the game leaves free */
static u32 s_used[2]; static bool s_joy[2];
static void look()
{
	s_used[0] = s_used[1] = 0; s_joy[0] = s_joy[1] = false;
	for (ioport_port *p = g_machine->m_ports; p; p = p->m_next) for (ioport_field *f = p->m_fields; f; f = f->next) if (f->player < 2)
	{
		if (f->type >= IPT_BUTTON1 && f->type <= IPT_BUTTON4) s_used[f->player] |= u32(MM_B1) << (f->type - IPT_BUTTON1);
		if (f->type == IPT_JOYSTICK_LEFT || f->type == IPT_JOYSTICKLEFT_LEFT) s_joy[f->player] = true;
	}
}
static int turn(int player, u32 p, bool &manual)
{
	const u32 u = s_used[player & 1]; u32 inc = MM_B6, dec = MM_B5; if (!(u & MM_B3)) dec |= MM_B3; if (!(u & MM_B2)) inc |= MM_B2; else if (!(u & (MM_B3 | MM_B4))) inc |= MM_B4;
	if (p & (inc | dec)) manual = true; return (p & inc ? 1 : 0) - (p & dec ? 1 : 0);
}
void ioport_port::update(u32 pads)
{
	u32 v = 0;
	for (ioport_field *f = m_fields; f; f = f->next)
	{
		if (f->fn || f->type == IPT_VBLANK_ || !cond(*f)) continue;
		if (f->type == IPT_DIP || f->type == IPT_CONF) { v |= f->value & f->mask; continue; }
		if (f->type >= IPT_POSITIONAL && f->type <= IPT_AD_STICK_Y)
		{
			/* a dial or a ball: moved by the pad's directions */
			const u32 p = f->player ? pads >> 16 : pads & 0xffff; const bool vert = f->type == IPT_TRACKBALL_Y || f->type == IPT_DIAL_V || f->type == IPT_LIGHTGUN_Y || f->type == IPT_AD_STICK_Y;
			int d = (p & (vert ? MM_DOWN : MM_RIGHT) ? 1 : 0) - (p & (vert ? MM_UP : MM_LEFT) ? 1 : 0);
			if ((f->type == IPT_POSITIONAL || f->type == IPT_DIAL) && f->player < 2 && s_joy[f->player]) d = turn(f->player, p, f->manual); if (f->sensrev) d = -d;
			if (f->count)
			{
				if (f->fdir && !f->manual && (p & 15) && !(p & MM_B1))
				{
					static const s8 at[16] = {-1, 0, 4, -1, 6, 7, 5, 6, 2, 1, 3, 2, -1, 0, 4, -1}; /* eighths of a turn from up, clockwise */
					const int a = at[p & 15]; if (a >= 0) { const int c = f->count, to = ((f->fup + f->fdir * ((a * c + 4) / 8)) % c + c) % c, w = (to - int(f->pos) + c) % c; d = !w ? 0 : w <= c / 2 ? 1 : -1; f->wasdown = false; }
				}
				f->wasdown = !f->wasdown; f->pos = (f->pos + (f->wasdown ? d : 0) + f->count) % f->count; const u32 x = f->remap ? f->remap[f->pos] : f->pos; v |= (x << u32(__builtin_ctz(f->mask))) & f->mask;
			}
			else if (f->minmax && f->type != IPT_DIAL && f->type != IPT_DIAL_V && f->type != IPT_TRACKBALL_X && f->type != IPT_TRACKBALL_Y)
			{
				/* a stick, a wheel or a pedal: back to its place when let go */
				if (f->type == IPT_PEDAL) d = p & MM_UP ? 1 : 0; const int home = int(f->def & f->mask) >> __builtin_ctz(f->mask); if (!f->wasdown) { f->wasdown = true; f->pos = u32(home); }
				int x = int(f->pos); const int k = f->delta ? f->delta : 4;
				if (d) x = std::clamp(x + d * k, int(f->amin), int(f->amax)); else x = x > home ? std::max(home, x - k) : std::min(home, x + k);
				f->pos = u32(x); v |= (f->pos << __builtin_ctz(f->mask)) & f->mask;
			}
			else { int sh = __builtin_ctz(f->mask); f->pos += u32(d * (f->delta ? f->delta / 4 + 1 : 2)); v |= (f->pos << sh) & f->mask; }
			continue;
		}
		const bool down = pressed(*f, pads); bool on = down;
		if (f->toggle) { if (down && !f->wasdown) f->pos ^= 1; f->wasdown = down; on = f->pos & 1; }
		if (f->impulse) { if (down && !f->wasdown) f->pos = f->impulse; f->wasdown = down; on = f->pos > 0; if (f->pos) f->pos--; }
		v |= on ? (f->def ^ f->mask) & f->mask : f->def;
	}
	m_static = v;
}
u32 MM_HOTF(ioport_port::read)()
{
	u32 v = m_static;
	if (m_dynamic) for (ioport_field *f = m_fields; f; f = f->next)
	{
		if ((!f->fn && f->type != IPT_VBLANK_) || !cond(*f)) continue;
		const u32 sh = u32(__builtin_ctz(f->mask | 0x80000000u)); u32 x = f->fn ? f->fn(0, 0, 0) : u32(g_machine->m_screen->vblank());
		x = (x << sh) & f->mask; if (f->def & f->mask) x ^= f->mask;
		v = (v & ~f->mask) | x;
	}
	return v;
}
void mm_ports_update(u32 pads)
{
	s_pads = pads; for (ioport_port *p = g_machine->m_ports; p; p = p->m_next) p->update(pads);
	for (ioport_port *p = g_machine->m_ports; p; p = p->m_next) for (ioport_field *f = p->m_fields; f; f = f->next) if (f->wfn && f->type != IPT_OUTPUT)
	{ const u32 v = (p->read() & f->mask) >> __builtin_ctz(f->mask | 0x80000000u); if (f->clast != v) { f->clast = v; f->wfn(0, v, ~0u); } }
	for (ioport_port *p = g_machine->m_ports; p; p = p->m_next) for (ioport_field *f = p->m_fields; f; f = f->next) if (f->chg)
	{
		const u32 v = (p->read() & f->mask) >> __builtin_ctz(f->mask | 0x80000000u), o = f->clast; f->clast = v;
		if (o != ~0u && o != v) f->chg(f->ccast(f->ctag ? f->cbase->subdevice(f->ctag) : f->cbase), f->cmf, *f, f->cparam, o, v);
	}
}

/* --- the DIP switches as menu rows ------------------------------------------------------ */
#define MAXROWS 24
static mm_dip_t s_rows[MAXROWS]; static ioport_field *s_f[MAXROWS]; static u32 s_val[MAXROWS][16]; static int s_n; static const void *s_for;
static bool shown(const char *n)
{ static const char *const no[] = {"Unknown", "Unused", "Flip Screen", "Cabinet", "Service Mode", "Coin B", "Coin C", "Freeze", "Invulnerability", "Clear all ram on reset"}; for (const char *x : no) if (same(n, x)) return false; return true; }
int mm_dips(const mm_dip_t **rows)
{
	*rows = s_rows; if (!g_machine) return 0; if (s_for == g_machine && s_n) return s_n;
	s_for = g_machine; s_n = 0;
	for (ioport_port *p = g_machine->m_ports; p; p = p->m_next) for (ioport_field *f = p->m_fields; f && s_n < MAXROWS; f = f->next)
	{
		if ((f->type != IPT_DIP) || !f->mask || !f->name || !f->settings || !cond(*f) || !shown(f->name)) continue;
		mm_dip_t &r = s_rows[s_n]; r.label = f->name; r.count = 0; r.def = 0;
		for (ioport_setting *s = f->settings; s && r.count < 16; s = s->next) if (cond(*s))
		{ bool dup = false; for (int i = 0; i < r.count; i++) dup |= same(r.names[i], s->name); if (dup) continue; if (s->value == f->def) r.def = r.count; s_val[s_n][r.count] = s->value; r.names[r.count++] = s->name; }
		if (r.count > 1) s_f[s_n++] = f;
	}
	return s_n;
}
int mm_dip_get(int k) { for (int i = 0; i < s_rows[k].count; i++) if (s_val[k][i] == s_f[k]->value) return i; return s_rows[k].def; }
void mm_dip_set(int k, int c) { if (k < s_n && c >= 0 && c < s_rows[k].count) { s_f[k]->value = s_val[k][c]; mm_ports_update(s_pads); } }
void mm_dips_forget() { s_for = nullptr; s_n = 0; }
