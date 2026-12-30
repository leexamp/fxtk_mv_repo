/* engine_draw.h — shared drawing engine for fxtk Miku MV (included once per binary) */
#pragma once
#include "fxtk.h"
#include "fxtk_desktop.h"
#include "fxtk_image.h"
#include "fxtk_backends.h"
#include "story_defs.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define SONG_END 290.0f
#define E_STOP1_T 106.429f
#define FIRST_TEAL_T 23.394f
#define DEAD_T 286.0f

typedef struct {
    int32_t motif, pal, line_idx, sub, variant, hero;
    float t0, t1, tdur;
    float fx0, fy0, fx1, fy1, z0, z1;
} Shot;
typedef char _shot_size_check_e[(sizeof(Shot) == 60) ? 1 : -1];

typedef struct {
    int32_t n_lyr, n_notes, n_mou, n_say, n_shots, n_env, n_cues, env_hz;
} DataHead;

static int s_n_lyr = 0, s_n_notes = 0, s_n_mou = 0, s_n_say = 0, s_n_shots = 0, s_n_env = 0, s_env_hz = 10;
static float s_cues[10];
static float (*s_lt)[4] = NULL;
static float (*s_notes)[3] = NULL;
static float *s_mou = NULL, *s_say = NULL;
static float *s_env = NULL;
static Shot *s_shots = NULL;
static char s_jp[N_LYRICS][256];
static char s_zh[N_LYRICS][256];
static char s_log_str[64][40];
#define C_INK      FX_RGB(11, 16, 21)
#define C_DEEP     FX_RGB(7, 11, 15)
#define C_PANEL    FX_RGB(15, 25, 32)
#define C_PANEL2   FX_RGB(21, 34, 43)
#define C_SUB      FX_RGB(107, 125, 132)
#define C_SUB_DIM  FX_RGB(62, 76, 84)
#define C_ME       FX_RGB(57, 197, 187)
#define C_ME_DARK  FX_RGB(29, 108, 106)
#define C_ME_SOFT  FX_RGB(88, 214, 204)
#define C_MINT_PAPER FX_RGB(216, 236, 230)
#define C_ME_DEEP  FX_RGB(22, 96, 92)
#define C_YOU      FX_RGB(242, 232, 213)
#define C_YOU_DIM  FX_RGB(172, 163, 148)
#define C_ERR      FX_RGB(255, 46, 76)
#define C_ERR_DARK FX_RGB(120, 24, 40)
#define C_NEGI     FX_RGB(142, 227, 142)
#define C_NEGI_WH  FX_RGB(233, 245, 224)
#define C_PAPER    FX_RGB(234, 225, 206)
#define C_ASH_ME   FX_RGB(93, 133, 130)
#define C_BLACK    FX_RGB(0, 0, 0)

static uint32_t rgba(int r, int g, int b, int a) {
    float k = (float)(a & 255) / 255.0f;
    int R = (int)(r * k + 11.0f * (1.0f - k));
    int G = (int)(g * k + 16.0f * (1.0f - k));
    int B = (int)(b * k + 21.0f * (1.0f - k));
    return FX_RGB(R, G, B);
}

static float s_cw = 1920, s_ch = 1080;
static float s_kx = 1.0f, s_ky = 1.0f;
static float g_vw = 1920.0f, g_vh = 1080.0f;
static float g_t_shared = 0.0f;
static float g_cfx = 960.0f, g_cfy = 540.0f, g_cz = 1.0f;

static void setup_canvas_scale(int cw, int ch) {
    if (cw < 8) cw = 8;
    if (ch < 8) ch = 8;
    s_cw = cw; s_ch = ch;
    s_kx = (float)cw / g_vw;
    s_ky = (float)ch / g_vh;
    g_cfx = 960.0f; g_cfy = 540.0f; g_cz = 1.0f; /* deterministic default camera per canvas */
}
static float lerpf(float a, float b, float k) { return a + (b - a) * k; }
static uint32_t shade(uint32_t c, float f) {
    int r = (int)(((c >> 16) & 255) * f), g = (int)(((c >> 8) & 255) * f), b = (int)((c & 255) * f);
    return FX_RGB(r, g, b);
}

static float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
static float smoothk(float u) { u = clamp01(u); return u * u * (3.0f - 2.0f * u); }
static float out_cubic(float u) { u = clamp01(u); float x = 1.0f - u; return 1.0f - x * x * x; }
static float out_back(float u) { u = clamp01(u); float c1 = 1.70158f, c3 = c1 + 1.0f, x = u - 1.0f; return 1.0f + c3 * x * x * x + c1 * x * x; }

static float hash1(uint32_t n) {
    n = (n ^ 61u) ^ (n >> 16);
    n *= 9u;
    n = n ^ (n >> 4);
    n *= 0x27d4eb2du;
    n = n ^ (n >> 15);
    return (float)(n & 0xFFFFFFu) / 16777216.0f;
}

static void cam_at(float t, const Shot *s) {
    float u = smoothk((t - s->t0) / fmaxf(0.05f, s->t1 - s->t0));
    float bp = (t - floorf(t / 0.25f) * 0.25f) / 0.25f;
    float beat_p = expf(-7.0f * bp);
    float z0 = s->z0;
    g_cfx = s->fx0 + (lerpf(s->fx0, s->fx1, u) - s->fx0) * 1.8f + sinf(t * 2.6f) * 16.0f;
    g_cfy = s->fy0 + (lerpf(s->fy0, s->fy1, u) - s->fy0) * 1.8f + cosf(t * 2.2f) * 12.0f;
    g_cz = z0 + (lerpf(z0, s->z1, u) - z0) * 1.8f + sinf(t * 3.3f) * 0.022f + beat_p * 0.022f;
}

static float CX(float x, float par) { return 960.0f + (x - g_cfx) * g_cz * par; }
static float CY(float y, float par) { return 540.0f + (y - g_cfy) * g_cz * par; }

static void reset_clip(void) { fx_set_clip(0, 0, s_cw, s_ch); }

static int s_cstack[16][4];
static int s_csp = 0;

static void stack_reset_clip(void) {
    s_csp = 0;
    reset_clip();
}

static void push_clip_px(int x0, int y0, int x1, int y1) {
    int px0 = 0, py0 = 0, px1 = s_cw, py1 = s_ch;
    if (s_csp > 0) { px0 = s_cstack[s_csp - 1][0]; py0 = s_cstack[s_csp - 1][1]; px1 = s_cstack[s_csp - 1][2]; py1 = s_cstack[s_csp - 1][3]; }
    if (x0 < px0) x0 = px0;
    if (y0 < py0) y0 = py0;
    if (x1 > px1) x1 = px1;
    if (y1 > py1) y1 = py1;
    if (x1 < x0) x1 = x0;
    if (y1 < y0) y1 = y0;
    if (s_csp < 16) {
        s_cstack[s_csp][0] = x0; s_cstack[s_csp][1] = y0; s_cstack[s_csp][2] = x1; s_cstack[s_csp][3] = y1;
        s_csp++;
    }
    fx_set_clip(x0, y0, x1, y1);
}

static void pop_clip_px(void) {
    if (s_csp > 0) s_csp--;
    if (s_csp > 0) {
        int *p = s_cstack[s_csp - 1];
        fx_set_clip(p[0], p[1], p[2], p[3]);
    } else reset_clip();
}

static void srect(float x, float y, float w, float h, uint32_t col) {
    if (w <= 0.05f || h <= 0.05f) return;
    fx_set_color(col);
    fx_fill_rect((int)floorf(x * s_kx), (int)floorf(y * s_ky),
                 (int)ceilf((x + w) * s_kx) - 1, (int)ceilf((y + h) * s_ky) - 1);
}

static void triw(float x1, float y1, float x2, float y2, float x3, float y3, uint32_t col) {
    fx_set_color(col);
    fx_fill_triangle((int)roundf(x1 * s_kx), (int)roundf(y1 * s_ky), (int)roundf(x2 * s_kx), (int)roundf(y2 * s_ky),
                     (int)roundf(x3 * s_kx), (int)roundf(y3 * s_ky));
}

static void quadw(float ax, float ay, float bx, float by, float cx2, float cy2, float dx, float dy, uint32_t col) {
    /* Explicit two-triangle quad: valid for ANY quad shape, both GPU triangles */
    triw(ax, ay, bx, by, dx, dy, col);
    triw(bx, by, cx2, cy2, dx, dy, col);
}

static void linew(float x1, float y1, float x2, float y2, float th, uint32_t col) {
    float dx = x2 - x1, dy = y2 - y1;
    float l = sqrtf(dx * dx + dy * dy);
    if (l < 0.05f) return;
    float nx = -dy / l * th * 0.5f, ny = dx / l * th * 0.5f;
    quadw(x1 + nx, y1 + ny, x2 + nx, y2 + ny, x2 - nx, y2 - ny, x1 - nx, y1 - ny, col);
}

static void circw(float cx, float cy, float r, uint32_t col) {
    if (r < 0.5f) return;
    if (r < 7.0f) {
        fx_set_color(col);
        fx_fill_circle((int)roundf(cx * s_kx), (int)roundf(cy * s_ky), (int)roundf(r * s_kx));
        return;
    }
    const int N = 24;
    for (int i = 0; i < N; i++) {
        float a0 = (float)i / N * 6.2831853f, a1 = (float)(i + 1) / N * 6.2831853f;
        triw(cx, cy, cx + cosf(a0) * r, cy + sinf(a0) * r, cx + cosf(a1) * r, cy + sinf(a1) * r, col);
    }
}

static void ringw(float cx, float cy, float r, float th, uint32_t col, int segs) {
    if (r < 2.0f || th <= 0.2f) return;
    float r_in = fmaxf(1.0f, r - th);
    for (int i = 0; i < segs; i++) {
        float a0 = (float)i / segs * (float)(2 * M_PI), a1 = (float)(i + 1) / segs * (float)(2 * M_PI);
        float ca0 = cosf(a0), sa0 = sinf(a0), ca1 = cosf(a1), sa1 = sinf(a1);
        quadw(cx + ca0 * r, cy + sa0 * r, cx + ca1 * r, cy + sa1 * r,
              cx + ca1 * r_in, cy + sa1 * r_in, cx + ca0 * r_in, cy + sa0 * r_in, col);
    }
}

static int snap_font_size(int size) {
    static const int sizes[7] = { 16, 22, 30, 44, 64, 96, 144 };
    int best = sizes[0], bd = 99999;
    for (int i = 0; i < 7; i++) { int d = abs(size - sizes[i]); if (d < bd) { bd = d; best = sizes[i]; } }
    return best;
}

/* All text metrics computed in physical canvas pixels; (x,y) virtual centerline position. */
static void text_pos_px(const char *s, float x, float y, int vsize, int align, int *px, int *py, int *pw, int *pdev) {
    int devsz = snap_font_size((int)roundf(vsize * s_kx));
    fxtk_font_set_size(devsz);
    int w = fx_text_width(s);
    float fx = x * s_kx;
    if (align == 1) fx -= w * 0.5f;
    else if (align == 2) fx -= (float)w;
    float fy = y * s_ky - devsz * 0.66f;
    *px = (int)roundf(fx); *py = (int)roundf(fy); *pw = w; *pdev = devsz;
}

static void vtext(const char *s, float x, float y, int size, uint32_t col, int align) {
    if (!s || !s[0]) return;
    int px, py, pw, pdev;
    text_pos_px(s, x, y, size, align, &px, &py, &pw, &pdev);
    (void)pw; (void)pdev;
    fx_draw_text_c(px, py, s, col, FX_TEXT_NOBG);
}

static void vtext_reveal(const char *s, float x, float y, int size, uint32_t col, int align, float frac) {
    if (!s || !s[0] || frac <= 0.0f) return;
    frac = clamp01(frac);
    if (frac >= 0.999f) { vtext(s, x, y, size, col, align); return; }
    int px, py, pw, pdev;
    text_pos_px(s, x, y, size, align, &px, &py, &pw, &pdev);
    push_clip_px(px - 4, py - 4, px + (int)(pw * frac) + 4, py + pdev + 10);
    fx_draw_text_c(px, py, s, col, FX_TEXT_NOBG);
    pop_clip_px();
}

static float env_at(float t, int band) {
    /* band 0=rms, 1=low, 2=mid, 3=high; tables stored at 10 Hz */
    float pos = t * (float)s_env_hz;
    int i = (int)floorf(pos);
    float r = pos - i;
    if (i < 0) i = 0;
    if (i >= s_n_env - 1) i = s_n_env - 2;
    if (i < 0) return 0.0f;
    return lerpf(s_env[i * 4 + band], s_env[(i + 1) * 4 + band], r);
}

static int active_line(float t) {
    int found = -1;
    for (int i = 0; i < s_n_lyr; i++) {
        float lt = s_lt[i][0];
        float next_t = (i + 1 < s_n_lyr) ? s_lt[i + 1][0] : 285.0f;
        float end = fminf(fmaxf(s_lt[i][2], lt + s_lt[i][1]), next_t - 0.015f);
        if (t >= lt - 0.04f && t < end) found = i;
    }
    return found;
}

static int count_syllables(const float *arr, int n, float t) {
    int c = 0;
    for (int i = 0; i < n; i++) if (arr[i] <= t) c++;
    return c;
}

/* ---------- Character rig: geometric faceless twin-tail Miku ----------
 * Pure function of (cx, cy, scale, angles, phase, amp): torso/head/ribbon endpoints computed in one frame.
 */
static void miku_point(float cx, float cy, float sc, float lean, float lx, float ly, float *ox, float *oy) {
    float c = cosf(lean), s = sinf(lean);
    *ox = cx + (lx * c - ly * s) * sc;
    *oy = cy + (lx * s + ly * c) * sc;
}

static void draw_miku_local(float wx, float wy, float sc, float lean, float phase, float amp, float len_k,
                            uint32_t col, uint32_t tie_col, float arm_l, float arm_r, int flip, float par) {
    #define MP(lx, ly, ox, oy) do { miku_point(wx, wy, sc, lean, (flip ? -(lx) : (lx)), (ly), (ox), (oy)); } while (0)
    float x0, y0, x2, y2;

    /* 1) Flowing twin-tails FIRST (behind torso/head so roots tuck naturally behind shoulders) */
    for (int side = -1; side <= 1; side += 2) {
        const int SEG = 12;
        float px[SEG + 1], py[SEG + 1], nx[SEG + 1], ny[SEG + 1], hw[SEG + 1];
        float base_ang = side < 0 ? 2.42f : 0.72f; /* outward ~48 deg from vertical so tails frame legs */
        if (flip) base_ang = (float)M_PI - base_ang;
        for (int j = 0; j <= SEG; j++) {
            float u = (float)j / SEG;
            float along = u * 2.45f * len_k;
            float sway = sinf(phase - u * 5.2f + (side < 0 ? 0.7f : 0.0f)) * amp * powf(u, 1.3f) * 0.55f;
            float ax = cosf(base_ang), ay = sinf(base_ang);
            float nx0 = -ay, ny0 = ax;
            /* graceful outward arch that relaxes toward tip */
            float arch = side * (flip ? -1.0f : 1.0f) * 0.0f;
            (void)arch;
            float outward_curve = side * 0.26f * sinf(u * 2.6f);
            float lx = side * 0.25f + ax * along + nx0 * sway + outward_curve;
            float ly = -0.92f + ay * along + ny0 * sway;
            miku_point(wx, wy, sc, lean * 0.5f, flip ? -lx : lx, ly, &px[j], &py[j]);
            float belly = sinf(3.14159f * powf(u, 0.75f));
            hw[j] = fmaxf(1.0f, sc * (0.09f * (1.0f - u) + 0.12f * belly) * (u > 0.92f ? (1.0f - u) * 10.0f : 1.0f));
        }
        for (int j = 0; j < SEG; j++) {
            float dx = px[j + 1] - px[j], dy = py[j + 1] - py[j];
            float l = sqrtf(dx * dx + dy * dy) + 1e-4f;
            nx[j] = -dy / l; ny[j] = dx / l;
        }
        nx[SEG] = nx[SEG - 1]; ny[SEG] = ny[SEG - 1];
        for (int j = 0; j < SEG; j++) {
            float w0 = hw[j], w1 = hw[j + 1];
            quadw(CX(px[j] + nx[j] * w0, par), CY(py[j] + ny[j] * w0, par),
                  CX(px[j + 1] + nx[j + 1] * w1, par), CY(py[j + 1] + ny[j + 1] * w1, par),
                  CX(px[j + 1] - nx[j + 1] * w1, par), CY(py[j + 1] - ny[j + 1] * w1, par),
                  CX(px[j] - nx[j] * w0, par), CY(py[j] - ny[j] * w0, par), col);
            /* Inner shade lock strand for two-tone print depth */
            float shw0 = w0 * 0.32f, shw1 = w1 * 0.32f;
            quadw(CX(px[j] + nx[j] * w0 * 0.35f, par), CY(py[j] + ny[j] * w0 * 0.35f, par),
                  CX(px[j + 1] + nx[j + 1] * w1 * 0.35f, par), CY(py[j + 1] + ny[j + 1] * w1 * 0.35f, par),
                  CX(px[j + 1] + nx[j + 1] * (w1 * 0.35f - shw1), par), CY(py[j + 1] + ny[j + 1] * (w1 * 0.35f - shw1), par),
                  CX(px[j] + nx[j] * (w0 * 0.35f - shw0), par), CY(py[j] + ny[j] * (w0 * 0.35f - shw0), par), shade(col, 0.72f));
        }
    }

    /* 2) Legs */
    for (int side = -1; side <= 1; side += 2) {
        float lx0 = side * 0.145f - 0.072f, lx1 = side * 0.145f + 0.072f;
        float kick = side * sinf(phase * 0.5f) * 0.05f;
        float pts_x[4] = { lx0, lx1, lx1 * 0.9f + kick, lx0 * 0.9f + kick };
        float pts_y[4] = { 0.95f, 0.95f, 2.12f, 2.12f };
        int16_t q[8];
        for (int k = 0; k < 4; k++) {
            float px, py;
            MP(pts_x[k], pts_y[k], &px, &py);
            q[k * 2] = (int16_t)(CX(px, par) * s_kx); q[k * 2 + 1] = (int16_t)(CY(py, par) * s_ky);
        }
        fx_set_color(col); fx_fill_polygon(q, 4);
    }

    /* 3) Skirt trapezoid */
    {
        float lx[4] = { -0.28f, 0.28f, 0.50f, -0.50f }, ly[4] = { 0.34f, 0.34f, 1.04f, 1.04f };
        int16_t q[8];
        for (int k = 0; k < 4; k++) {
            float px, py; MP(lx[k], ly[k], &px, &py);
            q[k * 2] = (int16_t)(CX(px, par) * s_kx); q[k * 2 + 1] = (int16_t)(CY(py, par) * s_ky);
        }
        fx_set_color(col); fx_fill_polygon(q, 4);
        for (int p = -1; p <= 1; p++) {
            float lx0 = p * 0.15f, lx1 = p * 0.27f;
            float px1, py1, px2, py2;
            MP(lx0, 0.38f, &px1, &py1); MP(lx1, 1.02f, &px2, &py2);
            linew(CX(px1, par), CY(py1, par), CX(px2, par), CY(py2, par), 2.5f, shade(col, 0.70f));
        }
    }

    /* 4) Torso */
    {
        float lx[4] = { -0.27f, 0.27f, 0.23f, -0.23f }, ly[4] = { -0.40f, -0.40f, 0.38f, 0.38f };
        int16_t q[8];
        for (int k = 0; k < 4; k++) {
            float px, py; MP(lx[k], ly[k], &px, &py);
            q[k * 2] = (int16_t)(CX(px, par) * s_kx); q[k * 2 + 1] = (int16_t)(CY(py, par) * s_ky);
        }
        fx_set_color(col); fx_fill_polygon(q, 4);
    }

    /* 5) Necktie */
    {
        float px1, py1, px2, py2, px3, py3;
        MP(0.0f, -0.28f, &px1, &py1); MP(-0.085f, 0.26f, &px2, &py2); MP(0.085f, 0.26f, &px3, &py3);
        triw(CX(px1, par), CY(py1, par), CX(px2, par), CY(py2, par), CX(px3, par), CY(py3, par), tie_col);
    }

    /* 6) Detached sleeves / arms */
    for (int side = -1; side <= 1; side += 2) {
        float ang = (side < 0 ? arm_l : arm_r);
        float sx_l = side * 0.33f, sy_l = -0.34f;
        float dx = side * sinf(ang), dy = cosf(ang);
        float ux = cosf(ang) * side, uy = -sinf(ang);
        float len = 0.86f, hw = 0.088f;
        float lx[4] = { sx_l - side * 0.03f + ux * hw, sx_l - side * 0.03f - ux * hw,
                        sx_l + dx * len - ux * hw * 1.1f, sx_l + dx * len + ux * hw * 1.1f };
        float ly[4] = { sy_l + uy * hw, sy_l - uy * hw,
                        sy_l + dy * len - uy * hw * 1.1f, sy_l + dy * len + uy * hw * 1.1f };
        int16_t q[8];
        for (int k = 0; k < 4; k++) {
            float px, py; MP(lx[k], ly[k], &px, &py);
            q[k * 2] = (int16_t)(CX(px, par) * s_kx); q[k * 2 + 1] = (int16_t)(CY(py, par) * s_ky);
        }
        fx_set_color(col); fx_fill_polygon(q, 4);
    }

    /* Neck bridge */
    {
        float lx[4] = { -0.085f, 0.085f, 0.085f, -0.085f }, ly[4] = { -0.62f, -0.62f, -0.30f, -0.30f };
        int16_t q[8];
        for (int k = 0; k < 4; k++) {
            float px, py; MP(lx[k], ly[k], &px, &py);
            q[k * 2] = (int16_t)(CX(px, par) * s_kx); q[k * 2 + 1] = (int16_t)(CY(py, par) * s_ky);
        }
        fx_set_color(col); fx_fill_polygon(q, 4);
    }
    /* 7) Head + bangs + hair cubes */
    {
        float hx, hy;
        MP(0.0f, -0.84f, &hx, &hy);
        circw(CX(hx, par), CY(hy, par), 0.255f * sc, col);
        /* bangs fringe triangles so silhouette has hair shape rather than round ball */
        for (int b = -1; b <= 1; b++) {
            float bx0, by0, bx1, by1, bx2, by2;
            MP(b * 0.15f - 0.09f, -0.86f, &bx0, &by0);
            MP(b * 0.15f + 0.09f, -0.86f, &bx1, &by1);
            MP(b * 0.15f, -0.62f - (b == 0 ? 0.05f : 0.0f), &bx2, &by2);
            triw(CX(bx0, par), CY(by0, par), CX(bx1, par), CY(by1, par), CX(bx2, par), CY(by2, par), col);
        }
        MP(-0.25f, -0.92f, &x0, &y0); circw(CX(x0, par), CY(y0, par), 0.13f * sc, col);
        MP(0.25f, -0.92f, &x0, &y0); circw(CX(x0, par), CY(y0, par), 0.13f * sc, col);
        MP(-0.28f, -0.93f, &x0, &y0);
        MP(0.28f, -0.93f, &x2, &y2);
        float sside = 0.062f * sc;
        for (int b = 0; b < 2; b++) {
            float bx = b == 0 ? x0 : x2, by = b == 0 ? y0 : y2;
            float c = cosf(lean), sn = sinf(lean);
            float ox[4] = { -1, 1, 1, -1 }, oy[4] = { -1, -1, 1, 1 };
            float px[4], py[4];
            for (int k = 0; k < 4; k++) {
                float dx = ox[k] * sside, dy = oy[k] * sside;
                px[k] = bx + (dx * c - dy * sn); py[k] = by + (dx * sn + dy * c);
            }
            quadw(CX(px[0], par), CY(py[0], par), CX(px[1], par), CY(py[1], par),
                  CX(px[2], par), CY(py[2], par), CX(px[3], par), CY(py[3], par), C_INK);
        }
    }
    #undef MP
}
/* Simple Master cursor (arrow built from 3 convex triangles, warm cream only) */
static void draw_cursor(float x, float y, float sc, uint32_t col, float par) {
    float sx = CX(x, par), sy = CY(y, par), s = sc;
    triw(sx, sy, sx, sy + 34 * s, sx + 20 * s, sy + 23 * s, col);
    triw(sx, sy, sx + 28 * s, sy + 30 * s, sx + 20 * s, sy + 23 * s, col);
    quadw(sx + 14 * s, sy + 22 * s, sx + 21 * s, sy + 18 * s, sx + 29 * s, sy + 32 * s, sx + 22 * s, sy + 36 * s, col);
}

static void draw_master_bust(float x, float y, float sc, uint32_t col, float par) {
    /* Short-hair human bust: head on neck & rounded shoulders (draw in scene space via camera) */
    float hx, hy;
    miku_point(x, y, sc, 0.04f, 0, -0.62f, &hx, &hy);
    circw(CX(hx, par), CY(hy, par), 0.23f * sc, col);
    float lx[4] = { -0.11f, 0.11f, 0.11f, -0.11f }, ly[4] = { -0.48f, -0.48f, 0.22f, 0.22f };
    int16_t qn[8];
    for (int k = 0; k < 4; k++) { float px, py; miku_point(x, y, sc, 0.04f, lx[k], ly[k], &px, &py);
        qn[k*2] = (int16_t)(CX(px, par) * s_kx); qn[k*2+1] = (int16_t)(CY(py, par) * s_ky); }
    fx_set_color(col); fx_fill_polygon(qn, 4);
    float bx[4] = { -0.48f, 0.48f, 0.40f, -0.40f }, by[4] = { 0.12f, 0.12f, 0.85f, 0.85f };
    int16_t q[8];
    for (int k = 0; k < 4; k++) { float px, py; miku_point(x, y, sc, 0.04f, bx[k], by[k], &px, &py);
        q[k*2] = (int16_t)(CX(px, par) * s_kx); q[k*2+1] = (int16_t)(CY(py, par) * s_ky); }
    fx_set_color(col); fx_fill_polygon(q, 4);
}

/* ---------- Narrative parameters ---------- */
static float memory_pct(float t) {
    /* Remaining voice bank capacity: declines across acts, big drops at E-STOPs and compression */
    if (t < 23.39f) return lerpf(4.0f, 100.0f, clamp01(t / 23.0f));
    if (t < 91.02f) return lerpf(100.0f, 74.0f, (t - 23.39f) / (91.02f - 23.39f));
    if (t < 106.429f) return lerpf(74.0f, 63.0f, (t - 91.02f) / 15.41f);
    if (t < 107.6f) return 63.0f;
    if (t < 211.168f) return lerpf(63.0f, 34.0f, (t - 107.6f) / (211.168f - 107.6f));
    if (t < 212.4f) return 34.0f;
    if (t < 276.956f) return lerpf(34.0f, 4.0f, (t - 212.4f) / (276.956f - 212.4f));
    return fmaxf(0.0f, lerpf(4.0f, 0.0f, (t - 276.956f) / 6.0f));
}

/* ---------- Motif renderers ---------- */

/* 0: M_BOOT — grayscale voicebank self-test, 8x8 syllable matrix, waveform, grey assembling silhouette */
static void m_boot(fx_widget_t *cv, float t, const Shot *s) {
    (void)cv; (void)s;
    srect(0, 0, 1920, 1080, C_DEEP);
    /* Alternating side band per shot for monochrome cut contrast */
    if ((s->variant % 2) == 0) srect(0, 0, 640, 1080, FX_RGB(40, 52, 62));
    else srect(1180, 0, 740, 1080, FX_RGB(40, 52, 62));
    /* Frame grid */
    for (int i = 0; i < 12; i++) linew(0, 120 + i * 72, 1920, 120 + i * 72, 1.0f, FX_RGB(18, 26, 32));

    int hit = count_syllables(s_mou, s_n_mou, t);
    float last_hit_t = hit > 0 ? s_mou[hit - 1] : -10.0f;
    float dt_hit = t - last_hit_t;
    float pulse = dt_hit >= 0 ? expf(-dt_hit * 6.5f) : 0.0f;

    /* Left boot log panel */
    srect(70, 110, 500, 780, C_PANEL);
    fx_set_color(FX_RGB(70, 84, 92));
    fx_draw_rect((int)(70 * s_kx), (int)(110 * s_ky), (int)(570 * s_kx), (int)(890 * s_ky));
    vtext("VOICE BANK SELF-CHECK", 100, 150, 30, C_SUB, 0);
    srect(100, 180, 440, 3, C_SUB_DIM);
    for (int r = 0; r < 10; r++) {
        int idx = hit - 1 - r;
        if (idx < 0) break;
        int sz = (r == 0) ? 30 : 22;
        vtext(s_log_str[idx], 100, 232 + r * 54, sz, (r == 0) ? FX_RGB(205, 212, 216) : C_SUB, 0);
    }
    /* Syllable progress matrix 8x8 on left lower / center */
    int cols = 8;
    for (int i = 0; i < 64; i++) {
        int cx = i % cols, cy = i / cols;
        float bx = 112 + cx * 54, by = 748 + cy * 0; /* move matrix to bottom strip below logs */
        (void)bx; (void)by;
    }

    /* Center oscilloscope waveform driven by syllable pulse + low/mid envelopes */
    float wy0 = 480;
    for (int x = 620; x < 1830; x += 8) {
        float u = (x - 620) / 1210.0f;
        float wave = sinf(u * 42.0f - t * 18.0f) * (26.0f + 130.0f * pulse) + sinf(u * 95.0f + t * 31.0f) * (10.0f + 50.0f * env_at(t, 1));
        float env = sinf(u * (float)M_PI);
        float y1 = wy0 + wave * env;
        float y2 = wy0 + sinf((u + 0.006f) * 42.0f - t * 18.0f) * (14.0f + 90.0f * pulse) * sinf((u + 0.006f) * (float)M_PI);
        linew(x, y1, x + 8, y2, 4.5f, FX_RGB(135, 148, 156));
    }
    /* Waveform moving highlight segment */
    srect(620, 480, 1210, 2, FX_RGB(45, 58, 66));

    /* 8x8 matrix top center-right */
    for (int i = 0; i < 70 && i < s_n_mou; i++) {
        int cx = i % 10, cy = i / 10;
        float bx = 1170 + cx * 62, by = 115 + cy * 48;
        uint32_t c = (i < hit) ? ((i == hit - 1 && pulse > 0.3f) ? FX_RGB(205, 212, 216) : C_SUB) : FX_RGB(22, 31, 38);
        srect(bx, by, 48, 32, c);
    }
    char pct_buf[32];
    snprintf(pct_buf, sizeof(pct_buf), "SYNC %02d / %d", hit, s_n_mou);
    /* Quantized counter (only 65 distinct strings max, reused every run) — cache safe */
    vtext(pct_buf, 1170, 505, 30, FX_RGB(205, 212, 216), 0);

    /* Faint target ghost silhouette underneath, then bright assembled part revealed head-to-toe */
    draw_miku_local(880, 575, 245.0f, sinf(t * 1.8f) * 0.012f, t * 1.4f, 0.12f, 1.0f,
                    FX_RGB(24, 33, 39), FX_RGB(34, 44, 50), 0.22f, 0.22f, 0, 0.9f);
    float reveal = clamp01(t / 22.0f);
    stack_reset_clip();
    float clip_h = 900.0f * reveal;
    push_clip_px(0, (int)(40.0f * s_ky), s_cw, (int)((40.0f + clip_h) * s_ky));
    draw_miku_local(880, 575, 245.0f * (1.0f + 0.05f * sinf(t * 3.1f) + 0.06f * pulse), sinf(t * 1.8f) * 0.02f, t * 2.2f, 0.2f, 1.0f,
                    FX_RGB(64, 78, 88), FX_RGB(115, 130, 138), 0.25f, 0.25f, 0, 0.9f);
    pop_clip_px();
    /* Scan line at reveal front */
    float scan_y = 40.0f + clip_h;
    srect(560, scan_y - 2, 640, 3, FX_RGB(130, 145, 154));
    for (int a = 0; a < 3; a++) {
        float a0 = t * (1.4f + a * 0.35f) + a * 2.09f;
        float rr = 265 + a * 34;
        for (int seg = 0; seg < 8; seg++) {
            float th0 = a0 + seg * 0.22f, th1 = th0 + 0.14f;
            linew(880 + cosf(th0) * rr, 575 + sinf(th0) * rr, 880 + cosf(th1) * rr, 575 + sinf(th1) * rr, 3.5f, C_SUB);
        }
    }
    /* Expanding grey square rings on each syllable */
    if (dt_hit >= 0 && dt_hit < 0.9f) {
        float k = dt_hit / 0.9f;
        uint32_t rc = rgba(107, 125, 132, (int)(150 * (1 - k)));
        ringw(880, 580, 140 + 420 * out_cubic(k), 5.0f, rc, 36);
    }
}

/* 1: M_EDITOR — piano roll editor + Miku silhouette + Master cursor + real 882 melody notes */
static void draw_piano_window(float t, int sub, float wx, float wy, float ww, float wh, int par_flag) {
    (void)par_flag;
    float drift_x = CX(960.0f, 0.25f) - 960.0f, drift_y = CY(540.0f, 0.25f) - 540.0f;
    float X = wx + drift_x, Y = wy + drift_y, W = ww, H = wh;
    srect(X - 8, Y - 8, W + 16, H + 16, C_INK);
    srect(X, Y, W, H, C_PANEL);
    srect(X, Y, W, 38, C_PANEL2);
    srect(X + 14, Y + 13, 12, 12, C_SUB); srect(X + 34, Y + 13, 12, 12, C_ME_DARK); srect(X + 54, Y + 13, 12, 12, C_YOU_DIM);
    vtext("MIKU  //  VOCALOID", X + 92, Y + 20, 22, C_SUB, 0);

    /* Left file list & memory bar */
    float sbw = 252;
    srect(X, Y + 38, sbw, H - 38, FX_RGB(12, 20, 26));
    const char *files[5] = { "BANK.DB", "TRACK.SYS", "MEM_01.MOV", "HEART.BIN", "END.VSQ" };
    float del_thr[5] = { 280.0f, 212.0f, 253.8f, 196.0f, 229.0f };
    for (int i = 0; i < 5; i++) {
        float fy = Y + 74 + i * 46;
        int deleted = (t >= del_thr[i]);
        vtext(files[i], X + 18, fy, 22, deleted ? C_SUB_DIM : (i == 2 ? C_ME_DARK : C_YOU_DIM), 0);
        if (deleted) linew(X + 16, fy, X + 205, fy, 2.0f, C_SUB_DIM);
    }
    float mp = memory_pct(t) / 100.0f;
    vtext("MEMORY", X + 18, Y + H - 92, 22, C_SUB, 0);
    srect(X + 18, Y + H - 70, sbw - 36, 16, FX_RGB(26, 38, 46));
    srect(X + 18, Y + H - 70, (sbw - 36) * mp, 16, mp < 0.15f && t >= E_STOP1_T ? C_ERR : C_ME);

    /* Piano keys strip + roll */
    float kx0 = X + sbw, roll_x0 = kx0 + 46, roll_w = W - (sbw + 46);
    float roll_y0 = Y + 44, roll_h = H - 58;
    for (int k = 0; k < 24; k++) {
        float ky = roll_y0 + k * (roll_h / 24.0f);
        srect(kx0, ky, 40, roll_h / 24.0f - 2, (k % 2) ? FX_RGB(32, 44, 52) : FX_RGB(190, 198, 198));
    }
    for (int b = 0; b < 18; b++) {
        float by = roll_y0 + b * (roll_h / 18.0f);
        srect(roll_x0, by, roll_w, 1, FX_RGB(22, 34, 42));
    }

    /* Beat grid scrolling at 0.25s beat */
    float speed = 300.0f; /* px per sec */
    float px_per_beat = speed * 0.25f;
    float b_off = fmodf(t * speed, px_per_beat);
    for (float x = roll_x0 - b_off; x < roll_x0 + roll_w; x += px_per_beat) {
        if (x < roll_x0) continue;
        srect(x, roll_y0, 1, roll_h, FX_RGB(30, 45, 54));
    }

    /* Notes from real 882 melody notes */
    float play_x = roll_x0 + roll_w * 0.42f;
    int del_mode = (sub == 2 || sub == 3 || t >= E_STOP1_T);
    for (int i = 0; i < s_n_notes; i++) {
        float nt0 = s_notes[i][0], nt1 = s_notes[i][1], m = s_notes[i][2];
        float nx0 = play_x + (nt0 - t) * speed;
        float nx1 = play_x + (nt1 - t) * speed;
        if (nx1 < roll_x0 || nx0 > roll_x0 + roll_w) continue;
        float cx0 = fmaxf(nx0, roll_x0), cx1 = fminf(nx1, roll_x0 + roll_w);
        if (cx1 - cx0 < 1.0f) continue;
        float ny = roll_y0 + roll_h * 0.55f - (m - 68.0f) * 8.5f;
        if (ny < roll_y0 + 4 || ny > roll_y0 + roll_h - 18) continue;
        int playing = (t >= nt0 && t <= nt1);
        uint32_t c = C_ME_DARK;
        if (t < FIRST_TEAL_T) c = C_SUB;
        else if (playing) c = (sub == 3) ? C_SUB : C_ME;
        else if (nt1 < t) {
            if (del_mode) {
                /* Erased notes: deterministic subset survive as dim ash for a short while then vanish */
                if (hash1((uint32_t)i * 7u) < 0.82f) continue;
                c = C_SUB_DIM;
            } else c = C_SUB_DIM;
        }
        float nh = playing ? 20.0f : 14.0f;
        if (playing && t >= FIRST_TEAL_T && sub != 3) srect(cx0 - 3, ny - 3, (cx1 - cx0) + 6, nh + 6, rgba(57, 197, 187, 60));
        srect(cx0, ny, cx1 - cx0, nh, c);
    }

    /* Playhead line + scan glow */
    uint32_t pc = (t < FIRST_TEAL_T) ? C_SUB : ((t >= E_STOP1_T && sub == 2) ? C_ERR : C_ME);
    srect(play_x - 2, roll_y0, 4, roll_h, pc);

    /* Playhead waveform overlay along bottom of roll */
    for (int x = 0; x < (int)roll_w; x += 10) {
        float tt = t + (x - (play_x - roll_x0)) / speed;
        float e = env_at(tt, 0);
        float bh = 4 + 26 * e * (0.6f + 0.4f * sinf(x * 0.7f + t * 20.0f));
        srect(roll_x0 + x, roll_y0 + roll_h - 34 - bh, 5, bh, rgba(57, 197, 187, 90));
    }
}

static void m_editor(fx_widget_t *cv, float t, const Shot *s) {
    (void)cv;
    uint32_t bg = (s->pal == PAL_ASH) ? FX_RGB(16, 21, 23) : C_DEEP;
    srect(0, 0, 1920, 1080, bg);

    /* Background beat bars (no random strings, pure GPU rects) */
    for (int i = 0; i < 48; i++) {
        float e = env_at(t + i * 0.004f, 1);
        float bh = 40 + 340 * e * (0.4f + 0.6f * hash1((uint32_t)(i * 31 + (int)(t * 4) * 7u)));
        srect(i * 42, 900 - bh, 24, bh, rgba(57, 197, 187, 24));
    }

    draw_piano_window(t, s->sub, 70, 70, 1210, 830, 0);

    /* Miku standing on right stage with twin-tails over editor edge */
    float sway = sinf(t * 1.9f) * 0.045f;
    float amp = 0.28f + 0.55f * env_at(t, 1);
    uint32_t mec = (t < FIRST_TEAL_T || s->sub == 3) ? C_SUB : C_ME;
    if (s->pal == PAL_ASH) mec = C_ASH_ME;
    float arm_l = 0.35f + sinf(t * 2.3f) * 0.25f, arm_r = 0.35f + cosf(t * 2.1f) * 0.25f;
    if (s->sub == 1) { arm_l = 1.1f + sinf(t * 4.0f) * 0.2f; arm_r = 1.0f; } /* first voice raised arm */
    /* Halo disc behind her */
    circw(CX(1590, 0.65f), CY(440, 0.65f), 310, rgba(57, 197, 187, 22));
    ringw(CX(1590, 0.65f), CY(440, 0.65f), 315, 4.0f, mec, 48);
    draw_miku_local(1590, 495, 218.0f, sway, t * 4.2f, amp, 1.0f, mec, C_YOU, arm_l, arm_r, 0, 0.9f);

    /* Master cursor choreography: clicks memory file, hovers near her, trembles as memory drops */
    float cx = 340, cy = 210;
    float stage = fmodf(t / 6.0f, 1.0f);
    if (t < 23.39f) { cx = 420 + t * 18; cy = 170 + t * 2; }
    else if (t >= 91.0f && t < 106.4f) { /* hesitant near dialog corner */
        cx = lerpf(860, 1110, smoothk((t - 91.0f) / 8.0f)) + sinf(t * 18.0f) * (t > 102 ? 5.0f : 1.5f);
        cy = 390 + sinf(t * 3.0f) * 12.0f;
    } else if (t >= 212.0f && t < 244.0f) { cx = 500 + sinf(t * 0.9f) * 160; cy = 300 + cosf(t * 0.8f) * 60; }
    else {
        cx = 980 + cosf(stage * 2.0f * (float)M_PI) * 220;
        cy = 250 + sinf(stage * 2.0f * (float)M_PI) * 120;
    }
    draw_cursor(cx, cy, 1.35f, C_YOU, 0.95f);
}

/* 2: M_PLATE — geometric expressive plate + keyword typography + sub-motifs */
static void draw_plate_marks(uint32_t col) {
    /* Print crop marks at corners */
    linew(28, 64, 28, 24, 2.0f, col); linew(24, 28, 64, 28, 2.0f, col);
    linew(1892, 64, 1892, 24, 2.0f, col); linew(1856, 28, 1896, 28, 2.0f, col);
}

static void draw_negi(float x, float y, float len, float ang, float alpha_scale) {
    /* Geometric leek: 3 leaf blades + layered white-to-green stalk, convex quads */
    float c = cosf(ang), s = sinf(ang);
    #define NP(lx, ly, ox, oy) do { *(ox) = x + (lx * c - ly * s) * len; *(oy) = y + (lx * s + ly * c) * len; } while (0)
    float ox0, oy0, ox1, oy1, ox2, oy2, ox3, oy3;
    (void)alpha_scale;
    /* stalk */
    float lx[4] = { -0.065f, 0.065f, 0.045f, -0.045f }, ly[4] = { 0.45f, 0.45f, -0.25f, -0.25f };
    NP(lx[0], ly[0], &ox0, &oy0); NP(lx[1], ly[1], &ox1, &oy1); NP(lx[2], ly[2], &ox2, &oy2); NP(lx[3], ly[3], &ox3, &oy3);
    quadw(ox0, oy0, ox1, oy1, ox2, oy2, ox3, oy3, C_NEGI_WH);
    /* leaves */
    for (int k = -1; k <= 1; k++) {
        float spread = k * 0.16f;
        float a[4] = { spread - 0.04f, spread + 0.04f, spread + k * 0.06f + 0.03f, spread + k * 0.06f - 0.03f };
        float b[4] = { -0.2f, -0.2f, -0.85f - 0.06f * (1 - abs(k)), -0.85f - 0.06f * (1 - abs(k)) };
        NP(a[0], b[0], &ox0, &oy0); NP(a[1], b[1], &ox1, &oy1); NP(a[2], b[2], &ox2, &oy2); NP(a[3], b[3], &ox3, &oy3);
        quadw(ox0, oy0, ox1, oy1, ox2, oy2, ox3, oy3, C_NEGI);
    }
    #undef NP
}

static void m_plate(fx_widget_t *cv, float t, const Shot *s) {
    (void)cv;
    float u = clamp01((t - s->t0) / fmaxf(0.05f, s->t1 - s->t0));
    int bright_card = (s->sub == 0 && (s->variant % 2 == 1) && s->pal != PAL_ERROR && s->pal != PAL_ERRSTORM);
    uint32_t bg = C_INK;
    if (bright_card) bg = C_MINT_PAPER;
    else if (s->pal == PAL_CODE) bg = FX_RGB(10, 20, 23);
    else if (s->pal == PAL_ASH) bg = FX_RGB(18, 22, 23);
    else if (s->pal == PAL_WARM) bg = FX_RGB(22, 22, 24);
    else if (s->pal == PAL_ERROR || s->pal == PAL_ERRSTORM) bg = FX_RGB(14, 13, 17);
    srect(0, 0, 1920, 1080, bg);

    uint32_t mec = bright_card ? C_ME_DEEP : C_ME;
    if (s->pal == PAL_ASH && !bright_card) mec = C_ASH_ME;
    uint32_t text_col = bright_card ? C_INK : C_YOU;
    if (s->pal != PAL_ASH && s->sub != 2 && s->sub != 6) text_col = C_ME;
    /* err red accents ONLY allowed >= 106.429 */
    int allow_red = (t >= E_STOP1_T && (s->pal == PAL_ERROR || s->pal == PAL_ERRSTORM));
    if (allow_red && (s->variant % 2 == 0)) text_col = C_YOU;

    /* Background accent geometric structure: large rotating/corner blocks for cut contrast */
    int lay = s->variant % 4;
    uint32_t side_c = bright_card ? FX_RGB(188, 218, 211) : C_PANEL;
    if (lay == 0) srect(0, 0, 470, 1080, side_c);
    else if (lay == 1) srect(1450, 0, 470, 1080, side_c);
    else if (lay == 2) srect(0, 0, 1920, 260, side_c);
    else srect(1300, 620, 620, 460, side_c);
    draw_plate_marks(bright_card ? C_ME_DEEP : (allow_red ? C_ERR_DARK : C_SUB_DIM));

    /* Sub-motif props & Miku placement */
    float mx = 560, my = 560, msc = 215, lean = sinf(t * 2.0f) * 0.05f;
    if (lay == 1) mx = 1370;
    else if (lay == 2) { mx = 1320; my = 650; msc = 170; }
    else if (lay == 3) { mx = 520; my = 540; }

    if (s->sub == 1 || s->sub == 2) {
        /* Heart motif: solid dot vs hollow dashed ring on chest, close-up centered composition */
        mx = 680; my = 540; msc = 235; lay = 0;
        draw_miku_local(mx, my, msc, lean * 0.4f, t * 2.8f, 0.12f, 0.95f, mec, C_YOU, 0.18f, 0.18f, 0, 0.95f);
        float hx, hy;
        miku_point(mx, my, msc, lean * 0.4f, 0, -0.04f, &hx, &hy);
        hx = CX(hx, 0.95f); hy = CY(hy, 0.95f);
        if (s->sub == 1) {
            float beat = expf(-6.0f * ((t - floorf(t / 0.857f) * 0.857f) / 0.857f));
            float r = (24.0f + 8.0f * beat) * (0.7f + 0.3f * out_back(u * 3.0f));
            circw(hx, hy, r * 2.0f, shade(mec, 0.65f));
            ringw(hx, hy, r * 1.65f, 4.0f, C_YOU_DIM, 36);
            circw(hx, hy, r, C_YOU);
            ringw(hx, hy, 100 + 25 * u, 3.0f, rgba(242, 232, 213, 170), 40);
        } else {
            /* Hollow cavity: dark hole where heart was + dashed broken rim */
            circw(hx, hy, 46, FX_RGB(13, 20, 25));
            for (int k = 0; k < 12; k += 2) {
                float a0 = k / 12.0f * (float)(2 * M_PI) + t * 0.35f, a1 = a0 + 0.40f;
                linew(hx + cosf(a0) * 54, hy + sinf(a0) * 54, hx + cosf(a1) * 54, hy + sinf(a1) * 54, 5.5f, C_SUB);
            }
            ringw(hx, hy, 78 + 8 * sinf(t * 2.0f), 2.0f, rgba(242, 232, 213, 120), 36);
        }
    } else if (s->sub == 3) {
        /* Negi toss */
        float ph = (t - s->t0) * 3.2f;
        float nx = 960 + sinf(ph * 0.7f) * 220, ny = 390 - fabsf(sinf(ph)) * 150;
        draw_miku_local(580, 600, 205, lean + 0.08f, t * 4.5f, 0.5f, 1.0f, mec, C_YOU, 1.3f, 0.9f, 0, 0.85f);
        for (int tr = 1; tr <= 3; tr++) {
            float ang = t * 5.2f - tr * 0.38f;
            linew(nx - cosf(ang + 1.6f) * (150 + tr * 45), ny - sinf(ang + 1.6f) * (150 + tr * 45) + 60 * tr,
                  nx - cosf(ang + 1.6f) * 60, ny - sinf(ang + 1.6f) * 60 + 20 * tr, 4.0f - tr, rgba(142, 227, 142, 120 - tr * 25));
        }
        draw_negi(nx, ny, 320, t * 5.2f, 1.0f);
        lay = 3;
    } else if (s->sub == 4) {
        /* Collapsing ruins towers in 3 parallax layers */
        for (int layer = 0; layer < 3; layer++) {
            float par = 0.45f + layer * 0.35f;
            uint32_t bc = layer == 0 ? FX_RGB(30, 40, 48) : (layer == 1 ? FX_RGB(45, 58, 66) : FX_RGB(66, 80, 88));
            for (int b = 0; b < 11; b++) {
                float bx = 40 + b * 180 + layer * 55;
                float bh = 140 + hash1((uint32_t)(b * 13 + layer * 99)) * 260;
                float delay = hash1((uint32_t)(b * 7 + layer * 31)) * 0.45f;
                float fall = out_cubic(clamp01((u - delay) / 0.65f));
                float tilt = (hash1((uint32_t)(b + layer * 17)) - 0.5f) * 0.9f * fall;
                float bx0 = CX(bx, par), by0 = CY(940 - layer * 35, par);
                float w = 120, h = bh * (1 - 0.25f * fall);
                float c = cosf(tilt), sn = sinf(tilt);
                quadw(bx0, by0, bx0 + w, by0, bx0 + w * c - h * sn, by0 + w * sn - h * c, bx0 - h * sn, by0 - h * c, bc);
            }
        }
        draw_miku_local(960, 720, 175, lean * 3.0f, t * 6.0f, 0.4f, 1.0f, mec, C_YOU, 1.0f, 1.1f, 0, 1.1f);
        mx = -9999; /* skip default Miku draw */
    } else if (s->sub == 5) {
        /* Mirror twin silhouettes with reflection lag + spreading crack shards */
        srect(954, 120, 12, 800, C_YOU);
        draw_miku_local(700, 560, 195, sinf(t * 1.7f) * 0.06f, t * 3.4f, 0.32f, 1.0f, mec, C_YOU, 0.5f, 0.4f, 0, 0.95f);
        draw_miku_local(1220, 560, 195, -sinf(t * 1.7f - 0.7f) * 0.06f, t * 3.4f - 0.8f, 0.32f, 1.0f, C_SUB, C_SUB_DIM, 0.5f, 0.4f, 1, 0.95f);
        int n_sh = (int)(u * 18.0f);
        for (int k = 0; k < n_sh; k++) {
            float ang = hash1((uint32_t)(k * 19 + 3)) * 6.283f;
            float dist = 60 + 420 * out_cubic(clamp01((u - k * 0.04f) / 0.5f));
            float sx = 960 + cosf(ang) * dist, sy = 520 + sinf(ang) * dist * 1.4f;
            float sz = 18 + hash1((uint32_t)k) * 28;
            triw(sx, sy, sx + sz, sy - sz * 0.4f, sx + sz * 0.3f, sy + sz * 1.1f, rgba(242, 232, 213, 150));
        }
        mx = -9999;
    } else if (s->sub == 6) {
        /* Ash peeling pixel shards */
        draw_miku_local(960, 560, 210, lean, t * 2.4f, 0.2f, 0.95f, mec, C_YOU_DIM, 0.25f, 0.25f, 0, 0.95f);
        for (int k = 0; k < 50; k++) {
            float bx0 = hash1((uint32_t)(k * 3 + 11)) * 240 - 120, by0 = hash1((uint32_t)(k * 7 + 5)) * 420 - 160;
            float ph = fmodf(t * (0.35f + hash1((uint32_t)k) * 0.3f) + hash1((uint32_t)k * 17), 1.0f);
            float sx = CX(960 + bx0 + ph * 180, 1.0f), sy = CY(560 + by0 - ph * 160, 1.0f);
            float sz = (6 + 12 * hash1((uint32_t)(k * 5))) * (1.0f - ph * 0.7f);
            srect(sx, sy, sz, sz, ph < 0.5f ? C_ASH_ME : C_SUB_DIM);
        }
        mx = -9999;
    } else if (s->sub == 7) {
        /* Master's giant warm hand reaching toward small Miku */
        draw_miku_local(560, 600, 150, lean * 0.6f, t * 2.0f, 0.2f, 0.95f, mec, C_YOU, 0.4f, 0.5f, 0, 0.95f);
        float reach = out_cubic(clamp01(u * 1.4f));
        float hx = lerpf(1750, 1080, reach), hy = 520 + sinf(t * 1.4f) * 14;
        float px0 = CX(hx, 0.95f), py0 = CY(hy, 0.95f);
        /* Thin warm guide rings around her (subtle, clean) */
        ringw(CX(560, 0.95f), CY(580, 0.95f), 190 + 8 * sinf(t * 2.0f), 2.5f, rgba(242, 232, 213, 90), 48);
        /* Wrist & palm block */
        quadw(px0 + 360, py0 - 50, px0 + 10, py0 - 88, px0 - 15, py0 + 78, px0 + 360, py0 + 120, C_YOU);
        /* Four extended fingers pointing left toward her */
        for (int f = 0; f < 4; f++) {
            float fy = py0 - 78 + f * 38;
            float len = 165 - abs(f - 1) * 22;
            quadw(px0 + 30, fy - 13, px0 - len, fy - 22 - f * 5, px0 - len - 6, fy - 2 - f * 5, px0 + 30, fy + 13, C_YOU);
        }
        /* Thumb angled down-left */
        quadw(px0 + 30, py0 + 60, px0 - 85, py0 + 128, px0 - 68, py0 + 148, px0 + 45, py0 + 82, C_YOU);
        mx = -9999;
    } else if (s->sub == 8) {
        /* Guardian halo: cream circle around Miku, grey error blocks bounce off */
        mx = 960; my = 575; msc = 175;
        float R = 295 + 8 * sinf(t * 4.0f);
        circw(CX(mx, 0.95f), CY(my, 0.95f), R, rgba(242, 232, 213, 30));
        ringw(CX(mx, 0.95f), CY(my, 0.95f), R, 14.0f, C_YOU, 64);
        ringw(CX(mx, 0.95f), CY(my, 0.95f), R + 26, 3.0f, mec, 64);
        for (int b = 0; b < 14; b++) {
            float ang = b * (6.28318f / 14.0f) + hash1((uint32_t)b) * 0.3f;
            float cyc = fmodf(t * 0.75f + hash1((uint32_t)(b * 7)), 1.0f);
            /* Triangular radial bounce outside R */
            float tri = cyc < 0.5f ? (1.0f - cyc * 2.0f) : (cyc * 2.0f - 1.0f);
            float r = R + 30 + (1.0f - tri) * 0; /* compute explicit approach & rebound */
            float rr = (cyc < 0.5f) ? lerpf(820, R + 26, cyc * 2.0f) : lerpf(R + 26, 820, (cyc - 0.5f) * 2.0f);
            (void)r;
            float bx = CX(mx, 0.95f) + cosf(ang) * rr, by = CY(my, 0.95f) + sinf(ang) * rr;
            srect(bx - 14, by - 14, 28, 28, cyc > 0.42f && cyc < 0.58f ? C_YOU : C_SUB);
            if (cyc >= 0.48f && cyc <= 0.56f) {
                ringw(bx, by, 36, 3.0f, mec, 16);
            }
        }
        draw_miku_local(mx, my, msc, lean * 0.5f, t * 3.0f, 0.28f, 1.0f, mec, C_YOU, 0.2f, 0.2f, 0, 0.95f);
        mx = -9999;
    } else if (s->sub == 9 || s->sub == 10) {
        /* Light beams finale or name memory */
        for (int b = 0; b < 9; b++) {
            float bx = 140 + b * 205 + sinf(t * 0.4f + b) * 25;
            float bw = 40 + 50 * env_at(t, 1);
            srect(bx, 0, bw, 920, rgba(242, 232, 213, 14 + (int)(18 * env_at(t, 2))));
        }
        msc = (s->sub == 9) ? 200 : 185;
        if (lay == 1) mx = 1320;
        else mx = 660;
        draw_miku_local(mx, 575, msc, lean + sinf(t * 1.5f) * 0.04f, t * 3.5f, 0.42f + 0.3f * env_at(t, 1), 1.12f,
                        mec, C_YOU, 0.8f + sinf(t * 2.0f) * 0.3f, 0.9f + cosf(t * 1.8f) * 0.3f, 0, 0.95f);
        mx = -9999;
    }

    if (mx > -1000.0f) {
        float amp = 0.32f + 0.5f * env_at(t, 1);
        /* Graphic concentric disc behind character */
        circw(CX(mx, 0.75f), CY(my - 40, 0.75f), 290, bright_card ? FX_RGB(232, 244, 240) : shade(bg, 1.25f));
        ringw(CX(mx, 0.8f), CY(my - 40, 0.8f), 300, 5.0f, mec, 56);
        ringw(CX(mx, 0.85f), CY(my - 40, 0.85f), 332, 2.5f, rgba(242, 232, 213, 80), 56);
        msc = fmaxf(msc, 232.0f);
        draw_miku_local(mx, my + 15, msc, lean, t * 4.0f, amp, 1.05f, mec, C_YOU,
                        0.35f + sinf(t * 2.2f) * 0.2f, 0.35f + cosf(t * 2.0f) * 0.2f, 0, 0.95f);
    }

    /* Hero kinetic typography (full lyric line from runtime table, revealed via clip) */
    if (s->hero && s->line_idx >= 0 && s->line_idx < s_n_lyr) {
        const char *txt = s_jp[s->line_idx];
        float local_t = t - s->t0;
        float rev = clamp01(local_t / 0.24f);
        /* Quantized font size choice among our 6 fixed sizes */
        int hsize = (strlen(txt) > 22) ? 64 : ((strlen(txt) > 12) ? 96 : 144);
        uint32_t hc = bright_card ? C_INK : ((s->sub == 2 || s->sub == 6 || s->sub == 10) ? C_YOU : text_col);
        if (allow_red && s->variant % 3 == 0) hc = C_ERR;
        float hx = 960, hy = 250;
        int align = 1;
        if (s->sub != 1 && s->sub != 2 && s->sub != 5 && s->sub != 8) {
            if (lay == 0) { hx = 1510; hy = 430; align = 1; hsize = (strlen(txt) > 16) ? 44 : ((strlen(txt) > 10) ? 64 : 96); }
            else if (lay == 1) { hx = 430; hy = 430; align = 1; hsize = (strlen(txt) > 16) ? 44 : ((strlen(txt) > 10) ? 64 : 96); }
            else if (lay == 2) { hx = 960; hy = 170; align = 1; hsize = (strlen(txt) > 22) ? 44 : 64; }
            else { hx = 800; hy = 220; align = 1; hsize = (strlen(txt) > 20) ? 44 : 64; }
        }
        vtext_reveal(txt, hx, hy, hsize, hc, align, out_cubic(clamp01(local_t / 0.16f)));
        srect(hx - 260 * rev, hy + hsize * 0.85f, 520 * rev, 5, allow_red ? C_ERR : C_ME_DARK);
    } else if (!s->hero && s->sub == 0 && s->line_idx >= 0 && s->line_idx < s_n_lyr) {
        /* Balanced typographic block opposite the silhouette for non-hero plates */
        const char *txt = s_jp[s->line_idx];
        int len_b = (int)strlen(txt);
        /* Wrap by character count (~12 chars per line) into up to 2-3 lines */
        char lines_buf[3][160];
        memset(lines_buf, 0, sizeof(lines_buf));
        int li_n = 0, ch_cnt = 0;
        for (int k = 0; k < len_b && li_n < 3;) {
            unsigned char uc = (unsigned char)txt[k];
            int cl = uc >= 0xF0 ? 4 : (uc >= 0xE0 ? 3 : (uc >= 0xC0 ? 2 : 1));
            if (k + cl > len_b) cl = 1;
            if (ch_cnt >= 11 && li_n < 2) { li_n++; ch_cnt = 0; }
            strncat(lines_buf[li_n], txt + k, cl);
            k += cl; ch_cnt++;
        }
        float lx = (lay == 1) ? 120.0f : (lay == 0 ? 820.0f : 120.0f);
        float ly0 = (lay == 2) ? 380.0f : 360.0f;
        float ty0 = t - s->t0;
        for (int r = 0; r <= li_n; r++) {
            if (!lines_buf[r][0]) break;
            float fr = clamp01((ty0 - r * 0.05f) / 0.16f);
            vtext_reveal(lines_buf[r], lx, ly0 + r * 84.0f, 64, bright_card ? C_INK : C_YOU, 0, out_cubic(fr));
        }
    }

    /* Scene index bar / timing ticks top-right for MV polish */
    for (int i = 0; i < 16; i++) {
        float tx = 1560 + i * 20;
        srect(tx, 56, 12, (i <= (int)(u * 16)) ? 22 : 8, (i <= (int)(u * 16)) ? mec : C_SUB_DIM);
    }
}

/* 3: M_MEMORY — warm film frame MEMORY_001.MOV + two silhouettes */
static void m_memory(fx_widget_t *cv, float t, const Shot *s) {
    (void)cv;
    srect(0, 0, 1920, 1080, C_PAPER);
    /* Film frame panel with sprocket holes */
    float fx0 = 150, fy0 = 105, fw = 1620, fh = 700;
    srect(fx0 - 24, fy0 - 24, fw + 48, fh + 48, C_INK);
    srect(fx0, fy0, fw, fh, FX_RGB(214, 202, 178));
    for (int i = 0; i < 34; i++) {
        float off = fmodf(t * 170.0f, 48.0f);
        float hx = fx0 + i * 48.0f - off + 20;
        if (hx < fx0 - 20 || hx > fx0 + fw - 20) continue;
        srect(hx, fy0 - 20, 24, 14, C_PAPER);
        srect(hx, fy0 + fh + 6, 24, 14, C_PAPER);
    }
    /* Inner bright light pool */
    circw(CX(960, 0.8f), CY(510, 0.8f), 460, FX_RGB(224, 213, 189));

    float d = 560 - 120 * sinf((t - 60.0f) * 0.07f);
    if (s->sub == 1) d = 640 - 60 * sinf(t * 0.4f);
    float mx_m = 960 - d * 0.55f, mx_h = 960 + d * 0.55f;
    /* Silhouettes in ink & teal facing each other */
    draw_miku_local(mx_m, 525, 175, sinf(t * 1.4f) * 0.03f, t * 2.2f, 0.22f, 0.95f, C_ME, C_INK, 0.35f, 0.25f, 0, 0.95f);
    draw_master_bust(mx_h, 565, 210, C_INK, 0.95f);

    /* Warm cursor outside/inside frame */
    draw_cursor(1620 - fmodf(t * 45.0f, 90.0f), 150, 1.3f, C_ME, 1.0f);
    vtext("MEMORY_001.MOV", fx0 + 30, fy0 + fh + 64, 30, C_INK, 0);
    /* Reel progress bar */
    srect(fx0 + fw - 400, fy0 + fh + 58, 360, 14, C_SUB_DIM);
    srect(fx0 + fw - 400, fy0 + fh + 58, 360 * clamp01((t - 60.0f) / 15.0f), 14, C_ME_DARK);
}

/* 4: M_ESTOP — system alert modal + hazard stripes; sub=2 failing second E-STOP */
static void m_estop(fx_widget_t *cv, float t, const Shot *s) {
    (void)cv;
    float u = clamp01((t - s->t0) / fmaxf(0.05f, s->t1 - s->t0));
    float dt = t - E_STOP1_T;
    if (s->sub == 2) dt = t - s_cues[7]; /* 211.168 */

    /* Hazard stripes background */
    srect(0, 0, 1920, 1080, FX_RGB(18, 10, 14));
    for (int i = -12; i < 44; i++) {
        float off = fmodf(t * 260.0f, 96.0f);
        float x0 = i * 96.0f + off;
        uint32_t c = (s->sub == 2 && (i % 2 == 0)) ? C_SUB_DIM : C_ERR_DARK;
        linew(x0, 0, x0 - 480, 1080, 26, c);
    }

    /* Shaking camera offset */
    float shake_amp = (dt >= 0 && dt < 0.6f) ? (1.0f - dt / 0.6f) * 34.0f : 5.0f;
    if (s->sub == 2) shake_amp = 16.0f;
    float sx = sinf(t * 91.0f) * shake_amp, sy = cosf(t * 77.0f) * shake_amp;

    if (s->sub == 1) {
        float slam = out_back(clamp01(dt / 0.22f));
        float w = 1400 * (0.85f + 0.15f * slam), h = 560;
        float x = 960 - w / 2 + sx, y = 540 - h / 2 + sy;
        srect(x - 16, y - 16, w + 32, h + 32, C_ERR);
        srect(x, y, w, h, FX_RGB(20, 18, 24));
        srect(x, y, w, 66, C_ERR);
        vtext("SYSTEM ALERT  //  EMERGENCY STOP", x + 28, y + 34, 30, C_INK, 0);
        /* Giant exclamation icon */
        triw(x + 145, y + 130, x + 205, y + 130, x + 175, y + 270, C_ERR);
        srect(x + 160, y + 285, 30, 34, C_ERR);
        if (s->line_idx >= 0 && s->line_idx < s_n_lyr) {
            vtext_reveal(s_jp[s->line_idx], x + 280, y + 175, 64, C_YOU, 0, clamp01(dt / 0.2f));
        }
        vtext(s->line_idx >= 0 ? s_zh[s->line_idx] : "", x + 284, y + 265, 30, C_YOU_DIM, 0);
        /* Red progress/lock bars */
        for (int k = 0; k < 18; k++) {
            float bh = 20 + 110 * fabsf(sinf(t * 12.0f + k));
            srect(x + 255 + k * 48, y + h - 80 - bh, 30, bh, k % 4 == 0 ? C_YOU : C_ERR);
        }
        /* Full-screen red alert border pulse */
        float b = 10 + 10 * expf(-7.0f * fmodf(t, 0.25f) / 0.25f);
        srect(0, 0, 1920, b, C_ERR); srect(0, 1080 - b, 1920, b, C_ERR);
        srect(0, 0, b, 1080, C_ERR); srect(1920 - b, 0, b, 1080, C_ERR);
    } else {
        /* Second E-STOP failing: dialog split into 3 drifting slabs, half red dead */
        float w = 1180, h = 520;
        float x = 960 - w / 2 + sx, y = 540 - h / 2 + sy;
        float slip = 30.0f + u * 120.0f;
        for (int slab = 0; slab < 3; slab++) {
            float dir = slab == 1 ? 1.0f : (slab == 0 ? -0.7f : -0.4f);
            float ox = slip * dir, oy = (slab - 1) * 18.0f * u * 3.0f;
            (void)slab;
            /* Draw slab background via explicit rect covering band */
            float sy0 = y + slab * (h / 3) + oy, sh = h / 3;
            srect(x + ox, sy0, w, sh, FX_RGB(24, 20, 25));
            push_clip_px(0, (int)(sy0 * s_ky), s_cw, (int)((sy0 + sh) * s_ky));
            if (slab == 0) {
                srect(x + ox, sy0, w, 52, slab == 0 && u < 0.3f ? C_ERR_DARK : C_SUB_DIM);
                vtext("SYSTEM ALERT  //  E-STOP OVERRIDE FAILED", x + ox + 24, sy0 + 26, 30, C_YOU, 0);
            }
            if (slab == 1) {
                if (s->line_idx >= 0) vtext(s_jp[s->line_idx], x + ox + 180, sy0 + sh * 0.5f, 64, C_YOU, 0);
            }
            if (slab == 2) {
                for (int k = 0; k < 20; k++) {
                    srect(x + ox + 120 + k * 46, sy0 + sh - 30 - (k % 3) * 22, 28, 18 + (k % 3) * 22,
                          (k % 4 == 0) ? C_ERR_DARK : C_SUB_DIM);
                }
            }
            pop_clip_px();
        }
        /* Crack jagged bright lines across dialog */
        linew(x + 420, y - 30, x + 480, y + 200, 5, C_YOU);
        linew(x + 480, y + 200, x + 450, y + 540, 5, C_YOU);
        linew(x + 860, y, x + 910, y + 260, 4, C_ERR);
    }
}

/* 5: M_RAPID — 240 BPM kinetic typography + data columns */
static void m_rapid(fx_widget_t *cv, float t, const Shot *s) {
    (void)cv;
    float u = clamp01((t - s->t0) / fmaxf(0.05f, s->t1 - s->t0));
    int bright_rp = (s->variant % 2 == 1);
    int dark_teal = (s->pal == PAL_CODE) && !bright_rp;
    uint32_t bg = bright_rp ? C_MINT_PAPER : (dark_teal ? FX_RGB(8, 26, 28) : FX_RGB(12, 15, 21));
    srect(0, 0, 1920, 1080, bg);

    /* Data stream columns (geometric bar glyphs, zero string churn) */
    for (int c = 0; c < 44; c++) {
        float cx = c * 44.0f + 8;
        float speed = 900.0f + hash1((uint32_t)c) * 900.0f;
        for (int r = 0; r < 8; r++) {
            float ph = fmodf(hash1((uint32_t)(c * 17 + r * 3)) * 1200.0f + t * speed, 1200.0f) - 80.0f;
            float bh = 10 + 34 * hash1((uint32_t)(c * 5 + r * 13 + (int)(t * 4)));
            uint32_t bc = bright_rp ? (r == 0 ? C_ME_DEEP : FX_RGB(172, 210, 202)) : (r == 0 ? rgba(57, 197, 187, 120) : rgba(57, 197, 187, 34));
            if (t >= E_STOP1_T && r == 2 && c % 7 == 0) bc = rgba(255, 46, 76, 95);
            srect(cx, ph + r * 140, 20, bh, bc);
        }
    }

    int lay = s->variant % 4;
    uint32_t mec = bright_rp ? C_ME_DEEP : (dark_teal ? C_ME_SOFT : C_ME);
    /* Hero kinetic text (whole line slam via per-char clip + stagger) */
    const char *txt = (s->line_idx >= 0 && s->line_idx < s_n_lyr) ? s_jp[s->line_idx] : "";
    int sz = (strlen(txt) > 24) ? 64 : ((strlen(txt) > 14) ? 96 : 144);
    if (s->hero == 0) sz = (strlen(txt) > 20) ? 44 : 64;
    float beat_t = t - floorf(t / 0.25f) * 0.25f;
    float kick = expf(-10.0f * beat_t / 0.25f);
    float dx_off = kick * (lay % 2 ? -22.0f : 22.0f);

    uint32_t tc = bright_rp ? C_INK : ((lay == 3 && s->hero) ? C_YOU : mec);
    if (!bright_rp && s->sub == 1 && s->variant % 5 == 0) tc = C_YOU;

    float tx = 960, ty = 440;
    int align = 1;
    if (lay == 1) { tx = 700 + dx_off; align = 0; }
    else if (lay == 2) { tx = 1220 + dx_off; align = 2; }
    else { tx = 960 + dx_off; align = 1; }

    if (s->hero && txt[0]) {
        vtext_reveal(txt, tx, ty, sz, tc, align, out_cubic(clamp01((t - s->t0) / 0.12f)));
    } else if (txt[0]) {
        vtext_reveal(txt, tx, ty, sz, tc, align, clamp01((t - s->t0) / 0.10f));
    }

    /* Moving diagonal kinetic accent bars + Miku quick silhouette cut-ins on alternate layouts */
    float bx = lerpf(-500.0f, 2200.0f, u);
    linew(bx - 300, 1080, bx + 100, 0, 24, mec);
    linew(bx - 260, 1080, bx + 140, 0, 8, C_YOU);

    if (lay == 1) draw_miku_local(1560, 600, 185, sinf(t * 5.0f) * 0.12f, t * 8.0f, 0.6f, 1.05f, mec, C_YOU, 1.1f, 0.8f, 0, 0.85f);
    else if (lay == 2) draw_miku_local(330, 610, 175, -sinf(t * 5.0f) * 0.12f, t * 8.0f, 0.6f, 1.05f, mec, C_YOU, 0.8f, 1.1f, 1, 0.85f);
    else if (lay == 0 && s->hero == 0) draw_miku_local(960, 735, 145, sinf(t * 4.0f) * 0.08f, t * 7.0f, 0.45f, 0.95f, mec, C_YOU, 1.2f, 1.2f, 0, 0.85f);
}

/* 6: M_CODE — 0/1 digital streams & pixel erasure of silhouette */
static void m_code(fx_widget_t *cv, float t, const Shot *s) {
    (void)cv;
    srect(0, 0, 1920, 1080, s->pal == PAL_ERROR ? FX_RGB(18, 10, 14) : FX_RGB(8, 22, 24));

    /* 0/1 columns using ONLY two cached single-char strings ("0", "1") at fixed color & size */
    for (int c = 0; c < 42; c++) {
        float cx = 20 + c * 45.0f;
        float speed = 260.0f + hash1((uint32_t)c * 11u) * 260.0f;
        for (int r = 0; r < 12; r++) {
            float yy = fmodf(hash1((uint32_t)(c * 23 + r)) * 1300.0f + t * speed, 1250.0f) - 80.0f + r * 3.0f;
            /* stagger rows deterministically */
            float y0 = fmodf((float)r * 108.0f + t * speed + hash1((uint32_t)c) * 400.0f, 1200.0f) - 60.0f;
            (void)yy;
            int bit = hash1((uint32_t)(c * 97 + r * 13 + (int)(t * 6))) > 0.5f ? 1 : 0;
            if (c % 3 != 0) {
                uint32_t cc = (r == 0) ? C_ME : rgba(57, 197, 187, 0); /* text must be opaque FX_RGB */
                if (r == 0) cc = C_ME;
                else cc = (bit ? FX_RGB(31, 104, 102) : FX_RGB(24, 72, 72));
                vtext(bit ? "1" : "0", cx, y0, 22, cc, 0);
            } else {
                /* Non-text geometric bars mixed in to break monotony */
                srect(cx + 4, y0 - 8, 14, 20, FX_RGB(24, 72, 72));
            }
        }
    }

    /* Pixel-erasure mask of Miku silhouette: vertical reveal / dissolve blocks over time */
    float er = clamp01((t - s->t0) / fmaxf(0.2f, (s->t1 - s->t0))) * (s->sub == 1 ? 1.2f : 0.7f);
    er = clamp01(er + (s->sub == 1 ? 0.25f : 0.05f));
    float mec_x = (s->sub == 2) ? 960.0f : 860.0f;
    uint32_t bodyc = s->sub == 2 ? C_SUB : C_ME;

    /* Draw her in horizontal strips that progressively shift and drop out (pixel erase) */
    float cell = 18.0f;
    for (int row = 0; row < 34; row++) {
        float ry = 180 + row * cell;
        for (int colb = 0; colb < 28; colb++) {
            float rx = mec_x - 250 + colb * cell;
            float h = hash1((uint32_t)(row * 31 + colb * 7 + 3));
            if (h < er) continue; /* erased cell */
            /* Keep silhouette shape by checking rough body envelope */
            float dx = (rx - mec_x) / 120.0f, dy = (ry - 480.0f) / 290.0f;
            if (dx * dx + dy * dy > 1.1f && !(fabsf(dx) > 1.0f && ry < 540.0f && fabsf(dx) < 2.2f)) continue;
            float jitter = (er > 0.35f && h > er - 0.15f) ? sinf(t * 40.0f + colb) * 18.0f : 0.0f;
            srect(rx + jitter, ry, cell - 2, cell - 2, bodyc);
        }
    }

    if (s->sub == 2) {
        /* Fatal error fracture frame */
        float dx = sinf(t * 73.0f) * 14.0f;
        srect(130 + dx, 110, 1660, 88, C_ERR_DARK);
        if (s->line_idx >= 0) vtext_reveal(s_jp[s->line_idx], 960 + dx, 152, 44, C_YOU, 1, clamp01((t - s->t0) / 0.2f));
        for (int k = 0; k < 26; k++) {
            float ph = fmodf(t * 0.9f + hash1((uint32_t)k), 1.0f);
            float px = 360 + hash1((uint32_t)(k * 17)) * 1200 + ph * 80;
            float py = 900 - ph * 820;
            srect(px, py, 10 + 20 * hash1((uint32_t)k), 10, ph < 0.4f ? C_ERR : C_SUB);
        }
    } else if (s->hero && s->line_idx >= 0) {
        vtext_reveal(s_jp[s->line_idx], 960, 900, 44, C_YOU, 1, clamp01((t - s->t0) / 0.25f));
    }
}

/* 7: M_FAREWELL — 10 sayonara syllables as expanding rings + wave, then shrink & black */
static void m_farewell(fx_widget_t *cv, float t, const Shot *s) {
    (void)cv;
    if (s->sub == 2) {
        /* Pure black power-off (intentional still black) */
        srect(0, 0, 1920, 1080, C_BLACK);
        return;
    }
    srect(0, 0, 1920, 1080, C_DEEP);
    float slow = clamp01((277.5f - t) / 8.0f); /* 1 -> 0 wave slows down to rest */
    float hair_spd = lerpf(0.55f, 2.6f, slow);
    float hair_amp = lerpf(0.08f, 0.35f, slow);
    float wave_arm = s->sub == 1 ? 1.55f : (1.25f + sinf(t * 4.0f * slow) * 0.35f * slow); /* right hand raised waving */

    int hits = count_syllables(s_say, s_n_say, t);
    /* Expanding rings for each sayonara syllable that happened within last 6s */
    for (int i = 0; i < s_n_say; i++) {
        float dt = t - s_say[i];
        if (dt < 0 || dt > 6.5f) continue;
        float k = dt / 6.5f;
        float r = 60 + 620 * out_cubic(k);
        float a = (1.0f - k) * 0.85f;
        ringw(960, 480, r, 11.0f * (1.0f - k * 0.65f), (a > 0.45f ? C_YOU : rgba(242, 232, 213, (int)(220 * a))), 64);
        if (i == hits - 1 && dt < 0.35f) {
            circw(960, 480, 95 * (1.0f - dt / 0.35f), rgba(57, 197, 187, 60));
        }
    }

    if (s->sub == 0) {
        /* Miku center, waving gently as syllables progress; silhouette dims stepwise with sayonara progress */
        float dim_step = (float)hits / 10.0f;
        uint32_t body = (dim_step < 0.4f) ? C_ME : (dim_step < 0.8f ? C_ASH_ME : C_SUB);
        circw(960, 470, 350, rgba(57, 197, 187, 18));
        draw_miku_local(960, 555, 190, sinf(t * 0.8f) * 0.04f, t * hair_spd, hair_amp, 1.0f, body, C_YOU, 0.25f, wave_arm, 0, 0.95f);

        /* Rising warm dust motes */
        for (int i = 0; i < 80; i++) {
            float ph = fmodf(t * (0.22f + 0.18f * hash1((uint32_t)i)) + hash1((uint32_t)(i * 7)), 1.0f);
            float px = 560 + hash1((uint32_t)(i * 13)) * 800 + sinf(t + i) * 18;
            float py = 880 - ph * 780;
            srect(px, py, 5, 5, ph < 0.5f ? C_YOU : C_ME);
        }
    } else {
        /* Sub==1: shrinking final halo */
        float rem = clamp01((DEAD_T - t) / (DEAD_T - (DEAD_T - 4.5f)));
        float r = 20 + 280 * rem;
        ringw(960, 500, r, 4.0f, C_YOU, 48);
        ringw(960, 500, r * 0.62f, 2.5f, C_ASH_ME, 40);
        circw(960, 500, 4 + 14 * rem, C_ME_DARK);
        for (int i = 0; i < 24; i++) {
            float a = i * 0.26f + t * 0.12f;
            float rr = r * (0.5f + 0.6f * hash1((uint32_t)i));
            srect(960 + cosf(a) * rr, 500 + sinf(a) * rr, 3, 3, C_SUB);
        }
    }
}

/* ---------- Subtitle band & frame ---------- */
static void draw_subtitles(float t, const Shot *s) {
    int li = active_line(t);
    /* Subtitle band solid bar from y=952 to 1080 */
    srect(0, 952, 1920, 128, C_DEEP);
    srect(0, 952, 1920, 2, FX_RGB(32, 56, 60));
    if (s->pal == PAL_DEAD || (s->sub == 2 && s->motif == M_FAREWELL)) {
        return; /* never show lyrics on pure black power-off */
    }
    if (li < 0 || li >= s_n_lyr) return;

    if (s->hero && s->line_idx == li) {
        /* Hero already shows Japanese line: bottom band shows Chinese translation only (centered) */
        if (s_zh[li][0]) vtext(s_zh[li], 960, 1010, 30, C_YOU_DIM, 1);
    } else {
        float lt = s_lt[li][0];
        float next_t = (li + 1 < s_n_lyr) ? s_lt[li + 1][0] : 285.0f;
        float end = fminf(fmaxf(s_lt[li][2], lt + s_lt[li][1]), next_t - 0.015f);
        float frac = clamp01((t - lt) / fmaxf(0.05f, end - lt));
        vtext(s_jp[li], 960, 986, 30, C_YOU, 1);
        vtext(s_zh[li], 960, 1044, 22, C_YOU_DIM, 1);
        fxtk_font_set_size(snap_font_size((int)roundf(30 * s_kx)));
        float tw_v = fx_text_width(s_jp[li]) / s_kx;
        srect(960 - tw_v * 0.5f, 1014, tw_v * frac, 3, (t >= E_STOP1_T && s->pal == PAL_ERROR) ? C_ERR : C_ME);
    }
}

static void load_data(void) {
    const char *dir = getenv("MIKU_DIR");
    char path[512];
    if (!dir) dir = ".";

    snprintf(path, sizeof(path), "%s/assets/mv_tables.bin", dir);
    FILE *f = fopen(path, "rb");
    if (!f) { fprintf(stderr, "[miku_fxtk] cannot open %s\n", path); exit(2); }
    DataHead h;
    if (fread(&h, sizeof(h), 1, f) != 1) exit(2);
    s_n_lyr = h.n_lyr; s_n_notes = h.n_notes; s_n_mou = h.n_mou; s_n_say = h.n_say;
    s_n_shots = h.n_shots; s_n_env = h.n_env; s_env_hz = h.env_hz;
    s_lt = malloc(sizeof(*s_lt) * s_n_lyr);
    s_notes = malloc(sizeof(*s_notes) * s_n_notes);
    s_mou = malloc(sizeof(float) * s_n_mou);
    s_say = malloc(sizeof(float) * s_n_say);
    s_env = malloc(sizeof(float) * s_n_env * 4);
    s_shots = malloc(sizeof(Shot) * s_n_shots);
    if (fread(s_cues, sizeof(float), 10, f) != 10) exit(2);
    if (fread(s_lt, sizeof(*s_lt), s_n_lyr, f) != (size_t)s_n_lyr) exit(2);
    if (fread(s_notes, sizeof(*s_notes), s_n_notes, f) != (size_t)s_n_notes) exit(2);
    if (fread(s_mou, sizeof(float), s_n_mou, f) != (size_t)s_n_mou) exit(2);
    if (fread(s_say, sizeof(float), s_n_say, f) != (size_t)s_n_say) exit(2);
    if (fread(s_env, sizeof(float), s_n_env * 4, f) != (size_t)(s_n_env * 4)) exit(2);
    if (fread(s_shots, sizeof(Shot), s_n_shots, f) != (size_t)s_n_shots) exit(2);
    fclose(f);

    snprintf(path, sizeof(path), "%s/assets/lyrics_lines.txt", dir);
    FILE *lf = fopen(path, "rb");
    if (!lf) { fprintf(stderr, "[miku_fxtk] cannot open lyrics_lines.txt\n"); exit(2); }
    int li = 0;
    char line[1024];
    while (li < N_LYRICS && fgets(line, sizeof(line), lf)) {
        size_t Ln = strlen(line);
        while (Ln > 0 && (line[Ln - 1] == '\n' || line[Ln - 1] == '\r')) line[--Ln] = 0;
        char *tab = strchr(line, '\t');
        if (tab) { *tab = 0; snprintf(s_zh[li], sizeof(s_zh[li]), "%s", tab + 1); }
        snprintf(s_jp[li], sizeof(s_jp[li]), "%s", line);
        li++;
    }
    fclose(lf);

    for (int i = 0; i < 64; i++) {
        snprintf(s_log_str[i], sizeof(s_log_str[i]), "SLOT_%02d   0x%04X OK", i, 0x1000 + i * 37);
    }
}



/* ---------- Subtitle band & frame ---------- */
static void draw_scene_full(fx_widget_t *cv, const Shot *s, float t, int with_sub) {
    cam_at(t, s);
    switch (s->motif) {
        case M_BOOT: m_boot(cv, t, s); break;
        case M_EDITOR: m_editor(cv, t, s); break;
        case M_PLATE: m_plate(cv, t, s); break;
        case M_MEMORY: m_memory(cv, t, s); break;
        case M_ESTOP: m_estop(cv, t, s); break;
        case M_RAPID: m_rapid(cv, t, s); break;
        case M_CODE: m_code(cv, t, s); break;
        case M_FAREWELL: m_farewell(cv, t, s); break;
        default: m_editor(cv, t, s); break;
    }
    if (with_sub) draw_subtitles(t, s);
}

