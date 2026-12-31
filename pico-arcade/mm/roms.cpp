/* The ROM sets: found by size and CRC in a folder's zips and loose files, and
 * put together as MAME's ROM_LOAD lists say. After pico-1943's romload.c. */
#include "emu.h"
#include "mm_internal.h"
extern "C" {
#include "miniz.h"
}
static const mm_io_t *s_io; static const char *s_dir;
const char *mm_set_name(const game_driver *d) { return d->name; } const char *mm_set_title(const game_driver *d) { return d->title; }

static u32 le16(const u8 *p) { return u32(p[0] | (p[1] << 8)); } static u32 le32(const u8 *p) { return u32(p[0]) | (u32(p[1]) << 8) | (u32(p[2]) << 16) | (u32(p[3]) << 24); }
static void *talloc(u32 n) { return s_io->alloc ? s_io->alloc(s_io->ctx, n) : malloc(n); } static void tfree(void *p) { if (!p) return; if (s_io->free) s_io->free(s_io->ctx, p); else free(p); }
/* short-lived and too big for the SRAM's heap */
void *mm_tmp(u32 n) { return talloc(n); }
void mm_tmp_free(void *p) { tfree(p); }
static u32 crcof(const char *h) { return h && h[0] == 'R' ? u32(strtoul(h + 1, nullptr, 16)) : 0; }
static u8 kind(const rom_entry &e) { return u8(e.flags & 15); }
/* a file's whole length: its parts, and those after it */
static u32 filelen(const rom_entry *e) { u32 n = e->len; for (++e; kind(*e) == ROME_CONT || kind(*e) == ROME_IGNORE || kind(*e) == ROME_RELOAD; ++e) { if (kind(*e) == ROME_CONT || kind(*e) == ROME_IGNORE) n += e->len; } return n; }
static bool needed(const rom_entry &e) { return kind(e) == ROME_FILE && !(e.flags & (3u << 22)) && e.hash && e.hash[0] == 'R'; }

/* everything in the folder, as (crc, size, where) */
struct found_t { u32 crc, size, comp, ofs; u16 name; u8 method, zip; };
struct scan_t { found_t *f; int n, max; char *names; u32 nused, nmax; int nfiles; struct { u32 size; u16 name; } files[96]; };
static void dircb(void *a, const char *name, uint32_t size, int isdir)
{ scan_t &s = *static_cast<scan_t *>(a); if (isdir || name[0] == '.' || s.nfiles >= 96) return; const u32 l = u32(strlen(name)) + 1; if (s.nused + l > s.nmax) return; memcpy(s.names + s.nused, name, l); s.files[s.nfiles].size = size; s.files[s.nfiles++].name = u16(s.nused); s.nused += l; }
static bool iszip(const char *n) { const size_t l = strlen(n); return l > 4 && n[l - 4] == '.' && (n[l - 3] | 32) == 'z' && (n[l - 2] | 32) == 'i' && (n[l - 1] | 32) == 'p'; }
static void path(char *b, size_t n, const char *name) { snprintf(b, n, "%s/%s", s_dir, name); }
static scan_t *scan()
{
	scan_t *s = static_cast<scan_t *>(talloc(sizeof(scan_t))); if (!s) return nullptr;
	memset(s, 0, sizeof *s); s->max = 700; s->nmax = 4096; s->f = static_cast<found_t *>(talloc(s->max * sizeof(found_t))); s->names = static_cast<char *>(talloc(s->nmax)); u8 *buf = static_cast<u8 *>(talloc(4096));
	if (!s->f || !s->names || !buf) { tfree(s->f); tfree(s->names); tfree(buf); tfree(s); return nullptr; }
	s_io->list_dir(s_io->ctx, s_dir, dircb, s);
	for (int i = 0; i < s->nfiles; i++)
	{
		char p[160]; path(p, sizeof p, s->names + s->files[i].name); void *fh = s_io->open(s_io->ctx, p); if (!fh) continue;
		const u32 fs = s_io->size(s_io->ctx, fh);
		if (iszip(p))
		{
			const u32 tail = fs < 1024 ? fs : 1024; int eo = -1;
			if (tail >= 22 && s_io->read_at(s_io->ctx, fh, fs - tail, buf, tail) == int(tail)) for (int k = int(tail) - 22; k >= 0; k--) if (le32(buf + k) == 0x06054b50) { eo = k; break; }
			if (eo >= 0)
			{
				u32 n = le16(buf + eo + 10), o = le32(buf + eo + 16);
				for (; n && s->n < s->max; n--)
				{
					u8 h[46]; if (s_io->read_at(s_io->ctx, fh, o, h, 46) != 46 || le32(h) != 0x02014b50) break;
					found_t &f = s->f[s->n++]; f.method = u8(le16(h + 10)); f.crc = le32(h + 16); f.comp = le32(h + 20); f.size = le32(h + 24); f.ofs = le32(h + 42); f.name = s->files[i].name; f.zip = 1; o += 46 + le16(h + 28) + le16(h + 30) + le16(h + 32);
				}
			}
		}
		else if (fs && fs <= 0x400000 && s->n < s->max)
		{
			mz_ulong c = MZ_CRC32_INIT; u32 o = 0; while (o < fs) { const u32 k = fs - o < 4096 ? fs - o : 4096; if (s_io->read_at(s_io->ctx, fh, o, buf, k) != int(k)) break; c = mz_crc32(c, buf, k); o += k; }
			if (o == fs) { found_t &f = s->f[s->n++]; f.crc = u32(c); f.size = f.comp = fs; f.ofs = 0; f.method = 0; f.zip = 0; f.name = s->files[i].name; }
		}
		s_io->close(s_io->ctx, fh);
	}
	tfree(buf); return s;
}
static void unscan(scan_t *s) { if (s) { tfree(s->f); tfree(s->names); tfree(s); } }
/* older dumps of the microcontrollers, which MAME ran the games with then */
static const u32 s_alt[][2] = {{0x076ea82a, 0x6ef08fb3} /* Metro-Cross: Pac-Land's */};
static const found_t *look(const scan_t *s, u32 crc, u32 size)
{
	for (int i = 0; i < s->n; i++) if (s->f[i].crc == crc && s->f[i].size == size) return &s->f[i];
	for (const auto &a : s_alt) if (a[0] == crc) return look(s, a[1], size);
	return nullptr;
}
/* A file goes by in pieces of 32 KB, so that the biggest sets leave room in the PSRAM for themselves */
#define PIECE u32(32768)
typedef void (*sink_t)(void *, const u8 *, u32 pos, u32 n);
static bool extract(const scan_t *s, const found_t &f, u8 *win, sink_t sink, void *ctx)
{
	char p[160]; path(p, sizeof p, s->names + f.name); void *fh = s_io->open(s_io->ctx, p); if (!fh) return false;
	bool ok = false; u32 o = f.ofs; u8 h[30]; mz_ulong crc = MZ_CRC32_INIT;
	if (f.zip) { if (s_io->read_at(s_io->ctx, fh, o, h, 30) != 30 || le32(h) != 0x04034b50) { s_io->close(s_io->ctx, fh); return false; } o += 30 + le16(h + 26) + le16(h + 28); }
	if (f.method == 0) { u32 at = 0; while (at < f.size) { const u32 k = std::min(f.size - at, PIECE); if (s_io->read_at(s_io->ctx, fh, o + at, win, k) != int(k)) break; crc = mz_crc32(crc, win, k); sink(ctx, win, at, k); at += k; } ok = at == f.size; }
	else if (f.method == 8)
	{
		u8 *in = static_cast<u8 *>(talloc(4096)); tinfl_decompressor *d = static_cast<tinfl_decompressor *>(talloc(sizeof(tinfl_decompressor)));
		if (in && d)
		{
			tinfl_init(d); tinfl_status st = TINFL_STATUS_FAILED; u32 io = 0, il = 0, ip = 0, op = 0, at = 0;
			do
			{
				if (ip == il && io < f.comp) { il = f.comp - io < 4096 ? f.comp - io : 4096; if (s_io->read_at(s_io->ctx, fh, o + io, in, il) != int(il)) { st = TINFL_STATUS_FAILED; break; } io += il; ip = 0; }
				size_t a = il - ip, b = PIECE - op; st = tinfl_decompress(d, in + ip, &a, win, win + op, &b, io < f.comp ? TINFL_FLAG_HAS_MORE_INPUT : 0); ip += u32(a); op += u32(b);
				if (op == PIECE || (st == TINFL_STATUS_DONE && op)) { crc = mz_crc32(crc, win, op); sink(ctx, win, at, op); at += op; op = 0; }
			} while (st == TINFL_STATUS_NEEDS_MORE_INPUT || st == TINFL_STATUS_HAS_MORE_OUTPUT);
			ok = st == TINFL_STATUS_DONE && at == f.size;
		}
		tfree(in); tfree(d);
	}
	s_io->close(s_io->ctx, fh); return ok && u32(crc) == f.crc;
}
/* the programmable logic is not used, only kept */
static bool logic(const char *r) { if (strstr(r, "pld") || strstr(r, "_pals") || strstr(r, "decryption_pal")) return true; for (const char *x : {"pal", "pals", "gal", "gals"}) if (!strcmp(r, x)) return true; return false; }
static int lacks(const scan_t *s, const game_driver *d, const char **names, int max, int *have)
{ int m = 0, h = 0; bool skip = false; for (const rom_entry *e = d->rom; kind(*e) != ROME_END; e++) if (kind(*e) == ROME_REGION) skip = logic(e->name); else if (needed(*e) && !skip) { if (look(s, crcof(e->hash), filelen(e))) h++; else { if (names && m < max) names[m] = e->name; m++; } } if (have) *have = h; return m; }
int mm_probe(int t, const mm_io_t *io, const char *dir, int *files)
{ s_io = io; s_dir = dir; if (files) *files = 0; scan_t *s = scan(); if (!s) return -1; int r = -1, h = 0; for (int v = 0; mm_titles[t].sets[v]; v++) { int have; const int m = lacks(s, mm_titles[t].sets[v], nullptr, 0, &have); if (have > h) h = have; if (!m) { r = v; break; } } if (files) *files = h; unscan(s); return r; }
int mm_missing(int t, const mm_io_t *io, const char *dir, const char **names, int max)
{ s_io = io; s_dir = dir; scan_t *s = scan(); if (!s) return 0; int best = 0, bm = 1 << 30; for (int v = 0; mm_titles[t].sets[v]; v++) { const int m = lacks(s, mm_titles[t].sets[v], nullptr, 0, nullptr); if (m < bm) { bm = m; best = v; } } const int m = lacks(s, mm_titles[t].sets[best], names, max, nullptr); unscan(s); return m; }

/* the bytes from..from + len of an entry into a region, in groups with gaps between */
static void put(memory_region *r, const rom_entry &e, u32 flags, const u8 *src, u32 from, u32 len)
{
	const u32 group = flags & (1u << 21) ? 16 : ((flags >> 8) & 3) + 1, skip = (flags >> 4) & 15, end = r->m_bytes; u8 *b = r->m_base; const bool rev = flags & ROM_REVERSE, hi = flags & ROM_NIBBLE_HI, lo = flags & ROM_NIBBLE_LO;
	if (group == 1 && !skip && !hi && !lo) { const u32 o = e.ofs + from; if (o < end) memcpy(b + o, src, std::min(len, end - o)); return; }
	u32 g = from % group, o = e.ofs + (from / group) * (group + skip);
	for (u32 i = 0; i < len; i++)
	{
		const u32 at = o + (rev ? group - 1 - g : g); if (++g == group) { g = 0; o += group + skip; }
		if (at >= end) continue; if (hi) b[at] = u8((b[at] & 15) | (src[i] << 4)); else if (lo) b[at] = u8((b[at] & 0xf0) | (src[i] & 15)); else b[at] = src[i];
	}
}
/* a piece of a file to every entry that has some of it */
struct into_t { memory_region *r; const rom_entry *e; };
static void into(void *x, const u8 *src, u32 pos, u32 n)
{
	const into_t &t = *static_cast<into_t *>(x); u32 at = 0; const u32 flags = t.e->flags;
	for (const rom_entry *e = t.e; e == t.e || kind(*e) == ROME_CONT || kind(*e) == ROME_IGNORE || kind(*e) == ROME_RELOAD; e++)
	{
		if (kind(*e) == ROME_RELOAD) at = 0;
		const u32 a = std::max(at, pos), b = std::min(at + e->len, pos + n);
		if (a < b && kind(*e) != ROME_IGNORE)
		{
			const u32 fl = kind(*e) == ROME_RELOAD && (e->flags & (1u << 20)) ? 0 : flags; u32 c = a;
			/* what a reload covers afterwards is its own: the file comes in pieces, to all of them at once */
			const rom_entry *n = e + 1; while (kind(*n) == ROME_CONT || kind(*n) == ROME_IGNORE) n++;
			if (!(fl & ((1u << 21) | 0x3f0 | ROM_NIBBLE_HI | ROM_NIBBLE_LO)) && kind(*n) == ROME_RELOAD && !(n->ofs >= e->ofs + e->len || n->ofs + n->len <= e->ofs) && n->ofs != e->ofs)
			{
				const u32 lo = n->ofs > e->ofs ? at + (n->ofs - e->ofs) : at, hi = at + (n->ofs + n->len - e->ofs); /* in the file */
				if (c < lo) { const u32 q = std::min(b, lo); put(t.r, *e, fl, src + (c - pos), c - at, q - c); c = q; }
				if (c < b && c < hi) c = std::min(b, hi);
			}
			if (c < b) put(t.r, *e, fl, src + (c - pos), c - at, b - c);
		}
		at += e->len;
	}
}
bool mm_tight;
static bool load(const game_driver *d)
{
	{ u32 n = 0; for (const rom_entry *e = d->rom; kind(*e) != ROME_END; e++) if (kind(*e) == ROME_REGION) n += e->len; mm_tight = n > 3400000; }
	scan_t *s = scan(); if (!s) return false; bool ok = true; memory_region *r = nullptr; memory_region **tail = &g_machine->m_regions;
	u8 *tmp = static_cast<u8 *>(talloc(PIECE)); if (!tmp) { unscan(s); return false; }
	for (const rom_entry *e = d->rom; kind(*e) != ROME_END && ok; e++) switch (kind(*e))
	{
	case ROME_REGION:
	{
		r = new (mm_alloc(sizeof(memory_region), MM_COLD)) memory_region; r->m_name = e->name[0] == ':' ? e->name + 1 : e->name; r->m_bytes = e->len; r->m_width = e->flags & ROMREGION_16BIT ? 2 : 1;
		/* the CPUs' programs in SRAM, while they leave room for the rest */
		bool cpu = false; for (cpu_device *c = g_machine->m_cpus; c; c = c->m_nextcpu) if (!strcmp(c->tag(), r->m_name)) cpu = true;
		r->m_hot = false; (void)cpu; r->m_base = static_cast<u8 *>(mm_alloc(e->len + 8, r->m_hot ? MM_HOT : MM_COLD));
		if (e->flags & ROMREGION_ERASEFF) memset(r->m_base, 0xff, e->len); *tail = r; tail = &r->m_next; r->m_flags = e->flags; break;
	}
	case ROME_FILE:
	{
		if (e->flags & (1u << 22)) break; /* another choice of BIOS */
		into_t t = {r, e}; const u32 len = filelen(e);
		if ((e->flags & (1u << 23)) && e->hash) { if (const found_t *f = look(s, crcof(e->hash), len)) { if (!extract(s, *f, tmp, into, &t)) memset(r->base(), 0, r->bytes()); } }
		if (needed(*e) && !logic(r->m_name)) { const found_t *f = look(s, crcof(e->hash), len); ok = f && extract(s, *f, tmp, into, &t); if (!ok) mm_fatal("file not read", e->name); }
		else { memset(tmp, 0, PIECE); for (u32 o = 0; o < len; o += PIECE) into(&t, tmp, o, std::min(len - o, PIECE)); }
		break;
	}
	case ROME_CONT: case ROME_IGNORE: case ROME_RELOAD: break; /* with their file */
	case ROME_FILL: memset(r->m_base + e->ofs, int(e->flags >> 24), e->len); break;
	case ROME_COPY: { memory_region *q = g_machine->m_root->memregion(e->name); if (q) memcpy(r->m_base + e->ofs, q->m_base + e[1].ofs, e->len); e++; break; }
	default: break;
	}
	for (r = g_machine->m_regions; r; r = r->m_next) { if (r->m_flags & ROMREGION_INVERT) for (u32 i = 0; i < r->m_bytes; i++) r->m_base[i] ^= 0xff; if (r->m_width == 2 && (r->m_flags & ROMREGION_BE)) for (u32 i = 0; i + 1 < r->m_bytes; i += 2) std::swap(r->m_base[i], r->m_base[i + 1]); }
	tfree(tmp); unscan(s); return ok;
}
u32 mm_hot_reserve = 90 * 1024;

/* --- what main.cpp calls ---------------------------------------------------------------- */
void mm_dips_forget();
void mm_init(mm_fmt_t f, int rate, void *hot, uint32_t n, void *(*a)(uint32_t), void (*fr)(void *)) { mm_fmt = f; mm_rate = rate; mm_mem_init(hot, n, a, fr); }
const char *mm_start(int t, int v, const mm_io_t *io, const char *dir)
{ mm_stop(); s_io = io; s_dir = dir; const char *e = mm_machine_start(mm_titles[t].sets[v], load); if (e) { mm_stop(); return e; } return nullptr; }
void mm_stop(void) { if (g_machine) mm_dips_forget(); g_machine = nullptr; const char *e = mm_error(); mm_mem_reset(); if (e) printf("(%s)\n", e); }
void mm_sound_reset(void); void syn_frame_begin(void);
void mm_reset(void) { if (g_machine) mm_machine_reset(); }
static bool s_fresh; int mm_nvram_fresh(void) { const int f = s_fresh; s_fresh = false; return f; }
int mm_nvram(int k, uint8_t **d, uint32_t *n) { if (!g_machine || k >= g_machine->m_nnv) return 0; *d = g_machine->m_nv[k].p; *n = g_machine->m_nv[k].n; return 1; }
void mm_run_frame(uint32_t pads) { if (watchdog_timer_device *w = watchdog_timer_device::s_dog) if (--w->m_left <= 0) g_machine->m_soft = true; if (g_machine->m_soft) { g_machine->m_soft = false; mm_machine_reset(); s_fresh = true; } mm_ports_update(pads); syn_frame_begin(); mm_run_machine_frame(); }
