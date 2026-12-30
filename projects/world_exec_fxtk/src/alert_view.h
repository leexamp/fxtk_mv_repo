/* alert_view.h — 760x420 native ALERT / EXECUTION modal window (miku_fxtk Alert-window role) */
#pragma once
#include "win_views.h"

static void draw_alert_window(float t, const Shot *s) {
    int loop_mode = (t >= 147.5f);
    if (!loop_mode) {
        uint32_t bg = C_CREAM, red = C_RED;
        srect(0, 0, g_vw, g_vh, bg);
        /* Big red title bar */
        srect(0, 0, g_vw, 64, red);
        srect(0, 61, g_vw, 4, C_INK);
        srect(22, 20, 24, 24, C_CREAM);
        triw(26, 39, 34, 25, 42, 39, red);
        txt("CRITICAL ERROR // 0x0005", 64, 33, 24, C_CREAM, 0);
        txt("world.exec", g_vw - 26, 33, 24, C_CREAM, 2);
        /* Warning triangle + headline */
        warn_triangle(96, 168, 58, red, bg);
        txt("ILLEGAL ARGUMENT", 180, 138, 48, C_INK, 0);
        txt("target is a person, not a parameter", 182, 186, 24, red, 0);
        /* Code snippet strip */
        srect(32, 240, g_vw - 64, 66, C_INK);
        txt("setPresence(you, ONLINE);  // E_ACCES", 52, 274, 24, C_CREAM, 0);
        linew(52, 286, 560, 286, 4, red);
        /* Buttons with beat flash */
        int press = ((int)(t * 4.3f)) % 2;
        srect(46, 336, 300, 58, press ? red : C_INK);
        txt("RETRY ANYWAY", 196, 366, 24, C_CREAM, 1);
        rframe(370, 336, 320, 58, 3, C_INK);
        txt("ACCEPT REFUSAL", 530, 366, 24, C_INK, 1);
        rframe(2, 2, g_vw - 4, g_vh - 4, 4, red);
    } else {
        uint32_t bg = C_INK, red = C_RED;
        srect(0, 0, g_vw, g_vh, bg);
        hazard_band(0, 0, g_vw, 28, red, C_BLACK, -t * 180);
        hazard_band(0, g_vh - 28, g_vw, 28, red, C_BLACK, t * 180);
        txt("EXECUTION LOOP // MODAL", 28, 54, 24, C_CREAM, 0);
        int rnd = (s->motif == M_EXEC_LOOP) ? s->variant : (13 + (int)t % 4);
        if (rnd < 1) rnd = 1; if (rnd > 16) rnd = 16;
        placard_draw(PC_EXEC_CR, g_vw * 0.5f, 132, 84, 1, 1.0f);
        /* Giant round fraction */
        txt(s_round_frac[rnd], 60, 242, 100, rnd > 12 ? C_RED_H : red, 0);
        txt(rnd > 12 ? "OVERFLOW" : "while (!you.online)", 400, 222, 34, C_CREAM, 0);
        txt(s_reply_lbl[rnd], 400, 266, 24, C_ORANGE, 0);
        /* 4 big syllable blocks */
        int cyc = (int)(fmodf(t - s->t0, BEAT_SEC * 2.0f) / (BEAT_SEC * 0.5f)) % 4;
        for (int k = 0; k < 4; k++) {
            uint32_t c = (k == cyc) ? C_ORANGE : (k < cyc ? red : C_RED_DD);
            srect(36 + k * 176, 324, 160, 44, c);
        }
        rframe(2, 2, g_vw - 4, g_vh - 4, 4, red);
    }
}
