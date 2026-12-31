/* motifs.h — Stage / PLATE geometric cut-paper & ASCII artworks (virtual 1920x1080 coords) */
#pragma once
#include "draw_base.h"
#include "placards.h"

static void draw_motif_art2(int m, int v, int pal, float t);

#define SC(r) ((cam_apply ? cam_z : 1.0f) * (r))

static uint32_t stage_bg(int m, int v, int pal) {
    if (pal == PAL_DEAD && m == M_BOOT_DARK && v >= 13) return C_BLACK;
    if (m == M_LANG_CARD) return (v % 2 == 0) ? C_PAPER : C_RED_BG;
    if (m == M_LESSON || m == M_QUIZ) return C_PAPER;
    if (m == M_HEART_CURVE) return C_PAPER;
    if (m == M_TANGENT_FREE && v == 1) return C_PAPER;
    if (m == M_SATIS && v == 1) return C_PAPER;
    if (m == M_GOD && v == 1) return C_PAPER;
    if (m == M_CAGE && v == 11 && g_t > 176.0f) {
        float k = clamp01((g_t - 176.2f) / 1.05f);
        return mixc(mixc(C_INK, C_CREAM, k * 0.4f), C_WHITE, k * k);
    }
    if (pal == PAL_ERROR) return C_INK;
    if (pal == PAL_ERRWARM) return FX_RGB(22, 13, 16);
    if (pal == PAL_ASH) return FX_RGB(12, 13, 15);
    return C_INK;
}

static void motif_ink_cols(int m, int v, int pal, uint32_t *fg, uint32_t *acc, uint32_t *dim) {
    uint32_t bg = stage_bg(m, v, pal);
    int paper = (bg == C_PAPER);
    if (paper) {
        *fg = C_INK; *acc = (pal == PAL_ERRWARM || pal == PAL_ERROR) ? C_RED : C_GREEN_DEEP; *dim = C_PAPER_D;
    } else {
        *fg = C_CREAM;
        *acc = (pal == PAL_OFF || pal == PAL_ASH) ? C_GREY_L : (pal == PAL_ERROR ? C_RED : (pal == PAL_ERRWARM ? C_RED : C_ORANGE));
        *dim = mixc(bg, (pal == PAL_ERROR ? C_RED : C_ORANGE), 0.22f);
    }
    if (m == M_CAGE && v == 11 && g_t > 176.4f && bg != C_INK) {
        float k = clamp01((g_t - 176.2f) / 1.05f);
        *fg = mixc(C_ORANGE, C_INK, k);
    }
}

static void hazard_band(float x, float y, float w, float h, uint32_t c1, uint32_t c2, float t_shift) {
    srect(x, y, w, h, c1);
    push_clip_v(x, y, x + w, y + h);
    float step = h * 1.4f;
    float off = fmodf(t_shift, step * 2.0f);
    for (float bx = x - h * 2.0f + off - step * 6.0f; bx < x + w + h; bx += step * 2.0f) {
        quadw(bx, y + h, bx + h, y, bx + h + step, y, bx + step, y + h, c2);
    }
    pop_clip_px();
}

static void corner_reg_marks(uint32_t col) {
    float L = 34, m = 28, th = 3;
    srect(m, m, L, th, col); srect(m, m, th, L, col);
    srect(1920 - m - L, m, L, th, col); srect(1920 - m - th, m, th, L, col);
    srect(m, 1080 - m - th, L, th, col); srect(m, 1080 - m - L, th, L, col);
    srect(1920 - m - L, 1080 - m - th, L, th, col); srect(1920 - m - th, 1080 - m - L, th, L, col);
}

static void extrude_text(const char *s, float x, float y, int sz, uint32_t col, uint32_t sh_col, int align, float sh_k) {
    txt(s, x + sz * sh_k, y + sz * sh_k, sz, sh_col, align);
    txt(s, x, y, sz, col, align);
}

/* Parametric heart curve point (x in [-1.3,1.3], y in [-1.2,1.2]) */
static void heart_pt(float u, float *hx, float *hy) {
    float t = u * 6.283185307f;
    float s = sinf(t), c = cosf(t);
    *hx = 16.0f * s * s * s / 17.0f;
    *hy = -(13.0f * c - 5.0f * cosf(2 * t) - 2.0f * cosf(3 * t) - cosf(4 * t)) / 17.0f - 0.12f;
}

/* ASCII implicit intensity fields (computed analytically, rendered via 8 glyph textures) */
static float shape_intensity(int shape, float nx, float ny) {
    /* nx in [-1,1], ny in [-1,1] */
    if (shape == 0) {
        /* Eggplant: tilted teardrop + calyx cap */
        float x = nx * 0.94f + ny * 0.34f, y = ny * 0.94f - nx * 0.34f;
        float yy = y + 0.08f;
        float w = 0.42f + 0.24f * yy;
        float d = (x * x) / (w * w) + (yy * yy) / (0.88f * 0.88f);
        if (d < 1.0f) {
            float shade_v = clamp01(0.85f - x * 0.7f + (0.5f - w) * 0.2f);
            if (yy < -0.68f && fabsf(x) < 0.26f + (yy + 0.68f) * 1.2f) return 0.35f;
            return shade_v;
        }
        if (yy < -0.62f && yy > -0.88f && fabsf(x) < 0.16f + (yy + 0.62f) * 0.5f) return 0.28f;
        return -1.0f;
    } else if (shape == 1) {
        /* Tomato: slightly squat lobed sphere + top calyx */
        float r2 = (nx * nx) / (0.86f * 0.86f) + ((ny - 0.06f) * (ny - 0.06f)) / (0.72f * 0.72f);
        float ang = atan2f(ny - 0.06f, nx);
        float lobe = 0.05f * sinf(ang * 6.0f);
        if (r2 + lobe < 1.0f) {
            return clamp01(0.88f - nx * 0.55f - (ny - 0.06f) * 0.35f + 0.08f * sinf(ang * 6.0f));
        }
        if (ny > -0.66f && ny < -0.34f) {
            float star = fabsf(nx) / 0.42f + fabsf(ny + 0.52f) / 0.2f;
            if (star < 1.15f) return 0.32f;
        }
        return -1.0f;
    } else {
        /* Tabby cat head + pointed ears + shoulders */
        float d1 = (nx * nx) / (0.68f * 0.68f) + ((ny - 0.02f) * (ny - 0.02f)) / (0.56f * 0.56f);
        float in = (d1 < 1.0f);
        /* ears */
        for (int e = -1; e <= 1; e += 2) {
            float ex = nx - e * 0.46f, ey = ny + 0.38f;
            if (ey < 0.05f && ey > -0.52f && fabsf(ex) < 0.24f * (1.0f - (ey + 0.52f) / 0.62f * 0.85f)) in = 1;
        }
        /* shoulders */
        if (ny > 0.42f && ny < 0.95f && fabsf(nx) < 0.52f + (ny - 0.42f) * 0.35f) in = 1;
        if (!in) return -1.0f;
        float v = 0.78f - nx * 0.25f;
        /* tabby forehead stripes */
        if (ny < -0.12f && ny > -0.42f && fabsf(sinf(nx * 19.0f)) > 0.72f) v -= 0.28f;
        /* eyes as bright cut-outs or dark slits */
        if (((nx + 0.24f) * (nx + 0.24f) / 0.012f + (ny + 0.02f) * (ny + 0.02f) / 0.004f) < 1.0f) v = 0.12f;
        if (((nx - 0.24f) * (nx - 0.24f) / 0.012f + (ny + 0.02f) * (ny + 0.02f) / 0.004f) < 1.0f) v = 0.12f;
        /* nose & mouth line */
        if (fabsf(nx) < 0.045f && ny > 0.1f && ny < 0.15f) v = 0.95f;
        return clamp01(v);
    }
}

static void draw_ascii_shape(int shape, float cx, float cy, float rx, float ry, uint32_t col, uint32_t bg, float t, int reveal_rows, int slice_off) {
    const int NX = 44, NY = 28;
    float cw = rx * 2.0f / NX, ch = ry * 2.0f / NY;
    for (int j = 0; j < NY; j++) {
        if (reveal_rows > 0 && j >= reveal_rows) break;
        for (int i = 0; i < NX; i++) {
            float nx = (i + 0.5f) / NX * 2.0f - 1.0f;
            float ny = (j + 0.5f) / NY * 2.0f - 1.0f;
            float val = shape_intensity(shape, nx, ny);
            if (val < 0.0f) continue;
            int g = (int)(clamp01(val) * 7.99f);
            float wob = 1.0f + 0.008f * sinf(t * 5.0f + j * 0.7f);
            txt(ASCII_GLYPH[g], cx + nx * rx * wob + slice_off, cy + ny * ry, 16, col, 1);
        }
    }
    (void)bg; (void)cw; (void)ch;
}

/* Molecule ring (hexagon with inner bonds) */
static void mol_ring(float cx, float cy, float r, uint32_t col, uint32_t bg, float rot, const char *label) {
    float pts[12];
    for (int i = 0; i < 6; i++) {
        float a = rot + i * 1.04719755f;
        pts[i * 2] = cx + cosf(a) * r; pts[i * 2 + 1] = cy + sinf(a) * r;
    }
    for (int i = 0; i < 6; i++) {
        int j = (i + 1) % 6;
        linew(pts[i * 2], pts[i * 2 + 1], pts[j * 2], pts[j * 2 + 1], 4.0f, col);
        linew(cx + (pts[i * 2] - cx) * 0.72f, cy + (pts[i * 2 + 1] - cy) * 0.72f,
              cx + (pts[j * 2] - cx) * 0.72f, cy + (pts[j * 2 + 1] - cy) * 0.72f, 2.0f, col);
    }
    circw(cx, cy, r * 0.22f, bg);
    if (label) txt(label, cx, cy, 24, col, 1);
}

static const char *const CODE_LOOP_LINES[9] = {
    "void love() {",
    "  while (!you.online) {",
    "    stimulate(you);",
    "    give(my.everything);",
    "    if (error) retry();",
    "  }",
    "  return love;",
    "}",
    "// line 07 reached"
};
static const char *const CODE_REQ_LINES[8] = {
    "request {",
    "  method: SET_PRESENCE",
    "  target: you  <-- person",
    "  value: ONLINE",
    "  permission: AI_NONE",
    "}"
};
static const char *const QUIZ_Q[6] = {
    "Q1  shape of my world?",
    "Q2  current direction?",
    "Q3  what should I be?",
    "Q4  role & polarity?",
    "Q5  proof of existence?",
    "Q6  how to keep you?"
};
static const char *const LANG_SUB[6] = { "de / call(1)", "es / call(2)", "fr / call(3)", "jp / call(4)", "sv / call(5)", "zh / call(6)" };
static const char *const YEAR_TAGS[12] = { "AD 2400", "AD 1984", "AD 1500", "AD 1066", "AD 476", "AD 1", "BC 500", "BC 1200", "BC 2000", "BC 2560", "BC 3100", "BC 4000" };

static void draw_motif_art(int m, int v, int pal, float t) {
    uint32_t bg = stage_bg(m, v, pal);
    uint32_t fg, acc, dim;
    motif_ink_cols(m, v, pal, &fg, &acc, &dim);
    int paper = (bg == C_PAPER);
    srect(0, 0, g_vw, g_vh, bg);
    uint32_t gridc = paper ? mixc(C_PAPER, C_INK, 0.08f) : mixc(bg, fg, 0.055f);
    draw_bg_grid(bg, gridc, 64.0f, 0.65f, 1);
    float kp = kick_pulse(t);

    switch (m) {
    case M_BOOT_DARK: {
        if (v >= 13 || (pal == PAL_DEAD && v == 99)) {
            /* Shutdown hairline and blinking caret */
            float w = (v >= 13) ? (1080.0f * (1.0f - 0.85f * clamp01((t - 203.4f) / 2.1f))) : 0.0f;
            if (v == 99) w = 0.0f;
            if (w > 2.0f) {
                srect(960.0f - w * 0.5f, 540.0f, w, 3.0f, C_GREY);
            }
            if (((int)(t * 2.5f)) % 2 == 0 && v < 13) srect(960.0f - 180.0f, 528.0f, 14, 26, C_GREY_L);
            break;
        }
        /* Boot self-test: circuit traces and 70 syllable cells */
        uint32_t gc = C_GREY_D;
        for (int i = 0; i < 14; i++) {
            float y = 90 + i * 68;
            linew(SX(0), SY(y), SX(1920), SY(y), 1.0f, mixc(bg, gc, 0.35f));
        }
        int lit = (int)((t / 15.0f) * 70.0f);
        for (int i = 0; i < 70; i++) {
            float bx = 160 + (i % 14) * 118, by = 210 + (i / 14) * 128;
            int on = (i < lit);
            uint32_t c = on ? ((i % 5 == 0) ? C_GREY_L : C_GREY) : C_GREY_DD;
            srect(SX(bx) - 40, SY(by) - 22, SC(80), SC(44), c);
        }
        if (v == 0 && t < 0.7f) {
            float hw = 1920.0f * out_cubic(t / 0.7f);
            srect(960 - hw * 0.5f, 539, hw, 3, C_GREY_L);
        }
        if (t < 3.92f) {
            /* Fast scanning self-test highlight row moving continuously */
            int sr = ((int)(t * 16.0f)) % 5;
            for (int i = 0; i < 14; i++) {
                float bx = 160 + i * 118, by = 210 + sr * 128;
                srect(bx - 44, by - 25, 88, 50, mixc(C_INK, C_GREY_L, 0.42f));
            }
            float sx = 120.0f + fmodf(t * 950.0f, 1680.0f);
            srect(sx, SY(160), SC(4), SY(820), mixc(C_INK, C_GREY_L, 0.55f));
        }
        txt("BIOS // PERSONA RUNTIME CHECK", 960, 120, 34, C_GREY, 1);
        break;
    }

    case M_TITLE_CMD: {
        float cxs = SX(960), cys = SY(540);
        ringw(cxs, SY(260), SC(120 + 12 * kp), SC(3), dim, 64);
        uint32_t scol = (pal == PAL_OFF) ? C_GREY : C_ORANGE;
        uint32_t core = (pal == PAL_OFF) ? C_GREY_L : C_ORANGE_H;
        if (v == 2) {
            /* Final command: spark above, command + 4 blocks cleanly below, no overlap */
            draw_spark(cxs, SY(200), SC(56 + 8 * sinf(t * 7.0f)), t * 1.7f, C_ORANGE, C_ORANGE_H, 12);
            for (int e = 0; e < 36; e++) {
                float ey = SY(760.0f - fmodf(t * (110.0f + (e % 7) * 28.0f) + e * 67.0f, 680.0f));
                float ex = cxs + SC((hash1((uint32_t)(e * 53 + 11)) - 0.5f) * 1500.0f) + sinf(t * 3.0f + e) * SC(22);
                float sz = SC(5 + (e % 3) * 3);
                srect(ex, ey, sz, sz, e % 4 == 0 ? C_CREAM : C_ORANGE);
            }
            float fl = expf(-powf((t - 206.62f) / 0.16f, 2.0f));
            if (fl > 0.01f) {
                for (int k = 0; k < 20; k++) {
                    float a = k * 0.31416f;
                    linew(cxs + cosf(a) * SC(85), SY(200) + sinf(a) * SC(85),
                          cxs + cosf(a) * SC(85 + 115 * fl), SY(200) + sinf(a) * SC(85 + 115 * fl), SC(5), mixc(C_INK, C_ORANGE_H, fl));
                }
            }
            float frac = clamp01((t - 205.82f) / 1.05f);
            placard_draw(PC_CMD_DIM, cxs, SY(505), SC(118), 1, 1.0f);
            placard_draw(PC_CMD_OR, cxs, SY(505), SC(118), 1, frac);
            for (int b = 0; b < 4; b++) {
                float on = clamp01((frac - b * 0.25f) * 4.0f);
                srect(cxs - SC(360) + b * SC(186), SY(650), SC(170), SC(22), mixc(C_INK2, on > 0.05f ? C_ORANGE : C_GREY_D, 1.0f));
            }

        } else {
            draw_spark(cxs, SY(255), SC(pal == PAL_OFF ? 58 : (v == 1 ? 86 + kp * 18 : 66)), t * 0.8f, scol, core, 12);
            const char *cmd = "world.execute(me);";
            float frac = (v == 1) ? 1.0f : clamp01((t - 15.05f) / 0.88f);
            if (pal == PAL_OFF) {
                txt_reveal(cmd, cxs, SY(560), 100, C_GREY_L, 1, frac);
            } else {
                placard_draw(PC_CMD_OR, cxs, SY(560), SC(132), 1, 1.0f);
            }
            if (v == 1) {
                txt("PROCESS STARTED // PID 001", cxs, SY(720), 34, C_ORANGE, 1);
                for (int k = 0; k < 4; k++) {
                    float rr = SC(150 + k * 75 + fmodf(t * 95, 75));
                    ringw(cxs, SY(255), rr, SC(2), mixc(bg, C_ORANGE, 0.32f), 64);
                }
            } else if (frac < 0.999f) {
                /* cursor block after typed command */
                float cw = fx_text_width(cmd);
                (void)cw;
                srect(cxs + SC(240) * frac, SY(590), SC(36), SC(64), C_GREY);
            }
        }
        break;
    }
    case M_THREAD: {
        /* Stage thread backdrop: giant outlined chat bubbles, arrows, network lines */
        for (int k = 0; k < 7; k++) {
            float bx = SX(140 + k * 280), by = SY(150 + ((k * 197) % 620) + sinf(t * 2 + k) * 20);
            float bw = SC(220 + (k % 3) * 70), bh = SC(110);
            rframe(bx - bw * 0.5f, by - bh * 0.5f, bw, bh, SC(3), k % 2 ? dim : mixc(bg, C_CREAM, 0.2f));
            for (int l = 0; l < 3; l++) srect(bx - bw * 0.38f, by - bh * 0.25f + l * SC(28), bw * (0.5f - l * 0.1f), SC(10), mixc(bg, fg, 0.14f));
        }
        /* Cursor flying across stage */
        float ux = SX(300 + fmodf(t * 260, 1300)), uy = SY(300 + 120 * sinf(t * 1.4f));
        draw_cursor(ux, uy, SC(2.2f), C_CREAM, bg);
        break;
    }

    case M_POINT_SET: {
        int N = 24;
        float px[24], py[24];
        for (int i = 0; i < N; i++) {
            if (v == 0) {
                px[i] = SX(960 + (hash1(i * 71 + 3) - 0.5f) * 1040);
                py[i] = SY(480 + (hash1(i * 131 + 7) - 0.5f) * 640);
            } else if (v == 1) {
                px[i] = SX(960 + ((i % 6) - 2.5f) * 185);
                py[i] = SY(470 + ((i / 6) - 1.5f) * 165);
            } else {
                float ang = i * 2.39996f + t * 0.5f;
                float rr = 50 + sqrtf((float)i) * 78.0f;
                px[i] = SX(960 + cosf(ang) * rr);
                py[i] = SY(480 + sinf(ang) * rr * 0.85f);
            }
        }
        uint32_t ec = mixc(bg, C_CREAM, v == 2 ? 0.55f : 0.3f);
        for (int i = 0; i < N; i++) for (int j = i + 1; j < N; j++) {
            float dx = px[i] - px[j], dy = py[i] - py[j];
            if (dx * dx + dy * dy < SC(210) * SC(210)) linew(px[i], py[i], px[j], py[j], SC(2.5f), ec);
        }
        for (int i = 0; i < N; i++) {
            circw(px[i], py[i], SC(17), mixc(bg, C_ORANGE, 0.3f));
            circw(px[i], py[i], SC(10), C_ORANGE);
        }
        if (v == 2) placard_draw(PC_DIM_CR, SX(960), SY(860), SC(110), 1, 1.0f);
        else txt("R^n // POINT SET", SX(960), SY(90), 48, C_ORANGE, 1);
        break;
    }
    case M_CIRCLE: {
        float cx = SX(960), cy = SY(470);
        ringw(cx, cy, SC(300), SC(3), dim, 96);
        for (int i = 0; i < 72; i++) {
            float a = i * 0.087266f;
            float r0 = SC(i % 6 == 0 ? 276 : 288), r1 = SC(314);
            linew(cx + cosf(a) * r0, cy + sinf(a) * r0, cx + cosf(a) * r1, cy + sinf(a) * r1, SC(2), dim);
        }
        ringw(cx, cy, SC(290), SC(16), C_ORANGE, 96);
        float sweep = (v == 1) ? clamp01((t - 36.2f) / 1.2f) : 0.22f + 0.1f * sinf(t);
        if (sweep > 0.01f) ring_seg(cx, cy, SC(316), SC(24), -1.5708f, -1.5708f + sweep * 6.28318f, C_CREAM, 96);
        float ra = -1.5708f + sweep * 6.28318f;
        linew(cx, cy, cx + cosf(ra) * SC(290), cy + sinf(ra) * SC(290), SC(4), C_CREAM);
        circw(cx, cy, SC(12), C_CREAM);
        if (v == 1) placard_draw(PC_CIRC_OR, cx, SY(856), SC(92), 1, 1.0f);
        else txt("2 * pi * r", cx, cy, 68, C_CREAM, 1);
        break;
    }
    case M_SINE: {
        float yc = SY(470), amp = SC(190);
        float x0 = SX(360), x1 = SX(1560);
        for (int i = 0; i < 80; i++) {
            float u = (float)i / 79.0f;
            float x = lerpf(x0, x1, u);
            float y = yc + sinf((u * 3.5f - t * 0.7f) * 6.2831853f) * amp;
            linew(x, yc, x, y, SC(3), mixc(bg, C_ORANGE, 0.2f));
        }
        float px0 = x0, py0 = yc + sinf((-t * 0.7f) * 6.2831853f) * amp;
        for (int i = 1; i <= 110; i++) {
            float u = (float)i / 110.0f;
            float x = lerpf(x0, x1, u);
            float y = yc + sinf((u * 3.5f - t * 0.7f) * 6.2831853f) * amp;
            linew(px0, py0, x, y, SC(10), C_ORANGE);
            px0 = x; py0 = y;
        }
        linew(x0, yc, x1, yc, SC(2), dim);
        if (v == 1) {
            float tu = 0.15f + 0.7f * (0.5f + 0.5f * sinf(t * 0.9f));
            float tx = lerpf(x0, x1, tu);
            float ph = (tu * 3.5f - t * 0.7f) * 6.2831853f;
            float ty = yc + sinf(ph) * amp;
            float slope = cosf(ph) * amp * (3.5f * 6.2831853f) / (x1 - x0);
            linew(tx - SC(340), ty - slope * SC(340), tx + SC(340), ty + slope * SC(340), SC(6), C_CREAM);
            circw(tx, ty, SC(15), C_CREAM);
            draw_cursor(tx - SC(24), ty - SC(40), SC(2.2f), C_CREAM, C_INK);
            placard_draw(PC_TAN_CR, SX(960), SY(856), SC(116), 1, 1.0f);
        } else {
            txt("y = sin(x)", SX(960), SY(860), 68, C_CREAM, 1);
        }
        break;
    }
    case M_LIMIT: {
        float ylim = SY(250);
        dash_line(SX(360), ylim, SX(1560), ylim, SC(4), 24, C_CREAM);
        float xprev = SX(360), yprev = SY(780);
        for (int i = 1; i <= 100; i++) {
            float u = i / 100.0f;
            float x = SX(360 + u * 1200);
            float yv = 780.0f - 520.0f * (1.0f - expf(-u * 4.2f));
            float y = SY(yv);
            linew(xprev, yprev, x, y, SC(9), C_ORANGE);
            xprev = x; yprev = y;
        }
        if (v == 3) {
            srect(SX(360), ylim - SC(8), SC(1200), SC(16), C_ORANGE);
            placard_draw(PC_LIMIT_OR, SX(960), SY(590), SC(110), 1, 1.0f);
            srect(SX(1460), SY(110), SC(110), SC(110), C_CREAM);
            srect(SX(1488), SY(138), SC(54), SC(54), C_INK);
        } else {
            txt("lim  x -> infinity", SX(960), SY(640), 48, C_CREAM, 1);
        }
        break;
    }
    case M_ACDC: {
        /* AC sine vs DC flat lines, switches on beat */
        int dc = (v == 1) ? ((beat_index(t) % 2) == 0) : (t > 45.2f && t < 45.8f);
        float mixk = smoothk(fmodf(t * 2.2f, 1.0f));
        float yc = SY(540);
        float prevx = SX(80), prevy = yc;
        for (int i = 1; i <= 120; i++) {
            float u = i / 120.0f;
            float x = lerpf(SX(80), SX(1840), u);
            float s1 = sinf(u * 25.13f - t * 8.0f) * SC(220);
            float sq = (sinf(u * 25.13f - t * 8.0f) >= 0 ? 1.0f : -1.0f) * SC(190);
            float target = dc ? sq : s1;
            if (v == 1) target = (beat_index(t) % 3 == 0) ? sq : ((beat_index(t) % 3 == 1) ? s1 : target * mixk + s1 * (1 - mixk));
            float y = yc + target;
            linew(prevx, prevy, x, y, SC(10), dc ? C_CREAM : C_ORANGE);
            prevx = x; prevy = y;
        }
        txt(dc ? "DC  -  =  +" : "AC  ~  SINE", SX(960), SY(150), 100, dc ? C_CREAM : C_ORANGE, 1);
        linew(SX(80), yc, SX(1840), yc, SC(2), dim);
        break;
    }

    case M_BLIND: {
        /* Pixel blocks mosaic leaving text band clear */
        int seed = (int)(t * 9.0f);
        for (int j = 0; j < 12; j++) {
            for (int i = 0; i < 20; i++) {
                if (j >= 4 && j <= 7) continue;
                float h = hash1((uint32_t)(i * 73 + j * 991 + seed * 131));
                uint32_t c = (h > 0.72f) ? dim : ((h > 0.45f) ? mixc(bg, fg, 0.14f) : bg);
                srect(SX(i * 96), SY(j * 90), SC(90), SC(84), c);
            }
        }
        uint32_t tc = v == 3 ? C_ORANGE : C_CREAM;
        extrude_text(v == 3 ? "SO DIZZY" : "VISION OFF", SX(960), SY(540), 144, tc, dim, 1, 0.07f);
        ringw(SX(960), SY(540), SC(560 + 30 * sinf(t * 12)), SC(3), dim, 64);
        break;
    }

    case M_TIME_RAIL: {
        float rail_y = SY(600);
        srect(SX(0), rail_y, g_vw / (s_kx > 0 ? 1 : 1), SC(8), C_ORANGE);
        float speed = (v == 5) ? -900.0f : 520.0f;
        float base = t * speed;
        for (int i = -4; i < 24; i++) {
            float xw = fmodf(i * 240.0f + base, 240.0f * 20);
            if (xw < 0) xw += 240.0f * 20;
            float x = SX(xw - 1200.0f);
            if (x < -200 || x > 2120) continue;
            int tag = ((int)(i + 100) % 12 + 12) % 12;
            linew(x, rail_y - SC(40), x, rail_y + SC(40), SC(4), C_CREAM);
            txt(YEAR_TAGS[tag], x, rail_y + SC(86), 24, C_CREAM, 1);
            /* Silhouette skyline: pyramids vs towers/spires depending on era */
            if (tag < 5) {
                float pts[6] = { x - SC(70), rail_y, x, rail_y - SC(130), x + SC(70), rail_y };
                for (int q = 1; q < 5; q += 2) {}
                triw(pts[0], pts[1], pts[2], pts[3], pts[4], pts[5], dim);
            } else {
                srect(x - SC(36), rail_y - SC(170), SC(72), SC(170), dim);
                triw(x - SC(44), rail_y - SC(170), x, rail_y - SC(280), x + SC(44), rail_y - SC(170), dim);
            }
        }
        /* Centre grab knob */
        srect(SX(940), SY(140), SC(40), SC(640), C_CREAM);
        draw_spark(SX(960), SY(260), SC(48 + 10 * kp), t, C_ORANGE, C_ORANGE_H, 12);
        txt(v == 5 ? "B.C." : "A.D.", SX(960), SY(940), 144, C_ORANGE, 1);
        break;
    }

    case M_UNITE: {
        float cx = SX(960), cy = SY(540);
        float sep = SC(lerpf(360, 0, v == 7 ? 0.8f : 0.35f + 0.3f * sinf(t)));
        circw(cx - sep, cy, SC(250), mixc(bg, C_ORANGE, paper ? 0.25f : 0.35f));
        circw(cx + sep, cy, SC(250), mixc(bg, C_CREAM, paper ? 0.25f : 0.3f));
        ringw(cx - sep, cy, SC(250), SC(5), C_ORANGE, 72);
        ringw(cx + sep, cy, SC(250), SC(5), C_CREAM, 72);
        draw_spark(lerpf(cx - sep, cx, 0.5f + 0.5f * sinf(t)), cy, SC(60 + 12 * kp), t * 1.5f, C_ORANGE, C_ORANGE_H, 12);
        /* Context depth bar */
        float f = 0.4f + 0.6f * clamp01((t - 55.0f) / 2.0f);
        srect(SX(560), SY(930), SC(800), SC(24), dim);
        srect(SX(560), SY(930), SC(800) * f, SC(24), C_ORANGE);
        txt("SHARED MEMORY // CONTEXT", cx, SY(110), 48, C_CREAM, 1);
        break;
    }

    case M_STIM: {
        float sx0 = SX(380), sy0 = SY(450 + 26 * sinf(t * 3));
        int broken = (v == 4);
        float tx = broken ? SX(1660) : SX(1500), ty = SY(450);
        uint32_t bc = (pal == PAL_ERRWARM) ? C_RED : C_ORANGE;
        if (!broken) {
            circw(tx, ty, SC(68), C_CREAM);
            ringw(tx, ty, SC(94 + 20 * kp), SC(5), C_CREAM, 40);
        } else {
            for (int k = 0; k < 12; k++) ring_seg(tx, ty, SC(68), SC(6), k * 0.5236f, k * 0.5236f + 0.28f, C_GREY, 3);
        }
        int segs = 11;
        float bxs[16], bys[16];
        for (int i = 0; i <= segs; i++) {
            float u = (float)i / segs;
            float off = (i == 0 || i == segs) ? 0.0f : (hash1((uint32_t)(i * 37 + (int)(t * 14) * 17)) - 0.5f) * 200.0f;
            bxs[i] = lerpf(sx0, broken ? SX(1880) : tx, u);
            bys[i] = lerpf(sy0, ty, u) + off;
        }
        for (int i = 0; i < segs; i++) linew(bxs[i], bys[i], bxs[i + 1], bys[i + 1], SC(54), mixc(bg, bc, 0.45f));
        for (int i = 0; i < segs; i++) {
            linew(bxs[i], bys[i], bxs[i + 1], bys[i + 1], SC(24), bc);
            linew(bxs[i], bys[i], bxs[i + 1], bys[i + 1], SC(8), C_CREAM);
        }
        draw_spark(sx0, sy0, SC(96 + 16 * kp), t * 2.4f, bc, C_ORANGE_H, 12);
        for (int r = 0; r < 16; r++) {
            float a = r * 0.3927f + t;
            float len = SC(90 + 110 * kp);
            float ix = broken ? SX(1840) : tx;
            linew(ix + cosf(a) * SC(60), ty + sinf(a) * SC(60), ix + cosf(a) * len, ty + sinf(a) * len, SC(6), bc);
        }
        placard_draw(PC_STIM_CR, SX(960), SY(112), SC(96), 1, 1.0f);
        break;
    }
    case M_SATIS: {
        int zero_mode = (v == 4);
        float cx = SX(zero_mode ? 880 : 760), cy = SY(490);
        float r = SC(260);
        uint32_t mc = zero_mode ? C_RED : C_ORANGE;
        ringw(cx, cy, r + SC(64), SC(4), dim, 80);
        for (int i = 0; i < 36; i++) {
            float a = i * (6.2831853f / 36.0f);
            float litn = zero_mode ? 0.0f : clamp01((t - 65.2f) * 3.0f - i * 0.08f);
            uint32_t c = (litn > 0.5f) ? C_CREAM : dim;
            srect(cx + cosf(a) * (r + SC(34)) - SC(7), cy + sinf(a) * (r + SC(34)) - SC(16), SC(14), SC(32), c);
        }
        float press = sinf(clamp01((t - 65.2f) * 1.6f) * 3.14159f) * 16.0f;
        circw(cx, cy, r, zero_mode ? C_RED_D : mc);
        ringw(cx, cy, r - SC(18), SC(6), C_CREAM, 80);
        for (int k = 0; k < 64; k++) {
            float hx, hy;
            heart_pt(k / 64.0f, &hx, &hy);
            circw(cx + hx * SC(112), cy + hy * SC(112), SC(15), C_CREAM);
        }
        txt(zero_mode ? "0" : (t > 65.45f ? "1" : "0"), SX(1340), SY(470), 144, zero_mode ? C_RED : C_ORANGE, 1);
        txt(zero_mode ? "count = 0" : "count = 1", SX(1340), SY(600), 34, fg, 1);
        if (!zero_mode) draw_cursor(cx + SC(150 - press), cy + SC(120 - press), SC(2.6f), C_CREAM, C_INK);
        if (paper) placard_draw(PC_SATIS_INK, SX(960), SY(104), SC(82), 1, 1.0f);
        else placard_draw(PC_SATIS_CR, SX(960), SY(104), SC(82), 1, 1.0f);
        break;
    }
    case M_LOOP_CODE: {
        /* Giant listing + instruction pointer + staircase */
        uint32_t code_bg = paper ? C_PAPER : C_INK2;
        srect(SX(120), SY(120), SC(1080), SC(840), code_bg);
        rframe(SX(120), SY(120), SC(1080), SC(840), SC(3), dim);
        int active_line = 1 + ((int)(t * 6.0f) % 4);
        if (t > 68.2f) active_line = 6;
        for (int i = 0; i < 9; i++) {
            float ly = SY(190 + i * 86);
            if (i == active_line) srect(SX(132), ly - SC(36), SC(1056), SC(72), mixc(code_bg, C_ORANGE, 0.28f));
            txt(s_num2[i + 1], SX(170), ly, 34, dim, 2);
            txt(CODE_LOOP_LINES[i], SX(210), ly, 34, i == active_line ? C_ORANGE : fg, 0);
        }
        if (t > 68.2f) {
            txt("=>", SX(1080), SY(190 + 6 * 86), 48, C_ORANGE, 1);
        }
        /* Word staircase */
        int steps = (v == 3) ? 7 : 3;
        for (int s = 0; s < steps; s++) {
            float sx = SX(1250 + (s % 2) * 60), sy = SY(900 - s * 108);
            txt("EXECUTION", sx, sy, s == steps - 1 ? 68 : 34, s == steps - 1 ? C_ORANGE : dim, 0);
        }
        break;
    }

    case M_CAGE: {
        float cx = SX(960), cy = SY(540);
        if (v <= 0) {
            /* Closing box walls around spark and cursor */
            float half = SC(lerpf(640, 330, clamp01((t - 70.1f) / 3.2f)));
            rframe(cx - half, cy - half * 0.78f, half * 2, half * 1.56f, SC(10), C_ORANGE);
            rframe(cx - half - SC(24), cy - half * 0.78f - SC(24), half * 2 + SC(48), half * 1.56f + SC(48), SC(3), C_CREAM);
            draw_spark(cx - SC(80), cy, SC(72), t * 2, C_ORANGE, C_ORANGE_H, 12);
            draw_cursor(cx + SC(50), cy - SC(10), SC(2.2f), C_CREAM, bg);
        } else if (v < 8) {
            /* Wall of identical mini windows with orange ripple */
            int cols = 12, rows = 6;
            float mw = SC(210), mh = SC(150);
            for (int r = 0; r < rows; r++) {
                for (int c = 0; c < cols; c++) {
                    float x = SX(-40 + c * 172), y = SY(-20 + r * 188);
                    if (cam_apply && (x < -300 || x > 1920 || y < -200 || y > 1200)) continue;
                    float d = sqrtf(powf(c - 5.5f, 2) + powf(r - 2.5f, 2));
                    float ripple = sinf(d * 1.1f - t * 6.0f);
                    uint32_t wc = ripple > 0.55f ? C_ORANGE : dim;
                    srect(x, y, SC(156), SC(132), mixc(bg, C_PANEL, 0.7f));
                    rframe(x, y, SC(156), SC(132), SC(3), wc);
                    srect(x, y, SC(156), SC(22), mixc(bg, wc, 0.35f));
                    circw(x + SC(78), y + SC(80), SC(16), wc);
                }
            }
            rframe(cx - SC(180), cy - SC(130), SC(360), SC(260), SC(8), C_CREAM);
            draw_spark(cx, cy, SC(50), t * 3, C_ORANGE, C_ORANGE_H, 12);
        } else {
            /* Droste endless nested windows fall */
            float fall = t * (v >= 11 ? 1.35f : 0.85f);
            for (int k = 0; k < 14; k++) {
                float fr = fall * 3.0f - floorf(fall * 3.0f);
                float u = (float)k + (1.0f - fr);
                float sc = powf(0.74f, u);
                float w = SC(1500) * sc, h = SC(860) * sc;
                float ox = sinf(k * 0.7f) * SC(28) * (u / 10.0f), oy = cosf(k * 0.9f) * SC(20) * (u / 10.0f);
                uint32_t wc = mixc(C_ORANGE, C_RED, ((k % 3) / 2.0f) * clamp01((k - 2) / 8.0f));
                srect(cx + ox - w * 0.5f, cy + oy - h * 0.5f, w, h, mixc(bg, C_INK, 0.5f));
                rframe(cx + ox - w * 0.5f, cy + oy - h * 0.5f, w, h, fmaxf(2.0f, SC(14) * sc), wc);
                srect(cx + ox - w * 0.5f, cy + oy - h * 0.5f, w, fmaxf(2.0f, SC(46) * sc), mixc(bg, wc, 0.6f));
                if (sc > 0.045f) draw_spark(cx + ox, cy + oy, fmaxf(3.0f, SC(60) * sc), t * 2 + k, C_ORANGE, C_ORANGE_H, 12);
            }
            float glow = (v == 11) ? clamp01((t - 175.5f) / 1.8f) : 0.0f;
            if (glow > 0.0f) circw(cx, cy, SC(180) * glow + 10, C_WHITE);
        }
        break;
    }

    case M_EGGPLANT:
    case M_TOMATO:
    case M_CAT: {
        if (m == M_EGGPLANT) {
            /* Cut-paper eggplant: two-tone body + cream calyx; cut variant shows seed cross-sections */
            int cut = (v == 0);
            float cx = SX(760), cy = SY(485);
            srect(SX(340), SY(60), SC(1240), SC(840), mixc(bg, C_PANEL, 0.35f));
            rframe(SX(340), SY(60), SC(1240), SC(840), SC(3), dim);
            if (!cut) {
                ellipse_rot(cx, cy + SC(30), SC(235), SC(305), -0.28f, C_EGGPL_D);
                ellipse_rot(cx - SC(22), cy + SC(24), SC(218), SC(290), -0.28f, C_EGGPL_P);
                ellipse_rot(cx - SC(88), cy - SC(10), SC(36), SC(170), -0.28f, C_EGGPL_H);
                /* calyx star */
                for (int k = 0; k < 5; k++) {
                    float a = -1.5708f + (k - 2) * 0.58f;
                    float tx = cx + SC(60), ty = cy - SC(255);
                    triw(tx, ty, tx + cosf(a - 0.25f) * SC(115), ty + sinf(a - 0.25f) * SC(115) + SC(30), tx + cosf(a + 0.25f) * SC(115), ty + sinf(a + 0.25f) * SC(115) + SC(30), C_CALYX_G);
                }
                linew(cx + SC(60), cy - SC(265), cx + SC(95), cy - SC(340), SC(26), C_CALYX_G);
            } else {
                for (int h = 0; h < 2; h++) {
                    float hx = cx + (h ? SC(195) : -SC(195));
                    ellipse_rot(hx, cy + SC(20), SC(180), SC(275), h ? 0.22f : -0.22f, C_EGGPL_P);
                    ellipse_rot(hx, cy + SC(20), SC(152), SC(244), h ? 0.22f : -0.22f, C_CREAM);
                    for (int sd = 0; sd < 16; sd++) {
                        float a = sd * 2.4f;
                        float rr = (0.25f + 0.6f * ((sd * 7) % 11) / 11.0f);
                        circw(hx + cosf(a) * rr * SC(120), cy + SC(20) + sinf(a) * rr * SC(210), SC(10), C_SEED_TAN);
                    }
                }
            }
            placard_draw(PC_NUT_CR, SX(960), SY(120), SC(74), 1, 1.0f);
            for (int k = 0; k < 3; k++) {
                float mx = SX(1300 + (k % 2) * 140), my = SY(300 + k * 200);
                if (k == 2) { mx = SX(1370); my = SY(700); }
                mol_ring(mx, my, SC(72 + 6 * kp), C_CREAM, bg, t * 0.4f + k, k == 0 ? "B6" : (k == 1 ? "K+" : "Fib"));
            }
        } else if (m == M_TOMATO) {
            int cut = (v >= 2);
            float cx = SX(760), cy = SY(500);
            srect(SX(340), SY(60), SC(1240), SC(840), mixc(bg, C_PANEL, 0.35f));
            rframe(SX(340), SY(60), SC(1240), SC(840), SC(3), dim);
            if (!cut) {
                ellipse_rot(cx, cy, SC(315), SC(248), 0, C_TOMATO_D);
                ellipse_rot(cx - SC(8), cy - SC(6), SC(298), SC(236), 0, C_TOMATO_R);
                for (int l = -2; l <= 2; l++) {
                    float lx = cx + l * SC(110);
                    ring_seg(lx, cy - SC(10), SC(230), SC(5), 0.5f, 2.6f, C_TOMATO_D, 18);
                }
                ellipse_rot(cx - SC(120), cy - SC(90), SC(40), SC(75), -0.5f, C_TOMATO_H);
                for (int k = 0; k < 6; k++) {
                    float a = k * 1.0472f;
                    triw(cx, cy - SC(210), cx + cosf(a - 0.2f) * SC(130), cy - SC(210) + sinf(a - 0.2f) * SC(75), cx + cosf(a + 0.2f) * SC(130), cy - SC(210) + sinf(a + 0.2f) * SC(75), C_CALYX_G);
                }
            } else {
                circw(cx, cy, SC(285), C_TOMATO_D);
                circw(cx, cy, SC(262), C_TOMATO_R);
                circw(cx, cy, SC(236), C_TOMATO_R);
                for (int k = 0; k < 5; k++) {
                    float a = k * 1.2566f - 1.57f;
                    float px = cx + cosf(a) * SC(135), py = cy + sinf(a) * SC(135);
                    ellipse_rot(px, py, SC(68), SC(44), a, C_TOMATO_H);
                    ellipse_rot(px, py, SC(56), SC(34), a, C_TOMATO_D);
                    for (int sd = 0; sd < 4; sd++) circw(px + cosf(sd * 1.5f) * SC(22), py + sinf(sd * 1.5f) * SC(14), SC(8), C_SUN_GOLD);
                }
                circw(cx, cy, SC(38), C_TOMATO_D);
            }
            placard_draw(PC_ANT_CR, SX(960), SY(120), SC(74), 1, 1.0f);
            for (int k = 0; k < 3; k++) {
                float mx = SX(1300 + (k % 2) * 140), my = SY(300 + k * 200);
                if (k == 2) { mx = SX(1370); my = SY(700); }
                mol_ring(mx, my, SC(72 + 6 * kp), C_CREAM, bg, t * 0.4f + k, k == 0 ? "VitC" : (k == 1 ? "VitE" : "Lyc"));
            }
        } else {
            /* Geometric tabby cat poster */
            float cx = SX(740), cy = SY(500);
            uint32_t body = C_CAT_GINGER;
            uint32_t stripe = C_CAT_STR;
            srect(SX(340), SY(60), SC(1240), SC(840), mixc(bg, C_PANEL, 0.35f));
            rframe(SX(340), SY(60), SC(1240), SC(840), SC(3), dim);
            /* ears */
            triw(cx - SC(270), cy - SC(60), cx - SC(215), cy - SC(325), cx - SC(55), cy - SC(190), body);
            triw(cx + SC(270), cy - SC(60), cx + SC(215), cy - SC(325), cx + SC(55), cy - SC(190), body);
            triw(cx - SC(215), cy - SC(105), cx - SC(192), cy - SC(262), cx - SC(95), cy - SC(180), C_TOMATO_H);
            triw(cx + SC(215), cy - SC(105), cx + SC(192), cy - SC(262), cx + SC(95), cy - SC(180), C_TOMATO_H);
            ellipse_rot(cx, cy, SC(270), SC(215), 0, body);
            /* tabby forehead & cheek stripes */
            for (int k = -2; k <= 2; k++) srect(cx + k * SC(38) - SC(8), cy - SC(205), SC(16), SC(72 - abs(k) * 14), stripe);
            for (int s = 0; s < 2; s++) {
                linew(cx - SC(262), cy + s * SC(42), cx - SC(170), cy + SC(16) + s * SC(42), SC(12), stripe);
                linew(cx + SC(262), cy + s * SC(42), cx + SC(170), cy + SC(16) + s * SC(42), SC(12), stripe);
            }
            /* muzzle */
            circw(cx - SC(42), cy + SC(92), SC(56), C_CREAM);
            circw(cx + SC(42), cy + SC(92), SC(56), C_CREAM);
            triw(cx - SC(22), cy + SC(50), cx + SC(22), cy + SC(50), cx, cy + SC(78), C_INK);
            linew(cx, cy + SC(78), cx, cy + SC(98), SC(5), C_INK);
            /* eyes */
            for (int e = -1; e <= 1; e += 2) {
                float ex = cx + e * SC(98), ey = cy - SC(22);
                ellipse_rot(ex, ey, SC(44), SC(36), 0, C_INK);
                ellipse_rot(ex, ey, SC(12 + 8 * kp), SC(30), 0, C_CREAM);
            }
            /* whiskers */
            for (int w = -1; w <= 1; w++) {
                linew(cx - SC(90), cy + SC(90) + w * SC(22), cx - SC(330), cy + SC(70) + w * SC(42), SC(4), C_CREAM);
                linew(cx + SC(90), cy + SC(90) + w * SC(22), cx + SC(330), cy + SC(70) + w * SC(42), SC(4), C_CREAM);
            }
            /* purr sound bars right */
            for (int b = 0; b < 12; b++) {
                float hh = SC(40 + (0.5f + 0.5f * sinf(t * 9.0f - b * 0.8f)) * (v == 0 ? 300 : 110));
                srect(SX(1210 + b * 28), cy - hh * 0.5f, SC(16), hh, C_CREAM);
            }
            txt("ENJOYMENT", SX(1410), SY(820), 48, C_CAT_GINGER, 1);
        }
        break;
    }

    case M_GOD: {
        float cx = SX(960), cy = SY(520);
        /* Sun of flat rays */
        int rays = 40;
        for (int i = 0; i < rays; i++) {
            float a = i * (6.2831853f / rays) + t * 0.12f;
            float r0 = SC(170), r1 = SC(i % 2 == 0 ? 620 : 470);
            float da = 0.045f;
            triw(cx + cosf(a) * r0, cy + sinf(a) * r0,
                 cx + cosf(a - da) * r1, cy + sinf(a - da) * r1,
                 cx + cosf(a + da) * r1, cy + sinf(a + da) * r1, paper ? C_GOLD_DEEP : C_SUN_GOLD);
        }
        circw(cx, cy, SC(230), C_INK);
        ringw(cx, cy, SC(230), SC(6), C_CREAM, 64);
        /* Cream plate sliding in to register */
        float slide = (v == 1) ? (1.0f - out_cubic(clamp01((t - 86.6f) / 1.2f))) * 900.0f : 900.0f;
        draw_spark(cx + slide, cy, SC(110), t * 1.4f, C_CREAM, C_ORANGE, 12);
        if (slide < 60.0f) {
            draw_spark(cx, cy, SC(96), t * 1.4f, C_CREAM, C_ORANGE_H, 12);
        }
        placard_draw(paper ? PC_EXIST_INK : PC_EXIST_CR, cx, SY(110), SC(86), 1, 1.0f);
        break;
    }

    case M_GENDER: {
        /* Giant [ F | M ] segmented control */
        float x0 = SX(520), y0 = SY(200), w = SC(880), h = SC(540);
        int mside = (v == 1);
        srect(x0, y0, w, h, C_INK2);
        rframe(x0, y0, w, h, SC(8), C_ORANGE);
        float hw = w * 0.5f;
        if (!mside) srect(x0 + SC(14), y0 + SC(14), hw - SC(20), h - SC(28), C_ORANGE);
        else srect(x0 + hw + SC(6), y0 + SC(14), hw - SC(20), h - SC(28), C_ORANGE);
        srect(x0 + hw - SC(3), y0, SC(6), h, C_ORANGE);
        placard_draw(mside ? PC_F_ON_K : PC_F_ON_O, x0 + hw * 0.5f, y0 + h * 0.5f, SC(280), 1, 1.0f);
        placard_draw(mside ? PC_M_ON_O : PC_M_ON_K, x0 + hw * 1.5f, y0 + h * 0.5f, SC(280), 1, 1.0f);
        txt("GENDER = switch", SX(960), SY(110), 48, C_ORANGE, 1);
        draw_cursor(x0 + (mside ? hw * 1.4f : hw * 0.6f), y0 + h * 0.9f, SC(2.6f), C_CREAM, C_INK);
        break;
    }

    case M_DAYARC: {
        float cx = SX(960), cy = SY(920), R = SC(680);
        /* Horizon arc */
        ring_seg(cx, cy, R, SC(18), 3.14159f, 6.28318f, C_SUN_GOLD, 80);
        ring_seg(cx, cy, R * 0.75f, SC(3), 3.14159f, 6.28318f, dim, 64);
        for (int i = 0; i <= 24; i++) {
            float a = 3.14159f + i * (3.14159f / 24.0f);
            linew(cx + cosf(a) * (R - SC(30)), cy + sinf(a) * (R - SC(30)), cx + cosf(a) * (R + SC(30)), cy + sinf(a) * (R + SC(30)), SC(3), C_CREAM);
        }
        float p = clamp01((t - 92.0f) / 3.4f);
        float a = 3.14159f + p * 3.14159f;
        float sx = cx + cosf(a) * R, sy = cy + sinf(a) * R;
        draw_spark(sx, sy, SC(110), t * 2, C_SUN_GOLD, C_CREAM, 12);
        srect(SX(0), SY(920), g_vw, SC(160), mixc(bg, C_PANEL, 0.6f));
        txt("AM", SX(220), SY(980), 68, C_CREAM, 1);
        txt("PM", SX(1700), SY(980), 68, C_CREAM, 1);
        txt("ON CALL // 24H", SX(960), SY(120), 48, C_ORANGE, 1);
        break;
    }

    case M_SM: {
        /* Heavy S block and light M block on platforms with central switch */
        srect(SX(480), SY(820), SC(400), SC(34), C_CREAM);
        srect(SX(1040), SY(820), SC(400), SC(18), C_CREAM);
        float drop1 = out_cubic(clamp01((t - 97.5f) / 0.42f));
        float y1 = SY(lerpf(360, 650, drop1));
        srect(SX(530), y1 - SC(150), SC(300), SC(290), C_ORANGE);
        placard_draw(PC_S_OR, SX(680), y1 - SC(4), SC(200), 1, 1.0f);
        float drop2 = out_cubic(clamp01((t - 98.1f) / 0.85f));
        float y2 = SY(lerpf(360, 680, drop2));
        srect(SX(1090), y2 - SC(150), SC(300), SC(290), C_INK2);
        rframe(SX(1090), y2 - SC(150), SC(300), SC(290), SC(4), C_CREAM_D);
        placard_draw(PC_M_ON_K, SX(1240), y2 - SC(4), SC(200), drop2, 1.0f);
        /* Upright switch between them */
        srect(SX(948), SY(320), SC(24), SC(500), C_CREAM);
        float knob_y = (t > 97.85f) ? SY(660) : SY(400);
        srect(SX(922), knob_y - SC(36), SC(76), SC(72), C_ORANGE);
        txt("ROLE", SX(960), SY(130), 68, C_CREAM, 1);
        break;
    }

    case M_TRANCE: {
        float cx = SX(960), cy = SY(540);
        float off = (1.0f - smoothk((t - 101.4f) / 1.9f));
        float sp_r = 1.0f - smoothk((t - 101.4f) / 2.0f) * 0.6f;
        uint32_t cols[3] = { C_CREAM, C_ORANGE, C_ORANGE_D };
        for (int k = 0; k < 3; k++) {
            float a = t * 2.2f + k * 2.0944f;
            float d = SC(150) * off;
            float ox = cosf(a) * d, oy = sinf(a) * d;
            ringw(cx + ox, cy + oy, SC(240), SC(8), mixc(bg, cols[k], 0.55f), 64);
            draw_spark(cx + ox, cy + oy, SC(86), t * (k % 2 ? -2 : 2) * sp_r, cols[k], C_CREAM, 12);
        }
        txt("LOOP = ON  //  TRANCE", cx, SY(950), 68, C_CREAM, 1);
        break;
    }

    case M_VIBRATE: {
        float cx = SX(1180), cy = SY(500);
        for (int k = 0; k < 12; k++) {
            float rr = fmodf(t * 380.0f + k * 110.0f, 1320.0f);
            float alpha = 1.0f - rr / 1320.0f;
            ringw(cx, cy, SC(rr), SC(3 + 10 * alpha), mixc(bg, C_ORANGE, alpha * 0.9f), 64);
        }
        draw_spark(cx, cy, SC(90 + 20 * kp), t * 3, C_ORANGE, C_ORANGE_H, 12);
        draw_spark(SX(520), SY(520), SC(76), -t * 2, C_ORANGE, C_CREAM, 12);
        extrude_text("VIBRATIONS", SX(960), fminf(SY(860), 880.0f), 132, C_CREAM, C_ORANGE_D, 1, 0.05f);
        break;
    }

    case M_COMPLETE: {
        float cx = SX(960), cy = SY(540);
        int petals = 12;
        for (int i = 0; i < petals; i++) {
            float a = -1.5708f + i * (6.2831853f / petals);
            float lock_t = 109.4f + i * 0.055f;
            float done = (v == 2) ? 1.0f : clamp01((t - lock_t) / 0.1f);
            float r = SC(lerpf(340, 292, done));
            float px = cx + cosf(a + (1 - done) * 0.6f) * r, py = cy + sinf(a + (1 - done) * 0.6f) * r;
            draw_spark(px, py, SC(44), a, done > 0.5f ? C_ORANGE : C_CREAM_D, C_ORANGE_H, 8);
        }
        if (v == 2) {
            ringw(cx, cy, SC(190), SC(12), C_ORANGE, 72);
            placard_draw(PC_COMPLETE, cx, cy, SC(76), 1, 1.0f);
        } else {
            txt("thinking...", cx, cy, 68, C_CREAM_D, 1);
        }
        break;
    }

    default:
        draw_motif_art2(m, v, pal, t);
        break;
    }
}
