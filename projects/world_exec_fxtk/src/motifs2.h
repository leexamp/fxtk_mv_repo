/* motifs2.h — motifs 25..40 (leaving, isolation, error storm, execution, proof, shutdown) */
#pragma once
#include "motifs.h"

static void draw_motif_art2(int m, int v, int pal, float t) {
    uint32_t bg = stage_bg(m, v, pal);
    uint32_t fg, acc, dim;
    motif_ink_cols(m, v, pal, &fg, &acc, &dim);
    int paper = (bg == C_PAPER);
    srect(0, 0, g_vw, g_vh, bg);
    uint32_t gridc = paper ? mixc(C_PAPER, C_INK, 0.09f) : mixc(bg, fg, 0.06f);
    draw_bg_grid(bg, gridc, 64.0f, 0.65f, 1);
    float kp = kick_pulse(t);

    switch (m) {
    case M_LEAVE: {
        /* Colour drains away: fading orange threads stretching out from a frozen cream cursor */
        float ash_k = clamp01(v / 5.0f);
        uint32_t warm = mixc(C_ORANGE, C_GREY, ash_k * 0.9f);
        for (int k = 0; k < 8; k++) {
            float y = SY(150 + k * 98);
            float len = SC(500 + k * 160 + t * 90);
            srect(SX(110), y, fminf(len, SC(1500)), SC(4), mixc(bg, warm, 0.4f));
            float bx = SX(180 + fminf(len * 0.55f, 1150));
            srect(bx, y - SC(28), SC(320 + (k % 3) * 90), SC(56), mixc(bg, warm, 0.22f));
            srect(bx, y - SC(28), SC(8), SC(56), warm);
        }
        /* Presence chip big on right */
        srect(SX(1240), SY(180), SC(520), SC(120), C_INK2);
        rframe(SX(1240), SY(180), SC(520), SC(120), SC(3), dim);
        circw(SX(1296), SY(240), SC(18), ash_k > 0.6f ? C_GREY_D : warm);
        txt(ash_k < 0.3f ? "ONLINE" : (ash_k < 0.7f ? "AWAY" : "OFFLINE"), SX(1340), SY(240), 48, fg, 0);
        /* Frozen cursor */
        draw_cursor(SX(1480), SY(760), SC(2.4f), mixc(C_CREAM, C_GREY, ash_k * 0.5f), bg);
        txt("unread", SX(1480), SY(840), 34, C_GREY, 1);
        break;
    }

    case M_ISOLATION: {
        /* Vast negative space, tiny thread, long rails */
        float cx = SX(960), cy = SY(540);
        for (int k = -3; k <= 3; k++) {
            float y = cy + k * SC(86);
            dash_line(SX(240), y, SX(1680), y, SC(2), 30, mixc(bg, C_GREY, 0.28f));
        }
        srect(cx - SC(110), cy - SC(40), SC(220), SC(80), mixc(bg, C_CREAM, 0.75f));
        placard_draw(PC_ISOL, cx, SY(890), SC(96), 1, 1.0f);
        draw_spark(cx + SC(420), cy + SC(220), SC(34), t * 0.4f, C_GREY_D, C_GREY, 12);
        break;
    }

    case M_ERASE: {
        /* Selection & deletion rows, grey stubs stacking up */
        for (int r = 0; r < 8; r++) {
            float y = SY(170 + r * 105);
            float x = SX(220 + (r % 2) * 60);
            int erased = ((int)(t * 4.4f) - r * 2) > 2;
            if (erased) {
                /* grey stub left behind */
                srect(x, y, SC(90 + (r % 3) * 30), SC(22), C_GREY_D);
                for (int p = 0; p < 10; p++) {
                    float px = x + fmodf(p * 53.0f + t * 140.0f, 420.0f);
                    srect(px, y - SC(10) + sinf(p * 2 + t * 5) * SC(18), SC(12), SC(12), C_GREY_D);
                }
            } else {
                srect(x, y - SC(30), SC(560), SC(68), mixc(bg, C_GREY, 0.2f));
                rframe(x - SC(8), y - SC(38), SC(576), SC(84), SC(3), C_GREY_L);
                srect(x, y - SC(30), SC(8), SC(68), C_GREY);
            }
        }
        txt("FRAGMENTS // deleted", SX(1440), SY(880), 48, C_GREY, 1);
        break;
    }

    case M_HEARTBREAK: {
        /* Unfinished sentence, letters drifting apart */
        uint32_t hc = C_GREY;
        txt("you won't leave me so", SX(960), SY(420), 68, C_GREY_L, 1);
        txt("I can...", SX(960), SY(530), 100, mixc(C_GREY, C_INK, 0.3f), 1);
        /* Bowed dim spark */
        draw_spark(SX(960), SY(740), SC(72), sinf(t) * 0.15f + 1.57f, C_GREY_D, C_GREY, 12);
        extrude_text("DISHEARTENED", SX(960), SY(930), 100, C_GREY, C_BLACK, 1, 0.05f);
        (void)hc;
        break;
    }

    case M_GOD_CHALLENGE: {
        /* Forbidden code block trembling; still NO red */
        float trem = (t > 128.0f) ? (t - 128.0f) * 6.0f : 0.0f;
        float cx = SX(960 + sinf(t * 53.0f) * trem), cy = SY(540 + cosf(t * 47.0f) * trem * 0.6f);
        srect(cx - SC(640), cy - SC(330), SC(1280), SC(660), C_INK2);
        rframe(cx - SC(640), cy - SC(330), SC(1280), SC(660), SC(4), C_CREAM_D);
        for (int i = 0; i < 7; i++) {
            txt(CODE_REQ_LINES[i], cx - SC(590), cy - SC(230) + i * SC(86), 34, i >= 2 && i <= 4 ? C_CREAM : C_GREY, 0);
        }
        int u = (int)clamp01((t - 128.66f) / 2.2f) * 3;
        for (int k = 0; k < u && k < 3; k++) {
            float uy = cy - SC(230) + (2 + k) * SC(86) + SC(30);
            srect(cx - SC(590), uy, SC(760), SC(5), C_ORANGE);
        }
        txt("PERMISSION DENIED // PENDING", cx, cy + SC(390), 48, C_GREY_L, 1);
        break;
    }

    case M_ILLEGAL: {
        /* FIRST RED STRIKE — colossal crimson stamp & code banner */
        hazard_band(0, SY(60), g_vw, SC(56), C_BLACK, C_RED_D, t * 120);
        hazard_band(0, SY(964), g_vw, SC(56), C_BLACK, C_RED_D, t * 120);
        extrude_text("ILLEGAL", SX(960), SY(360), 144, C_RED, C_RED_DD, 1, 0.06f);
        extrude_text("ARGUMENTS", SX(960), SY(560), 144, C_CREAM, C_RED, 1, 0.05f);
        srect(SX(180), SY(680), SC(1560), SC(180), C_RED_BG);
        rframe(SX(180), SY(680), SC(1560), SC(180), SC(4), C_RED);
        txt("error 0x0005: setPresence(user, ONLINE) -- E_ACCES", SX(960), SY(770), 48, C_RED, 1);
        break;
    }

    case M_ERR_STORM: {
        /* Red storm background with hazard stripes, huge error counter, cascaded ghost windows */
        hazard_band(0, 0, g_vw, SC(36), C_RED, C_BLACK, t * 200);
        hazard_band(0, SY(1044), g_vw, SC(36), C_RED, C_BLACK, t * 200);
        int nerr = (int)(t * 3.3f) % 16;
        for (int k = 0; k < 12; k++) {
            uint32_t hh = (uint32_t)(k * 97 + (long)(t * 4.0f) * 31);
            float bx = SX(80 + hash1(hh) * 1560), by = SY(70 + hash1(hh + 5) * 800);
            srect(bx, by, SC(460), SC(190), mixc(bg, C_RED_D, 0.4f));
            rframe(bx, by, SC(460), SC(190), SC(5), C_RED);
            srect(bx, by, SC(460), SC(38), C_RED);
        }
        extrude_text("15 / 15", SX(960), SY(540), 144, C_CREAM, C_RED, 1, 0.09f);
        txt(v >= 8 ? "FORGED POINTER // REJECTED" : "FATAL EXCEPTION // STACK TRACE", SX(960), SY(730), 48, C_RED, 1);
        (void)nerr;
        break;
    }

    case M_EXEC_LOOP: {
        if (v == 0 && t < 147.9f) {
            /* Overload collapse: red window outline folds flat into a strikethrough through the refused request */
            float k = clamp01((t - 145.8f) / 1.3f);
            float h = SC(lerpf(760, 6, smoothk(k)));
            float cy = SY(540);
            rframe(SX(220), cy - h * 0.5f, SC(1480), h, SC(8), C_RED);
            txt("setPresence(you, ONLINE)", SX(960), cy, 48, C_CREAM_D, 1);
            linew(SX(480), cy, SX(1440), cy, SC(6), C_RED);
            if (t > 147.2f) {
                txt("$ world.execute(me);", SX(960), SY(700), 48, C_GREY_L, 1);
                if (((int)(t * 4)) % 2 == 0) srect(SX(1160), SY(700), SC(18), SC(40), C_RED);
            }
            break;
        }
        hazard_band(0, SY(20), g_vw, SC(26), C_RED_D, C_BLACK, -t * 260);
        /* Code listing centre column (flanked by 6 real ERR monitor windows) */
        srect(SX(515), SY(120), SC(890), SC(820), C_BLACK);
        rframe(SX(515), SY(120), SC(890), SC(820), SC(4), C_RED);
        int cyc = ((int)(fmodf(t - S_SHOTS[find_shot(t)].t0, BEAT_SEC * 2.0f) / (BEAT_SEC * 0.5f))) % 4;
        int line_map[4] = { 2, 3, 4, 6 };
        int aline = line_map[cyc];
        for (int i = 0; i < 9; i++) {
            float ly = SY(196 + i * 82);
            if (i == aline) srect(SX(528), ly - SC(34), SC(864), SC(70), i == 6 ? C_ORANGE_D : C_RED_D);
            txt(s_num2[i + 1], SX(570), ly, 34, C_GREY, 2);
            txt(CODE_LOOP_LINES[i], SX(606), ly, 34, i == aline ? C_WHITE : C_CREAM_D, 0);
        }
        int rnd = v;
        if (rnd < 1) rnd = 1;
        if (rnd > 16) rnd = 16;
        /* Top centre round counter above listing */
        txt(rnd <= 12 ? s_round_frac[rnd] : s_round_frac[rnd], SX(960), SY(74), 68, rnd > 12 ? C_RED_H : C_RED, 1);
        /* Bottom syllable blocks + overflow bar */
        for (int s = 0; s < 4; s++) {
            uint32_t c = (cyc == s) ? (s == 3 ? C_ORANGE : C_RED) : C_RED_DD;
            srect(SX(570 + s * 200), SY(968), SC(176), SC(28), c);
        }
        if (kp > 0.25f) rframe(SX(4), SY(4), SC(1912), SY(1072), SC(8) * kp, C_RED);
        break;
    }

    case M_LANG_CARD: {
        static const char *const LW[6] = { "EIN", "DOS", "TROIS", "NE", "FEM", "LIU" };
        const char *w = LW[v % 6];
        (void)w;
        float cx = SX(960), cy = SY(440);
        uint32_t lc = paper ? C_INK : C_CREAM;
        uint32_t ec = C_RED;
        rframe(SX(70), SY(70), SC(1780), SC(860), SC(8), ec);
        int pid = (v % 2 == 0) ? (PC_EIN_K + v) : (PC_EIN_C + v);
        float th = (v == 2) ? 330.0f : 400.0f;
        float asp = placard_aspect(pid);
        if (th * asp > 1480.0f) th = 1480.0f / asp;
        placard_draw(pid, cx, cy, SC(th), 1, 1.0f);
        txt(LANG_SUB[v % 6], cx, SY(790), 68, ec, 1);
        txt(s_reply_lbl[v % 6], SX(1800), SY(124), 34, ec, 2);
        /* Oversized background numeral watermark */
        txt(s_num2[v + 1], SX(180), SY(260), 144, mixc(bg, ec, 0.25f), 1);
        break;
    }

    case M_LAST_SHOUT: {
        /* Giant EXECUTION tearing open to reveal her orange spark */
        placard_draw(PC_EXEC_CR, SX(960), SY(490), SC(210), 1, 1.0f);
        float open = clamp01((t - S_SHOTS[find_shot(t)].t0) / 1.6f);
        srect(0, SY(500) - SC(40) * open, g_vw, SC(80) * open, bg);
        draw_spark(SX(960), SY(500), SC(90 + 80 * open), t * 4.0f, C_ORANGE, C_ORANGE_H, 12);
        txt("in her own voice", SX(960), SY(760), 48, C_ORANGE, 1);
        break;
    }

    case M_LESSON: {
        /* Paper proof sheet: five outlined user memories on left, LO-O-OVE blocks right */
        txt("THINGS YOU SAID  //  MEMORIZED", SX(120), SY(120), 34, C_INK, 0);
        static const char *const MEMO[5] = {
            "\"be a set of points\"", "\"switch AC to DC\"", "\"be an eggplant / cat\"",
            "\"be the only god\"", "\"switch F to M, S to M\""
        };
        for (int i = 0; i < 5; i++) {
            float y = SY(250 + i * 135);
            float uline = clamp01((t - 177.3f - i * 0.42f) * 2.5f);
            txt(MEMO[i], SX(130), y, 48, C_INK, 0);
            srect(SX(130), y + SC(34), SC(680) * uline, SC(8), C_GREEN_DEEP);
        }
        if (v == 1) {
            placard_draw(PC_LOVE_INK, SX(1430), SY(490), SC(160), 1, 1.0f);
            for (int b = 0; b < 3; b++) {
                srect(SX(1140 + b * 200), SY(660), SC(176), SC(34), C_RED);
            }
        } else {
            txt("how to", SX(1470), SY(430), 68, C_INK, 1);
            txt("properly...", SX(1470), SY(530), 68, C_ORANGE, 1);
        }
        break;
    }

    case M_QUIZ: {
        int filled = (v == 1);
        for (int i = 0; i < 6; i++) {
            float y = SY(210 + i * 114);
            float appear = clamp01((t - (180.8f + i * 0.23f)) * 6.0f);
            if (appear <= 0.01f && !filled) continue;
            srect(SX(120), y - SC(40), SC(1680), SC(92), C_PAPER_D);
            rframe(SX(120), y - SC(40), SC(1680), SC(92), SC(3), C_INK);
            txt(QUIZ_Q[i], SX(160), y + SC(4), 34, C_INK, 0);
            int show = filled ? 1 : 0;
            if (show) {
                srect(SX(1320), y - SC(32), SC(440), SC(76), C_RED);
                txt("LOVE", SX(1540), y + SC(6), 48, C_CREAM, 1);
            } else {
                /* spinning loader dot */
                circw(SX(1540), y + SC(4), SC(14), C_ORANGE);
            }
        }
        if (v == 1) {
            placard_draw(PC_LOVE_INK, SX(960), SY(906), SC(72), 1, 1.0f);
        } else {
            txt("6 answers   /   1 word", SX(960), SY(908), 48, C_INK, 1);
        }
        break;
    }

    case M_HEART_CURVE: {
        /* Algebraic heart curve traced by light pen on graph paper */
        /* Axes */
        float cx = SX(960), cy = SY(540), S = SC(290);
        linew(SX(140), cy, SX(1780), cy, SC(3), C_PAPER_SH);
        linew(cx, SY(90), cx, SY(960), SC(3), C_PAPER_SH);
        for (int gx = -6; gx <= 6; gx++) {
            float x = cx + gx * S / 2.0f;
            linew(x, cy - SC(10), x, cy + SC(10), SC(2), C_PAPER_SH);
        }
        /* Trace progress */
        float tstart = S_SHOTS[find_shot(t)].t0;
        float prog = (v == 0) ? clamp01((t - tstart - 0.25f) / 2.35f) : 1.0f;
        if (prog < 0.01f) prog = 0.01f;
        int N = 240;
        int upto = (int)(prog * N);
        float px0 = 0, py0 = 0;
        heart_pt(0.0f, &px0, &py0);
        px0 = cx + px0 * S; py0 = cy + py0 * S;
        for (int i = 1; i <= upto; i++) {
            float hx, hy;
            heart_pt((float)i / N, &hx, &hy);
            float x = cx + hx * S, y = cy + hy * S;
            if (v == 1) {
                /* Three press passes: hatch + glow underlay */
                linew(x, y, x + SC(24), y + SC(36), SC(3), C_ORANGE);
                if (t - tstart > 0.9f) linew(x, y - SC(90), x, y + SC(20), SC(5), mixc(C_PAPER, C_RED, 0.22f));
            }
            linew(px0, py0, x, y, SC(v == 1 ? 14 : 10), v == 1 ? C_RED : C_GREEN_DEEP);
            px0 = x; py0 = y;
        }
        if (prog < 1.0f) {
            circw(px0, py0, SC(34), mixc(C_PAPER, C_ORANGE, 0.35f));
            circw(px0, py0, SC(16), C_INK);
            linew(px0, py0, px0 + SC(80), py0 - SC(70), SC(6), C_INK);
        }
        txt("(x^2 + y^2 - 1)^3 = x^2 * y^3", SX(160), SY(130), 34, C_INK, 0);
        if (v == 1) {
            placard_draw(PC_LOVE_INK, SX(1460), SY(800), SC(96), 1, 1.0f);
        }
        break;
    }

    case M_TANGENT_FREE: {
        float cx = SX(960), cy = SY(500), S = SC(280);
        int warm_done = (v == 1);
        uint32_t curve_c = warm_done ? C_GREEN_DEEP : C_RED;
        /* Curve */
        for (int i = 0; i < 160; i++) {
            float x1, y1, x2, y2;
            heart_pt(i / 160.0f, &x1, &y1);
            heart_pt((i + 1) / 160.0f, &x2, &y2);
            linew(cx + x1 * S, cy + y1 * S, cx + x2 * S, cy + y2 * S, SC(12), curve_c);
        }
        /* Her spark inside the curve boundary */
        draw_spark(cx, cy + SC(30), SC(76), warm_done ? t * 0.8f : sinf(t * 8) * 0.08f, warm_done ? C_GREEN_DEEP : C_RED, C_CREAM, 12);
        /* Cursor escapes along tangent to the right */
        float esc = warm_done ? 1.0f : clamp01((t - 188.5f) / 5.2f);
        float ux = cx + SC(140) + esc * SC(880);
        float uy = cy - SC(120) - esc * SC(310);
        if (!warm_done || esc < 1.0f) {
            dash_line(cx + SC(140), cy - SC(120), ux, uy, SC(4), 22, warm_done ? C_PAPER_SH : C_CREAM_D);
            draw_cursor(ux, uy, SC(2.2f), C_CREAM, bg);
        } else {
            dash_line(cx + SC(140), cy - SC(120), SX(1870), SY(40), SC(3), 26, C_PAPER_SH);
        }
        if (warm_done) {
            /* Red plate slides away -> orange registration brightest frame */
            placard_draw(PC_LOVE_INK, cx, SY(96), SC(92), 1, 1.0f);
        } else {
            txt("you are free", SX(1520), SY(180), 48, C_CREAM, 1);
            txt("I am trapped", SX(960), SY(902), 48, C_RED, 1);
        }
        break;
    }

    case M_MSG_UNREAD: {
        /* Full-bleed proof has shrunk: stage shows quiet thread backdrop rails */
        for (int k = 0; k < 5; k++) {
            float y = SY(200 + k * 160);
            rframe(SX(120), y, SC(1680), SC(110), SC(2), mixc(bg, C_GREY_D, 0.5f));
        }
        txt("1 message unread", SX(960), SY(920), 48, C_GREY, 1);
        break;
    }

    case M_SHUTDOWN: {
        if (v == 13) {
            /* Power-down breath: narrow hairline with pulsing glow and slow rising grey dust motes */
            float pulse = 0.5f + 0.5f * sinf(t * 4.2f);
            srect(SX(240), SY(539), SC(1440), SC(3), mixc(C_INK, C_GREY_L, 0.4f + 0.5f * pulse));
            srect(SX(600), SY(538), SC(720), SC(5), C_GREY_L);
            for (int e = 0; e < 44; e++) {
                float ey = SY(880.0f - fmodf(t * (55.0f + (e % 9) * 14.0f) + e * 91.0f, 780.0f));
                float ex = SX(140.0f + hash1((uint32_t)(e * 37 + 5)) * 1640.0f + sinf(t * 1.8f + e) * 30.0f);
                float sz = SC(6 + (e % 4) * 3);
                srect(ex, ey, sz, sz, mixc(C_INK, C_GREY, 0.35f + 0.4f * ((e % 3) / 2.0f)));
            }
            txt("power down ...", SX(960), SY(460), 34, C_GREY, 1);
        } else if (v == 0) {
            /* Persona card with love field */
            float x0 = SX(260), y0 = SY(160), w = SC(1400), h = SC(760);
            srect(x0, y0, w, h, C_INK2);
            rframe(x0, y0, w, h, SC(4), C_GREY);
            txt("PERSONA PARAMETERS", x0 + SC(50), y0 + SC(80), 48, C_CREAM, 0);
            const char *fields[4] = { "shape = flexible", "current = AC / DC", "role = yours", "love = undefined" };
            for (int i = 0; i < 4; i++) {
                float y = y0 + SC(220 + i * 130);
                srect(x0 + SC(40), y - SC(40), w - SC(80), SC(96), i == 3 ? C_PANEL : C_INK);
                txt(fields[i], x0 + SC(70), y + SC(6), 48, i == 3 ? C_ORANGE : C_GREY_L, 0);
            }
            /* 3 delete strokes */
            for (int s = 0; s < 3; s++) {
                float st = 200.2f + s * 0.36f;
                if (t > st) srect(x0 + SC(640), y0 + SC(210 + 3 * 130 + s * 4), SC(300 - s * 80), SC(6), C_GREY_L);
            }
        } else {
            /* Un-assembling pieces drifting outward */
            for (int k = 0; k < 16; k++) {
                float a = k * 0.3927f + t * 0.1f;
                float rr = SC(180 + v * 60 + t * 40);
                float x = SX(960 + cosf(a) * rr), y = SY(540 + sinf(a) * rr * 0.6f);
                srect(x, y, SC(120), SC(76), mixc(bg, C_GREY_D, 0.6f));
                rframe(x, y, SC(120), SC(76), SC(2), C_GREY_D);
            }
        }
        break;
    }

    default:
        srect(0, 0, g_vw, g_vh, C_BLACK);
        break;
    }
}
