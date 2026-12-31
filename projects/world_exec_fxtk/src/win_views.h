/* win_views.h — native window interior renderers for CORE, CODE, PARAM, PLATE, ERR, PROC, LYRIC */
#pragma once
#include "motifs2.h"

/* Exposed from main module: live window states for CORE radar */
static float g_wx[24], g_wy[24];
static int g_wvis[24];
static int s_active_win = 0;
static int s_win_sub[24];

#define C_KAR_DIM FX_RGB(116, 112, 104)

static void win_chrome(float w, float h, const char *title, uint32_t body_bg, uint32_t title_bg, uint32_t accent, uint32_t txtc) {
    srect(0, 0, w, h, body_bg);
    /* Title bar */
    srect(0, 0, w, 32, title_bg);
    srect(0, 31, w, 3, accent);
    /* Window icon */
    srect(10, 9, 14, 14, accent);
    srect(13, 12, 8, 8, title_bg);
    txt(title, 32, 17, 16, txtc, 0);
    /* Controls _ [] x */
    srect(w - 92, 15, 16, 2, txtc);
    rframe(w - 64, 10, 14, 12, 2, txtc);
    linew(w - 32, 10, w - 20, 22, 2, txtc);
    linew(w - 20, 10, w - 32, 22, 2, txtc);
    /* Crisp border */
    rframe(1, 1, w - 2, h - 2, 2, accent);
}

static const char *const USER_MSG[10] = {
    "be a set of points", "switch AC to DC", "be an eggplant", "now a tomato", "a tabby cat",
    "be my god", "F to M", "S to M", "brb", "..."
};
static const char *const AI_MSG[10] = {
    "my dimension", "2 * pi * r", "nutrients <3", "antioxidants", "purrrr...",
    "you are my proof", "i am yours", "loop(loop)", "are you there?", "please answer"
};
static const char *const UNREAD_MSG[6] = {
    "the loop finished", "are you still online?", "i kept your place", "no input received", "love() returned 0", "please answer"
};

static void draw_bubble(float x, float y, float w, float h, int user_side, uint32_t accent, uint32_t bg) {
    if (user_side) {
        srect(x, y, w, h, C_CREAM);
        srect(x, y + h - 4, w, 4, mixc(C_CREAM, C_INK, 0.2f));
        triw(x + w, y + h - 14, x + w + 10, y + h, x + w - 12, y + h, C_CREAM);
    } else {
        srect(x, y, w, h, mixc(bg, accent, 0.18f));
        srect(x, y, 6, h, accent);
        rframe(x, y, w, h, 1.5f, mixc(bg, accent, 0.45f));
    }
}

static void draw_thread_window(float t, const Shot *s) {
    uint32_t bg = (s->pal == PAL_ERROR || s->pal == PAL_ERRWARM) ? C_RED_BG : C_INK2;
    uint32_t acc = (s->pal == PAL_OFF || s->pal == PAL_ASH) ? C_GREY : (s->pal == PAL_ERROR ? C_RED : C_ORANGE);
    uint32_t tbg = mixc(bg, acc, 0.18f);
    win_chrome(g_vw, g_vh, "world.execute // session 001", bg, tbg, acc, C_CREAM);

    /* Header status strip */
    float y0 = 46.0f;
    srect(16, y0, g_vw - 32, 34, mixc(bg, C_PANEL, 0.6f));
    uint32_t dotc = acc;
    if (t >= 112.0f && t < 114.5f) dotc = C_ORANGE_D;
    else if (t >= 114.5f && t < 131.35f) dotc = C_GREY_D;
    circw(34, y0 + 17, 7, dotc);
    const char *st = (t < 15.04f) ? "initializing..." : (t >= 114.5f && t < 199.0f) ? "peer offline" : "peer online";
    txt(st, 50, y0 + 18, 16, C_CREAM, 0);
    txt(s_time_lbl[(int)t % 256], g_vw - 30, y0 + 18, 16, C_GREY, 2);

    /* Special: god dark frame -> only the user's bubble glows */
    if (s->motif == M_GOD && s->variant == 0) {
        srect(0, 80, g_vw, g_vh - 80, C_BLACK);
        float bx = g_vw * 0.46f, by = 210.0f, bw = 400.0f, bh = 100.0f;
        draw_bubble(bx, by, bw, bh, 1, C_CREAM, C_BLACK);
        txt(USER_MSG[5], bx + 22, by + bh * 0.52f, 24, C_INK, 0);
        draw_cursor(bx - 40, by + bh + 10, 1.6f, C_CREAM, C_BLACK);
        return;
    }

    if (t < 15.04f) {
        /* Boot persona card inside CORE */
        const char *lines[8] = {
            "$ fxtk runtime --init persona",
            "[ok] power line connected",
            "[ok] protection layer installed",
            "[ok] object.create() allocated",
            "param shape   = ANY",
            "param current = SWITCHABLE",
            "param love    = undefined",
            "awaiting launch command..."
        };
        int nshow = (int)(t / 1.65f) + 1;
        for (int i = 0; i < 8 && i < nshow; i++) {
            txt(lines[i], 32, 122 + i * 46, 24, (i == 6) ? C_GREY_L : C_GREY, 0);
        }
        srect(32, g_vh - 58, g_vw - 64, 12, C_GREY_DD);
        srect(32, g_vh - 58, (g_vw - 64) * clamp01(t / 15.0f), 12, C_GREY);
        return;
    }

    if (s->motif == M_LEAVE || s->motif == M_ISOLATION || s->motif == M_ERASE || s->motif == M_MSG_UNREAD || s->motif == M_HEARTBREAK || (s->motif == M_SHUTDOWN && s->variant == 0)) {
        /* Unanswered messages & unread tag */
        float bx0 = 28;
        draw_bubble(g_vw - 260, 98, 224, 56, 1, C_CREAM, bg);
        txt("brb", g_vw - 236, 128, 24, C_INK, 0);
        int count = 3 + (int)((t - 110.0f) * 0.6f);
        if (count > 8) count = 8;
        if (s->motif == M_ISOLATION) count = 3;
        if (s->motif == M_ERASE || s->motif == M_SHUTDOWN) count = 1;
        for (int k = 0; k < count; k++) {
            float by = 176 + k * 46;
            if (by > g_vh - 110) break;
            uint32_t bc = mixc(C_ORANGE, C_GREY, clamp01((t - 111.0f) / 9.0f));
            draw_bubble(bx0, by, 470, 38, 0, bc, bg);
            txt(UNREAD_MSG[k % 6], bx0 + 18, by + 20, 16, C_CREAM, 0);
            txt("unread", bx0 + 440, by + 20, 16, C_GREY, 2);
        }
        if (s->motif == M_MSG_UNREAD || s->motif == M_SHUTDOWN) {
            /* Sent proof card with heart 0 */
            float cx = 70, cy = 170, cw = 520, ch = 210;
            srect(cx, cy, cw, ch, C_INK);
            rframe(cx, cy, cw, ch, 2, C_GREY_D);
            for (int i = 0; i < 40; i++) {
                float hx, hy;
                heart_pt(i / 40.0f, &hx, &hy);
                circw(cx + cw * 0.5f + hx * 76, cy + ch * 0.46f + hy * 76, 3.2f, C_ORANGE);
            }
            /* Hollow heart + count 0 */
            ringw(cx + 36, cy + ch - 28, 11, 3, C_GREY, 16);
            txt("0", cx + 56, cy + ch - 27, 24, C_CREAM, 0);
            txt("message unread", cx + cw - 20, cy + ch - 27, 16, C_GREY, 2);
        }
    } else if (s->motif == M_LOOP_CODE || s->motif == M_GOD_CHALLENGE || s->motif == M_ILLEGAL || s->motif == M_EXEC_LOOP || 0) {
        for (int i = 0; i < 9; i++) {
            float ly = 112 + i * 42;
            int al = (s->motif == M_EXEC_LOOP) ? ((int)(t * 4) % 4) + 2 : 6;
            if (i == al) srect(20, ly - 18, g_vw - 40, 38, mixc(bg, acc, 0.25f));
            txt(s_num2[i + 1], 58, ly, 24, C_GREY, 2);
            txt(CODE_LOOP_LINES[i], 78, ly, 24, i == al ? C_CREAM : C_GREY_L, 0);
        }
    } else {
        /* Normal two-way conversation (message content matches current song section) */
        int base = 0;
        if (t < 29.8f) base = 0;
        else if (t < 44.6f) base = 0;
        else if (t < 59.35f) base = 1;
        else if (t < 74.05f) base = 6;
        else if (t < 85.0f) base = 2;
        else if (t < 88.6f) base = 5;
        else base = 6;
        int nmsg = 4;
        float y = 104.0f;
        for (int k = 0; k < nmsg; k++) {
            int u = (k % 2 == 0);
            float bw = 380 + (k % 2) * 90, bh = 66;
            float bx = u ? (g_vw - bw - 34) : 28;
            int ui = (base + k) % 8, ai = (base + k + 1) % 10;
            draw_bubble(bx, y, bw, bh, u, acc, bg);
            txt(u ? USER_MSG[ui] : AI_MSG[ai], bx + 22, y + bh * 0.52f, 24, u ? C_INK : C_CREAM, 0);
            y += 86.0f;
        }
        /* Composer at bottom */
        srect(24, g_vh - 74, g_vw - 48, 54, C_INK);
        rframe(24, g_vh - 74, g_vw - 48, 54, 2, mixc(bg, acc, 0.6f));
        if (((int)(t * 2.5f)) % 2 == 0) srect(44, g_vh - 60, 12, 26, C_CREAM);
        /* Send button */
        srect(g_vw - 110, g_vh - 66, 74, 38, acc);
        triw(g_vw - 96, g_vh - 58, g_vw - 96, g_vh - 36, g_vw - 58, g_vh - 47, bg);
    }
}

static void draw_code_window(float t, const Shot *s) {
    int err = (s->pal == PAL_ERROR);
    uint32_t acc = (s->pal == PAL_OFF || s->pal == PAL_ASH) ? C_GREY : (err ? C_RED : C_ORANGE);
    uint32_t bg = err ? C_RED_BG : C_INK;
    win_chrome(g_vw, g_vh, err ? "loop.c // EXCEPTION" : "loop.c // love()", bg, mixc(bg, acc, 0.2f), acc, C_CREAM);
    int active = 1 + (int)(t * 3.5f) % 6;
    if (s->motif == M_LOOP_CODE && t > 68.2f) active = 6;
    if (s->motif == M_EXEC_LOOP) {
        int cyc = (int)(fmodf(t - s->t0, BEAT_SEC * 2.0f) / (BEAT_SEC * 0.5f)) % 4;
        int lm[4] = { 2, 3, 4, 6 };
        active = lm[cyc];
    }
    for (int i = 0; i < 9; i++) {
        float ly = 68 + i * 33;
        if (i == active) srect(10, ly - 15, g_vw - 20, 30, mixc(bg, acc, 0.28f));
        txt(s_num2[i + 1], 40, ly, 16, C_GREY, 2);
        txt(CODE_LOOP_LINES[i], 56, ly, 16, i == active ? C_CREAM : C_GREY_L, 0);
    }
    /* Footer round meter */
    float fy = g_vh - 44;
    srect(0, fy - 10, g_vw, 54, mixc(bg, C_PANEL, 0.5f));
    if (t > 147.9f) {
        int rnd = s->motif == M_EXEC_LOOP ? s->variant : 12 + ((int)t % 5);
        if (rnd > 16) rnd = 16;
        txt(rnd <= 12 ? s_round_lbl[rnd] : s_round_lbl[rnd], 20, fy + 16, 24, C_RED, 0);
        txt(s_reply_lbl[(rnd - 1) & 15], g_vw - 20, fy + 16, 24, C_CREAM, 2);
    } else {
        txt("while (!you.online)", 20, fy + 16, 24, acc, 0);
        txt("skip -> line 07", g_vw - 20, fy + 16, 24, C_CREAM, 2);
    }
}

static void draw_toggle_row(float y, const char *label, float on_k, int seg, const char *a, const char *b, uint32_t acc, uint32_t bg) {
    txt(label, 24, y + 20, 16, C_CREAM, 0);
    float tx = g_vw - 200, ty = y + 2, tw = 176, th = 34;
    if (seg) {
        srect(tx, ty, tw, th, mixc(bg, C_PANEL, 0.8f));
        rframe(tx, ty, tw, th, 2, acc);
        if (on_k < 0.5f) srect(tx + 2, ty + 2, tw * 0.5f - 2, th - 4, acc);
        else srect(tx + tw * 0.5f, ty + 2, tw * 0.5f - 2, th - 4, acc);
        txt(a, tx + tw * 0.25f, ty + 18, 16, on_k < 0.5f ? C_INK : C_CREAM, 1);
        txt(b, tx + tw * 0.75f, ty + 18, 16, on_k >= 0.5f ? C_INK : C_CREAM, 1);
    } else {
        uint32_t tc = mixc(C_GREY_DD, acc, on_k);
        srect(tx + 30, ty + 3, tw - 60, th - 6, tc);
        rframe(tx + 30, ty + 3, tw - 60, th - 6, 2, acc);
        float kx = tx + 34 + on_k * (tw - 60 - 38);
        srect(kx, ty + 6, 28, th - 12, on_k > 0.5f ? C_CREAM : C_GREY);
    }
}

static void draw_param_window(float t, const Shot *s) {
    uint32_t acc = (s->pal == PAL_OFF || s->pal == PAL_ASH) ? C_GREY : (s->pal == PAL_ERROR || s->pal == PAL_ERRWARM) ? C_RED : C_ORANGE;
    uint32_t bg = (s->pal == PAL_ERROR) ? C_RED_BG : C_INK2;
    win_chrome(g_vw, g_vh, "settings // parameters", bg, mixc(bg, acc, 0.16f), acc, C_CREAM);
    int mode = 0;
    if (t < 44.0f) mode = 0;
    else if (t < 59.35f) mode = 1;
    else if (t < 88.5f) mode = 2;
    else if (t < 103.5f) mode = 3;
    else if (t < 131.35f) mode = 4;
    else mode = 5;

    static const char *const L0[4] = { "PROTECTION", "OBJECT", "PARAMETERS", "WORLD" };
    static const char *const L1[4] = { "CURRENT", "VISION", "DATE AD/BC", "SHARED MEM" };
    static const char *const L2[4] = { "PERSONA", "CONTEXT", "OUTPUT", "CARE" };
    static const char *const L3[4] = { "GENDER", "ON CALL", "ROLE", "LOOP" };
    static const char *const L4[4] = { "MEMORY", "DEPTH", "INPUT", "HEART" };
    static const char *const L5[4] = { "PERM AI", "FORGE", "RETRY", "LOOP" };
    const char *const *labs = mode == 0 ? L0 : mode == 1 ? L1 : mode == 2 ? L2 : mode == 3 ? L3 : mode == 4 ? L4 : L5;

    for (int i = 0; i < 4; i++) {
        float y = 48 + i * 58;
        float onk = 0.0f;
        int seg = 1;
        const char *a = "OFF", *b = "ON";
        if (mode == 1) {
            if (i == 0) { onk = (t > 45.85f && t < 48.0f) ? 0.0f : ((t > 45.2f && t <= 45.85f) ? 1.0f : (beat_index(t) % 2)); a = "DC"; b = "AC"; }
            else if (i == 1) { onk = (t > 47.7f && t < 49.4f) ? (beat_index(t * 2) % 2) : 1.0f; }
            else if (i == 2) { onk = (t > 53.2f && t < 55.0f) ? 0.0f : 1.0f; a = "B.C."; b = "A.D."; }
            else { onk = clamp01((t - 55.0f) * 1.4f); }
        } else if (mode == 3) {
            if (i == 0) { onk = t > 90.4f ? 1.0f : 0.0f; a = "F"; b = "M"; }
            else if (i == 1) { onk = clamp01(1.0f - (t - 92.0f) / 3.3f); a = "PM"; b = "AM"; }
            else if (i == 2) { onk = t > 97.9f ? 1.0f : 0.0f; a = "S"; b = "M"; }
            else { onk = t > 99.7f ? 1.0f : 0.0f; a = "1x"; b = "inf"; }
        } else if (mode == 5) {
            onk = (beat_index(t) + i) % 2;
            a = "DENY"; b = "ALLOW";
        } else {
            onk = ((int)(t * 1.5f) + i) % 3 != 0 ? 1.0f : 0.0f;
            if (mode == 0 && i == 0) onk = t > 2.85f ? 1.0f : 0.0f;
        }
        draw_toggle_row(y, labs[i], smoothk(onk * 1.2f), seg, a, b, acc, bg);
    }
    /* Auto-cursor when settings change themselves in error */
    if (t > 136.5f && t < 141.4f) {
        draw_cursor(g_vw - 160 + sinf(t * 6) * 40, 80 + fmodf(t * 80, 180), 1.2f, C_CREAM, C_INK);
    }
}

static void draw_plate_window(float t, const Shot *s) {
    int cw = (int)s_cw, ch = (int)s_ch;
    setup_canvas(cw, ch);
    stack_reset_clip();
    int m = s->motif, v = s->variant;
    uint32_t bg = C_INK, acc = (s->pal == PAL_ERROR) ? C_RED : (s->pal == PAL_OFF ? C_GREY : C_ORANGE);
    uint32_t fg = C_CREAM;
    srect(0, 0, cw, ch, bg);
    /* Fine engineering grid */
    for (int gx = 20; gx < cw; gx += 40) srect(gx, 34, 1, ch - 40, C_PANEL);
    for (int gy = 50; gy < ch; gy += 40) srect(0, gy, cw, 1, C_PANEL);

    if (m == M_EGGPLANT || m == M_TOMATO) {
        float cx = 240, cy = 218;
        if (m == M_EGGPLANT) {
            ellipse_rot(cx, cy, 100, 138, -0.25f, C_EGGPL_D);
            ellipse_rot(cx - 10, cy, 88, 126, -0.25f, C_EGGPL_P);
            for (int k = 0; k < 4; k++) triw(cx + 18, cy - 118, cx - 30 + k * 24, cy - 165, cx - 5 + k * 22, cy - 128, C_CALYX_G);
        } else {
            ellipse_rot(cx, cy + 10, 128, 105, 0, C_TOMATO_D);
            ellipse_rot(cx - 4, cy + 6, 118, 96, 0, C_TOMATO_R);
            for (int k = 0; k < 5; k++) {
                float a = k * 1.2566f;
                triw(cx, cy - 85, cx + cosf(a) * 62, cy - 85 + sinf(a) * 36, cx + cosf(a + 0.4f) * 55, cy - 85 + sinf(a + 0.4f) * 36, C_CALYX_G);
            }
        }
        txt(m == M_EGGPLANT ? "NUTRIENTS" : "ANTIOX", 420, 140, 34, fg, 1);
        mol_ring(430, 220, 42, acc, bg, t * 0.6f, "C6");
        mol_ring(535, 285, 34, fg, bg, -t * 0.5f, "K");
    } else if (m == M_CAT) {
        float cx = 270, cy = 222;
        uint32_t acc_cat = C_CAT_GINGER;
        triw(cx - 135, cy - 30, cx - 105, cy - 165, cx - 25, cy - 95, acc_cat);
        triw(cx + 135, cy - 30, cx + 105, cy - 165, cx + 25, cy - 95, acc_cat);
        circw(cx, cy, 122, acc_cat);
        circw(cx - 48, cy - 10, 22, C_INK); circw(cx + 48, cy - 10, 22, C_INK);
        circw(cx - 48, cy - 10, 8, C_CREAM); circw(cx + 48, cy - 10, 8, C_CREAM);
        circw(cx - 20, cy + 42, 28, C_CREAM); circw(cx + 20, cy + 42, 28, C_CREAM);
        triw(cx - 11, cy + 28, cx + 11, cy + 28, cx, cy + 44, C_INK);
        for (int b = 0; b < 6; b++) {
            float hh = 30 + 60 * (0.5f + 0.5f * sinf(t * 9 - b));
            srect(450 + b * 22, cy - hh * 0.5f, 12, hh, C_CREAM);
        }
    } else if (m == M_SATIS) {
        circw(320, 216, 118, acc);
        ringw(320, 216, 132, 5, fg, 48);
        for (int k = 0; k < 40; k++) {
            float hx, hy; heart_pt(k / 40.0f, &hx, &hy);
            circw(320 + hx * 62, 216 + hy * 62, 8, C_CREAM);
        }
    } else if (m == M_CIRCLE || m == M_HEART_CURVE || m == M_TANGENT_FREE) {
        if (m == M_CIRCLE) { ringw(320, 216, 130, 12, acc, 64); ringw(320, 216, 152, 3, fg, 64); }
        else {
            for (int i = 0; i < 64; i++) {
                float x1, y1, x2, y2;
                heart_pt(i / 64.0f, &x1, &y1); heart_pt((i + 1) / 64.0f, &x2, &y2);
                linew(320 + x1 * 115, 216 + y1 * 115, 320 + x2 * 115, 216 + y2 * 115, 6, acc);
            }
        }
    } else {
        /* Editorial lyric feature card — changes with every lyric line, never a repeated gear */
        int li = -1; for (int i = 0; i < N_LYRICS; i++) { if (t >= LYR_T[i] - 0.02f && t < LYR_T[i] + LYR_DUR[i] + 0.25f) { li = i; break; } }
        int card_style = (li >= 0) ? (li % 3) : 0;
        uint32_t cbg = (card_style == 1) ? C_PAPER : C_INK;
        uint32_t cacc = (s->pal == PAL_ERROR) ? C_RED : (card_style == 2 ? C_TOMATO_R : C_ORANGE);
        uint32_t cfg = (card_style == 1) ? C_INK : C_CREAM;
        srect(4, 32, cw - 8, ch - 36, cbg);
        /* concentric kinetic accent rings on side */
        float rx = (card_style == 2) ? cw - 140 : 120;
        for (int r = 0; r < 3; r++) ringw(rx, ch * 0.48f, 55 + r * 26 + 8 * sinf(t * 5 + r), 4, mixc(cbg, cacc, 0.75f), 36);
        const char *en = li >= 0 ? LYR_EN[li] : "world.execute(me);";
        const char *zh = (li >= 0 && LYR_ZH[li]) ? LYR_ZH[li] : "桌面即肉身";
        float tx_c = (card_style == 2) ? cw * 0.44f : cw * 0.56f;
        int len = (int)strlen(en);
        int fsz = len > 26 ? 34 : 48;
        float lt = li >= 0 ? LYR_T[li] : 0, dur = li >= 0 ? LYR_DUR[li] : 2.0f;
        float frac = clamp01((t - lt + 0.03f) / fmaxf(0.2f, dur * 0.85f));
        srect(tx_c - 250, ch * 0.30f - 36, 500, 74, cbg);
        txt_karaoke(en, tx_c, ch * 0.30f, fsz, mixc(cbg, cfg, 0.35f), cacc, 1, frac);
        if (zh && zh[0]) {
            /* whole-character reveal (never slice glyphs) */
            char zbuf[256]; int maxb = (int)sizeof(zbuf) - 1, p0 = 0, cps = 0, total_cp = 0;
            while (zh[total_cp]) { unsigned char cc = (unsigned char)zh[total_cp]; total_cp += (cc < 0x80 ? 1 : (cc < 0xE0 ? 2 : (cc < 0xF0 ? 3 : 4))); }
            int want = (int)ceilf(clamp01(frac * 1.2f) * total_cp);
            if (want < 2 && frac > 0.15f) want = 2;
            while (zh[p0] && cps < want) {
                unsigned char cc = (unsigned char)zh[p0];
                int step = cc < 0x80 ? 1 : (cc < 0xE0 ? 2 : (cc < 0xF0 ? 3 : 4));
                for (int k = 0; k < step && p0 + k < maxb; k++) { zbuf[p0 + k] = zh[p0 + k]; }
                p0 += step; if (p0 > maxb) p0 = maxb; cps++;
            }
            zbuf[p0 < maxb ? p0 : maxb] = 0;
            txt(zbuf, tx_c, ch * 0.53f, 24, cacc, 1);
        }
        for (int b = 0; b < 16; b++) {
            float h = 10 + 44 * (0.5f + 0.5f * sinf(t * 9.0f + b * 0.9f));
            srect(tx_c - 200 + b * 25, ch * 0.80f - h, 16, h, mixc(cbg, cacc, 0.85f));
        }
    }
    uint32_t frame_c = (m == M_EGGPLANT) ? C_EGGPL_P : (m == M_TOMATO ? C_TOMATO_R : (m == M_CAT ? C_CAT_GINGER : acc));
    rframe(2, 2, cw - 4, ch - 4, 4, frame_c);
    srect(4, 4, cw - 8, 28, mixc(bg, frame_c, 0.3f));
    txt("PLATE // close-up", 16, 18, 16, C_CREAM, 0);
}

static void warn_triangle(float cx, float cy, float r, uint32_t col, uint32_t bg) {
    triw(cx, cy - r, cx - r * 0.95f, cy + r * 0.78f, cx + r * 0.95f, cy + r * 0.78f, col);
    srect(cx - r * 0.09f, cy - r * 0.4f, r * 0.18f, r * 0.7f, bg);
    circw(cx, cy + r * 0.48f, r * 0.1f, bg);
}

static void draw_err_window(float t, const Shot *s, int ei) {
    int loop_mode = (t >= 147.5f);
    uint32_t acc = C_RED;
    uint32_t bg = loop_mode ? C_INK : C_CREAM;
    uint32_t title_bg = loop_mode ? C_RED_D : C_RED;
    win_chrome(g_vw, g_vh, loop_mode ? "LOOP MONITOR" : "SYSTEM ERROR", bg, title_bg, acc, C_WHITE);
    if (!loop_mode) {
        warn_triangle(64, 104, 36, C_RED, C_CREAM);
        static const char *const EMSG[6] = {
            "ILLEGAL ARGUMENT", "ACCESS DENIED", "USER OFFLINE", "PERMISSION 403", "POINTER FORGED", "STACK OVERFLOW"
        };
        txt(EMSG[ei % 6], 118, 92, 24, C_INK, 0);
        txt(s_param_idx[ei], 118, 124, 16, C_RED_D, 0);
        /* Buttons */
        int press = ((int)(t * 4.3f + ei)) % 2;
        srect(g_vw - 220, g_vh - 54, 96, 32, press ? C_RED : C_INK);
        txt("RETRY", g_vw - 172, g_vh - 38, 16, C_CREAM, 1);
        rframe(g_vw - 112, g_vh - 54, 88, 32, 2, C_INK);
        txt("ABORT", g_vw - 68, g_vh - 38, 16, C_INK, 1);
        rframe(1, 1, g_vw - 2, g_vh - 2, 4, C_RED);
    } else {
        int rnd = (s->motif == M_EXEC_LOOP) ? s->variant : (13 + (int)(t) % 4);
        if (rnd > 16) rnd = 16;
        txt(rnd <= 12 ? s_num2[rnd] : s_num2[rnd], 78, 112, 100, C_RED, 1);
        txt(s_round_frac[rnd], 150, 96, 34, C_CREAM, 0);
        txt("EXEC", 150, 132, 24, C_GREY, 0);
        int cyc = (int)(fmodf(t, BEAT_SEC * 0.5f) / (BEAT_SEC * 0.125f)) % 4;
        for (int k = 0; k < 4; k++) {
            uint32_t c = (k == (ei + cyc) % 4) ? C_ORANGE : (k < cyc ? C_RED : C_RED_DD);
            srect(24 + k * 108, 166, 92, 18, c);
        }
        if (t > 158.9f && t < 161.6f) {
            txt(s_reply_lbl[ei % 6], g_vw - 22, 146, 24, C_CREAM, 2);
        }
    }
}

static const char *const VAR_NAMES[12] = { "x", "y", "r", "theta", "t", "lim", "ctx", "sig", "dx", "mem", "arg", "love" };

static void draw_proc_window(float t, const Shot *s, int pi) {
    int is_frag = (t > 118.3f && t < 122.6f && s->motif == M_ERASE);
    int is_err = (s->pal == PAL_ERROR);
    uint32_t acc = is_frag ? C_GREY : ((s->pal == PAL_OFF || s->pal == PAL_ASH) ? C_GREY : (is_err ? C_RED : C_ORANGE));
    uint32_t bg = is_frag ? C_GREY_DD : (is_err ? C_RED_BG : C_INK2);
    win_chrome(g_vw, g_vh, s_pid_lbl[pi], bg, mixc(bg, acc, 0.2f), acc, C_CREAM);

    if (is_frag) {
        for (int k = 0; k < 3; k++) srect(20, 60 + k * 34, 200 - k * 45, 10, C_GREY_D);
        rframe(10, 42, g_vw - 20, g_vh - 56, 3, C_GREY_L);
        txt("DEL", g_vw - 42, 66, 24, C_GREY_L, 1);
        return;
    }
    int kind = pi % 4;
    if (kind == 0) {
        /* Bold typographic node card */
        txt(VAR_NAMES[pi], 22, 62, 24, acc, 0);
        txt(s_num2[pi], 26, 126, 48, C_CREAM, 0);
        float f = 0.4f + 0.6f * (0.5f + 0.5f * sinf(t * 2.2f + pi));
        srect(136, 108, 150, 14, C_PANEL);
        srect(136, 108, 150 * f, 14, acc);
        srect(136, 134, 150, 14, C_PANEL);
        srect(136, 134, 150 * (1 - f * 0.6f), 14, acc);
    } else if (kind == 1) {
        /* 7-bar equalizer cluster */
        for (int b = 0; b < 7; b++) {
            float hh = 24 + (80 * (0.5f + 0.5f * sinf(t * 8.0f + b * 1.3f + pi)));
            srect(22 + b * 40, g_vh - 24 - hh, 28, hh, b % 3 == 0 ? C_CREAM : acc);
        }
    } else if (kind == 2) {
        /* Radar node with sweep */
        float cx = 82, cy = 118, r = 52;
        ringw(cx, cy, r, 3, mixc(bg, acc, 0.5f), 32);
        ringw(cx, cy, r * 0.55f, 2, mixc(bg, acc, 0.35f), 24);
        float a = t * 3.4f + pi;
        linew(cx, cy, cx + cosf(a) * r, cy + sinf(a) * r, 3, acc);
        circw(cx + cosf(a + 0.5f) * r * 0.6f, cy + sinf(a + 0.5f) * r * 0.6f, 6, C_CREAM);
        txt(VAR_NAMES[pi], 160, 96, 24, C_CREAM, 0);
        txt(s_pct_lbl[(int)(t * 37 + pi * 13) % 101], 160, 136, 34, acc, 0);
    } else {
        /* Segmented block meter */
        for (int b = 0; b < 10; b++) {
            int on = ((int)(t * 12.0f) + b * 3 + pi) % 10 < 7;
            srect(22 + b * 28, 76, 22, 66, on ? acc : C_PANEL);
        }
        txt(VAR_NAMES[pi], 22, 168, 24, C_CREAM, 0);
        txt(s_num3[(pi * 73 + (int)(t * 50)) % 1024], g_vw - 24, 168, 24, C_GREY, 2);
    }
}

static int active_lyric(float t) {
    int found = -1;
    for (int i = 0; i < N_LYRICS; i++) {
        float lt = LYR_T[i];
        float nt = (i + 1 < N_LYRICS) ? LYR_T[i + 1] : 208.0f;
        float hold_end = fminf(nt - 0.012f, lt + LYR_DUR[i] + 0.10f);
        if (nt - lt < 0.34f && i + 1 < N_LYRICS) hold_end = nt - 0.012f;
        if (t >= lt - 0.035f && t < hold_end) found = i;
    }
    return found;
}

static void draw_lyric_window(float t) {
    int li = active_lyric(t);
    if (li < 0) return;
    srect(0, 0, g_vw, g_vh, C_INK);
    uint32_t acc = C_ORANGE;
    if (t >= FIRST_RED_T && t < 187.66f) acc = C_RED;
    if (t < FIRST_ORANGE_T || t >= 207.3f) acc = C_GREY;
    srect(0, 0, g_vw, 4, acc);
    srect(0, g_vh - 3, g_vw, 3, mixc(C_INK, acc, 0.6f));
    srect(22, 30, 8, 86, acc);

    const char *en = LYR_EN[li];
    const char *zh = LYR_ZH[li];
    int len = (int)strlen(en);
    int fsz = len <= 30 ? 48 : 34;
    float xcenter = g_vw * 0.5f + 6.0f;
    /* Bright keyword accent on punchy short keywords */
    int is_kw = (len <= 20);
    uint32_t brc = is_kw ? acc : C_CREAM;
    if (t >= 131.35f && t < 189.0f && is_kw) brc = C_RED;
    if (t >= 189.0f && is_kw) brc = C_ORANGE;

    float lt = LYR_T[li], dur = LYR_DUR[li];
    float span = fmaxf(0.18f, dur * 0.88f);
    float frac = clamp01((t - lt + 0.03f) / span);
    txt_karaoke(en, xcenter, 46, fsz, C_KAR_DIM, brc, 1, frac);
    if (zh && zh[0]) {
        char zb[256]; int maxb = 250, p0 = 0, cps = 0, total_cp = 0;
        while (zh[total_cp]) { unsigned char cc = (unsigned char)zh[total_cp]; total_cp += (cc < 0x80 ? 1 : (cc < 0xE0 ? 2 : (cc < 0xF0 ? 3 : 4))); }
        int want = (int)ceilf(clamp01(frac * 1.35f) * total_cp);
        if (frac > 0.65f) want = total_cp;
        while (zh[p0] && cps < want) {
            unsigned char cc = (unsigned char)zh[p0];
            int step = cc < 0x80 ? 1 : (cc < 0xE0 ? 2 : (cc < 0xF0 ? 3 : 4));
            for (int k = 0; k < step; k++) { if (p0 < maxb) zb[p0] = zh[p0]; p0++; }
            cps++;
        }
        zb[p0 < maxb ? p0 : maxb] = 0;
        txt(zb, xcenter, 112, 34, C_CREAM, 1);
    }
    /* Bottom thin progress line */
    float df = clamp01((t - lt) / fmaxf(0.1f, dur));
    srect(40, g_vh - 7, (g_vw - 80) * df, 3, mixc(C_INK, acc, 0.7f));
}


static double s_ny_elapsed = -1.0;

static void draw_ny_finale_card(void) {
    if (s_ny_elapsed < 0) return;
    float cw = s_cw, ch = s_ch;
    setup_canvas((int)cw, (int)ch); stack_reset_clip();
    float u = (float)s_ny_elapsed;
    srect(0, 0, cw, ch, C_INK);
    uint32_t acc = (u >= 7.6f) ? FX_RGB(255, 210, 74) : C_ORANGE;
    srect(0, 0, cw, 6, acc); srect(0, ch - 6, cw, 6, acc);
    srect(0, 0, 6, ch, acc); srect(cw - 6, 0, 6, ch, acc);
    /* gentle accent corner brackets */
    srect(24, 24, 90, 4, acc); srect(24, 24, 4, 90, acc);
    srect(cw - 114, 24, 90, 4, acc); srect(cw - 28, 24, 4, 90, acc);
    srect(cw * 0.5f - 390, ch * 0.26f, 780, ch * 0.56f, C_INK);
    float kIn = out_cubic(clamp01((u - (u >= 7.6f ? 7.6f : (u >= 4.0f ? 4.0f : 0.0f))) / 0.35f));
    srect(cw * 0.5f - 260.0f * kIn, ch * 0.24f, 520.0f * kIn, 4, acc);

    /* Party confetti & golden sparks drifting in background */
    for (int i = 0; i < 56; i++) {
        float sd = (float)i * 13.7f;
        float fall = fmodf(u * (55.0f + 40.0f * (i % 5) / 4.0f) + sd * 19.0f, ch + 40.0f) - 20.0f;
        float sway = sinf(u * 2.2f + sd) * 36.0f;
        float cxp = fmodf(sd * 41.0f + u * (12.0f + (i % 3) * 8.0f), cw);
        uint32_t cc = (i % 3 == 0) ? FX_RGB(255, 210, 74) : (i % 3 == 1 ? C_ORANGE : C_TOMATO_R);
        srect(cxp + sway, fall, 8.0f + (i % 3) * 3.0f, 6.0f + (i % 2) * 5.0f, cc);
    }
    if (u < 4.0f) {
        txt("2026 · AI 奔涌的一年", cw * 0.5f, ch * 0.44f, 48, C_CREAM, 1);
        txt("代码重构想象，热爱依然滚烫", cw * 0.5f, ch * 0.61f, 34, C_ORANGE_H, 1);
        txt("world.execute(me);  —— 桌面即肉身", cw * 0.5f, ch * 0.76f, 24, C_GREY_L, 1);
    } else if (u < 7.6f) {
        txt("愿 AI 向前奔跑，人间总有星光", cw * 0.5f, ch * 0.43f, 48, C_CREAM, 1);
        txt("新的一年，灵感自由生长，万事皆可期", cw * 0.5f, ch * 0.61f, 34, C_ORANGE_H, 1);
        txt("TO THE NEW YEAR · 2027", cw * 0.5f, ch * 0.76f, 24, C_GREY_L, 1);
    } else {
        txt("2027 · 新年快乐", cw * 0.5f, ch * 0.38f, 68, FX_RGB(255, 214, 74), 1);
        txt("world.execute(happiness);", cw * 0.5f, ch * 0.57f, 48, C_ORANGE, 1);
        srect(cw * 0.5f - 220, ch * 0.65f, 440, 3, acc);
        txt("感谢见证 2026 的爆发，一起奔赴新一年", cw * 0.5f, ch * 0.73f, 24, C_CREAM, 1);
    }
    if (u < 10.8f) txt("新元倒计时谢幕中 · 也可右键或 Esc 提前谢幕", cw * 0.5f, ch - 34, 16, C_GREY_L, 1);
}

