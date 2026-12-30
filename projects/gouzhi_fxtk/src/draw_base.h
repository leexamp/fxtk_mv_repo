/* draw_base.h — gouzhi_fxtk primitives, palette & geometry icons (fxtk sokol: premixed RGB only) */
#pragma once
#include "fxtk.h"
#include "fxtk_desktop.h"
#include "fxtk_backends.h"
#include "gz_data.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Palette: plum night / cream letter paper / rose pink / champagne gold / seal wine */
#define C_PLUM        FX_RGB(34, 23, 38)
#define C_PLUM2       FX_RGB(52, 33, 56)
#define C_PLUM_D      FX_RGB(22, 15, 26)
#define C_CREAM       FX_RGB(255, 243, 230)
#define C_PAPER       FX_RGB(255, 243, 230)
#define C_PAPER_D     FX_RGB(236, 218, 196)
#define C_PAPER_SH    FX_RGB(210, 188, 162)
#define C_GOLD_PAPER  FX_RGB(251, 232, 198)
#define C_INK_D       FX_RGB(46, 27, 38)
#define C_ROSE        FX_RGB(255, 107, 149)
#define C_ROSE_H      FX_RGB(255, 156, 184)
#define C_ROSE_D      FX_RGB(168, 52, 88)
#define C_WARM        FX_RGB(59, 30, 50)
#define C_WINE        FX_RGB(53, 19, 31)
#define C_SEAL        FX_RGB(206, 42, 70)
#define C_GOLD        FX_RGB(242, 184, 75)
#define C_GOLD_H      FX_RGB(255, 214, 128)
#define C_GOLD_D      FX_RGB(168, 114, 34)
#define C_DROP_C      FX_RGB(124, 202, 216)
#define C_GREY        FX_RGB(168, 150, 162)
#define C_GREY_D      FX_RGB(92, 78, 92)
#define C_PLAIN_BG    FX_RGB(239, 229, 227)
#define C_WHITE       FX_RGB(255, 252, 248)

static float s_cw = 1920.0f, s_ch = 1080.0f, s_kx = 1.0f, s_ky = 1.0f;
static float g_vw = 1920.0f, g_vh = 1080.0f, g_t = 0.0f;
static float cam_fx = 960.0f, cam_fy = 540.0f, cam_z = 1.0f;
static int cam_apply = 1;

static float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static float clamp01(float v) { return clampf(v, 0.0f, 1.0f); }
static float lerpf(float a, float b, float k) { return a + (b - a) * k; }
static float smoothk(float u) { u = clamp01(u); return u * u * (3 - 2 * u); }
static float out_cubic(float u) { u = clamp01(u); float x = 1 - u; return 1 - x * x * x; }
static float out_back(float u) { u = clamp01(u); float c1 = 1.70158f, c3 = c1 + 1.0f, x = u - 1; return 1 + c3 * x * x * x + c1 * x * x; }
static float hash1(uint32_t n) {
    n = (n ^ 61u) ^ (n >> 16); n *= 9u; n = n ^ (n >> 4); n *= 0x27d4eb2du; n = n ^ (n >> 15);
    return (float)(n & 0xFFFFFFu) / 16777216.0f;
}
static uint32_t mixc(uint32_t c1, uint32_t c2, float k) {
    k = clamp01(k);
    int r = (int)(((c1 >> 16) & 255) * (1 - k) + ((c2 >> 16) & 255) * k);
    int g = (int)(((c1 >> 8) & 255) * (1 - k) + ((c2 >> 8) & 255) * k);
    int b = (int)((c1 & 255) * (1 - k) + (c2 & 255) * k);
    return FX_RGB(r, g, b);
}

static void setup_canvas_scaled(int cw, int ch, float vw, float vh) {
    if (cw < 8) cw = 8; if (ch < 8) ch = 8;
    s_cw = cw; s_ch = ch; g_vw = vw; g_vh = vh;
    s_kx = (float)cw / vw; s_ky = (float)ch / vh;
}
static void setup_canvas(int cw, int ch) { setup_canvas_scaled(cw, ch, (float)cw, (float)ch); }

static float stage_x(float x) { return cam_apply ? 960.0f + (x - cam_fx) * cam_z : x; }
static float stage_y(float y) { return cam_apply ? 540.0f + (y - cam_fy) * cam_z : y; }
#define SX(x) stage_x(x)
#define SY(y) stage_y(y)
#define SC(r) ((cam_apply ? cam_z : 1.0f) * (r))

static int s_cstack[24][4], s_csp = 0;
static void reset_clip(void) { fx_set_clip(0, 0, (int)s_cw - 1, (int)s_ch - 1); }
static void stack_reset_clip(void) { s_csp = 0; reset_clip(); }
static void push_clip_px(int x0, int y0, int x1, int y1) {
    int px0 = 0, py0 = 0, px1 = (int)s_cw - 1, py1 = (int)s_ch - 1;
    if (s_csp > 0) { int *p = s_cstack[s_csp - 1]; px0 = p[0]; py0 = p[1]; px1 = p[2]; py1 = p[3]; }
    if (x0 < px0) x0 = px0; if (y0 < py0) y0 = py0;
    if (x1 > px1) x1 = px1; if (y1 > py1) y1 = py1;
    if (x1 < x0) x1 = x0; if (y1 < y0) y1 = y0;
    if (s_csp < 24) { s_cstack[s_csp][0] = x0; s_cstack[s_csp][1] = y0; s_cstack[s_csp][2] = x1; s_cstack[s_csp][3] = y1; s_csp++; }
    fx_set_clip(x0, y0, x1, y1);
}
static void push_clip_v(float x0, float y0, float x1, float y1) {
    push_clip_px((int)floorf(x0 * s_kx), (int)floorf(y0 * s_ky), (int)ceilf(x1 * s_kx), (int)ceilf(y1 * s_ky));
}
static void pop_clip_px(void) {
    if (s_csp > 0) s_csp--;
    if (s_csp > 0) { int *p = s_cstack[s_csp - 1]; fx_set_clip(p[0], p[1], p[2], p[3]); }
    else reset_clip();
}

static void srect(float x, float y, float w, float h, uint32_t col) {
    if (w <= 0.05f || h <= 0.05f) return;
    fx_set_color(col);
    fx_fill_rect((int)floorf(x * s_kx), (int)floorf(y * s_ky), (int)ceilf((x + w) * s_kx) - 1, (int)ceilf((y + h) * s_ky) - 1);
}
static void rframe(float x, float y, float w, float h, float th, uint32_t col) {
    srect(x, y, w, th, col); srect(x, y + h - th, w, th, col);
    srect(x, y, th, h, col); srect(x + w - th, y, th, h, col);
}
static void triw(float x1, float y1, float x2, float y2, float x3, float y3, uint32_t col) {
    fx_set_color(col);
    fx_fill_triangle((int)lroundf(x1 * s_kx), (int)lroundf(y1 * s_ky), (int)lroundf(x2 * s_kx), (int)lroundf(y2 * s_ky), (int)lroundf(x3 * s_kx), (int)lroundf(y3 * s_ky));
}
static void quadw(float ax, float ay, float bx, float by, float cx, float cy, float dx, float dy, uint32_t col) {
    triw(ax, ay, bx, by, dx, dy, col); triw(bx, by, cx, cy, dx, dy, col);
}
static void linew(float x1, float y1, float x2, float y2, float th, uint32_t col) {
    float dx = x2 - x1, dy = y2 - y1, l = sqrtf(dx * dx + dy * dy);
    if (l < 0.05f) return;
    float nx = -dy / l * th * 0.5f, ny = dx / l * th * 0.5f;
    quadw(x1 + nx, y1 + ny, x2 + nx, y2 + ny, x2 - nx, y2 - ny, x1 - nx, y1 - ny, col);
}
static void dash_line(float x1, float y1, float x2, float y2, float th, float seg, uint32_t col) {
    float dx = x2 - x1, dy = y2 - y1, l = sqrtf(dx * dx + dy * dy);
    if (l < 1.0f) return;
    int n = (int)(l / (seg * 2.0f));
    for (int i = 0; i <= n; i++) {
        float t0 = (i * seg * 2.0f) / l, t1 = fminf(1.0f, (i * seg * 2.0f + seg) / l);
        if (t0 < t1) linew(lerpf(x1, x2, t0), lerpf(y1, y2, t0), lerpf(x1, x2, t1), lerpf(y1, y2, t1), th, col);
    }
}
static void circw(float cx, float cy, float r, uint32_t col) {
    if (r < 0.6f) return;
    float rs = r * s_kx;
    if (rs < 6.0f) { fx_set_color(col); fx_fill_circle((int)lroundf(cx * s_kx), (int)lroundf(cy * s_ky), (int)lroundf(rs)); return; }
    const int N = 30;
    for (int i = 0; i < N; i++) {
        float a0 = (float)i / N * 6.2831853f, a1 = (float)(i + 1) / N * 6.2831853f;
        triw(cx, cy, cx + cosf(a0) * r, cy + sinf(a0) * r, cx + cosf(a1) * r, cy + sinf(a1) * r, col);
    }
}
static void ellipse_rot(float cx, float cy, float rx, float ry, float ang, uint32_t col) {
    float ca = cosf(ang), sa = sinf(ang);
    const int N = 32;
    for (int i = 0; i < N; i++) {
        float a0 = i * 6.2831853f / N, a1 = (i + 1) * 6.2831853f / N;
        float x0 = cosf(a0) * rx, y0 = sinf(a0) * ry, x1 = cosf(a1) * rx, y1 = sinf(a1) * ry;
        triw(cx, cy, cx + x0 * ca - y0 * sa, cy + x0 * sa + y0 * ca, cx + x1 * ca - y1 * sa, cy + x1 * sa + y1 * ca, col);
    }
}
static void ring_seg(float cx, float cy, float r, float th, float a0, float a1, uint32_t col, int segs) {
    if (r < 2.0f || th <= 0.1f) return;
    float r_in = fmaxf(1.0f, r - th);
    for (int i = 0; i < segs; i++) {
        float b0 = a0 + (a1 - a0) * i / segs, b1 = a0 + (a1 - a0) * (i + 1) / segs;
        float cb0 = cosf(b0), sb0 = sinf(b0), cb1 = cosf(b1), sb1 = sinf(b1);
        quadw(cx + cb0 * r, cy + sb0 * r, cx + cb1 * r, cy + sb1 * r, cx + cb1 * r_in, cy + sb1 * r_in, cx + cb0 * r_in, cy + sb0 * r_in, col);
    }
}
static void ringw(float cx, float cy, float r, float th, uint32_t col, int segs) {
    ring_seg(cx, cy, r, th, 0, 6.2831853f, col, segs);
}

static int snap_font(int sz) {
    static const int S[7] = { 16, 24, 34, 48, 68, 100, 144 };
    int best = S[0], bd = 999999;
    for (int i = 0; i < 7; i++) { int d = abs(sz - S[i]); if (d < bd) { bd = d; best = S[i]; } }
    return best;
}
static void text_metrics(const char *s, float x, float y, int vsz, int align, int *px, int *py, int *pw, int *pdev) {
    int dsz = snap_font((int)lroundf(vsz * s_kx));
    fxtk_font_set_size(dsz);
    int w = fx_text_width(s);
    float fx = x * s_kx;
    if (align == 1) fx -= w * 0.5f; else if (align == 2) fx -= w;
    float fy = y * s_ky - dsz * 0.74f;
    *px = (int)lroundf(fx); *py = (int)lroundf(fy); *pw = w; *pdev = dsz;
}
static void txt(const char *s, float x, float y, int sz, uint32_t col, int align) {
    if (!s || !s[0]) return;
    int px, py, pw, pdev;
    text_metrics(s, x, y, sz, align, &px, &py, &pw, &pdev);
    fx_draw_text_c(px, py, s, col, FX_TEXT_NOBG);
}
static void txt_reveal(const char *s, float x, float y, int sz, uint32_t col, int align, float frac) {
    if (!s || !s[0] || frac <= 0.0f) return;
    if (frac >= 0.999f) { txt(s, x, y, sz, col, align); return; }
    int px, py, pw, pdev;
    text_metrics(s, x, y, sz, align, &px, &py, &pw, &pdev);
    push_clip_px(px - 4, py - 4, px + (int)(pw * clamp01(frac)) + 4, py + pdev + 14);
    fx_draw_text_c(px, py, s, col, FX_TEXT_NOBG);
    pop_clip_px();
}
static void txt_karaoke(const char *s, float x, float y, int sz, uint32_t dimc, uint32_t brc, int align, float frac) {
    txt(s, x, y, sz, dimc, align);
    if (frac > 0.01f) txt_reveal(s, x, y, sz, brc, align, frac);
}

/* Precomputed strings */
static char s_pct_lbl[110][12], s_num2[120][8], s_round[64][24], s_ang_lbl[24][16];
static void init_strings(void) {
    for (int i = 0; i < 110; i++) snprintf(s_pct_lbl[i], 12, "%d%%", i);
    for (int i = 0; i < 120; i++) snprintf(s_num2[i], 8, "%02d", i);
    for (int i = 0; i < 64; i++) snprintf(s_round[i], 24, "No. %02d", i + 1);
    for (int i = 0; i < 24; i++) snprintf(s_ang_lbl[i], 16, "DAY %02d", i * 30);
}

static float env_band(float t, int band) {
    float pos = t * ENV_HZ;
    int i = (int)floorf(pos); float r = pos - i;
    if (i < 0) i = 0; if (i >= N_ENV - 1) i = N_ENV - 2;
    if (i < 0) return 0.0f;
    return lerpf(S_ENV[i][band], S_ENV[i + 1][band], r);
}
static float kick_pulse(float t) {
    int lo = 0, hi = N_KICKS - 1, ans = -1;
    while (lo <= hi) { int m = (lo + hi) >> 1; if (KICK_T[m] <= t) { ans = m; lo = m + 1; } else hi = m - 1; }
    if (ans < 0) return 0.0f;
    float dt = t - KICK_T[ans];
    return (dt < 0 || dt > 0.5f) ? 0.0f : expf(-dt * 12.0f);
}
static long beat_index(float t) { return (long)floorf((t - BEAT_ORIGIN) / BEAT_SEC); }
static float beat_phase(float t) { float b = (t - BEAT_ORIGIN) / BEAT_SEC; return b - floorf(b); }

static int find_shot(float t) {
    int lo = 0, hi = N_SHOTS - 1, ans = 0;
    while (lo <= hi) { int m = (lo + hi) >> 1; if (S_SHOTS[m].t0 <= t + 1e-5f) { ans = m; lo = m + 1; } else hi = m - 1; }
    return ans;
}
static void cam_for_shot(const Shot *s, float t, float *dx, float *dy) {
    float u = smoothk((t - s->t0) / fmaxf(0.05f, s->t1 - s->t0));
    cam_fx = lerpf(s->fx0, s->fx1, u); cam_fy = lerpf(s->fy0, s->fy1, u);
    cam_z = lerpf(s->z0, s->z1, u) * (1.0f + 0.007f * sinf(t * 1.7f)) + kick_pulse(t) * 0.01f;
    if (dx) *dx = (960.0f - cam_fx) * 0.12f;
    if (dy) *dy = (540.0f - cam_fy) * 0.12f;
}

/* ---------- Vector love-letter icons ---------- */
static void heart_pt(float u, float *hx, float *hy) {
    float t = u * 6.283185307f, s = sinf(t), c = cosf(t);
    *hx = 16.0f * s * s * s / 17.0f;
    *hy = -(13.0f * c - 5.0f * cosf(2 * t) - 2.0f * cosf(3 * t) - cosf(4 * t)) / 17.0f - 0.12f;
}
static void draw_heart(float cx, float cy, float r, uint32_t col) {
    /* Filled parametric heart via horizontal strip slices or triangles fan to centroid approximation */
    float px0, py0, px1, py1;
    heart_pt(0.0f, &px0, &py0);
    for (int i = 1; i <= 48; i++) {
        heart_pt((float)i / 48.0f, &px1, &py1);
        /* Fan from interior lower-center point to avoid self-intersection shading gaps */
        triw(cx, cy - r * 0.05f, cx + px0 * r, cy + py0 * r, cx + px1 * r, cy + py1 * r, col);
        px0 = px1; py0 = py1;
    }
}
static void draw_star4(float cx, float cy, float r, uint32_t col) {
    triw(cx, cy - r, cx - r * 0.2f, cy, cx + r * 0.2f, cy, col);
    triw(cx, cy + r, cx - r * 0.2f, cy, cx + r * 0.2f, cy, col);
    triw(cx - r, cy, cx, cy - r * 0.2f, cx, cy + r * 0.2f, col);
    triw(cx + r, cy, cx, cy - r * 0.2f, cx, cy + r * 0.2f, col);
}
static void draw_crescent(float cx, float cy, float r, uint32_t col, uint32_t bg) {
    circw(cx, cy, r, col);
    circw(cx + r * 0.46f, cy - r * 0.18f, r * 0.84f, bg);
}
/* Two interlocked rings (rose A left, gold B right) with woven over-under effect */
static void draw_rings_linked(float cx, float cy, float sep, float r, float th, uint32_t cA, uint32_t cB, uint32_t bg, int linked) {
    float ax = cx - sep * 0.5f, bx = cx + sep * 0.5f;
    ringw(ax, cy, r, th, cA, 72);
    ringw(bx, cy, r, th, cB, 72);
    if (linked) {
        /* Overlap crossings at x=cx: y offsets */
        float d = sep;
        if (d < 2 * r) {
            float yo = sqrtf(fmaxf(0.0f, r * r - (d * 0.5f) * (d * 0.5f)));
            /* Redraw segment of B over A at bottom crossing, A over B at top crossing for true chain link */
            float a_top = atan2f(-yo, -d * 0.5f) - 0.22f, a_top2 = atan2f(-yo, -d * 0.5f) + 0.22f;
            ring_seg(ax, cy, r + th * 0.5f, th, a_top, a_top2, cA, 5);
            float a_bot = atan2f(yo, d * 0.5f) - 0.22f, a_bot2 = atan2f(yo, d * 0.5f) + 0.22f;
            ring_seg(bx, cy, r + th * 0.5f, th, a_bot, a_bot2, cB, 5);
        }
    } else {
        /* faint background eraser under rings if desired: keep clean */
        (void)bg;
    }
}
static void draw_bow(float cx, float cy, float s, uint32_t col) {
    /* Ribbon tails */
    quadw(cx - 6 * s, cy + 6 * s, cx - 46 * s, cy + 78 * s, cx - 26 * s, cy + 82 * s, cx + 2 * s, cy + 16 * s, col);
    quadw(cx + 6 * s, cy + 6 * s, cx + 46 * s, cy + 78 * s, cx + 26 * s, cy + 82 * s, cx - 2 * s, cy + 16 * s, col);
    /* Loops as ellipses tilted */
    ellipse_rot(cx - 38 * s, cy - 10 * s, 36 * s, 24 * s, -0.35f, col);
    ellipse_rot(cx + 38 * s, cy - 10 * s, 36 * s, 24 * s, 0.35f, col);
    circw(cx, cy, 15 * s, col);
}
