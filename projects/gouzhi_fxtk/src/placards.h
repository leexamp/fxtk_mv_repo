/* placards.h — pre-baked high-res typographic placards (GPU-scaled via fx_draw_image, alpha-free solid bg) */
#pragma once
#include "fxtk_image.h"

#define STBTT_STATIC
#define STBTT_assert(x) ((void)0)
#include "vendor/stb/stb_truetype.h"

#define PLAC_H 200

typedef struct {
    const char *text;
    uint32_t fg, bg, sh;
    float sh_off;
} PlacDef;

/* bg/fg triples keep backgrounds matching stage_bg so placards blend seamlessly */
#define PB_INK      FX_RGB(10, 13, 18)
#define PB_PAPER    FX_RGB(234, 224, 204)
#define PB_RED_BG   FX_RGB(30, 12, 18)
#define PB_PAN      FX_RGB(16, 21, 29)
#define PB_ASH_BG   FX_RGB(12, 13, 15)

enum {
    GZ_PL_COVENANT = 0, GZ_PL_COVENANT_K, GZ_PL_VOW, GZ_PL_VOW_K, GZ_PL_CLOSER,
    GZ_PL_SHINE, GZ_PL_LETTER, GZ_PL_POEM, GZ_PL_TALE, GZ_PL_FOREVER,
    GZ_PL_PINKY, GZ_PL_WITHYOU, GZ_PL_N, GZ_PL_DUMMY
};
#define NUM_PLACARDS (GZ_PL_N)
static PlacDef s_pdef[NUM_PLACARDS];
static fx_image_t *s_pimg[NUM_PLACARDS];

static void plac_setup_defs(void) {
    uint32_t CR = C_CREAM, IN = C_INK_D, RD = C_ROSE, GD = C_GOLD;
    uint32_t PAP = C_PAPER, PLUM = C_PLUM, GOLD_P = C_GOLD_PAPER;
    for (int i = 0; i < NUM_PLACARDS; i++) s_pdef[i] = (PlacDef){ "", CR, PLUM, PLUM, 0 };
    s_pdef[GZ_PL_COVENANT]   = (PlacDef){ "金色的契约", IN, GOLD_P, C_PAPER_D, 0 };
    s_pdef[GZ_PL_COVENANT_K] = (PlacDef){ "金色的契约", C_GOLD_H, PLUM, C_GOLD_D, 10 };
    s_pdef[GZ_PL_VOW]        = (PlacDef){ "契约", CR, C_SEAL, C_SEAL, 0 };
    s_pdef[GZ_PL_VOW_K]      = (PlacDef){ "契约", IN, GOLD_P, GD, 10 };
    s_pdef[GZ_PL_CLOSER]     = (PlacDef){ "再靠近一点点", CR, C_WARM, C_ROSE_D, 10 };
    s_pdef[GZ_PL_SHINE]      = (PlacDef){ "再闪亮一点点", C_GOLD_H, PLUM, C_GOLD_D, 10 };
    s_pdef[GZ_PL_LETTER]     = (PlacDef){ "信", RD, PAP, PAP, 0 };
    s_pdef[GZ_PL_POEM]       = (PlacDef){ "诗", IN, PAP, PAP, 0 };
    s_pdef[GZ_PL_TALE]       = (PlacDef){ "童话", RD, PAP, PAP, 0 };
    s_pdef[GZ_PL_FOREVER]    = (PlacDef){ "一直牵着手", IN, GOLD_P, C_PAPER_D, 0 };
    s_pdef[GZ_PL_PINKY]      = (PlacDef){ "勾指起誓", CR, PLUM, C_ROSE_D, 10 };
    s_pdef[GZ_PL_WITHYOU]    = (PlacDef){ "不管要走多远", IN, GOLD_P, C_PAPER_D, 0 };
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

static int plac_init_one(int id, stbtt_fontinfo *fi, float scale, int ascent, int descent) {
    const PlacDef *d = &s_pdef[id];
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
    if (H < PLAC_H) H = PLAC_H;
    if (maxy + 24 > H) H = maxy + 24;
    fx_image_t *im = fx_image_create(W, H);
    if (!im) return 0;
    uint32_t bgc = d->bg, fgc = d->fg, shc = d->sh;
    for (int i = 0; i < W * H; i++) im->px[i] = bgc;
    int baseline = (int)(ascent * scale) + 12;
    for (int g = 0; g < nc; g++) {
        int gx = gs[g].px + gs[g].gx, gy = baseline + gs[g].gy;
        int sox = (int)d->sh_off, soy = (int)d->sh_off;
        for (int y = 0; y < gs[g].gh; y++) for (int x = 0; x < gs[g].gw; x++) {
            unsigned a = gs[g].bmp[y * gs[g].gw + x];
            if (!a) continue;
            float k = a / 255.0f;
            int sx = gx + x + sox, sy = gy + y + soy;
            if ((sox || soy) && sx >= 0 && sx < W && sy >= 0 && sy < H) {
                uint32_t *q = &im->px[sy * W + sx];
                if (*q == bgc) {
                    int rr = (int)(((bgc >> 16) & 255) * (1 - k) + ((shc >> 16) & 255) * k);
                    int gg = (int)(((bgc >> 8) & 255) * (1 - k) + ((shc >> 8) & 255) * k);
                    int bb = (int)((bgc & 255) * (1 - k) + (shc & 255) * k);
                    *q = FX_RGB(rr, gg, bb);
                }
            }
            int fx0 = gx + x, fy0 = gy + y;
            if (fx0 >= 0 && fx0 < W && fy0 >= 0 && fy0 < H) {
                uint32_t *q = &im->px[fy0 * W + fx0];
                int pr = (*q >> 16) & 255, pg = (*q >> 8) & 255, pb = *q & 255;
                *q = FX_RGB((int)(pr * (1 - k) + ((fgc >> 16) & 255) * k), (int)(pg * (1 - k) + ((fgc >> 8) & 255) * k), (int)(pb * (1 - k) + (fgc & 255) * k));
            }
        }
        stbtt_FreeBitmap(gs[g].bmp, NULL);
    }
    int y_top = H, y_bot = 0;
    for (int g = 0; g < nc; g++) {
        int r = baseline + gs[g].gy - (int)(d->sh_off > 0 ? d->sh_off : 0) - 8;
        int b2 = baseline + gs[g].gy + gs[g].gh + (int)(d->sh_off > 0 ? d->sh_off : 0) + 8;
        if (r < y_top) y_top = r;
        if (b2 > y_bot) y_bot = b2;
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
    plac_setup_defs();
    const char *path = getenv("FXTK_FONT");
    if (!path || !path[0]) path = "/usr/share/fonts/opentype/noto/NotoSerifCJK-Bold.ttc";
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
    float scale = stbtt_ScaleForMappingEmToPixels(&fi, 200.0f);
    int ascent, descent, lg;
    stbtt_GetFontVMetrics(&fi, &ascent, &descent, &lg);
    for (int i = 0; i < NUM_PLACARDS; i++) plac_init_one(i, &fi, scale, ascent, descent);
    fprintf(stderr, "[plac] baked %d typographic placards\n", NUM_PLACARDS);
}

/* Draw placard centred at (cx, cy) virtual coords with desired on-screen height target_h virtual px */
static void placard_draw(int id, float cx, float cy, float target_h, int align, float reveal_frac) {
    if (id < 0 || id >= NUM_PLACARDS || !s_pimg[id]) return;
    fx_image_t *im = s_pimg[id];
    float scale = target_h / (float)im->h;
    float dw = im->w * scale, dh = target_h;
    if (dw > 1680.0f) { scale = 1680.0f / (float)im->w; dw = 1680.0f; dh = im->h * scale; }
    float x = cx, y = cy - dh * 0.5f;
    if (align == 1) x -= dw * 0.5f;
    else if (align == 2) x -= dw;
    if (reveal_frac <= 0.0f) return;
    push_clip_v(x, y - 4, x + dw * clamp01(reveal_frac), y + dh + 4);
    fx_draw_image(im, (int)lroundf(x * s_kx), (int)lroundf(y * s_ky), (int)lroundf(dw * s_kx), (int)lroundf(dh * s_ky));
    pop_clip_px();
}

static float placard_aspect(int id) {
    if (id < 0 || id >= NUM_PLACARDS || !s_pimg[id]) return 4.0f;
    return (float)s_pimg[id]->w / (float)s_pimg[id]->h;
}
