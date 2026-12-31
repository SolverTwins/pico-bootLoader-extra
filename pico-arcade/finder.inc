/*
 * The finder: a list of all the arcade games of the card, with their pictures,
 * whatever the program that plays them. Choosing one writes its program in the
 * flash and starts it with that game (launch.cpp); on quitting, the program
 * brings the finder back. Part of main.cpp, for picoBuscador (MM_FINDER).
 *
 * FINDER_DIR/games.txt, a line a game:
 *   title|folder|program.uf2|maker|year|kind|last-game file, or nothing|number
 * and FINDER_DIR/pics.bin, a picture of 128x96 RGB555 a line, in its order.
 * The folder is that of its ROMs; the last two are for programs that do not
 * take a game to start: the finder writes there the number that their own menu
 * shows first. The Neo Geo's (NEODIR) may be there as a folder, a zip or a .neo
 * file: its number is the names that it may have, and what is written is the one
 * that was found. Both files come from tools/mkfinder.py.
 */
struct fgame_t { const char *title, *folder, *program, *maker, *year, *kind, *last, *number; };
static fgame_t *fg;
static int fn = 0;             // games known
static uint8_t *fflag;         // 1 there, 2 favourite; recent games in frec[]
static const char **ffound;    // for the Neo Geo: what it is there, without .zip or .neo
static int16_t *fview;         // the games that the filters leave, in order
static int fviews = 0, fsel = 0, ftop = 0;
static int16_t frec[24];
static int fnrec = 0;
static const char *fmakers[96], *fkinds[24];
static int fnmakers = 0, fnkinds = 0;
static int fshow = 0, fmaker = 0, fkind = 0, flang = 0; // the filters; 0 Spanish, 1 English
static bool fpanel = false;
static int frow = 0, fheld = 0, fpicDelay = 0, fpicOf = -1;
static uint32_t fprev = 0;
static uint16_t *fpic;
static const char *fmessage = nullptr;

#define FVIEW 24 // lines of the list
#define FCOLS 23
#define FBG rgb(12, 14, 40)
#define FBAR rgb(40, 70, 150)
#define FDIM rgb(110, 115, 140)
#define FTXT rgb(215, 220, 235)
#define FHI rgb(255, 205, 60)
#define FWHITE rgb(255, 255, 255)
#define L(es, en) (flang ? en : es)

static void fcells(int col, int row, int width, const char *s, uint16_t fg, uint16_t bg)
{
    char t[41];
    snprintf(t, sizeof(t), "%-*.*s", width, width, s);
    screenText(col, row, t, fg, bg);
}

static char *freadFile(const char *path, uint32_t *size)
{
    FIL *fil = (FIL *)Frens::f_malloc(sizeof(FIL));
    char *d = nullptr;
    if (fil && f_open(fil, path, FA_READ) == FR_OK)
    {
        const uint32_t n = (uint32_t)f_size(fil);
        UINT br = 0;
        d = (char *)Frens::f_malloc(n + 1);
        if (d && f_read(fil, d, n, &br) != FR_OK)
            br = 0;
        if (d)
            d[br] = 0;
        if (size)
            *size = br;
        f_close(fil);
    }
    Frens::f_free(fil);
    return d;
}

static void fwriteFile(const char *path, const void *d, uint32_t n)
{
    FIL *fil = (FIL *)Frens::f_malloc(sizeof(FIL));
    if (fil && f_open(fil, path, FA_WRITE | FA_CREATE_ALWAYS) == FR_OK)
    {
        UINT bw;
        f_write(fil, d, n, &bw);
        f_close(fil);
    }
    Frens::f_free(fil);
}

static char fletter(int g)
{
    char c = fg[g].title[0];
    if (c >= 'a' && c <= 'z')
        c -= 32;
    return c >= 'A' && c <= 'Z' ? c : '#';
}

static int ffind(const char *folder)
{
    for (int i = 0; i < fn; i++)
        if (!strcmp(fg[i].folder, folder))
            return i;
    return -1;
}

// What the player left: SAVES/BUSCADOR.TXT
static void fsave()
{
    char *t = (char *)Frens::f_malloc(32768);
    if (!t)
        return;
    int n = snprintf(t, 32768, "lang=%d\nshow=%d\nmaker=%s\nkind=%s\n", flang, fshow, fmaker ? fmakers[fmaker - 1] : "", fkind ? fkinds[fkind - 1] : "");
    if (fviews)
        n += snprintf(t + n, 32768 - n, "last=%s\n", fg[fview[fsel]].folder);
    for (int i = 0; i < fnrec; i++)
        n += snprintf(t + n, 32768 - n, "rec=%s\n", fg[frec[i]].folder);
    for (int i = 0; i < fn && n < 32600; i++)
        if (fflag[i] & 2)
            n += snprintf(t + n, 32768 - n, "fav=%s\n", fg[i].folder);
    f_mkdir(GAMESAVEDIR);
    fwriteFile(GAMESAVEDIR "/BUSCADOR.TXT", t, (uint32_t)n);
    Frens::f_free(t);
}

static char fwas[48]; // the game that the list was at when the panel opened
static void ffilter(const char *keep)
{
    fviews = 0;
    if (fshow == 3)
    {
        for (int i = 0; i < fnrec; i++)
            fview[fviews++] = frec[i];
    }
    else
        for (int i = 0; i < fn; i++)
        {
            if (fshow == 0 && !(fflag[i] & 1))
                continue;
            if (fshow == 2 && !(fflag[i] & 2))
                continue;
            if (fmaker && strcmp(fg[i].maker, fmakers[fmaker - 1]))
                continue;
            if (fkind && strcmp(fg[i].kind, fkinds[fkind - 1]))
                continue;
            fview[fviews++] = (int16_t)i;
        }
    fsel = 0;
    if (keep)
        for (int i = 0; i < fviews; i++)
            if (!strcmp(fg[fview[i]].folder, keep))
                fsel = i;
    ftop = fsel - FVIEW / 2;
}

static void fload()
{
    char *t = freadFile(GAMESAVEDIR "/BUSCADOR.TXT", nullptr), *next = nullptr;
    static char last[48];
    last[0] = 0;
    for (char *l = t ? strtok_r(t, "\r\n", &next) : nullptr; l; l = strtok_r(nullptr, "\r\n", &next))
    {
        char *v = strchr(l, '=');
        if (!v)
            continue;
        *v++ = 0;
        const int g = *v ? ffind(v) : -1;
        if (!strcmp(l, "lang")) flang = atoi(v) & 1;
        else if (!strcmp(l, "show")) fshow = atoi(v) & 3;
        else if (!strcmp(l, "last")) snprintf(last, sizeof(last), "%s", v);
        else if (!strcmp(l, "rec") && g >= 0 && fnrec < 24) frec[fnrec++] = (int16_t)g;
        else if (!strcmp(l, "fav") && g >= 0) fflag[g] |= 2;
        else if (!strcmp(l, "maker")) { for (int i = 0; i < fnmakers; i++) if (!strcmp(fmakers[i], v)) fmaker = i + 1; }
        else if (!strcmp(l, "kind")) { for (int i = 0; i < fnkinds; i++) if (!strcmp(fkinds[i], v)) fkind = i + 1; }
    }
    Frens::f_free(t);
    ffilter(last);
}

#define NEODIR "/roms/neogeo/"
static bool fneo(int g) { return !strncmp(fg[g].folder, NEODIR, sizeof(NEODIR) - 1); }

// A name with only its letters and digits, small
static void fplain(char *d, int n, const char *s, int len)
{
    int k = 0;
    for (int i = 0; i < len && s[i] && k < n - 1; i++)
    {
        const char c = s[i] >= 'A' && s[i] <= 'Z' ? (char)(s[i] + 32) : s[i];
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
            d[k++] = c;
    }
    d[k] = 0;
}

// The Neo Geo game that something in NEODIR is, by its name or its title
static int fneoIs(const char *name, bool dir)
{
    const char *dot = dir ? nullptr : strrchr(name, '.');
    if (!dir && (!dot || (strcasecmp(dot, ".zip") && strcasecmp(dot, ".neo"))))
        return -1;
    char a[80], b[80];
    fplain(a, sizeof(a), name, dot ? (int)(dot - name) : 200);
    for (int i = 0; i < fn; i++)
    {
        if (!fneo(i))
            continue;
        for (const char *p = fg[i].number + (fg[i].number[0] == '!'); *p;)
        {
            const int n = (int)strcspn(p, ",");
            fplain(b, sizeof(b), p, n);
            if (!strcmp(a, b))
                return i;
            p += n + (p[n] == ',');
        }
        fplain(b, sizeof(b), fg[i].title, 200);
        if (!strcmp(a, b))
            return i;
    }
    return -1;
}

static void fneoHas(int g, const char *entry)
{
    char *p = (char *)Frens::f_malloc(strlen(entry) + 1);
    if (!p)
        return;
    strcpy(p, entry);
    ffound[g] = p;
    fflag[g] |= 1;
}

// Which games have something in their folder. It takes a while with hundreds of
// folders, so it is kept: FINDER_DIR/have.txt, a line a folder.
static void fscan(bool again)
{
    char *t = again ? nullptr : freadFile(FINDER_DIR "/have.txt", nullptr);
    for (int i = 0; i < fn; i++)
    {
        fflag[i] &= ~1;
        ffound[i] = nullptr;
    }
    if (t && !strncmp(t, "games ", 6) && atoi(t + 6) == fn)
    {
        char *next = nullptr;
        int from = 0;
        for (char *l = strtok_r(t, "\r\n", &next); l; l = strtok_r(nullptr, "\r\n", &next))
        {
            char *entry = strchr(l, '|');
            if (entry)
                *entry++ = 0;
            for (int k = 0; k < fn; k++)
            {
                const int i = (from + k) % fn; // in the same order: found at once
                if (!strcmp(fg[i].folder, l))
                {
                    if (entry)
                        fneoHas(i, entry);
                    else
                        fflag[i] |= 1;
                    from = i;
                    break;
                }
            }
        }
        Frens::f_free(t);
        return;
    }
    Frens::f_free(t);
    screenClear(FBG);
    screenText(-1, 12, L("Mirando los juegos de la tarjeta...", "Looking at the games on the card..."), FHI, FBG);
    DIR *d = (DIR *)Frens::f_malloc(sizeof(DIR));
    FILINFO *fi = (FILINFO *)Frens::f_malloc(sizeof(FILINFO));
    char *o = (char *)Frens::f_malloc((uint32_t)fn * 100 + 32);
    int n = o ? snprintf(o, 32, "games %d\n", fn) : 0, have = 0;
    for (int i = 0; d && fi && o && i < fn; i++)
    {
        if (fneo(i))
            continue;
        bool there = false;
        FILINFO &f = *fi;
        if (f_opendir(d, fg[i].folder) == FR_OK)
        {
            while (!there && f_readdir(d, &f) == FR_OK && f.fname[0])
                there = f.fname[0] != '.' && f.fsize > 0;
            f_closedir(d);
        }
        if (there)
        {
            fflag[i] |= 1;
            have++;
            n += snprintf(o + n, 96, "%.90s\n", fg[i].folder);
        }
        if (!(i & 7))
        {
            char m[41];
            snprintf(m, sizeof(m), "%d / %d  (%d)   ", i, fn, have);
            screenText(-1, 15, m, FTXT, FBG);
            paceFrame(false);
            tuh_task();
        }
    }
    // the Neo Geo's, in one go: whatever is in its folder
    if (d && fi && o && f_opendir(d, "/roms/neogeo") == FR_OK)
    {
        while (f_readdir(d, fi) == FR_OK && fi->fname[0])
        {
            const bool dir = fi->fattrib & AM_DIR;
            const int g = fneoIs(fi->fname, dir);
            if (g < 0 || ffound[g])
                continue;
            char e[40];
            snprintf(e, sizeof(e), "%.*s", dir ? 39 : (int)(strrchr(fi->fname, '.') - fi->fname), fi->fname);
            fneoHas(g, e);
            n += snprintf(o + n, 96, "%s|%s\n", fg[g].folder, e);
        }
        f_closedir(d);
    }
    if (o)
        fwriteFile(FINDER_DIR "/have.txt", o, (uint32_t)n);
    Frens::f_free(o);
    Frens::f_free(fi);
    Frens::f_free(d);
}

static int fsame(const void *a, const void *b) { return strcmp(*(const char *const *)a, *(const char *const *)b); }

static void fnames(const char *s, const char **list, int *n, int most)
{
    for (int i = 0; i < *n; i++)
        if (!strcmp(list[i], s))
            return;
    if (*s && *n < most)
        list[(*n)++] = s;
}

static void fbox(int x, int y, int w, int h, uint16_t c)
{
    for (int j = y; j < y + h; j++)
    {
        uint16_t *d = fbLine(j) + x;
        for (int i = 0; i < w; i++)
            d[i] = c;
    }
}

static void fdrawPicture(bool load)
{
    const int x0 = 188, y0 = 24;
    if (!fviews)
    {
        fbox(x0, y0, 128, 96, rgb(6, 7, 20));
        return;
    }
    const int g = fview[fsel];
    if (load && fpic && fpicOf != g)
    {
        FIL *fil = (FIL *)Frens::f_malloc(sizeof(FIL));
        UINT br = 0;
        if (fil && f_open(fil, FINDER_DIR "/pics.bin", FA_READ) == FR_OK)
        {
            if (f_lseek(fil, (FSIZE_t)g * 128 * 96 * 2) != FR_OK || f_read(fil, fpic, 128 * 96 * 2, &br) != FR_OK)
                br = 0;
            f_close(fil);
        }
        Frens::f_free(fil);
        if (br != 128 * 96 * 2)
            memset(fpic, 0, 128 * 96 * 2);
        fpicOf = g;
    }
    if (fpicOf != g)
    {
        fbox(x0, y0, 128, 96, rgb(6, 7, 20));
        return;
    }
    for (int y = 0; y < 96; y++)
    {
        uint16_t *d = fbLine(y0 + y) + x0;
        const uint16_t *s = fpic + y * 128;
        for (int x = 0; x < 128; x++)
        {
            const uint16_t c = s[x];
#if GR_PICODVI
            d[x] = (uint16_t)((c >> 3 & 0xf00) | (c >> 2 & 0xf0) | (c >> 1 & 0xf));
#else
            d[x] = c;
#endif
        }
    }
}

static void fdrawInfo()
{
    char t[41];
    for (int r = 16; r < 27; r++)
        fcells(23, r, 17, "", FTXT, FBG);
    if (!fviews)
        return;
    const fgame_t &g = fg[fview[fsel]];
    // the title, in up to three lines of 16
    const char *s = g.title;
    for (int r = 16; r < 19 && *s; r++)
    {
        int n = (int)strlen(s);
        if (n > 16)
            for (n = 16; n > 0 && s[n] != ' '; n--)
                ;
        if (!n)
            n = 16;
        snprintf(t, sizeof(t), " %.*s", n, s);
        fcells(23, r, 17, t, FHI, FBG);
        s += n;
        while (*s == ' ')
            s++;
    }
    snprintf(t, sizeof(t), " %s", g.maker);
    fcells(23, 20, 17, t, FTXT, FBG);
    snprintf(t, sizeof(t), " %s", g.year);
    fcells(23, 21, 17, t, FTXT, FBG);
    const char *e = strchr(g.kind, '/'); // "es/en"
    if (e)
        snprintf(t, sizeof(t), " %.*s", flang ? 40 : (int)(e - g.kind), flang ? e + 1 : g.kind);
    else
        snprintf(t, sizeof(t), " %s", g.kind);
    fcells(23, 22, 17, t, FTXT, FBG);
    const uint8_t f = fflag[fview[fsel]];
    fcells(23, 24, 17, f & 2 ? L(" * Favorito", " * Favourite") : "", FHI, FBG);
    fcells(23, 25, 17, f & 1 ? "" : L(" Sin sus ROMs", " No ROMs of it"), rgb(255, 100, 90), FBG);
    if (g.number[0] == '!') // too large for the memory: read from the card as it plays
        fcells(23, 23, 17, L(" A tirones quiza", " It may stutter"), rgb(255, 160, 60), FBG);
}

static void fdrawList()
{
    if (fsel < ftop + 3)
        ftop = fsel - 3;
    if (fsel > ftop + FVIEW - 4)
        ftop = fsel - FVIEW + 4;
    if (ftop > fviews - FVIEW)
        ftop = fviews - FVIEW;
    if (ftop < 0)
        ftop = 0;
    for (int r = 0; r < FVIEW; r++)
    {
        const int i = ftop + r;
        if (i >= fviews)
        {
            fcells(0, 3 + r, FCOLS, "", FTXT, FBG);
            continue;
        }
        char t[41];
        const uint8_t f = fflag[fview[i]];
        snprintf(t, sizeof(t), "%c%s", f & 2 ? '*' : ' ', fg[fview[i]].title);
        fcells(0, 3 + r, FCOLS, t, i == fsel ? FWHITE : f & 1 ? FTXT : FDIM, i == fsel ? FBAR : FBG);
    }
    if (!fviews)
        screenText(2, 12, L("No hay ninguno", "None of them"), FHI, FBG);
    // the letters
    const char now = fviews ? fletter(fview[fsel]) : 0;
    for (int k = 0; k < 27; k++)
    {
        const char c[2] = {k ? (char)('A' + k - 1) : '#', 0};
        screenText(6 + k, 1, c, c[0] == now ? FWHITE : FDIM, c[0] == now ? FBAR : FBG);
    }
    char t[41];
    snprintf(t, sizeof(t), "%d/%d", fviews ? fsel + 1 : 0, fviews);
    char u[10];
    snprintf(u, sizeof(u), "%9s", t);
    screenText(31, 0, u, FDIM, FBG);
}

static void fdrawFrame()
{
    screenClear(FBG);
    screenText(0, 0, L("BUSCADOR ARCADE", "ARCADE FINDER"), FHI, FBG);
    if (fmessage)
        screenText(-1, 27, fmessage, rgb(255, 100, 90), FBG);
    screenText(0, 28, L("A jugar  B favorito  Izq/Der otra letra", "A play  B favourite  Left/Right letter"), FDIM, FBG);
    screenText(0, 29, L("SELECT filtros         SEL+START ajustes", "SELECT filters        SEL+START settings"), FDIM, FBG);
}

static void fdrawPanel()
{
    const char *shows[2][4] = {{"Los que tengo", "Todos", "Favoritos", "Recientes"}, {"On the card", "All", "Favourites", "Recent"}};
    fbox(24, 48, 272, 136, rgb(30, 34, 80));
    screenText(5, 7, L("QUE JUEGOS SE VEN", "WHICH GAMES TO SHOW"), FHI, rgb(30, 34, 80));
    const char *names[6] = {L("Mostrar", "Show"), L("Marca", "Maker"), L("Genero", "Kind"), L("Idioma", "Language"), L("Volver a mirar la tarjeta", "Look at the card again"), L("Salir al pico-bootLoader", "Leave to pico-bootLoader")};
    for (int r = 0; r < 6; r++)
    {
        char t[41], v[24] = "";
        if (r == 0) snprintf(v, sizeof(v), "%s", shows[flang][fshow]);
        if (r == 1) snprintf(v, sizeof(v), "%.20s", fmaker ? fmakers[fmaker - 1] : L("Todas", "All"));
        if (r == 2)
        {
            const char *k = fkind ? fkinds[fkind - 1] : L("Todos", "All"), *e = strchr(k, '/');
            if (e) snprintf(v, sizeof(v), "%.*s", flang ? 20 : (int)(e - k), flang ? e + 1 : k);
            else snprintf(v, sizeof(v), "%.20s", k);
        }
        if (r == 3) snprintf(v, sizeof(v), "%s", flang ? "English" : "Espanol");
        if (r < 4) snprintf(t, sizeof(t), "%-9s< %-19s>", names[r], v);
        else snprintf(t, sizeof(t), "%s", names[r]);
        const uint16_t bg = r == frow ? FBAR : rgb(30, 34, 80);
        fbox(32, 72 + r * 16 - 4, 256, 16, bg);
        screenText(4, 9 + r * 2, t, r == frow ? FWHITE : FTXT, bg);
    }
}

static void finderRedraw()
{
    fdrawFrame();
    fdrawList();
    fdrawPicture(true);
    fdrawInfo();
    if (fpanel)
        fdrawPanel();
}

static void finderBegin()
{
    menuCanvas();
    if (!Frens::isPsramEnabled())
        fmessage = "It needs 8 MB of PSRAM.";
    if (!fg && !fmessage)
    {
        char *t = freadFile(FINDER_DIR "/games.txt", nullptr);
        int lines = 0;
        for (char *p = t; p && *p; p++)
            lines += *p == '\n';
        fg = (fgame_t *)Frens::f_malloc((uint32_t)(lines + 2) * sizeof(fgame_t));
        fflag = (uint8_t *)Frens::f_malloc((uint32_t)lines + 2);
        fview = (int16_t *)Frens::f_malloc((uint32_t)(lines + 26) * 2);
        ffound = (const char **)Frens::f_malloc((uint32_t)(lines + 2) * sizeof(char *));
        fpic = (uint16_t *)Frens::f_malloc(128 * 96 * 2);
        if (!t || !fg || !fflag || !fview || !ffound)
        {
            fmessage = FINDER_DIR "/games.txt: ?";
            fn = 0;
        }
        else
        {
            memset(fflag, 0, (size_t)lines + 2);
            memset(ffound, 0, (size_t)(lines + 2) * sizeof(char *));
            for (char *p = t; *p;)
            {
                char *e = p + strcspn(p, "\r\n"), *q = p;
                const char **f = &fg[fn].title;
                const bool more = *e != 0;
                *e = 0;
                if (*p && *p != '#')
                {
                    for (int k = 0; k < 8; k++)
                    {
                        f[k] = q;
                        q += strcspn(q, "|");
                        if (*q)
                            *q++ = 0;
                    }
                    fnames(fg[fn].maker, fmakers, &fnmakers, 96);
                    fnames(fg[fn].kind, fkinds, &fnkinds, 24);
                    fn++;
                }
                p = more ? e + 1 : e;
            }
            qsort(fmakers, (size_t)fnmakers, sizeof *fmakers, fsame);
            qsort(fkinds, (size_t)fnkinds, sizeof *fkinds, fsame);
        }
    }
    if (fn)
    {
        fscan(false);
        fnrec = 0;
        fload();
    }
    fprev = ~0u;
    finderRedraw();
}

static void fstart()
{
    const int g = fview[fsel];
    // the recent ones, this one first
    int n = 0;
    int16_t r[24];
    r[n++] = (int16_t)g;
    for (int i = 0; i < fnrec && n < 24; i++)
        if (frec[i] != g)
            r[n++] = frec[i];
    memcpy(frec, r, sizeof r);
    fnrec = n;
    fsave();
    if (fg[g].last[0]) // a program that only remembers the game played last
    {
        char dir[64];
        snprintf(dir, sizeof(dir), "%s", fg[g].last);
        char *s = strrchr(dir, '/');
        if (s)
        {
            *s = 0;
            f_mkdir(GAMESAVEDIR);
            f_mkdir(dir);
        }
        const char *w = ffound[g] ? ffound[g] : fg[g].number + (fg[g].number[0] == '!');
        fwriteFile(fg[g].last, w, (uint32_t)strcspn(w, ","));
    }
    screenClear(SCR_BG);
    screenText(-1, 12, fg[g].title, FHI, SCR_BG);
    screenText(-1, 15, L("Cargando su programa...", "Loading its program..."), FTXT, SCR_BG);
    screenText(-1, 21, L("La pantalla se apaga unos segundos", "The screen goes dark for a few seconds"), FDIM, SCR_BG);
    char path[80];
    snprintf(path, sizeof(path), "%s/%s", EMU_DIR, fg[g].program);
    static char why[41];
    snprintf(why, sizeof(why), "%.40s", launchProgram(path, fg[g].folder, launchProgress));
    fmessage = why; // it could not be
    finderRedraw();
}

static void finderFrame(uint32_t p)
{
    const uint32_t dirs = MM_PAD_UP | MM_PAD_DOWN | MM_PAD_LEFT | MM_PAD_RIGHT;
    uint32_t hit = p & ~fprev;
    if ((p & dirs) && p == fprev)
    {
        fheld++;
        const int every = fheld > 90 ? 2 : 5;
        if (fheld > 20 && fheld % every == 0)
            hit |= p & dirs;
    }
    else
        fheld = 0;
    fprev = p;
    if (fpanel)
    {
        const int step = hit & MM_PAD_RIGHT ? 1 : hit & MM_PAD_LEFT ? -1 : 0;
        const bool go = hit & (MM_PAD_A | MM_PAD_START);
        if (hit & MM_PAD_UP) frow = (frow + 5) % 6;
        if (hit & MM_PAD_DOWN) frow = (frow + 1) % 6;
        if (step && frow == 0) fshow = (fshow + 4 + step) % 4;
        // only the makers and kinds that have something to show
        if (step && frow == 1)
            do
            {
                fmaker = (fmaker + fnmakers + 1 + step) % (fnmakers + 1);
                ffilter(fwas);
            } while (fmaker && !fviews);
        if (step && frow == 2)
            do
            {
                fkind = (fkind + fnkinds + 1 + step) % (fnkinds + 1);
                ffilter(fwas);
            } while (fkind && !fviews);
        if (step && frow == 3) flang ^= 1;
        if (go && frow == 5)
        {
            fsave();
            Frens::rebootToBootloader();
        }
        if (go || (hit & (MM_PAD_B | MM_PAD_SELECT)))
        {
            fpanel = false;
            if (go && frow == 4)
                fscan(true);
            ffilter(fwas);
            fsave();
            finderRedraw();
        }
        else if (hit)
            fdrawPanel();
        return;
    }
    if (hit & MM_PAD_SELECT)
    {
        fpanel = true;
        snprintf(fwas, sizeof(fwas), "%s", fviews ? fg[fview[fsel]].folder : "");
        fdrawPanel();
        return;
    }
    if (!fviews)
        return;
    const int was = fsel;
    if (hit & MM_PAD_UP) fsel--;
    if (hit & MM_PAD_DOWN) fsel++;
    if (hit & MM_PAD_L) fsel -= FVIEW - 2;
    if (hit & MM_PAD_R) fsel += FVIEW - 2;
    if (fsel < 0) fsel = was > 0 ? 0 : fviews - 1;
    if (fsel >= fviews) fsel = was < fviews - 1 ? fviews - 1 : 0;
    if (hit & MM_PAD_RIGHT)
    {
        const char c = fletter(fview[fsel]);
        while (fsel < fviews - 1 && fletter(fview[fsel]) == c)
            fsel++;
    }
    if (hit & MM_PAD_LEFT)
    {
        char c = fletter(fview[fsel]);
        if (fsel && fletter(fview[fsel - 1]) != c)
            c = fletter(fview[--fsel]);
        while (fsel && fletter(fview[fsel - 1]) == c)
            fsel--;
    }
    if (hit & MM_PAD_B)
    {
        fflag[fview[fsel]] ^= 2;
        fsave();
        fdrawList();
        fdrawInfo();
    }
    if (fsel != was)
    {
        if (fmessage)
        {
            fmessage = nullptr;
            fdrawFrame();
        }
        fdrawList();
        fdrawInfo();
        fdrawPicture(false);
        fpicDelay = 7;
    }
    else if (fpicDelay && !--fpicDelay)
        fdrawPicture(true);
    if (hit & (MM_PAD_A | MM_PAD_START))
        fstart();
}
#undef L
