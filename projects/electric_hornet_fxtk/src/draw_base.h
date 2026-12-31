/* draw_base.h — Dream Away fxtk multi-window primitives (Linux & Windows MinGW safe) */
#pragma once
#include "fxtk.h"
#include "fxtk_desktop.h"
#include "fxtk_backends.h"
#include "eh_data.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Prism Dream palette */
#define C_NIGHT       FX_RGB(11, 14, 30)
#define C_NIGHT2      FX_RGB(27, 33, 66)
#define C_VOID        FX_RGB(5, 7, 19)
#define C_CYAN        FX_RGB(92, 225, 230)
#define C_CYAN_HI     FX_RGB(201, 251, 255)
#define C_CYAN_D      FX_RGB(42, 128, 152)
#define C_PINK        FX_RGB(255, 126, 182)
#define C_PINK_HI     FX_RGB(255, 214, 234)
#define C_PINK_D      FX_RGB(150, 52, 104)
#define C_GOLD        FX_RGB(255, 216, 102)
#define C_GOLD_HI     FX_RGB(255, 242, 190)
#define C_GOLD_D      FX_RGB(176, 124, 40)
#define C_VIOLET      FX_RGB(180, 107, 255)
#define C_VIOLET_D    FX_RGB(82, 44, 150)
#define C_TEXT        FX_RGB(246, 248, 255)
#define C_SUB         FX_RGB(166, 180, 226)
#define C_MUTE        FX_RGB(61, 74, 122)
#define C_MILK        FX_RGB(242, 245, 252)
#define C_MILK2       FX_RGB(220, 232, 250)
#define C_INK         FX_RGB(16, 21, 40)
#define C_INK_SUB     FX_RGB(74, 85, 120)

static float s_cw = 1920.0f, s_ch = 1080.0f, s_kx = 1.0f, s_ky = 1.0f;
static float g_t = 0.0f;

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

static void setup_canvas(int cw, int ch, float vw, float vh) {
    if (cw < 8) cw = 8; if (ch < 8) ch = 8;
    s_cw = (float)cw; s_ch = (float)ch;
    s_kx = s_cw / vw; s_ky = s_ch / vh;
}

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
    const int N = 26;
    for (int i = 0; i < N; i++) {
        float a0 = (float)i / N * 6.2831853f, a1 = (float)(i + 1) / N * 6.2831853f;
        triw(cx, cy, cx + cosf(a0) * r, cy + sinf(a0) * r, cx + cosf(a1) * r, cy + sinf(a1) * r, col);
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
static void star4(float cx, float cy, float r, uint32_t col) {
    float pts[8][2];
    for (int k = 0; k < 8; k++) {
        float a = k * 3.14159265f / 4.0f - 1.5707963f;
        float rr = (k % 2 == 0) ? r : r * 0.26f;
        pts[k][0] = cx + cosf(a) * rr; pts[k][1] = cy + sinf(a) * rr;
    }
    for (int k = 1; k < 7; k++) triw(pts[0][0], pts[0][1], pts[k][0], pts[k][1], pts[k + 1][0], pts[k + 1][1], col);
}

/* 16 spectral rainbow colors (violet -> blue -> cyan -> green -> gold -> red -> pink) */
static const uint32_t SPEC[16] = {
    FX_RGB(146, 86, 255), FX_RGB(102, 104, 255), FX_RGB(64, 148, 255), FX_RGB(46, 198, 255),
    FX_RGB(56, 228, 214), FX_RGB(86, 238, 152), FX_RGB(148, 240, 96), FX_RGB(214, 240, 76),
    FX_RGB(255, 226, 78), FX_RGB(255, 190, 68), FX_RGB(255, 140, 68), FX_RGB(255, 96, 92),
    FX_RGB(255, 70, 118), FX_RGB(255, 82, 166), FX_RGB(232, 96, 224), FX_RGB(186, 108, 255),
};
static uint32_t spec_c(float u) {
    float f = clamp01(u) * 15.0f;
    int i = (int)floorf(f); if (i > 14) i = 14;
    return mixc(SPEC[i], SPEC[i + 1], f - i);
}

static float env_val(const unsigned char *arr, float t) {
    float pos = t * (float)ENV_FPS;
    int i = (int)floorf(pos); float r = pos - i;
    if (i < 0) { i = 0; r = 0; }
    if (i >= N_ENV - 1) return arr[N_ENV - 1] / 255.0f * 1.5f;
    return (arr[i] * (1.0f - r) + arr[i + 1] * r) / 255.0f * 1.5f;
}
static float kick_pulse(float t) {
    float bp = (t - BEAT_ORIGIN) / BEAT_SEC;
    float ph = bp - floorf(bp);
    return expf(-ph * 5.2f);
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
