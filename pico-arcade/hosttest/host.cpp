/* Runs a game's frames on the PC: host dir title frames out [options]
 *   --pads file: "frame hex" lines   --png every n frames   --wav file   --rot n */
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <dirent.h>
#include <sys/stat.h>
#include <time.h>
#include "mm.h"
static int ld(void *, const char *d, mm_dir_cb cb, void *a) { DIR *x = opendir(d); if (!x) return 0; while (dirent *e = readdir(x)) { std::string p = std::string(d) + "/" + e->d_name; struct stat s; if (stat(p.c_str(), &s)) continue; cb(a, e->d_name, (uint32_t)s.st_size, S_ISDIR(s.st_mode)); } closedir(x); return 1; }
static void *op(void *, const char *p) { return fopen(p, "rb"); } static uint32_t sz(void *, void *f) { fseek((FILE *)f, 0, SEEK_END); return (uint32_t)ftell((FILE *)f); }
static int rd(void *, void *f, uint32_t o, void *b, uint32_t n) { fseek((FILE *)f, o, SEEK_SET); return (int)fread(b, 1, n, (FILE *)f); } static void cl(void *, void *f) { fclose((FILE *)f); }
static mm_io_t io = {nullptr, ld, op, sz, rd, cl, nullptr, nullptr}; static size_t cold; static void *ca(uint32_t n) { cold += n; return malloc(n); }
static uint16_t fb[320 * 240]; static int CW = 320, CH = 240; extern int mm_snd_only; void mm_poke(const char *dev, const char *space, uint32_t a, uint32_t v); struct pk { int f; std::string d, s; uint32_t a, v; }; static std::vector<pk> pokes; void mm_dump(); void mm_save_share(const char *, const char *);
void mm_debug_pcs(int);
int main(int c, char **v)
{
	if (c < 5) { for (int t = 0; t < mm_ntitles; t++) printf("%d %s %s\n", t, mm_titles[t].folder, mm_titles[t].title); return 1; }
	int t = atoi(v[2]), frames = atoi(v[3]), every = 0, rot = 0, hot = 112; std::vector<std::pair<int, std::string>> dumps; const char *nvf = nullptr, *wav = nullptr, *pf = nullptr; std::vector<std::pair<int, unsigned>> pads; { int q = 0; while (q < mm_ntitles && strcasecmp(v[2], mm_titles[q].folder)) q++; if (q < mm_ntitles) t = q; }
	for (int i = 5; i + 1 < c; i += 2) { std::string o = v[i]; if (o == "--png") every = atoi(v[i + 1]); else if (o == "--wav") wav = v[i + 1]; else if (o == "--rot") rot = atoi(v[i + 1]); else if (o == "--nv") nvf = v[i + 1]; else if (o == "--dump") dumps.push_back({atoi(v[i + 1]), strchr(v[i + 1], ':') + 1}); else if (o == "--hot") hot = atoi(v[i + 1]); else if (o == "--pads") pf = v[i + 1]; else if (o == "--poke") { FILE *f = fopen(v[i + 1], "r"); char d[64], q[32]; int n; unsigned a, b; while (f && fscanf(f, "%d %63s %31s %x %x", &n, d, q, &a, &b) == 5) pokes.push_back({n, d, q, a, b}); if (f) fclose(f); } else if (o == "--chip") mm_snd_only = atoi(v[i + 1]); }
	if (pf) if (FILE *f = fopen(pf, "r")) { int a; unsigned b; while (fscanf(f, "%d %x", &a, &b) == 2) pads.push_back({a, b}); fclose(f); }
	void *h = aligned_alloc(16, hot * 1024); mm_init(MM_FMT_RGB565, 44100, h, hot * 1024, ca, free); int have; int var = mm_probe(t, &io, v[1], &have);
	if (var < 0) { const char *n[8]; int m = mm_missing(t, &io, v[1], n, 8); printf("missing %d:", m); for (int i = 0; i < m && i < 8; i++) printf(" %s", n[i]); puts(""); return 2; }
	const char *e = mm_start(t, var, &io, v[1]); if (e) { printf("ERROR %s\n", e); return 3; } mm_set_rotation(rot); { int w, h; mm_picture_size(&w, &h); printf("picture %dx%d\n", w, h); if (h > 240) { int most = 76800 / h & ~3; CW = (w + 3 & ~3) + 32; if (CW > most) CW = most; if (CW > 320) CW = 320; CH = h; } mm_canvas_w = CW; mm_canvas_h = CH; } if (nvf) if (FILE *f = fopen(nvf, "rb")) { uint8_t *d; uint32_t n; if (mm_nvram(0, &d, &n)) fread(d, 1, n, f); fclose(f); mm_reset(); }
	printf("%s: %s, hot %u KB cold %zu KB\n", mm_set_name(mm_titles[t].sets[var]), mm_set_title(mm_titles[t].sets[var]), mm_hot_used() / 1024, cold / 1024); const mm_dip_t *r; int nd = mm_dips(&r); for (int i = 0; i < nd; i++) printf("  dip %s = %s (%d)\n", r[i].label, r[i].names[mm_dip_get(i)], r[i].count);
	FILE *w = wav ? fopen(wav, "wb") : nullptr; uint32_t hd[11] = {0x46464952, 0, 0x45564157, 0x20746d66, 16, 0x00020001, 44100, 176400, 0x00100004, 0x61746164, 0}; if (w) fwrite(hd, 1, 44, w); uint32_t nb = 0; int maxev = 0; unsigned pad = 0; clock_t t0 = clock(); double tr = 0, ts = 0;
	for (int f = 0; f < frames; f++)
	{
		for (auto &p : pads) if (p.first == f) pad = p.second;
		mm_run_frame(pad); if (getenv("PCT") && f % (getenv("PCS") ? atoi(getenv("PCS")) : 97) == 0) mm_debug_pcs(f); for (auto &p : dumps) if (p.first == f) { char q[300]; snprintf(q, sizeof q, "%s/%s_%d", v[4], p.second.c_str(), f); mm_save_share(p.second.c_str(), q); } for (auto &p : pokes) if (p.f == f + 1) mm_poke(p.d.c_str(), p.s.c_str(), p.a, p.v); const uint32_t *ev; int n = mm_take_events(&ev); if (n > maxev) maxev = n; static int16_t a[1470]; clock_t q = clock(); mm_sound_frame(ev, n, a, 735); ts += clock() - q; if (w) nb += fwrite(a, 1, sizeof a, w);
		if ((every && f % every == every - 1) || f == frames - 1) { q = clock(); for (int y = 0; y < CH; y += 16) mm_render_rows(fb + y * CW, CW, y, y + 16 < CH ? y + 16 : CH); tr += clock() - q; char p[256]; snprintf(p, sizeof p, "%s/%05d.ppm", v[4], f + 1); FILE *o = fopen(p, "wb"); fprintf(o, "P6 %d %d 255\n", CW, CH); for (int i = 0; i < CW * CH; i++) { uint16_t x = fb[i]; unsigned char b[3] = {(unsigned char)((x >> 11) * 255 / 31), (unsigned char)(((x >> 5) & 63) * 255 / 63), (unsigned char)((x & 31) * 255 / 31)}; fwrite(b, 1, 3, o); } fclose(o); }
	}
	if (w) { hd[1] = nb + 36; hd[10] = nb; fseek(w, 0, SEEK_SET); fwrite(hd, 1, 44, w); fclose(w); }
	printf("%d frames %.2f s, sound %.2f s, picture %.3f s; most events %d, dropped %u\n", frames, double(clock() - t0) / CLOCKS_PER_SEC, ts / CLOCKS_PER_SEC, tr / CLOCKS_PER_SEC, maxev, mm_dropped_events()); mm_stop(); return 0;
}
