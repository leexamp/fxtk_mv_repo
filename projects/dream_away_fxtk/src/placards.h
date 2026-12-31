/* placards.h — Dream Away baked high-res typographic placards (solid indigo bg, GPU-scaled) */
#pragma once
#include "fxtk_image.h"

#define STBTT_STATIC
#define STBTT_assert(x) ((void)0)
#include "vendor/stb/stb_truetype.h"

typedef struct { const char *text; uint32_t fg; } PlacDef;

enum {
    PL_TITLE = 0, PL_AWAY, PL_PRISM, PL_PRISMATIC, PL_DISP, PL_SPEC, PL_IRID, PL_REFR, PL_INTER, PL_SUPER,
    PL_PHASE, PL_LUMEN, PL_HALO, PL_CHROMA,
    PL_C_DISP, PL_C_SUPER, PL_C_IRID, PL_C_REFR, PL_C_POLAR, PL_C_INTER, PL_C_DIFF,
    PL_C_END, PL_C_RAINBOW, PL_C_NEVER, PL_C_DREAM, PL_C_SHINE,
    PL_N
};
static fx_image_t *s_pimg[PL_N];

static void plac_setup_defs(PlacDef *d) {
    for (int i = 0; i < PL_N; i++) d[i].text = "";
    d[PL_TITLE].text = "Dream Away";      d[PL_TITLE].fg = C_TEXT;
    d[PL_AWAY].text = "AWAY";            d[PL_AWAY].fg = C_CYAN_HI;
    d[PL_PRISM].text = "PRISM";          d[PL_PRISM].fg = C_TEXT;
    d[PL_PRISMATIC].text = "PRISMATIC";  d[PL_PRISMATIC].fg = C_TEXT;
    d[PL_DISP].text = "DISPERSION";      d[PL_DISP].fg = C_TEXT;
    d[PL_SPEC].text = "SPECTRUM";        d[PL_SPEC].fg = C_TEXT;
    d[PL_IRID].text = "IRIDESCENCE";     d[PL_IRID].fg = C_TEXT;
    d[PL_REFR].text = "REFRACTION";      d[PL_REFR].fg = C_TEXT;
    d[PL_INTER].text = "INTERFERENCE";   d[PL_INTER].fg = C_TEXT;
    d[PL_SUPER].text = "SUPERPOSITION";  d[PL_SUPER].fg = C_TEXT;
    d[PL_PHASE].text = "PHASE";          d[PL_PHASE].fg = C_CYAN_HI;
    d[PL_LUMEN].text = "LUMEN";          d[PL_LUMEN].fg = C_CYAN_HI;
    d[PL_HALO].text = "HALO";            d[PL_HALO].fg = C_PINK_HI;
    d[PL_CHROMA].text = "CHROMA";        d[PL_CHROMA].fg = C_GOLD_HI;
    d[PL_C_DISP].text = "色散";           d[PL_C_DISP].fg = C_CYAN;
    d[PL_C_SUPER].text = "叠加";          d[PL_C_SUPER].fg = C_CYAN;
    d[PL_C_IRID].text = "虹彩";           d[PL_C_IRID].fg = C_PINK;
    d[PL_C_REFR].text = "折射";           d[PL_C_REFR].fg = C_CYAN;
    d[PL_C_POLAR].text = "偏振";          d[PL_C_POLAR].fg = C_GOLD;
    d[PL_C_INTER].text = "干涉";          d[PL_C_INTER].fg = C_CYAN;
    d[PL_C_DIFF].text = "衍射";           d[PL_C_DIFF].fg = C_VIOLET;
    d[PL_C_END].text = "色散尽头";        d[PL_C_END].fg = C_PINK_HI;
    d[PL_C_RAINBOW].text = "虹之彼岸";     d[PL_C_RAINBOW].fg = C_CYAN_HI;
    d[PL_C_NEVER].text = "永不褪色";       d[PL_C_NEVER].fg = C_GOLD_HI;
    d[PL_C_DREAM].text = "白虹之梦";       d[PL_C_DREAM].fg = C_PINK;
    d[PL_C_SHINE].text = "向着光";         d[PL_C_SHINE].fg = C_GOLD;
}

static int u8_cp(const char *s, int *adv) {
    unsigned char c = (unsigned char)s[0];
    if (c < 0x80) { *adv = 1; return c; }
    if ((c & 0xE0) == 0xC0) { *adv = 2; return ((c & 0x1F) << 6) | (s[1] & 0x3F); }
    if ((c & 0xF0) == 0xE0) { *adv = 3; return ((c & 0x0F) << 12) | ((s[1] & 0x3F) << 6) | (s[2] & 0x3F); }
    *adv = 4; return ((c & 7) << 18) | ((s[1] & 0x3F) << 12) | ((s[2] & 0x3F) << 6) | (s[3] & 0x3F);
}
static unsigned char *plac_font_data = NULL;
static size_t plac_font_sz = 0;

static const char *find_cjk_font(void) {
    const char *env = getenv("FXTK_FONT");
    const char *cands[8];
    int n = 0;
    if (env && env[0]) cands[n++] = env;
    cands[n++] = "/usr/share/fonts/opentype/noto/NotoSerifCJK-Bold.ttc";
    cands[n++] = "/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc";
    cands[n++] = "C:/Windows/Fonts/msyhbd.ttc";
    cands[n++] = "C:/Windows/Fonts/msyh.ttc";
    cands[n++] = "C:/Windows/Fonts/simhei.ttf";
    cands[n++] = "/usr/share/fonts/truetype/wqy/wqy-microhei.ttc";
    for (int i = 0; i < n; i++) {
        if (!cands[i]) continue;
        FILE *fp = fopen(cands[i], "rb");
        if (fp) { fclose(fp); return cands[i]; }
    }
    return cands[n - 1];
}

static int plac_init_one(int id, stbtt_fontinfo *fi, float scale, int ascent, int descent) {
    static PlacDef defs[PL_N];
    plac_setup_defs(defs);
    const PlacDef *d = &defs[id];
    if (!d->text[0]) return 0;
    int cps[64], nc = 0, p = 0;
    while (d->text[p] && nc < 60) { int adv = 1; int cp = u8_cp(d->text + p, &adv); cps[nc++] = cp; p += adv; }
    typedef struct { int adv, gx, gy, gw, gh, px; unsigned char *bmp; } GInfo;
    GInfo gs[64];
    int pen_x = 24, maxx = 0, maxy = 0;
    for (int i = 0; i < nc; i++) {
        int adv = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(fi, cps[i], &adv, &lsb);
        int gw = 0, gh = 0, gx = 0, gy = 0;
        unsigned char *bmp = stbtt_GetCodepointBitmap(fi, scale, scale, cps[i], &gw, &gh, &gx, &gy);
        gs[i].adv = (int)(adv * scale + 0.5f); gs[i].gx = gx; gs[i].gy = gy; gs[i].gw = gw; gs[i].gh = gh; gs[i].px = pen_x; gs[i].bmp = bmp;
        if (pen_x + gx + gw > maxx) maxx = pen_x + gx + gw;
        int bottom = (int)(ascent * scale) + gy + gh;
        if (bottom > maxy) maxy = bottom;
        pen_x += gs[i].adv;
        if (i + 1 < nc) pen_x += (int)(stbtt_GetCodepointKernAdvance(fi, cps[i], cps[i + 1]) * scale + 0.5f);
    }
    (void)descent;
    int W = maxx + 40;
    int H = (int)(ascent * scale + (-descent < 0 ? -descent : 0) * scale) + 48;
    if (maxy + 24 > H) H = maxy + 24;
    uint32_t bgc = C_NIGHT;
    fx_image_t *im = fx_image_create(W, H);
    if (!im) return 0;
    for (int i = 0; i < W * H; i++) im->px[i] = bgc;
    int baseline = (int)(ascent * scale) + 12;
    for (int g = 0; g < nc; g++) {
        int gx = gs[g].px + gs[g].gx, gy = baseline + gs[g].gy;
        for (int y = 0; y < gs[g].gh; y++) for (int x = 0; x < gs[g].gw; x++) {
            unsigned a = gs[g].bmp[y * gs[g].gw + x];
            if (!a) continue;
            float k = a / 255.0f;
            int fx0 = gx + x, fy0 = gy + y;
            if (fx0 >= 0 && fx0 < W && fy0 >= 0 && fy0 < H) {
                uint32_t *q = &im->px[fy0 * W + fx0];
                int pr = (*q >> 16) & 255, pg = (*q >> 8) & 255, pb = *q & 255;
                *q = FX_RGB((int)(pr * (1 - k) + ((d->fg >> 16) & 255) * k), (int)(pg * (1 - k) + ((d->fg >> 8) & 255) * k), (int)(pb * (1 - k) + (d->fg & 255) * k));
            }
        }
        stbtt_FreeBitmap(gs[g].bmp, NULL);
    }
    int y_top = H, y_bot = 0;
    for (int g = 0; g < nc; g++) {
        int r = baseline + gs[g].gy - 8, b2 = baseline + gs[g].gy + gs[g].gh + 8;
        if (r < y_top) y_top = r; if (b2 > y_bot) y_bot = b2;
    }
    if (y_top < 0) y_top = 0; if (y_bot > H) y_bot = H;
    int nh = y_bot - y_top;
    fx_image_t *crop = (nh > 8) ? fx_image_create(W, nh) : NULL;
    if (crop) {
        for (int y = 0; y < nh; y++) for (int x = 0; x < W; x++) crop->px[y * W + x] = im->px[(y_top + y) * W + x];
        fx_image_free(im); s_pimg[id] = crop;
    } else s_pimg[id] = im;
    return 1;
}

static void placards_init(void) {
    const char *path = find_cjk_font();
    FILE *fp = fopen(path, "rb");
    if (!fp) { fprintf(stderr, "[plac] cannot open font %s\n", path); return; }
    fseek(fp, 0, SEEK_END); long sz = ftell(fp); fseek(fp, 0, SEEK_SET);
    plac_font_data = (unsigned char *)malloc(sz);
    plac_font_sz = (size_t)sz;
    if (fread(plac_font_data, 1, sz, fp) != (size_t)sz) { fclose(fp); return; }
    fclose(fp);
    stbtt_fontinfo fi;
    int off = stbtt_GetFontOffsetForIndex(plac_font_data, 0);
    if (off < 0 || !stbtt_InitFont(&fi, plac_font_data, off)) { fprintf(stderr, "[plac] stb init failed\n"); return; }
    float scale = stbtt_ScaleForMappingEmToPixels(&fi, 180.0f);
    int ascent, descent, lg;
    stbtt_GetFontVMetrics(&fi, &ascent, &descent, &lg);
    for (int i = 0; i < PL_N; i++) plac_init_one(i, &fi, scale, ascent, descent);
    fprintf(stderr, "[plac] baked %d placards\n", PL_N);
}

static void placard_draw(int id, float cx, float cy, float target_h, int align, float reveal_frac) {
    if (id < 0 || id >= PL_N || !s_pimg[id] || reveal_frac <= 0.0f) return;
    fx_image_t *im = s_pimg[id];
    float scale = target_h / (float)im->h;
    float dw = im->w * scale, dh = target_h;
    if (dw > 1640.0f) { scale = 1640.0f / (float)im->w; dw = 1640.0f; dh = im->h * scale; }
    float x = cx, y = cy - dh * 0.5f;
    if (align == 1) x -= dw * 0.5f; else if (align == 2) x -= dw;
    push_clip_v(x, y - 4, x + dw * clamp01(reveal_frac), y + dh + 4);
    fx_draw_image(im, (int)lroundf(x * s_kx), (int)lroundf(y * s_ky), (int)lroundf(dw * s_kx), (int)lroundf(dh * s_ky));
    pop_clip_px();
}

static void placard_draw_box(int id, float cx, float cy, float target_h, float max_w, float reveal_frac) {
    if (id < 0 || id >= PL_N || !s_pimg[id] || reveal_frac <= 0.0f) return;
    fx_image_t *im = s_pimg[id];
    float scale = target_h / (float)im->h;
    float dw = im->w * scale, dh = target_h;
    if (dw > max_w) { scale = max_w / (float)im->w; dw = max_w; dh = im->h * scale; }
    float x = cx - dw * 0.5f, y = cy - dh * 0.5f;
    push_clip_v(x, y - 4, x + dw * clamp01(reveal_frac), y + dh + 4);
    fx_draw_image(im, (int)lroundf(x * s_kx), (int)lroundf(y * s_ky), (int)lroundf(dw * s_kx), (int)lroundf(dh * s_ky));
    pop_clip_px();
}
