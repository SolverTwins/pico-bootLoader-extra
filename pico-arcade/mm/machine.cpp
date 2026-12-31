/* The machine: memory, finders, address maps, timers and the frame. */
#include "emu.h"
#include "synth.h"
#include "mm_internal.h"

running_machine *g_machine;
const game_driver *g_driver;
const game_driver &running_machine::system() const { return *g_driver; }
u32 mm_prof[8];

/* --- memory ---------------------------------------------------------------- */
static u8 *s_hot; static u32 s_hotsize, s_hotused; static void *(*s_cold)(uint32_t); static void (*s_coldfree)(void *);
static struct coldhdr { coldhdr *next; u32 pad; } *s_blocks;
static const char *s_error;
extern "C" void *mm_alloc(size_t n, int where)
{
	n = (n + 7) & ~size_t(7);
	if (where == MM_HOT && s_hotused + n <= s_hotsize) { void *p = s_hot + s_hotused; s_hotused += u32(n); memset(p, 0, n); return p; }
	coldhdr *h = static_cast<coldhdr *>(s_cold(u32(n + 16)));
	if (!h) { mm_fatal("out of memory", ""); static u8 dummy[8]; return dummy; }
	h->next = s_blocks; s_blocks = h; void *p = reinterpret_cast<u8 *>(h) + 16; memset(p, 0, n); return p;
}
uint32_t mm_hot_used(void) { return s_hotused; }
void *mm_hot_base() { return s_hot; }
u32 mm_hot_left() { return s_hotsize - s_hotused; }
extern "C" void mm_fatal(const char *what, const char *detail)
{ if (!s_error) { s_error = what; printf("mini-MAME: %s: %s\n", what, detail ? detail : ""); } }
void mm_mem_init(void *hot, u32 n, void *(*a)(uint32_t), void (*f)(void *)) { s_hot = static_cast<u8 *>(hot); s_hotsize = n; s_cold = a; s_coldfree = f; }
void mm_mem_reset() { s_hotused = 0; s_error = nullptr; while (s_blocks) { coldhdr *h = s_blocks; s_blocks = h->next; s_coldfree(h); } }
const char *mm_error() { return s_error; }

static const char *dupstr(const char *a, const char *b = "")
{ size_t n = strlen(a), m = strlen(b); char *p = static_cast<char *>(mm_alloc(n + m + 1, MM_COLD)); memcpy(p, a, n); memcpy(p + n, b, m + 1); return p; }
const char *mm_strf(const char *fmt, int n) { char b[48]; snprintf(b, sizeof b, fmt, n); return dupstr(b); }

/* --- devices ------------------------------------------------------------------- */
finder_base::finder_base(device_t &base, const char *tag) : m_base(&base), m_tag(tag) { m_next = base.m_finders; base.m_finders = this; }
device_t::device_t(const machine_config &, device_type, const char *tag, device_t *owner, u32 clock) : m_owner(owner), m_clock((clock >> 24) == 0xff && owner ? u32(u64(owner->m_clock) * (clock >> 12 & 0xfff) / (clock & 0xfff)) : clock)
{
	while (*tag == ':') tag++;
	if (owner && owner->m_tag[0]) { m_tag = dupstr(dupstr(owner->m_tag, ":"), tag); } else m_tag = tag;
}
static device_t *find_device(const char *full)
{
	if (!*full) return g_machine->m_root;
	for (device_t *d = g_machine->m_devices; d; d = d->m_next) if (!d->m_removed && !strcmp(d->m_tag, full)) return d;
	return nullptr;
}
/* a tag as seen from a device: "x", "^x" (its owner's) or ":x" (the root's) */
static const char *fulltag(const device_t *d, const char *tag, char *buf, size_t n)
{
	while (*tag == '^') { if (d->m_owner) d = d->m_owner; tag++; if (*tag == ':') tag++; }
	if (*tag == ':') { snprintf(buf, n, "%s", tag + 1); return buf; }
	if (!d || !d->m_tag[0]) snprintf(buf, n, "%s", tag); else if (!*tag) snprintf(buf, n, "%s", d->m_tag); else snprintf(buf, n, "%s:%s", d->m_tag, tag);
	return buf;
}
device_t *device_t::subdevice(const char *tag) const
{
	char b[80]; if (!strcmp(tag, finder_base::DUMMY_TAG)) return nullptr;
	if (device_t *d = find_device(fulltag(this, tag, b, sizeof b))) return d;
	return find_device(tag); /* a full tag */
}
memory_region *device_t::memregion(const char *tag) const
{
	char b[80]; fulltag(this, tag, b, sizeof b);
	for (memory_region *r = g_machine->m_regions; r; r = r->m_next) if (!strcmp(r->m_name, b)) return r;
	for (memory_region *r = g_machine->m_regions; r; r = r->m_next) if (!strcmp(r->m_name, tag)) return r;
	return nullptr;
}
memory_share *mm_find_share(const device_t *d, const char *tag)
{
	char b[80], c[80]; fulltag(d, tag, b, sizeof b);
	for (memory_share *s = g_machine->m_shares; s; s = s->m_next) if (!strcmp(fulltag(s->m_owner, s->m_tag, c, sizeof c), b)) return s;
	return nullptr;
}
memory_share *device_t::memshare(const char *tag) const { return mm_find_share(this, tag); }
memory_share *mm_new_share(device_t *owner, const char *tag, size_t bytes)
{
	memory_share *s = new (mm_alloc(sizeof(memory_share), MM_COLD)) memory_share; s->m_owner = owner; s->m_tag = tag; s->m_bytes = bytes; s->m_ptr = mm_alloc(bytes, MM_HOT);
	s->m_next = g_machine->m_shares; g_machine->m_shares = s; return s;
}
memory_bank *device_t::membank(const char *tag, bool create) const
{
	char b[80], c[80]; fulltag(this, tag, b, sizeof b);
	for (memory_bank *k = g_machine->m_banks; k; k = k->m_next) if (!strcmp(fulltag(k->m_owner, k->m_tag, c, sizeof c), b)) return k;
	if (!create) return nullptr;
	memory_bank *k = new (mm_alloc(sizeof(memory_bank), MM_HOT)) memory_bank; k->m_tag = tag; k->m_owner = const_cast<device_t *>(this);
	k->m_next = g_machine->m_banks; g_machine->m_banks = k; return k;
}
ioport_port *device_t::ioport(const char *tag) const
{
	if (*tag == ':') tag++; else if (m_owner) { char b[80]; fulltag(this, tag, b, sizeof b); for (ioport_port *p = g_machine->m_ports; p; p = p->m_next) if (!strcmp(p->m_tag, b)) return p; }
	for (ioport_port *p = g_machine->m_ports; p; p = p->m_next) if (!strcmp(p->m_tag, tag)) return p;
	return nullptr;
}
device_t &device_t::add_route(int output, const char *target, double gain, int)
{
	route *r = static_cast<route *>(mm_alloc(sizeof(route), MM_COLD)); r->output = output; r->target = target; r->base = g_machine->m_config.current_device(); r->gain = float(gain); r->dev = nullptr; r->in = 0; r->next = m_routes; m_routes = r; return *this;
}
void machine_config::add(device_t *d)
{
	if (m_replace) { device_t *o = find_device(d->m_tag); if (o) o->m_removed = true; m_replace = false; }
	device_t **p = &g_machine->m_devices; while (*p) p = &(*p)->m_next; *p = d;
	device_t *c = m_cur; m_cur = d; d->device_add_mconfig(*this); m_cur = c;
}
void machine_config::device_remove(const char *tag) { if (device_t *d = find_device(tag)) d->m_removed = true; }

/* --- callbacks --------------------------------------------------------------------- */
void mm_bind::resolve() { if (cast && !obj) { device_t *d = tag ? base->subdevice(tag) : base; if (!d) { mm_fatal("callback without a device", tag); call = nullptr; return; } obj = cast(d); } }
device_t *devcb::m_owner_cfg() { device_t *d = g_machine->m_config.current_device(); return d ? d : m_owner; }
devcb::item *devcb::add(int kind) { item *i = new (mm_alloc(sizeof(item), MM_HOT)) item; i->kind = u8(kind); i->inv = 0; i->shift = 0; i->mask = ~0u; i->next = nullptr; item **p = &m_items; while (*p) p = &(*p)->next; *p = i; return i; }
devcb::item *devcb::last() { item *i = m_items; while (i && i->next) i = i->next; return i; }
void devcb::resolve()
{
	m_res = true;
	for (item *i = m_items; i; i = i->next)
		if (i->kind == K_FN) i->fn.resolve();
		else if (i->kind == K_LINE || i->kind == K_LINESTATE) { device_t *d = i->fn.base->subdevice(i->fn.tag); if (!d) mm_fatal("line without a CPU", i->fn.tag); i->fn.obj = d ? static_cast<cpu_device *>(d) : nullptr; }
		else if (i->kind == K_BANK) { i->fn.obj = i->fn.base->membank(i->fn.tag); if (!i->fn.obj) mm_fatal("callback without a bank", i->fn.tag); }
		else if (i->kind == K_PORT) i->fn.obj = i->fn.base->ioport(i->fn.tag);
}
u32 devcb::read(offs_t o, u32 mask)
{
	if (!m_items) return m_default;
	if (!m_res) resolve();
	u32 r = 0;
	for (item *i = m_items; i; i = i->next)
	{
		u32 v = i->kind == K_FN ? i->fn(o, 0, mask) : i->kind == K_PORT ? static_cast<ioport_port *>(i->fn.obj)->read() : u32(i->state);
		if (i->inv) v = ~v;
		v = i->shift >= 0 ? v >> i->shift : v << -i->shift; r |= v & i->mask;
	}
	return r;
}
void devcb::write(offs_t o, u32 data, u32 mask)
{
	if (!m_res) resolve();
	for (item *i = m_items; i; i = i->next)
	{
		u32 v = data; if (i->inv) v = v <= 1 && mask == ~0u ? v ^ 1 : ~v;
		v = i->shift >= 0 ? v >> i->shift : v << -i->shift; v &= i->mask;
		if (i->kind == K_FN) i->fn(o, v, mask);
		else if (i->kind == K_LINE) static_cast<cpu_device *>(i->fn.obj)->set_input_line(i->line, int(v & 1));
		else if (i->kind == K_BANK) static_cast<memory_bank *>(i->fn.obj)->set_entry(int(v));
		else if (i->kind == K_LINESTATE) { if (v & 1) static_cast<cpu_device *>(i->fn.obj)->set_input_line(i->line, i->state); }
	}
}

/* --- banks ---------------------------------------------------------------------------- */
void memory_bank::configure_entry(int n, void *base)
{
	if (n >= m_nentries) { int k = n + 1 < 8 ? 8 : (n + 8) & ~7; u8 **e = static_cast<u8 **>(mm_alloc(k * sizeof(u8 *), MM_HOT)); if (m_entries) memcpy(e, m_entries, m_nentries * sizeof(u8 *)); m_entries = e; m_nentries = k; }
	m_entries[n] = static_cast<u8 *>(base); if (m_cur == n) { m_base = m_entries[n]; patch(); }
}
void memory_bank::configure_entries(int s, int n, void *b, size_t stride) { for (int i = n - 1; i >= 0; i--) configure_entry(s + i, static_cast<u8 *>(b) + i * stride); }
void MM_HOTF(memory_bank::set_entry)(int n) { if (n == m_cur) return; if (n < 0 || n >= m_nentries) return; m_cur = n; m_base = m_entries[n]; patch(); }
void memory_bank::set_base(void *b) { m_base = static_cast<u8 *>(b); m_cur = -1; patch(); }
void MM_HOTF(memory_bank::patch)()
{
	for (ref *r = m_refs; r; r = r->next)
	{
		const u8 **t = r->w ? const_cast<const u8 **>(r->sp->m_wr) : r->sp->m_rd; const u8 *p = m_base ? m_base + r->ofs : nullptr;
		for (int i = 0; i < r->count; i++) t[r->first + i] = p ? p + i * 256 : nullptr;
	}
}

/* --- address maps ------------------------------------------------------------------------ */
address_map_entry &address_map::operator()(offs_t a, offs_t b)
{ address_map_entry *e = new (mm_alloc(sizeof(address_map_entry), MM_HOT)) address_map_entry; e->m_start = a; e->m_end = b; e->m_owner = this; e->m_dev = m_device; m_e.push_back(e); return *e; }
address_map_entry &memory_view::sub::operator()(offs_t a, offs_t b) { address_map_entry &e = (*v.m_map)(a, b); e.m_view = &v; e.m_viewn = n; return e; }
address_map_entry &address_map_entry::view(memory_view &v) { v.m_map = m_owner; v.m_start = m_start; v.m_end = m_end; m_rk = m_wk = M_NONE; return *this; }
void memory_view::update() { if (m_sp) m_sp->compile(m_start, m_end); }
device_t *address_map_entry::find(const char *t) { device_t *d = m_dev->subdevice(t); if (!d) { mm_fatal("map: no device", t); return m_dev; } return d; }
address_map_entry &address_map_entry::bankr(const char *t) { m_rk = M_BANK; m_rbank = m_dev->membank(t); return *this; }
address_map_entry &address_map_entry::bankw(const char *t) { m_wk = M_BANK; m_wbank = m_dev->membank(t); return *this; }
address_map_entry &address_map_entry::bankr(const finder_base &f) { m_rk = M_BANK; m_rbank = f.finder_base_device().membank(f.finder_tag()); return *this; }
address_map_entry &address_map_entry::bankw(const finder_base &f) { m_wk = M_BANK; m_wbank = f.finder_base_device().membank(f.finder_tag()); return *this; }
device_t &address_space::device() const { return *m_cpu; }

void address_space::prepare(address_map_entry &e)
{
	using E = address_map_entry;
	const u32 len = e.m_end - e.m_start + 1;
	if (e.m_rk == E::M_PORT) { e.m_port = e.m_dev->ioport(e.m_rtag); if (!e.m_port) { mm_fatal("map: no port", e.m_rtag); e.m_rk = E::M_NOP; } }
	if (e.m_wk == E::M_PORT) { e.m_wk = E::M_NOP; }
	if (e.m_region) { memory_region *r = e.m_dev->memregion(e.m_region); if (!r || e.m_rofs + len > r->bytes()) { mm_fatal("map: no region", e.m_region); e.m_rk = E::M_NOP; } else e.m_mem = r->base() + e.m_rofs; }
	else if (e.m_rk == E::M_ROM && m_num == AS_PROGRAM && !e.m_sharetag)
	{ memory_region *r = m_cpu->memregion(""); if (!r) r = m_cpu->m_owner->memregion(m_cpu->basetag()); if (!r || e.m_end >= r->bytes()) { mm_fatal("map: no ROM for", m_cpu->tag()); e.m_rk = E::M_NOP; } else e.m_mem = r->base() + e.m_start; }
	if (e.m_sharetag)
	{
		memory_share *s = mm_find_share(e.m_sharedev, e.m_sharetag);
		if (!s)
		{
			if (e.m_mem) { s = new (mm_alloc(sizeof(memory_share), MM_COLD)) memory_share; s->m_owner = e.m_sharedev; s->m_tag = e.m_sharetag; s->m_bytes = len; s->m_ptr = e.m_mem; s->m_next = g_machine->m_shares; g_machine->m_shares = s; }
			else { s = mm_new_share(e.m_sharedev, e.m_sharetag, len); s->m_bigend = m_cpu->bigend(); }
		}
		e.m_mem = static_cast<u8 *>(s->ptr());
	}
	if (!e.m_mem && (e.m_rk == E::M_RAM || e.m_wk == E::M_RAM))
	{
		/* memory already there for the same place (a read-only and a write-only half) */
		for (address_map_entry *o : m_map->m_e) if (o != &e && o->m_mem && o->m_view == e.m_view && o->m_viewn == e.m_viewn && o->m_start <= e.m_start && o->m_end >= e.m_end && (o->m_rk == E::M_RAM || o->m_wk == E::M_RAM)) e.m_mem = o->m_mem + (e.m_start - o->m_start);
		if (!e.m_mem) e.m_mem = static_cast<u8 *>(mm_alloc(len, MM_HOT));
	}
}
static u8 MM_HOTF(readentry)(address_map_entry &e, offs_t a, u8 unmapped)
{
	using E = address_map_entry; const offs_t o = (((a - e.m_start) & ~e.m_mirror) & e.m_mask) | (a & e.m_sel);
	switch (e.m_rk)
	{
	case E::M_RAM: case E::M_ROM: return e.m_mem[o];
	case E::M_BANK: return e.m_rbank->m_base ? e.m_rbank->m_base[o] : unmapped;
	case E::M_PORT: return u8(e.m_port->read());
	case E::M_FN: return u8(e.m_rf(o, 0, 0xff));
	default: return unmapped;
	}
}
static void MM_HOTF(writeentry)(address_map_entry &e, offs_t a, u8 d)
{
	using E = address_map_entry; const offs_t o = (((a - e.m_start) & ~e.m_mirror) & e.m_mask) | (a & e.m_sel);
	switch (e.m_wk)
	{
	case E::M_RAM: e.m_mem[o] = d; break;
	case E::M_BANK: if (e.m_wbank->m_base) e.m_wbank->m_base[o] = d; break;
	case E::M_FN: e.m_wf(o, d, 0xff); break;
	default: break;
	}
}
static inline bool covers(const address_map_entry &e, offs_t a) { const offs_t b = a & ~e.m_mirror; return b >= e.m_start && b <= e.m_end; }
u8 MM_HOTF(address_space::slow_r)(offs_t a)
{ a &= m_map->m_gmask & 0xffff; for (const u16 *l = &m_pool[m_rl[a >> 8]]; *l != 0xffff; l++) { address_map_entry &e = *m_map->m_e[*l]; if (covers(e, a)) return readentry(e, a, m_map->m_unmap); } return m_map->m_unmap; }
void MM_HOTF(address_space::slow_w)(offs_t a, u8 d)
{ a &= m_map->m_gmask & 0xffff; for (const u16 *l = &m_pool[m_wl[a >> 8]]; *l != 0xffff; l++) { address_map_entry &e = *m_map->m_e[*l]; if (covers(e, a)) { writeentry(e, a, d); return; } } }
u8 address_space::read_byte(offs_t a) { if (m_blk) return wide_r8(a); a &= 0xffff; return m_rd && m_rd[a >> 8] ? m_rd[a >> 8][a & 255] : slow_r(a); }
void address_space::write_byte(offs_t a, u8 d) { if (m_blk) { wide_w8(a, d); return; } a &= 0xffff; if (m_wr && m_wr[a >> 8]) m_wr[a >> 8][a & 255] = d; else slow_w(a, d); }
u16 address_space::list(const u16 *l, int n)
{
	for (size_t i = 0; i + n < m_pool.size(); i++) { int k = 0; while (k < n && m_pool[i + k] == l[k]) k++; if (k == n && m_pool[i + n] == 0xffff) return u16(i); }
	u16 at = u16(m_pool.size()); for (int i = 0; i < n; i++) m_pool.push_back(l[i]); m_pool.push_back(0xffff); return at;
}
/* Later entries are over earlier ones. */
void address_space::compile(offs_t from, offs_t to)
{
	if (m_blk) { compile_wide(from, to); return; }
	using E = address_map_entry; const int p0 = int(from >> 8), p1 = int((to & 0xffff) >> 8);
	for (int w = 0; w < 2; w++)
	{
		/* the banks' pages in this range are found again below */
		for (memory_bank *k = g_machine->m_banks; k; k = k->m_next)
			for (memory_bank::ref **r = &k->m_refs; *r;) { if ((*r)->sp == this && (*r)->w == (w != 0) && (*r)->first >= p0 && (*r)->first <= p1) *r = (*r)->next; else r = &(*r)->next; }
		for (int p = p0; p <= p1; p++)
		{
			u16 l[64]; int n = 0; const u8 *direct = nullptr; bool first = true;
			for (int i = int(m_map->m_e.size()) - 1; i >= 0 && n < 63; i--)
			{
				E &e = *m_map->m_e[i]; const int kind = w ? e.m_wk : e.m_rk;
				if (kind == E::M_NONE || (e.m_view && e.m_view->m_cur != e.m_viewn)) continue;
				const int q = p & ~int(e.m_mirror >> 8); if (q < int(e.m_start >> 8) || q > int(e.m_end >> 8)) continue;
				const bool full = (e.m_mirror & 0xff) == 0 && (q > int(e.m_start >> 8) || (e.m_start & 0xff) == 0) && (q < int(e.m_end >> 8) || (e.m_end & 0xff) == 0xff);
				l[n++] = u16(i);
				if (full && first && (e.m_mask & 0xff) == 0xff && (m_rd || m_wr))
				{
					const offs_t o = ((offs_t(q) << 8) - e.m_start) & e.m_mask;
					if ((kind == E::M_RAM || kind == E::M_ROM)) direct = e.m_mem + o;
					else if (kind == E::M_BANK)
					{
						memory_bank *k = w ? e.m_wbank : e.m_rbank; memory_bank::ref *r = static_cast<memory_bank::ref *>(mm_alloc(sizeof(memory_bank::ref), MM_HOT));
						r->sp = this; r->first = u16(p); r->count = 1; r->ofs = o; r->w = w; r->next = k->m_refs;
						/* one run of pages where it can be */
						if (k->m_refs && k->m_refs->sp == this && k->m_refs->w == r->w && k->m_refs->first + k->m_refs->count == p && k->m_refs->ofs + 256u * k->m_refs->count == o) k->m_refs->count++; else k->m_refs = r;
						direct = k->m_base ? k->m_base + o : nullptr;
					}
				}
				first = false; if (full) break;
			}
			if (n == 0) { static bool z; (void)z; }
			(w ? m_wl : m_rl)[p] = list(l, n);
			if (w ? m_wr != nullptr : m_rd != nullptr) { if (w) m_wr[p] = const_cast<u8 *>(direct); else m_rd[p] = direct; }
		}
	}
}
void address_space::fix(address_map_entry &e) { prepare(e); offs_t a = e.m_start, b = e.m_end; if (e.m_mirror) { a = 0; b = m_blk ? 0xffffff : 0xffff; } compile(a, b); }
void address_space::install_read_port(offs_t a, offs_t b, const char *t) { fix((*m_map)(a, b).portr(t)); }
void address_space::install_rom(offs_t a, offs_t b, void *p) { address_map_entry &e = (*m_map)(a, b); e.m_rk = address_map_entry::M_ROM; e.m_mem = static_cast<u8 *>(p); compile(a, b); }
void address_space::install_ram(offs_t a, offs_t b, void *p) { address_map_entry &e = (*m_map)(a, b); e.m_rk = e.m_wk = address_map_entry::M_RAM; e.m_mem = static_cast<u8 *>(p); compile(a, b); }

/* --- time ------------------------------------------------------------------------------------- */
attotime device_scheduler::time() const
{
	running_machine &m = *g_machine; s64 t = m.m_slice_start;
	if (cpu_device *c = m.m_running) { u32 k = c->cpu_clock(); if (k) t += s64(double(c->m_turn - c->left()) * 1e12 / k); }
	return attotime(t);
}
void emu_timer::mm_retime() { s64 d = INT64_MAX; for (emu_timer *t = g_machine->m_timers; t; t = t->m_next) if (t->m_on && t->m_due < d) d = t->m_due; g_machine->m_next_due = d; }
static u32 s_seq;
void emu_timer::adjust(attotime s, s32 p, attotime per) { m_seq = ++s_seq; m_param = p; m_period = per.ps <= 0 ? INT64_MAX : per.ps; m_due = s.is_never() ? INT64_MAX : g_machine->time().ps + std::max<s64>(s.ps, 0); m_on = true; mm_retime(); }
attotime emu_timer::remaining() const { return enabled() ? attotime(m_due - g_machine->time().ps) : attotime::never; }
attotime emu_timer::elapsed() const { return attotime(0); }
void device_scheduler::synchronize(timer_expired_delegate d, s32 param)
{
	if (!d.fn) return;
	/* asked for by a CPU: as soon as its instruction is over, the rest of its turn afterwards */
	if (cpu_device *r = g_machine->m_running) if (g_machine->m_npend < 8)
	{
		running_machine &m = *g_machine; m.m_pend[m.m_npend].fn = d.fn; m.m_pend[m.m_npend++].param = param; const int k = r->left(); if (k > 0) { r->eat(k); r->m_rem += k; } return;
	}
	/* a few timers, taken in turn */
	static emu_timer *pool[8]; static running_machine *of; if (of != g_machine) { of = g_machine; memset(pool, 0, sizeof pool); }
	for (emu_timer *&t : pool) { if (!t) { t = new emu_timer; t->m_next = g_machine->m_timers; g_machine->m_timers = t; } if (t->m_due == INT64_MAX) { t->m_fn = d.fn; t->adjust(attotime::zero, param); return; } }
	d.fn(0, u32(param), 0);
}
void device_scheduler::add_quantum(attotime q, attotime d) { running_machine &m = *g_machine; const s64 line = m.m_screen->m_refresh_ps / m.m_lines; m.m_qmult = int(std::min<s64>(64, line / std::max<s64>(q.ps, 1) + 1)); m.m_quntil = time().ps + d.ps; }
void device_scheduler::perfect_quantum(attotime d) { (void)d; g_machine->m_boost = 2; }
void sound_manager::system_mute(bool m) { if (m != g_machine->m_mute) { g_machine->m_mute = m; syn_put(0xf, 0x3ff, m ? 0 : 1); } }

static void MM_HOTF(fire_timers)(running_machine &m, s64 now)
{
	int guard = 0;
	while (m.m_next_due <= now && guard++ < 200)
	{
		emu_timer *b = nullptr; for (emu_timer *t = m.m_timers; t; t = t->m_next) if (t->m_on && t->m_due <= now && (!b || t->m_due < b->m_due || (t->m_due == b->m_due && s32(t->m_seq - b->m_seq) < 0))) b = t; /* at the same moment, as they were set */
		if (!b) break;
		const s64 due = b->m_due; if (b->m_period != INT64_MAX) b->m_due = due + b->m_period; else b->m_due = INT64_MAX;
		const s64 keep = m.m_slice_start; m.m_slice_start = due; if (b->m_fn) b->m_fn(0, u32(b->m_param), 0); m.m_slice_start = keep;
		emu_timer::mm_retime();
	}
}
timer_device *mm_scantimers; 

void mm_run_machine_frame()
{
	running_machine &m = *g_machine; screen_device *s = m.m_screen; const int L = m.m_lines, vb = (s->m_vis.max_y + 1) % L;
	const s64 line = s->m_refresh_ps / L; const int rest = int(s->m_refresh_ps - line * L); s64 at = m.m_frame_start; int over = 0; /* line starts without a 64-bit division each */
	for (int i = 0; i < L; i++)
	{
		const int v = vb + i >= L ? vb + i - L : vb + i; m.m_slice = v; m.m_slice_start = at; at += line; over += rest; if (over >= L) { over -= L; at++; }
		if (i == 0 && m.m_next_due <= m.m_slice_start + 1000000) fire_timers(m, m.m_slice_start + 1000000); /* one that falls together with the blanking comes first */
		if (i == 0 && !m.m_frame_start) s->m_frame++; /* power on: the first blanking has no edge */
		else if (i == 0) { s->m_frame++; s->m_segs = 0; s->m_vbl(1); s->vblank_state(true); for (cpu_device *c = m.m_cpus; c; c = c->m_nextcpu) if (!(c->m_susp & 3)) c->fire(c->m_vbl); }
		if (v == s->m_vis.min_y) { s->m_vbl(0); s->vblank_state(false); }
		for (timer_device *t = mm_scantimers; t; t = t->m_nexts) t->line(v);
		int mult = m.m_boost ? std::max(m.m_mult, 8) : m.m_mult; if (m.m_boost) m.m_boost--; if (m.m_qmult) { if (m.m_slice_start < m.m_quntil) mult = std::max(mult, m.m_qmult); else m.m_qmult = 0; }
		const s64 base = m.m_slice_start; const u32 step = u32(line) / u32(mult); s64 end = base;
		for (int k = 0; k < mult; k++)
		{
			end = k + 1 == mult ? base + line : end + step; m.m_sliceid++;
			for (cpu_device *c = m.m_cpus; c; c = c->m_nextcpu)
			{
				c->m_acc += c->m_inc / u32(mult); const int n = int(c->m_acc >> 12); c->m_acc &= 0xfff;
				if (c->m_per.call) while (c->m_per_due <= m.m_slice_start) { c->m_per_due += c->m_per_ps; if (!(c->m_susp & 3)) c->fire(c->m_per); }
				if (c->m_susp || !n) { c->m_total += n; if (c->m_nlq && !n) c->run_split(0); c->m_nlq = 0; continue; }
				m.m_running = c; c->m_turn = n; c->m_sid = m.m_sliceid; if (c->m_nlq) c->run_split(n); else c->go(n, n); c->m_total += n; m.m_running = nullptr; c->m_turn = 0;
			}
			m.m_slice_start = end; if (m.m_next_due <= end) fire_timers(m, end);
		}
	}
	m.m_frame_start += s->m_refresh_ps; m.m_slice_start = m.m_frame_start;
}

/* --- CPUs ----------------------------------------------------------------------------------------- */
void cpu_device::retime() { screen_device *s = g_machine->m_screen; if (s) m_inc = u32(double(cpu_clock()) * double(s->m_refresh_ps) / 1e12 / g_machine->m_lines * 4096.0 + 0.5); }
void cpu_device::device_start() { retime(); }
/* a few games answer a line while they poll, and then want it all the same: keep_lines() in their machine_config */
bool cpu_device::s_keep = false;
void cpu_device::set_input_line(int line, int state)
{
	if (line == INPUT_LINE_RESET) { if (state == CLEAR_LINE) { if (m_susp & 2) { m_susp &= ~2u; device_reset(); } } else if (state == ASSERT_LINE) { m_susp |= 2; if (g_machine->m_running == this) eat(left()); } else { device_reset(); } return; }
	if (line == INPUT_LINE_HALT) { if (state == CLEAR_LINE) m_susp &= ~1u; else { m_susp |= 1; if (g_machine->m_running == this) eat(left()); /* at once */ } return; }
	running_machine &m = *g_machine; cpu_device *r = m.m_running;
	if (r && r != this && m_sid != m.m_sliceid && !m_susp && !m_vector_once && m_nlq < 8 && r->m_turn > 0)
	{
		const u32 k = r->cpu_clock(); const int e = r->m_turn - r->left(); if (e > 0 && k) { m_lq[m_nlq++] = later{int(s64(e) * cpu_clock() / k), line, state}; return; }
	}
	/* what was still to come on this line is older than this */
	if (r == this && m_nlq && !s_keep) for (int i = 0; i < m_nlq; i++) if (m_lq[i].line == line) m_lq[i].line = -1;
	m_linestate = state; input(line, state);
}
void MM_HOTF(cpu_device::go)(int upto, int k)
{
	running_machine &m = *g_machine; m_turn = upto; run(k);
	while (m.m_npend)
	{
		m_turn = upto - m_rem;
		for (int i = 0; i < m.m_npend; i++) { running_machine::pend p = m.m_pend[i]; p.fn(0, u32(p.param), 0); } m.m_npend = 0;
		m_turn = upto; if (const int r = m_rem) { m_rem = 0; if (m_susp) { m_total += 0; break; } run(r); }
	}
}
void MM_HOTF(cpu_device::run_split)(int n)
{
	int done = 0;
	for (int i = 0; i < m_nlq; i++)
	{
		const later l = m_lq[i]; const int k = std::min(l.at, n); if (k > done) { go(k, k - done); done = k; }
		if (m_lq[i].line < 0) continue; m_linestate = l.state; input(l.line, l.state);
	}
	m_nlq = 0; m_turn = n; if (n > done) go(n, n - done);
}
void driver_device::updateflip() { if (g_machine->m_tilemaps) g_machine->m_tilemaps->set_flip_all((m_flip_screen_x ? TILEMAP_FLIPX : 0) | (m_flip_screen_y ? TILEMAP_FLIPY : 0)); }
void driver_device::phase(int k)
{
	if (m_ovr[k].call) { m_ovr[k].call(this, m_ovr[k].mf); return; }
	switch (k) { case 0: machine_start(); break; case 1: video_start(); break; case 2: machine_reset(); break; case 3: video_reset(); break; }
}

/* --- starting and stopping ------------------------------------------------------------------------------ */
static driver_device *root() { return static_cast<driver_device *>(g_machine->m_root); }
void mm_machine_reset()
{
	for (cpu_device *c = g_machine->m_cpus; c; c = c->m_nextcpu) c->m_susp = c->m_off ? 8 : 0;
	for (device_t *d = g_machine->m_devices; d; d = d->m_next) if (!d->m_removed) d->device_reset();
	root()->phase(2); root()->sound_reset(); root()->phase(3);
}
template <typename F> static void each(F f) { for (device_t *d = g_machine->m_devices; d; d = d->m_next) if (!d->m_removed) f(d); }

const char *mm_machine_start(const game_driver *drv, bool (*load)(const game_driver *))
{
	cpu_device::s_keep = false; g_driver = drv; g_machine = new (mm_alloc(sizeof(running_machine), MM_HOT)) running_machine; running_machine &m = *g_machine; mm_scantimers = nullptr; watchdog_timer_device::s_dog = nullptr;
	m.m_tilemaps = new (mm_alloc(sizeof(tilemap_manager), MM_HOT)) tilemap_manager;
	syn_begin();
	driver_device *r = drv->create(m.m_config); m.m_root = r; m.m_devices = r; m.m_config.m_root = m.m_config.m_cur = r;
	drv->config(r, m.m_config); m.m_config.m_cur = r;
	each([](device_t *d) { if (auto *c = mm_as_cpu(d)) { cpu_device **p = &g_machine->m_cpus; while (*p) p = &(*p)->m_nextcpu; *p = c; } });
	/* the screen's lines: MAME's scan time */
	if (screen_device *s = m.m_screen)
	{
		int l = s->m_h; if (!s->m_rawh && s->m_vblank_ps > 0) l = int(double(s->m_vis.height()) * double(s->m_refresh_ps) / double(s->m_refresh_ps - s->m_vblank_ps) + 0.5);
		m.m_lines = std::max<int>(l, s->m_vis.max_y + 2); m.m_slice_ps = s->m_refresh_ps / m.m_lines;
		if (m.m_config.m_quantum.ps > 0) { const s64 q = m.m_config.m_quantum.ps; m.m_mult = int(std::min<s64>(32, (m.m_slice_ps + q - 1) / q)); if (m.m_mult < 1) m.m_mult = 1; }
	}
	else return "no screen";
	mm_strips(); mm_palettes(); /* first, so that they are in the SRAM: every pixel shown goes through both */
	if (mm_error()) return mm_error();
	if (!load(drv)) return mm_error() ? mm_error() : "Its files could not be read.";
	input_builder ib; ib.dev = r; drv->ports(ib); mm_ports_done();
	/* devices first: the maps name them */
	each([](device_t *d) { for (finder_base *f = d->m_finders; f; f = f->m_next) if (f->m_isdev) f->findit(); });
	for (cpu_device *c = m.m_cpus; c; c = c->m_nextcpu)
	{
		for (int s = 0; s < 4; s++) if (c->m_map[s].call)
		{
			address_map *map = new (mm_alloc(sizeof(address_map), MM_HOT)) address_map(*c->m_map[s].dev); address_space *sp = new address_space(*c, map); sp->m_num = s; c->m_space[s] = sp;
			if (s == AS_PROGRAM) map->m_unmap = c->unmapped();
			c->m_map[s].call(c->m_map[s].obj, c->m_map[s].mf, *map); mm_views(map, sp);
		}
		c->bind_spaces();
		for (address_space *sp : c->m_space) if (sp) for (size_t i = 0; i < sp->m_map->m_e.size(); i++) sp->prepare(*sp->m_map->m_e[i]);
		if (mm_error()) return mm_error();
	}
	each([](device_t *d) { for (finder_base *f = d->m_finders; f; f = f->m_next) if (!f->m_isdev) f->findit(); });
	if (mm_error()) return mm_error();
	for (cpu_device *c = m.m_cpus; c; c = c->m_nextcpu) for (address_space *sp : c->m_space) if (sp) sp->compile(0, sp->m_blk ? 0xffffff : 0xffff);
	drv->init(r); /* may rearrange the graphics' ROMs */
	each([](device_t *d) { d->device_config_complete(); });
	each([](device_t *d) { d->device_post_config(); if (d->m_gfxif) d->m_gfxif->decode_gfx(); });
	each([](device_t *d) { if (d != g_machine->m_root) d->device_start(); });
	if (mm_error()) return mm_error();
	r->driver_start(); r->phase(0); r->sound_start(); r->phase(1);
	mm_promote();
	mm_machine_reset();
	return mm_error();
}
void mm_views(address_map *map, address_space *sp) { for (address_map_entry *e : map->m_e) if (e->m_view) { e->m_view->m_sp = sp; } }

/* What drivers take with new (their std::vectors and unique_ptrs) comes from
 * the game's memory, which goes all at once when it is left. */
#if defined(PICO_ON_DEVICE) && PICO_ON_DEVICE
static inline bool mine(void *p) { return (static_cast<u8 *>(p) >= s_hot && static_cast<u8 *>(p) < s_hot + s_hotsize) || (reinterpret_cast<uintptr_t>(p) >> 24) == 0x11; }
#ifndef MM_NEW_HOT
#define MM_NEW_HOT 4096 /* the most that a driver's new takes from the SRAM */
#endif
void *operator new(size_t n) { return g_machine ? mm_alloc(n, n <= MM_NEW_HOT ? MM_HOT : MM_COLD) : malloc(n ? n : 1); }
void *operator new[](size_t n) { return operator new(n); }
void operator delete(void *p) noexcept { if (p && !mine(p)) free(p); }
void operator delete[](void *p) noexcept { operator delete(p); }
void operator delete(void *p, size_t) noexcept { operator delete(p); }
void operator delete[](void *p, size_t) noexcept { operator delete(p); }
#endif
