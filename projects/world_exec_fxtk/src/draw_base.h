/* draw_base.h — primitives, palette discipline, text cache discipline, icons (shared by all windows) */
#pragma once
#include "fxtk.h"
#include "fxtk_desktop.h"
#include "fxtk_backends.h"
#include "mv_data.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Palette colours (pure RGB; alpha pre-mixed manually because sokol driver forces vertex alpha to 1) */
#define C_INK        FX_RGB(10, 13, 18)
#define C_INK2       FX_RGB(16, 21, 29)
#define C_PANEL      FX_RGB(23, 30, 41)
#define C_PANEL2     FX_RGB(32, 41, 54)
#define C_CREAM      FX_RGB(242, 232, 213)
#define C_CREAM_D    FX_RGB(170, 160, 142)
#define C_PAPER      FX_RGB(234, 224, 204)
#define C_PAPER_D    FX_RGB(210, 198, 176)
#define C_PAPER_SH   FX_RGB(186, 172, 148)
#define C_ORANGE     FX_RGB(61, 255, 122)   /* 磷光终端绿：她的主色 */
#define C_GREEN_DEEP FX_RGB(13, 136, 60)    /* 纸底专用深翠绿油墨 */
#define C_ORANGE_H   FX_RGB(152, 255, 190)
#define C_ORANGE_D   FX_RGB(20, 152, 74)
#define C_ORANGE_DD  FX_RGB(12, 78, 40)
#define C_RED        FX_RGB(255, 46, 76)
#define C_RED_H      FX_RGB(255, 104, 124)
#define C_RED_D      FX_RGB(136, 24, 44)
#define C_RED_DD     FX_RGB(58, 16, 26)
#define C_RED_BG     FX_RGB(30, 12, 18)
#define C_GREY       FX_RGB(138, 147, 158)
#define C_GREY_L     FX_RGB(212, 216, 222)
#define C_GREY_D     FX_RGB(66, 74, 86)
#define C_GREY_DD    FX_RGB(34, 40, 50)
#define C_BLACK      FX_RGB(0, 0, 0)
/* Natural object colours (objects keep real-world colours; only AI code/spark uses phosphor green) */
#define C_TOMATO_R   FX_RGB(232, 44, 52)
#define C_TOMATO_D   FX_RGB(166, 24, 34)
#define C_TOMATO_H   FX_RGB(255, 118, 110)
#define C_EGGPL_P    FX_RGB(124, 56, 178)
#define C_EGGPL_D    FX_RGB(72, 30, 110)
#define C_EGGPL_H    FX_RGB(178, 120, 228)
#define C_CALYX_G    FX_RGB(52, 152, 78)
#define C_SUN_GOLD   FX_RGB(255, 198, 62)
#define C_GOLD_DEEP  FX_RGB(204, 138, 22)
#define C_CAT_GINGER FX_RGB(232, 162, 78)
#define C_CAT_STR    FX_RGB(62, 42, 26)
#define C_SEED_TAN   FX_RGB(178, 146, 92)
#define C_WHITE      FX_RGB(255, 250, 240)

static float s_cw = 1920.0f, s_ch = 1080.0f;
static float s_kx = 1.0f, s_ky = 1.0f;
static float g_vw = 1920.0f, g_vh = 1080.0f;
static float g_t = 0.0f;

/* Camera for stage motif space (1920x1080 virtual design coords) */
static float cam_fx = 960.0f, cam_fy = 540.0f, cam_z = 1.0f, cam_rot = 0.0f;
static int cam_apply = 1;

static float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static float clamp01(float v) { return clampf(v, 0.0f, 1.0f); }
static float lerpf(float a, float b, float k) { return a + (b - a) * k; }
static float smoothk(float u) { u = clamp01(u); return u * u * (3.0f - 2.0f * u); }
static float out_cubic(float u) { u = clamp01(u); float x = 1.0f - u; return 1.0f - x * x * x; }
static float in_cubic(float u) { u = clamp01(u); return u * u * u; }
static float out_back(float u) { u = clamp01(u); float c1 = 1.70158f, c3 = c1 + 1.0f, x = u - 1.0f; return 1.0f + c3 * x * x * x + c1 * x * x; }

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
static uint32_t shade(uint32_t c, float f) {
    int r = clampf(((c >> 16) & 255) * f, 0, 255);
    int g = clampf(((c >> 8) & 255) * f, 0, 255);
    int b = clampf((c & 255) * f, 0, 255);
    return FX_RGB(r, g, b);
}

static void setup_canvas_scaled(int cw, int ch, float vw, float vh) {
    if (cw < 8) cw = 8;
    if (ch < 8) ch = 8;
    s_cw = (float)cw; s_ch = (float)ch;
    g_vw = vw; g_vh = vh;
    s_kx = (float)cw / vw; s_ky = (float)ch / vh;
}
static void setup_canvas(int cw, int ch) { setup_canvas_scaled(cw, ch, (float)cw, (float)ch); }

static float stage_x(float x, float par) {
    if (!cam_apply) return x;
    return 960.0f + (x - cam_fx) * cam_z * par;
}
static float stage_y(float y, float par) {
    if (!cam_apply) return y;
    return 540.0f + (y - cam_fy) * cam_z * par;
}
static void rot2(float x, float y, float cx, float cy, float ang, float *ox, float *oy) {
    float c = cosf(ang), s = sinf(ang), dx = x - cx, dy = y - cy;
    *ox = cx + dx * c - dy * s; *oy = cy + dx * s + dy * c;
}
#define SX(x) stage_x((x), 1.0f)
#define SY(y) stage_y((y), 1.0f)

static int s_cstack[24][4];
static int s_csp = 0;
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
    fx_fill_rect((int)floorf(x * s_kx), (int)floorf(y * s_ky),
                 (int)ceilf((x + w) * s_kx) - 1, (int)ceilf((y + h) * s_ky) - 1);
}
static void rframe(float x, float y, float w, float h, float th, uint32_t col) {
    srect(x, y, w, th, col); srect(x, y + h - th, w, th, col);
    srect(x, y, th, h, col); srect(x + w - th, y, th, h, col);
}
static void triw(float x1, float y1, float x2, float y2, float x3, float y3, uint32_t col) {
    fx_set_color(col);
    fx_fill_triangle((int)lroundf(x1 * s_kx), (int)lroundf(y1 * s_ky),
                     (int)lroundf(x2 * s_kx), (int)lroundf(y2 * s_ky),
                     (int)lroundf(x3 * s_kx), (int)lroundf(y3 * s_ky));
}
static void quadw(float ax, float ay, float bx, float by, float cx, float cy, float dx, float dy, uint32_t col) {
    triw(ax, ay, bx, by, dx, dy, col); triw(bx, by, cx, cy, dx, dy, col);
}
static void linew(float x1, float y1, float x2, float y2, float th, uint32_t col) {
    float dx = x2 - x1, dy = y2 - y1;
    float l = sqrtf(dx * dx + dy * dy);
    if (l < 0.05f) return;
    float nx = -dy / l * th * 0.5f, ny = dx / l * th * 0.5f;
    quadw(x1 + nx, y1 + ny, x2 + nx, y2 + ny, x2 - nx, y2 - ny, x1 - nx, y1 - ny, col);
}
static void dash_line(float x1, float y1, float x2, float y2, float th, float seg, uint32_t col) {
    float dx = x2 - x1, dy = y2 - y1;
    float l = sqrtf(dx * dx + dy * dy);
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
    const int N = 28;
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
    ring_seg(cx, cy, r, th, 0.0f, 6.2831853f, col, segs);
}

/* 7 fixed font sizes (plus driver default 18 = 8 slots total, zero eviction) */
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
    if (align == 1) fx -= w * 0.5f;
    else if (align == 2) fx -= w;
    float fy = y * s_ky - dsz * 0.72f;
    *px = (int)lroundf(fx); *py = (int)lroundf(fy); *pw = w; *pdev = dsz;
}
static void txt(const char *s, float x, float y, int sz, uint32_t col, int align) {
    if (!s || !s[0]) return;
    int px, py, pw, pdev;
    text_metrics(s, x, y, sz, align, &px, &py, &pw, &pdev);
    (void)pw; (void)pdev;
    fx_draw_text_c(px, py, s, col, FX_TEXT_NOBG);
}
/* Reveal left frac via clip (reuses single cached texture) */
static void txt_reveal(const char *s, float x, float y, int sz, uint32_t col, int align, float frac) {
    if (!s || !s[0] || frac <= 0.0f) return;
    if (frac >= 0.999f) { txt(s, x, y, sz, col, align); return; }
    int px, py, pw, pdev;
    text_metrics(s, x, y, sz, align, &px, &py, &pw, &pdev);
    push_clip_px(px - 4, py - 4, px + (int)(pw * clamp01(frac)) + 4, py + pdev + 14);
    fx_draw_text_c(px, py, s, col, FX_TEXT_NOBG);
    pop_clip_px();
}
/* Karaoke fill: dim full string then bright string clipped to frac */
static void txt_karaoke(const char *s, float x, float y, int sz, uint32_t dimc, uint32_t brc, int align, float frac) {
    txt(s, x, y, sz, dimc, align);
    if (frac > 0.01f) txt_reveal(s, x, y, sz, brc, align, frac);
}

/* Precomputed strings (never snprintf per-frame) */
static char s_num2[120][8], s_num3[1024][8];
static char s_round_lbl[64][24], s_round_frac[64][20], s_reply_lbl[32][28], s_pid_lbl[64][24], s_node_lbl[64][24];
static char s_pct_lbl[110][12], s_time_lbl[256][16], s_param_idx[64][16];
static const char *ASCII_GLYPH[8] = { ".", ":", "+", "*", "#", "%", "@", "@" };

static void init_strings(void) {
    for (int i = 0; i < 120; i++) snprintf(s_num2[i], 8, "%02d", i);
    for (int i = 0; i < 1024; i++) snprintf(s_num3[i], 8, "%03d", i);
    for (int i = 0; i < 64; i++) {
        snprintf(s_round_lbl[i], 24, "ROUND %02d", i);
        snprintf(s_round_frac[i], 20, "%02d / 12", i);
        snprintf(s_pid_lbl[i], 24, "pid %02d", i + 1);
        snprintf(s_node_lbl[i], 24, "p[%02d]", i);
        snprintf(s_param_idx[i], 16, "arg_%d", i);
    }
    for (int i = 0; i < 32; i++) snprintf(s_reply_lbl[i], 28, "replies: 0 / %d", i + 1);
    for (int i = 0; i < 110; i++) snprintf(s_pct_lbl[i], 12, "%d%%", i);
    for (int i = 0; i < 256; i++) snprintf(s_time_lbl[i], 16, "t+%03d", i);
}

/* Audio envelopes & beat helpers */
static float env_band(float t, int band) {
    float pos = t * ENV_HZ;
    int i = (int)floorf(pos);
    float r = pos - i;
    if (i < 0) i = 0;
    if (i >= N_ENV - 1) i = N_ENV - 2;
    if (i < 0) return 0.0f;
    return lerpf(S_ENV[i][band], S_ENV[i + 1][band], r);
}
static float kick_pulse(float t) {
    int lo = 0, hi = N_KICKS - 1, ans = -1;
    while (lo <= hi) { int m = (lo + hi) >> 1; if (KICK_T[m] <= t) { ans = m; lo = m + 1; } else hi = m - 1; }
    if (ans < 0) return 0.0f;
    float dt = t - KICK_T[ans];
    if (dt < 0 || dt > 0.5f) return 0.0f;
    return expf(-dt * 13.0f);
}
static float beat_phase(float t) {
    float b = (t - BEAT_ORIGIN) / BEAT_SEC;
    return b - floorf(b);
}
static long beat_index(float t) { return (long)floorf((t - BEAT_ORIGIN) / BEAT_SEC); }

static int find_shot(float t) {
    int lo = 0, hi = N_SHOTS - 1, ans = 0;
    while (lo <= hi) { int m = (lo + hi) >> 1; if (S_SHOTS[m].t0 <= t + 1e-5f) { ans = m; lo = m + 1; } else hi = m - 1; }
    return ans;
}

/* Camera update for a shot (pure function of t; smooth continuous motion inside every shot) */
static void cam_for_shot(const Shot *s, float t, float *dx_out, float *dy_out) {
    float u = smoothk((t - s->t0) / fmaxf(0.05f, s->t1 - s->t0));
    float fxp = lerpf(s->fx0, s->fx1, u), fyp = lerpf(s->fy0, s->fy1, u);
    float zp = lerpf(s->z0, s->z1, u);
    float rp = lerpf(s->rot0, s->rot1, u);
    /* Subtle breathing on top of structured camera */
    float kp = kick_pulse(t);
    float breathe = 1.0f + 0.008f * sinf(t * 2.1f);
    cam_fx = fxp; cam_fy = fyp; cam_z = zp * breathe + kp * 0.012f; cam_rot = rp + 0.008f * sinf(t * 0.7f);
    if (dx_out) *dx_out = (960.0f - cam_fx) * 0.28f;
    if (dy_out) *dy_out = (540.0f - cam_fy) * 0.28f;
}

/* ---------- Icons: Her 12-petal spark, User cursor ---------- */
static void draw_spark(float cx, float cy, float r, float rot, uint32_t col, uint32_t core_col, int petals) {
    if (r < 4.0f) { circw(cx, cy, r, col); return; }
    ringw(cx, cy, r * 0.98f, r * 0.045f, col, 32);
    for (int i = 0; i < petals; i++) {
        float a = rot + i * (float)(2 * M_PI) / petals;
        float w = 0.16f + 0.04f * sinf(i * 1.7f);
        float ca = cosf(a), sa = sinf(a);
        float px = -sa, py = ca;
        float r0 = r * 0.18f, r1 = r * 1.12f, rw = r * w;
        triw(cx + ca * r0 + px * rw, cy + sa * r0 + py * rw,
             cx + ca * r1, cy + sa * r1,
             cx + ca * r0 - px * rw, cy + sa * r0 - py * rw, col);
        triw(cx + ca * r0 + px * rw, cy + sa * r0 + py * rw,
             cx + ca * r0 - px * rw, cy + sa * r0 - py * rw,
             cx - ca * r * 0.05f, cy - sa * r * 0.05f, col);
    }
    circw(cx, cy, r * 0.36f, core_col);
    circw(cx, cy, r * 0.17f, C_WHITE);
}

static void draw_cursor(float x, float y, float sc, uint32_t fill, uint32_t outline) {
    static const float base[16] = {
        0, 0, 0, 42, 11, 32, 20, 48, 27, 44, 18, 28, 32, 28, 0, 0
    };
    /* Outline slightly larger behind */
    float pts[16];
    for (int i = 0; i < 7; i++) {
        pts[i * 2] = x + (base[i * 2] - 2.0f) * sc * 1.12f + 1.2f * sc;
        pts[i * 2 + 1] = y + (base[i * 2 + 1] + 1.5f) * sc * 1.12f - 0.8f * sc;
    }
    for (int i = 1; i < 6; i++) triw(pts[0], pts[1], pts[i * 2], pts[i * 2 + 1], pts[(i + 1) * 2], pts[(i + 1) * 2 + 1], outline);
    for (int i = 0; i < 7; i++) { pts[i * 2] = x + base[i * 2] * sc; pts[i * 2 + 1] = y + base[i * 2 + 1] * sc; }
    for (int i = 1; i < 6; i++) triw(pts[0], pts[1], pts[i * 2], pts[i * 2 + 1], pts[(i + 1) * 2], pts[(i + 1) * 2 + 1], fill);
}

/* Background technical grid (camera-aware with parallax) */
static void draw_bg_grid(uint32_t bg, uint32_t line_col, float step, float par, int crosses) {
    float gx = 960.0f + (0.0f - cam_fx) * cam_z * par;
    float gy = 540.0f + (0.0f - cam_fy) * cam_z * par;
    float st = step * cam_z;
    if (st < 14.0f) st = 14.0f;
    float x0 = fmodf(gx, st); if (x0 < 0) x0 += st;
    float y0 = fmodf(gy, st); if (y0 < 0) y0 += st;
    for (float x = x0; x < g_vw; x += st) {
        if (crosses) srect(x, 0, 1.0f / s_kx, g_vh, line_col);
    }
    for (float y = y0; y < g_vh; y += st) {
        if (crosses) srect(0, y, g_vw, 1.0f / s_ky, line_col);
    }
}

/* Scanlines overlay (thin subtle horizontal lines every 6px — cyber texture, cheap) */
static void scanlines(uint32_t bg, float k) {
    uint32_t c = mixc(bg, C_BLACK, k);
    for (float y = 0; y < g_vh; y += 6.0f) srect(0, y, g_vw, 1.0f, c);
}
