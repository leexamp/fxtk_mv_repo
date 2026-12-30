/* gz_wins.h — interior renderers for LETTER, PARAM, PLATE, VOW, LYRIC windows */
#pragma once
#include "gz_stage.h"

#define C_LYR_DIM FX_RGB(146, 104, 124)

static void win_frame(float w, float h, const char *title, uint32_t body, uint32_t bar, uint32_t acc) {
    srect(0, 0, w, h, body);
    srect(0, 0, w, 32, bar);
    srect(0, 30, w, 3, acc);
    circw(20, 16, 6, acc);
    txt(title, 34, 17, 16, C_CREAM, 0);
    /* Decorative three small squares on right (not fake buttons, just stationery rivets) */
    for (int k = 0; k < 3; k++) rframe(w - 64 + k * 18, 11, 10, 10, 2, acc);
    rframe(1, 1, w - 2, h - 2, 2, acc);
}

static int active_lyric_gz(float t) {
    int found = -1;
    for (int i = 0; i < N_LYRICS; i++) {
        float lt = LYR_T[i], nt = (i + 1 < N_LYRICS) ? LYR_T[i + 1] : SONG_DUR;
        float hold = fminf(nt - 0.015f, lt + LYR_DUR[i] + 0.14f);
        if (nt - lt < 0.45f && i + 1 < N_LYRICS) hold = nt - 0.015f;
        if (t >= lt - 0.04f && t < hold) found = i;
    }
    return found;
}

/* LETTER (640x400): stationery sheet with stamp & active/next lyric lines */
static void draw_letter_win(float t, const Shot *s) {
    win_frame(g_vw, g_vh, "letter.note // 情书手账", C_PAPER_D, C_PLUM, C_ROSE);
    /* Inner paper sheet */
    float x = 22, y = 46, w = g_vw - 44, h = g_vh - 66;
    srect(x, y, w, h, C_PAPER);
    rframe(x, y, w, h, 2, C_GOLD_D);
    /* Stamp top-right with perforated squares */
    float sx = x + w - 92, sy = y + 18;
    srect(sx, sy, 64, 76, C_CREAM);
    rframe(sx, sy, 64, 76, 2, C_ROSE_D);
    draw_heart(sx + 32, sy + 36, 18, C_ROSE);
    /* Postmark circle */
    ringw(sx - 6, sy + 34, 30, 2.5f, mixc(C_PAPER, C_PLUM, 0.35f), 36);
    ringw(sx - 6, sy + 34, 24, 1.5f, mixc(C_PAPER, C_PLUM, 0.35f), 32);

    int li = active_lyric_gz(t);
    if (li >= 0) {
        int p = (li > 0) ? li - 1 : 0, n = (li + 1 < N_LYRICS) ? li + 1 : li;
        /* Previous line small & muted with gold tick */
        txt(LYR_TXT[p], x + 26, y + 64, 24, C_PAPER_SH, 0);
        srect(x + 26, y + 86, 60, 3, C_GOLD);
        /* Current line big */
        float frac = clamp01((t - LYR_T[li] + 0.03f) / fmaxf(0.2f, LYR_DUR[li] * 0.85f));
        txt_karaoke(LYR_TXT[li], x + 26, y + 156, 34, mixc(C_PAPER, C_ROSE_D, 0.3f), C_ROSE_D, 0, frac);
        /* Gold underline rule */
        srect(x + 26, y + 192, (w - 140) * frac, 3, C_GOLD_D);
        /* Next line */
        txt(LYR_TXT[n], x + 26, y + 244, 24, C_GREY, 0);
        txt("Next line...", x + 26, y + 282, 16, C_PAPER_SH, 0);
    } else {
        /* Interlude keepsake card */
        for (int k = 0; k < 5; k++) srect(x + 30, y + 70 + k * 44, w - 170 - (k % 2) * 50, 6, mixc(C_PAPER, C_GOLD_D, 0.35f));
        draw_rings_linked(x + w - 120, y + h - 80, 52, 36, 8, C_ROSE, C_GOLD, C_PAPER, 1);
        txt("Letter to you", x + 30, y + h - 46, 24, C_INK_D, 0);
    }
}

/* PARAM (480x300): love ledger meters */
static void draw_param_win(float t, const Shot *s) {
    uint32_t acc = (s->pal == PAL_PAPER || s->pal == PAL_GOLD || s->pal == PAL_PURE) ? C_ROSE : C_GOLD;
    win_frame(g_vw, g_vh, "heart.ledger // 心动计量", C_PLUM, C_PLUM2, C_ROSE);
    /* Values: monotonic covenant progress + warm/soft/approach by section */
    float warm_k = 0.25f, soft_k = 0.25f, prox_k = 0.12f, vow_k = 0.0f;
    warm_k = clamp01(0.25f + 0.5f * env_band(t, 0) + 0.3f * (t > 47.0f && t < 49.8f ? 1 : 0) + 0.3f * (t > 160.0f && t < 162.5f ? 1 : 0));
    soft_k = clamp01(0.2f + 0.6f * ((t > 52.5f && t < 55.4f) || (t > 117.0f && t < 121.4f) || (t > 165.5f && t < 168.5f) ? 1.0f : 0.3f) + 0.12f * sinf(t * 2.5f));
    prox_k = clamp01(0.1f + 0.8f * (t / 170.0f) + (s->motif == G_APPROACH ? 0.15f : 0.0f));
    vow_k = t < 55.3f ? clamp01(t / 55.3f) * 0.3f : (t < 123.1f ? 0.3f + clamp01((t - 55.3f) / 67.8f) * 0.35f : 0.65f + clamp01((t - 123.1f) / 48.0f) * 0.35f);

    static const char *const LBL[4] = { "温暖度", "柔软度", "心意靠近", "契约值" };
    float vals[4] = { warm_k, soft_k, prox_k, vow_k };
    for (int i = 0; i < 4; i++) {
        float y = 52 + i * 58;
        draw_heart(34, y + 16, 12, i == 3 ? C_GOLD : C_ROSE);
        txt(LBL[i], 56, y + 16, 24, C_CREAM, 0);
        /* Track */
        float tx = 172, tw = 190;
        srect(tx, y + 6, tw, 20, C_PLUM_D);
        rframe(tx, y + 6, tw, 20, 2, mixc(C_PLUM, acc, 0.6f));
        float f = clamp01(vals[i]);
        srect(tx + 2, y + 8, (tw - 4) * f, 16, i == 3 ? C_GOLD : C_ROSE);
        /* Knob marker */
        srect(tx + (tw - 4) * f - 3, y + 2, 6, 28, C_CREAM);
        txt(s_pct_lbl[(int)(f * 100.0f + 0.5f)], g_vw - 22, y + 16, 24, i == 3 ? C_GOLD_H : C_CREAM, 2);
    }
}

/* PLATE (640x400): keepsake close-up print */
static void draw_plate_win(float t, const Shot *s) {
    int m = s->motif, pal = s->pal;
    int paper = (pal == PAL_PAPER || pal == PAL_GOLD || pal == PAL_PURE);
    uint32_t bg = paper ? C_PAPER : C_PLUM;
    uint32_t acc = paper ? C_GOLD_D : C_GOLD;
    srect(0, 0, g_vw, g_vh, bg);
    /* Subtle radial frame */
    rframe(14, 38, g_vw - 28, g_vh - 52, 3, mixc(bg, acc, 0.6f));

    float cx = g_vw * 0.5f, cy = g_vh * 0.54f;
    uint32_t fg = paper ? C_INK_D : C_CREAM;

    if (m == G_ENV_OPEN || m == G_TRIPTYCH) {
        draw_env_icon(cx, cy + 10, 320, 200, C_CREAM, C_ROSE_D, C_SEAL, (t < 15.0f) ? clamp01((t - 4.2f) / 11.0f) * 0.7f : 0.0f);
    } else if (m == G_MOON) {
        draw_crescent(cx - 20, cy, 105, C_GOLD, bg);
        for (int k = 0; k < 8; k++) {
            float a = k * 0.7854f + t * 0.3f;
            draw_star4(cx + cosf(a) * 150, cy + sinf(a) * 125, 16, k % 2 ? C_ROSE : C_GOLD);
        }
    } else if (m == G_MIRACLE || m == G_SPARKLE) {
        for (int k = 0; k < 12; k++) {
            float a = k * 0.5236f + t * 0.5f;
            triw(cx + cosf(a) * 55, cy + sinf(a) * 55, cx + cosf(a - 0.2f) * 155, cy + sinf(a - 0.2f) * 155, cx + cosf(a + 0.2f) * 155, cy + sinf(a + 0.2f) * 155, k % 2 ? C_ROSE : C_GOLD);
        }
        draw_star4(cx, cy, 64, paper ? C_ROSE_D : C_CREAM);
    } else if (m == G_GIFT) {
        draw_gift_icon(cx, cy + 30, 220, (m == G_GIFT && t > 35.8f && t < 38.6f) ? 50.0f : 0.0f, t, 0);
    } else if (m == G_DROP || m == G_RIPPLE) {
        draw_drop_shape(cx, cy - 10, 75, C_DROP_C, C_WHITE);
        for (int r = 0; r < 4; r++) {
            float rr = 70 + fmodf(t * 90 + r * 50, 200);
            ring_seg(cx, cy + 55, rr, 3, 0.15f, 3.0f, C_GOLD_D, 24);
        }
    } else if (m == G_COVENANT || m == G_FESTIVAL) {
        ringw(cx, cy, 130, 3, C_GOLD_D, 64);
        draw_rings_linked(cx, cy, 110, 76, 18, C_ROSE, C_GOLD, bg, 1);
        draw_heart(cx, cy - 122, 24, C_SEAL);
    } else if (m == G_ROAD || m == G_CORRIDOR) {
        draw_bow(cx, cy - 20, 1.7f, C_ROSE);
        draw_heart(cx, cy + 75, 34, C_GOLD);
    } else if (m == G_MOUNTAIN || m == G_SPLIT_LINE) {
        triw(cx - 150, cy + 90, cx - 20, cy - 85, cx + 90, cy + 90, C_ROSE);
        triw(cx - 20, cy + 90, cx + 80, cy - 45, cx + 170, cy + 90, C_GOLD_D);
        linew(cx - 20, cy - 85, cx - 20, cy - 145, 5, C_INK_D);
        triw(cx - 20, cy - 145, cx + 40, cy - 128, cx - 20, cy - 112, C_SEAL);
    } else if (m == G_PAPER_FLOWER) {
        for (int k = 0; k < 10; k++) {
            float a = k * 0.6283f + t * 0.4f;
            ellipse_rot(cx + cosf(a) * 55, cy + sinf(a) * 55, 48, 22, a, k % 2 ? C_ROSE : C_GOLD);
        }
        circw(cx, cy, 28, C_SEAL);
    } else if (m == G_PLAIN) {
        ringw(cx, cy, 68, 10, C_GREY, 48);
    } else {
        /* Rings / approach / soft / crystal default emblem */
        float sep = (m == G_APPROACH) ? (150.0f + 30.0f * cosf(t * 2.0f)) : 120.0f;
        draw_rings_linked(cx, cy, sep, 82, 18, C_ROSE, C_GOLD, bg, (m != G_APPROACH));
        draw_heart(cx, cy - 128, 24, C_ROSE);
    }
    (void)fg;
    /* Top ribbon header */
    srect(0, 0, g_vw, 32, paper ? C_INK_D : C_PLUM2);
    txt("keepsake.frame // 信物特写", 18, 17, 16, C_CREAM, 0);
    rframe(1, 1, g_vw - 2, g_vh - 2, 3, paper ? C_GOLD_D : C_ROSE);
}

/* VOW (760x420): golden covenant wax-seal modal (miku Alert-window counterpart) */
static void draw_vow_win(float t, const Shot *s) {
    srect(0, 0, g_vw, g_vh, C_GOLD_PAPER);
    /* Double ornamental border */
    rframe(8, 8, g_vw - 16, g_vh - 16, 6, C_GOLD_D);
    rframe(22, 22, g_vw - 44, g_vh - 44, 2, C_GOLD_D);
    /* Top title strip */
    srect(22, 22, g_vw - 44, 48, C_INK_D);
    txt("PINKY PROMISE  //  金色契约书", 44, 47, 24, C_GOLD_H, 0);
    draw_star4(g_vw - 52, 46, 12, C_GOLD);

    /* Interlocked rings */
    draw_rings_linked(g_vw * 0.5f, 165, 128, 72, 15, C_ROSE, C_GOLD, C_GOLD_PAPER, 1);

    /* Wax seal stamping animation: u_local based */
    float u_local = t - s->t0;
    float stamp_t = clamp01(u_local / 0.42f);
    float drop_y = (1.0f - out_cubic(stamp_t)) * 150.0f;
    float sc = 1.0f + (1.0f - out_back(stamp_t)) * 0.45f;
    float sx = 220, sy = 296;
    /* Target outline when not landed */
    if (stamp_t < 0.98f) ringw(sx, sy, 74, 3, C_GOLD_D, 40);
    /* Wax seal body */
    float rr = 72.0f * sc;
    circw(sx, sy + drop_y, rr + 5, mixc(C_SEAL, C_INK_D, 0.35f));
    circw(sx, sy + drop_y, rr, C_SEAL);
    ringw(sx, sy + drop_y, rr * 0.82f, 4, mixc(C_SEAL, C_WHITE, 0.3f), 48);
    txt("契约", sx, sy + drop_y - 2, 48, C_CREAM, 1);

    /* Right side vow lines & forever text */
    txt("交换无名指", 348, 248, 34, C_INK_D, 0);
    txt("金色的契约", 348, 296, 48, C_ROSE_D, 0);
    txt("WITH YOU, AS FAR AS IT GOES", 348, 352, 16, C_GOLD_D, 0);
    /* Shockwave ring on stamp landing */
    if (stamp_t > 0.7f && stamp_t < 1.0f) {
        float p = (stamp_t - 0.7f) / 0.3f;
        ringw(sx, sy, 74 + p * 90, 4 * (1 - p) + 1, C_GOLD_D, 48);
    }
}

/* LYRIC (1280x124): bottom karaoke bar */
static void draw_lyric_win(float t) {
    int li = active_lyric_gz(t);
    if (li < 0) return;
    srect(0, 0, g_vw, g_vh, C_PLUM);
    srect(0, 0, g_vw, 4, C_GOLD);
    srect(0, g_vh - 3, g_vw, 3, C_GOLD_D);
    srect(24, 22, 6, 76, C_ROSE);
    srect(g_vw - 30, 22, 6, 76, C_ROSE);

    float lt = LYR_T[li], dur = LYR_DUR[li];
    float frac = clamp01((t - lt + 0.03f) / fmaxf(0.2f, dur * 0.88f));
    txt_karaoke(LYR_TXT[li], g_vw * 0.5f, 50, 48, C_LYR_DIM, C_CREAM, 1, frac);
    txt(LYR_CAP[li], g_vw * 0.5f, 101, 16, C_GOLD, 1);
    srect(48, g_vh - 9, (g_vw - 96) * clamp01((t - lt) / fmaxf(0.1f, dur)), 3, C_ROSE);
}
