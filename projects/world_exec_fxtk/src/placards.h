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
    PC_CMD_OR = 0, PC_CMD_CR, PC_CMD_GREY,
    PC_DIM_CR, PC_DIM_OR, PC_CIRC_OR, PC_CIRC_CR, PC_TAN_CR, PC_LIMIT_OR,
    PC_STIM_CR, PC_STIM_OR, PC_SATIS_INK, PC_SATIS_CR, PC_NUT_CR, PC_ANT_CR,
    PC_EXIST_INK, PC_EXIST_CR, PC_VIB_CR, PC_EXEC_RED, PC_EXEC_CR, PC_EXEC_REDBG,
    PC_EIN_K, PC_DOS_K, PC_TROIS_K, PC_NE_K, PC_FEM_K, PC_LIU_K,
    PC_EIN_C, PC_DOS_C, PC_TROIS_C, PC_NE_C, PC_FEM_C, PC_LIU_C,
    PC_LOVE_RED, PC_LOVE_CR, PC_LOVE_OR, PC_LOVE_INK, PC_ILLEGAL, PC_ARG_CR,
    PC_S_OR, PC_M_CR, PC_F_K, PC_M_K, PC_F_ON_O, PC_F_ON_K, PC_M_ON_O, PC_M_ON_K, PC_CMD_DIM, PC_GOD_K, PC_GOD_CR, PC_COMPLETE,
    PC_ISOL, PC_FRAG_GREY, PC_N, PC_DUMMY
};
#define NUM_PLACARDS (PC_N)

static PlacDef s_pdef[NUM_PLACARDS];
static fx_image_t *s_pimg[NUM_PLACARDS];

static void plac_setup_defs(void) {
    uint32_t CR = C_CREAM, OR = C_ORANGE, RD = C_RED, IN = C_INK, GR = C_GREY_L;
    for (int i = 0; i < NUM_PLACARDS; i++) s_pdef[i] = (PlacDef){ "", CR, PB_INK, PB_INK, 0.0f };
    s_pdef[PC_CMD_OR]   = (PlacDef){ "world.execute(me);", OR, PB_INK, PB_INK, 0 };
    s_pdef[PC_CMD_CR]   = (PlacDef){ "world.execute(me);", CR, PB_INK, PB_INK, 0 };
    s_pdef[PC_CMD_GREY] = (PlacDef){ "world.execute(me);", GR, PB_INK, PB_INK, 0 };
    s_pdef[PC_DIM_CR]   = (PlacDef){ "DIMENSION", CR, PB_INK, C_ORANGE_D, 12 };
    s_pdef[PC_DIM_OR]   = (PlacDef){ "DIMENSION", OR, PB_INK, PB_INK, 0 };
    s_pdef[PC_CIRC_OR]  = (PlacDef){ "CIRCUMFERENCE", OR, PB_INK, PB_INK, 0 };
    s_pdef[PC_CIRC_CR]  = (PlacDef){ "CIRCUMFERENCE", CR, PB_INK, C_ORANGE_D, 12 };
    s_pdef[PC_TAN_CR]   = (PlacDef){ "TANGENTS", CR, PB_INK, C_ORANGE_D, 12 };
    s_pdef[PC_LIMIT_OR] = (PlacDef){ "LIMITATIONS", OR, PB_INK, C_ORANGE_DD, 10 };
    s_pdef[PC_STIM_CR]  = (PlacDef){ "STIMULATIONS", CR, PB_INK, C_ORANGE_D, 12 };
    s_pdef[PC_STIM_OR]  = (PlacDef){ "STIMULATIONS", OR, PB_INK, PB_INK, 0 };
    s_pdef[PC_SATIS_INK]= (PlacDef){ "SATISFACTION", IN, PB_PAPER, C_PAPER_D, 0 };
    s_pdef[PC_SATIS_CR] = (PlacDef){ "SATISFACTION", CR, PB_INK, C_ORANGE_D, 10 };
    s_pdef[PC_NUT_CR]   = (PlacDef){ "NUTRIENTS", CR, PB_INK, C_ORANGE_D, 10 };
    s_pdef[PC_ANT_CR]   = (PlacDef){ "ANTIOXIDANTS", CR, PB_INK, C_ORANGE_D, 10 };
    s_pdef[PC_EXIST_INK]= (PlacDef){ "EXISTENCE", IN, PB_PAPER, C_ORANGE, 12 };
    s_pdef[PC_EXIST_CR] = (PlacDef){ "EXISTENCE", CR, PB_INK, C_ORANGE_D, 12 };
    s_pdef[PC_VIB_CR]   = (PlacDef){ "VIBRATIONS", CR, PB_INK, C_ORANGE_D, 12 };
    s_pdef[PC_EXEC_RED] = (PlacDef){ "EXECUTION", RD, PB_INK, PB_INK, 0 };
    s_pdef[PC_EXEC_CR]  = (PlacDef){ "EXECUTION", CR, PB_INK, C_RED_D, 14 };
    s_pdef[PC_EXEC_REDBG]=(PlacDef){ "EXECUTION", RD, PB_RED_BG, PB_RED_BG, 0 };
    s_pdef[PC_EIN_K]    = (PlacDef){ "EIN", IN, PB_PAPER, C_RED, 14 };
    s_pdef[PC_DOS_K]    = (PlacDef){ "DOS", IN, PB_PAPER, C_RED, 14 };
    s_pdef[PC_TROIS_K]  = (PlacDef){ "TROIS", IN, PB_PAPER, C_RED, 14 };
    s_pdef[PC_NE_K]     = (PlacDef){ "NE", IN, PB_PAPER, C_RED, 14 };
    s_pdef[PC_FEM_K]    = (PlacDef){ "FEM", IN, PB_PAPER, C_RED, 14 };
    s_pdef[PC_LIU_K]    = (PlacDef){ "LIU", IN, PB_PAPER, C_RED, 14 };
    s_pdef[PC_EIN_C]    = (PlacDef){ "EIN", CR, PB_RED_BG, C_RED, 14 };
    s_pdef[PC_DOS_C]    = (PlacDef){ "DOS", CR, PB_RED_BG, C_RED, 14 };
    s_pdef[PC_TROIS_C]  = (PlacDef){ "TROIS", CR, PB_RED_BG, C_RED, 14 };
    s_pdef[PC_NE_C]     = (PlacDef){ "NE", CR, PB_RED_BG, C_RED, 14 };
    s_pdef[PC_FEM_C]    = (PlacDef){ "FEM", CR, PB_RED_BG, C_RED, 14 };
    s_pdef[PC_LIU_C]    = (PlacDef){ "LIU", CR, PB_RED_BG, C_RED, 14 };
    s_pdef[PC_LOVE_RED] = (PlacDef){ "LO-O-OVE", RD, PB_PAPER, C_PAPER_D, 0 };
    s_pdef[PC_LOVE_CR]  = (PlacDef){ "LO-O-OVE", CR, PB_INK, C_RED_D, 14 };
    s_pdef[PC_LOVE_OR]  = (PlacDef){ "LO-O-OVE", OR, PB_PAPER, C_PAPER_D, 0 };
    s_pdef[PC_LOVE_INK] = (PlacDef){ "LO-O-OVE", IN, PB_PAPER, C_RED, 14 };
    s_pdef[PC_ILLEGAL]  = (PlacDef){ "ILLEGAL", RD, PB_INK, PB_INK, 0 };
    s_pdef[PC_ARG_CR]   = (PlacDef){ "ARGUMENTS", CR, PB_INK, C_RED_D, 12 };
    s_pdef[PC_S_OR]     = (PlacDef){ "S", IN, C_ORANGE, PB_INK, 0 };
    s_pdef[PC_M_CR]     = (PlacDef){ "M", CR, PB_INK, C_ORANGE_D, 12 };
    s_pdef[PC_F_K]      = (PlacDef){ "F", IN, PB_PAPER, C_PAPER_D, 0 };
    s_pdef[PC_M_K]      = (PlacDef){ "M", IN, PB_PAPER, C_PAPER_D, 0 };
    s_pdef[PC_F_ON_O]   = (PlacDef){ "F", IN, OR, PB_INK, 0 };
    s_pdef[PC_F_ON_K]   = (PlacDef){ "F", CR, C_INK2, C_INK2, 0 };
    s_pdef[PC_M_ON_O]   = (PlacDef){ "M", IN, OR, PB_INK, 0 };
    s_pdef[PC_M_ON_K]   = (PlacDef){ "M", CR, C_INK2, C_INK2, 0 };
    s_pdef[PC_CMD_DIM]  = (PlacDef){ "world.execute(me);", C_GREY_D, PB_INK, PB_INK, 0 };
    s_pdef[PC_GOD_K]    = (PlacDef){ "EXISTENCE", IN, PB_PAPER, C_ORANGE, 12 };
    s_pdef[PC_GOD_CR]   = (PlacDef){ "EXISTENCE", CR, PB_INK, C_ORANGE_D, 12 };
    s_pdef[PC_COMPLETE] = (PlacDef){ "COMPLETE", CR, PB_INK, C_ORANGE_D, 10 };
    s_pdef[PC_ISOL]     = (PlacDef){ "ISOLATION", GR, PB_ASH_BG, PB_ASH_BG, 0 };
    s_pdef[PC_FRAG_GREY]= (PlacDef){ "FRAGMENTS", C_GREY, PB_ASH_BG, PB_ASH_BG, 0 };
}

static unsigned char *plac_font_data = NULL;
static size_t plac_font_sz = 0;

static int plac_init_one(int id, stbtt_fontinfo *fi, float scale, int ascent, int descent) {
    const PlacDef *d = &s_pdef[id];
    if (!d->text[0]) return 0;
    int n = (int)strlen(d->text);
    int pen_x = 24;
    int minx = 99999, maxx = 0, maxy = 0, top_y = 0;
    /* Measure via first pass glyph bitmaps */
    typedef struct { int code, adv, lsb, gx, gy, gw, gh, px; unsigned char *bmp; } GInfo;
    GInfo gs[128];
    int ng = 0;
    for (int i = 0; i < n && i < 120; i++) {
        int code = (unsigned char)d->text[i];
        int adv = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(fi, code, &adv, &lsb);
        int gw = 0, gh = 0, gx = 0, gy = 0;
        unsigned char *bmp = stbtt_GetCodepointBitmap(fi, scale, scale, code, &gw, &gh, &gx, &gy);
        gs[ng].code = code; gs[ng].adv = (int)(adv * scale + 0.5f); gs[ng].lsb = (int)(lsb * scale);
        gs[ng].gx = gx; gs[ng].gy = gy; gs[ng].gw = gw; gs[ng].gh = gh; gs[ng].px = pen_x; gs[ng].bmp = bmp;
        int right = pen_x + gx + gw;
        if (right > maxx) maxx = right;
        int bottom = (int)(ascent * scale) + gy + gh;
        if (bottom > maxy) maxy = bottom;
        ng++;
        pen_x += (int)(adv * scale + 0.5f);
        if (i + 1 < n) {
            int kern = stbtt_GetCodepointKernAdvance(fi, code, (unsigned char)d->text[i + 1]);
            pen_x += (int)(kern * scale + 0.5f);
        }
    }
    (void)descent; (void)top_y; (void)minx;
    int W = maxx + 40;
    int H = (int)(ascent * scale + (-descent < 0 ? -descent : 0) * scale) + 48;
    if (H < PLAC_H) H = PLAC_H;
    if (maxy + 24 > H) H = maxy + 24;
    fx_image_t *im = fx_image_create(W, H);
    if (!im) return 0;
    uint32_t bgc = d->bg, fgc = d->fg, shc = d->sh;
    for (int i = 0; i < W * H; i++) im->px[i] = bgc;
    int baseline = (int)(ascent * scale) + 12;
    for (int g = 0; g < ng; g++) {
        int gx = gs[g].px + gs[g].gx, gy = baseline + gs[g].gy;
        int sox = (int)d->sh_off, soy = (int)d->sh_off;
        for (int y = 0; y < gs[g].gh; y++) {
            for (int x = 0; x < gs[g].gw; x++) {
                unsigned a = gs[g].bmp[y * gs[g].gw + x];
                if (!a) continue;
                float k = a / 255.0f;
                /* shadow pixel (opaque solid sh_col, anti-aliased against bg) */
                int sx = gx + x + sox, sy = gy + y + soy;
                if (sox || soy) {
                    if (sx >= 0 && sx < W && sy >= 0 && sy < H) {
                        uint32_t *p = &im->px[sy * W + sx];
                        if (*p == bgc || d->sh_off == 0) {
                            int rr = (int)(((bgc >> 16) & 255) * (1 - k) + ((shc >> 16) & 255) * k);
                            int gg = (int)(((bgc >> 8) & 255) * (1 - k) + ((shc >> 8) & 255) * k);
                            int bb = (int)((bgc & 255) * (1 - k) + (shc & 255) * k);
                            im->px[sy * W + sx] = FX_RGB(rr, gg, bb);
                        }
                    }
                }
                /* fg glyph */
                int fx0 = gx + x, fy0 = gy + y;
                if (fx0 >= 0 && fx0 < W && fy0 >= 0 && fy0 < H) {
                    uint32_t *p = &im->px[fy0 * W + fx0];
                    /* blend against current (in case shadow underneath) */
                    int pr = (*p >> 16) & 255, pg = (*p >> 8) & 255, pb = *p & 255;
                    int rr = (int)(pr * (1 - k) + ((fgc >> 16) & 255) * k);
                    int gg = (int)(pg * (1 - k) + ((fgc >> 8) & 255) * k);
                    int bb = (int)(pb * (1 - k) + (fgc & 255) * k);
                    *p = FX_RGB(rr, gg, bb);
                }
            }
        }
        stbtt_FreeBitmap(gs[g].bmp, NULL);
    }
    /* Find ink bounds (pixels that differ from bg OR are part of fg/shadow marks) */
    int y_top = H, y_bot = 0;
    for (int g = 0; g < ng; g++) {
        int gy0 = baseline + gs[g].gy + gs[g].gh;
        int gy1 = baseline + gs[g].gy;
        int r = (int)gy1 - (int)(d->sh_off > 0 ? d->sh_off : 0) - 6;
        int b2 = (int)gy0 + (int)(d->sh_off > 0 ? d->sh_off : 0) + 6;
        if (r < y_top) y_top = r;
        if (b2 > y_bot) y_bot = b2;
    }
    if (y_top < 0) y_top = 0;
    if (y_bot > H) y_bot = H;
    int newH = y_bot - y_top;
    if (newH < 20 || s_pimg == NULL) {
        /* fallback keep */
    }
    fx_image_t *crop = fx_image_create(W, newH > 8 ? newH : H);
    if (crop) {
        int srcY0 = (newH > 8) ? y_top : 0;
        for (int y = 0; y < crop->h; y++) {
            for (int x = 0; x < W; x++) crop->px[y * W + x] = im->px[(srcY0 + y) * W + x];
        }
        fx_image_free(im);
        s_pimg[id] = crop;
    } else {
        s_pimg[id] = im;
    }
    return 1;
}

static void placards_init(void) {
    plac_setup_defs();
    const char *path = getenv("FXTK_FONT");
    if (!path || !path[0]) path = "/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc";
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
    if (dw > 1860.0f) { float k2 = 1860.0f / dw; dw *= k2; dh *= k2; }
    if (x < 14.0f) x = 14.0f;
    if (x + dw > 1906.0f) x = 1906.0f - dw;
    if (y < 12.0f) y = 12.0f;
    if (y + dh > 1068.0f) y = 1068.0f - dh;
    push_clip_v(x, y - 4, x + dw * clamp01(reveal_frac), y + dh + 4);
    fx_draw_image(im, (int)lroundf(x * s_kx), (int)lroundf(y * s_ky), (int)lroundf(dw * s_kx), (int)lroundf(dh * s_ky));
    pop_clip_px();
}

static float placard_aspect(int id) {
    if (id < 0 || id >= NUM_PLACARDS || !s_pimg[id]) return 4.0f;
    return (float)s_pimg[id]->w / (float)s_pimg[id]->h;
}
