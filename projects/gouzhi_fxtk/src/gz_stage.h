/* gz_stage.h — Stage window artworks for 《勾指起誓 — 无名指金约》 (virtual 1920x1080) */
#pragma once
#include "draw_base.h"
#include "placards.h"

static uint32_t gz_bg(int pal) {
    switch (pal) {
        case PAL_PAPER: return C_PAPER;
        case PAL_WARM: return C_WARM;
        case PAL_GOLD: return C_GOLD_PAPER;
        case PAL_PURE: return C_PLAIN_BG;
        case PAL_SEAL: return C_WINE;
        default: return C_PLUM;
    }
}
static int is_light_pal(int pal) { return pal == PAL_PAPER || pal == PAL_GOLD || pal == PAL_PURE; }

static void draw_env_icon(float cx, float cy, float w, float h, uint32_t body, uint32_t linec, uint32_t seal_c, float open_k) {
    srect(cx - w * 0.5f, cy - h * 0.5f, w, h, body);
    rframe(cx - w * 0.5f, cy - h * 0.5f, w, h, 4, linec);
    /* flap */
    float tip_y = open_k > 0.01f ? (cy - h * 0.5f - h * 0.58f * open_k) : (cy + h * 0.08f);
    if (open_k > 0.01f) {
        triw(cx - w * 0.5f, cy - h * 0.5f, cx + w * 0.5f, cy - h * 0.5f, cx, tip_y, mixc(body, C_PAPER_D, 0.7f));
        linew(cx - w * 0.5f, cy - h * 0.5f, cx, tip_y, 4, linec);
        linew(cx + w * 0.5f, cy - h * 0.5f, cx, tip_y, 4, linec);
    } else {
        triw(cx - w * 0.5f, cy - h * 0.5f, cx, cy + h * 0.08f, cx + w * 0.5f, cy - h * 0.5f, mixc(body, C_PAPER_D, 0.55f));
        linew(cx - w * 0.5f, cy - h * 0.5f, cx, cy + h * 0.08f, 4, linec);
        linew(cx + w * 0.5f, cy - h * 0.5f, cx, cy + h * 0.08f, 4, linec);
    }
    /* bottom fold lines */
    linew(cx - w * 0.5f, cy + h * 0.5f, cx - w * 0.1f, cy - h * 0.02f, 3, linec);
    linew(cx + w * 0.5f, cy + h * 0.5f, cx + w * 0.1f, cy - h * 0.02f, 3, linec);
    /* wax seal */
    circw(cx, cy + h * 0.06f, w * 0.085f, seal_c);
    draw_heart(cx, cy + h * 0.06f, w * 0.045f, body);
}

static void draw_drop_shape(float cx, float cy, float r, uint32_t col, uint32_t hi) {
    /* teardrop: triangle upper + ellipse bottom */
    triw(cx, cy - r * 1.15f, cx - r * 0.78f, cy + r * 0.25f, cx + r * 0.78f, cy + r * 0.25f, col);
    ellipse_rot(cx, cy + r * 0.22f, r * 0.8f, r * 0.78f, 0, col);
    ellipse_rot(cx - r * 0.28f, cy + r * 0.12f, r * 0.16f, r * 0.34f, -0.2f, hi);
}

static void draw_gift_icon(float cx, float cy, float w, float lift, float t, int burst) {
    float h = w * 0.68f;
    /* box body */
    srect(cx - w * 0.5f, cy - h * 0.3f, w, h, C_SEAL);
    rframe(cx - w * 0.5f, cy - h * 0.3f, w, h, 5, mixc(C_SEAL, C_PLUM_D, 0.4f));
    srect(cx - w * 0.07f, cy - h * 0.3f, w * 0.14f, h, C_GOLD);
    /* star burst from inside */
    if (lift > 20.0f || burst) {
        for (int k = 0; k < 22; k++) {
            float prog = fmodf((t - 35.8f) * 0.6f + k * 0.13f, 1.0f);
            float a = -1.5708f + (hash1(k * 37) - 0.5f) * 2.6f;
            float dist = 60 + prog * w * 1.1f;
            float sx = cx + cosf(a) * dist, sy = cy - h * 0.25f + sinf(a) * dist;
            draw_star4(sx, sy, (1.0f - prog) * 22.0f + 4.0f, k % 2 ? C_GOLD_H : C_ROSE_H);
        }
    }
    /* lid */
    float ly = cy - h * 0.3f - 44.0f - lift;
    srect(cx - w * 0.54f, ly, w * 1.08f, 56, C_ROSE);
    srect(cx - w * 0.07f, ly, w * 0.14f, 56, C_GOLD_H);
    rframe(cx - w * 0.54f, ly, w * 1.08f, 56, 4, C_PLUM_D);
    draw_bow(cx, ly - 10, w / 260.0f, C_GOLD);
}

static void draw_stage_backdrop(int pal, float t) {
    uint32_t bg = gz_bg(pal);
    srect(0, 0, g_vw, g_vh, bg);
    int light = is_light_pal(pal);
    uint32_t gc = light ? mixc(bg, C_INK_D, 0.06f) : mixc(bg, C_GOLD, 0.06f);
    /* Fine dot-cross grid */
    float offx = fmodf(cam_apply ? (960.0f - cam_fx) * 0.3f : 0.0f, 64.0f);
    float offy = fmodf(cam_apply ? (540.0f - cam_fy) * 0.3f : 0.0f, 64.0f);
    for (float x = offx; x < g_vw; x += 64.0f)
        for (float y = offy; y < g_vh; y += 64.0f) srect(SX(x) - 3, SY(y), 6, 2, gc);
    (void)t;
}

static void draw_gz_stage(int m, int v, int pal, float t) {
    draw_stage_backdrop(pal, t);
    int light = is_light_pal(pal);
    uint32_t fg = light ? C_INK_D : C_CREAM;
    uint32_t rose = (pal == PAL_GOLD) ? C_ROSE : C_ROSE;
    uint32_t gold = light ? C_GOLD_D : C_GOLD;
    float kp = kick_pulse(t);
    float t0 = S_SHOTS[find_shot(t)].t0;
    float u_local = t - t0;

    switch (m) {
    case G_ENV_OPEN: {
        float open_k = (v >= 9) ? 0.0f : clamp01((t - 4.2f) / 11.0f);
        /* Distant rings at top */
        float sep = (v >= 9) ? 380.0f : lerpf(680.0f, 420.0f, clamp01(t / 21.0f));
        draw_rings_linked(SX(960), SY(170), SC(sep), SC(48), SC(9), rose, gold, gz_bg(pal), 0);
        /* Letter rising behind envelope */
        float lift = (v >= 9) ? 0.0f : smoothk(open_k) * SC(190);
        float ex = SX(960), ey = SY(630);
        srect(ex - SC(290), ey - SC(320) - lift, SC(580), SC(420), C_PAPER);
        rframe(ex - SC(290), ey - SC(320) - lift, SC(580), SC(420), SC(3), C_PAPER_SH);
        if (lift > SC(20)) {
            for (int l = 0; l < 5; l++) srect(ex - SC(240), ey - SC(260) - lift + l * SC(56), SC(480 - (l % 2) * 120), SC(8), mixc(C_PAPER, C_ROSE, 0.35f));
        }
        draw_env_icon(ex, ey, SC(760), SC(430), C_CREAM, C_GOLD_D, C_SEAL, open_k);
        if (open_k < 0.05f) txt("A LETTER FOR YOU", ex, ey + SC(300), 34, C_GOLD, 1);
        else txt("SEALED WITH LOVE", ex, ey + SC(310), 34, C_GOLD, 1);
        break;
    }
    case G_TRIPTYCH: {
        /* Three unfolded letter/poem/fairytale panels */

        for (int p = 0; p < 3; p++) {
            float px = SX(340 + p * 420), py = SY(260), pw = SC(360), ph = SC(660);
            if (p == 2 && v == 0) py += SC(140);
            srect(px + SC(14), py + SC(14), pw, ph, mixc(gz_bg(pal), C_INK_D, 0.18f));
            srect(px, py, pw, ph, C_PAPER);
            rframe(px, py, pw, ph, SC(4), C_GOLD_D);
            float cx = px + pw * 0.5f, cy = py + ph * 0.42f;
            if (p == 0) {
                draw_env_icon(cx, cy, SC(230), SC(150), C_PAPER, C_ROSE_D, C_SEAL, 0.0f);
            } else if (p == 1) {
                for (int l = 0; l < 6; l++) srect(px + SC(44), py + SC(110) + l * SC(62), SC(272 - (l % 3) * 56), SC(10), l % 2 ? C_ROSE : C_GOLD_D);
                /* quill line */
                linew(px + SC(280), py + SC(460), px + SC(110), py + SC(250), SC(7), C_INK_D);
            } else {
                /* fairytale castle */
                srect(cx - SC(110), cy + SC(10), SC(220), SC(170), C_ROSE);
                srect(cx - SC(150), cy - SC(40), SC(60), SC(220), C_ROSE);
                srect(cx + SC(90), cy - SC(40), SC(60), SC(220), C_ROSE);
                srect(cx - SC(45), cy - SC(70), SC(90), SC(250), C_ROSE);
                triw(cx - SC(170), cy - SC(40), cx - SC(120), cy - SC(160), cx - SC(70), cy - SC(40), C_GOLD);
                triw(cx + SC(70), cy - SC(40), cx + SC(120), cy - SC(160), cx + SC(170), cy - SC(40), C_GOLD);
                triw(cx - SC(65), cy - SC(70), cx, cy - SC(210), cx + SC(65), cy - SC(70), C_GOLD);
                srect(cx - SC(24), cy + SC(110), SC(48), SC(70), C_INK_D);
                draw_crescent(cx + SC(110), py + SC(80), SC(34), C_GOLD, C_PAPER);
            }
        }
        placard_draw(GZ_PL_LETTER, SX(520), SY(100), SC(78), 1, 1.0f);
        placard_draw(GZ_PL_POEM, SX(940), SY(100), SC(78), 1, 1.0f);
        if (v == 1) placard_draw(GZ_PL_TALE, SX(1360), SY(100), SC(78), 1, 1.0f);
        break;
    }
    case G_MIRACLE: {
        float cx = SX(960), cy = SY(500);
        int rays = 16;
        for (int i = 0; i < rays; i++) {
            float a = i * (6.2831853f / rays) + t * 0.25f;
            float r0 = SC(160), r1 = SC(i % 2 == 0 ? 500 : 330);
            float da = 0.075f;
            triw(cx + cosf(a) * r0, cy + sinf(a) * r0,
                 cx + cosf(a - da) * r1, cy + sinf(a - da) * r1,
                 cx + cosf(a + da) * r1, cy + sinf(a + da) * r1, i % 2 ? C_GOLD : C_ROSE);
        }
        ringw(cx, cy, SC(220 + 12 * kp), SC(5), C_GOLD_H, 72);
        draw_heart(cx, cy, SC(110), C_CREAM);
        draw_heart(cx, cy, SC(86), C_ROSE);
        break;
    }
    case G_MOON: {
        float cx = SX(900), cy = SY(480);
        /* Orbit ellipse ring */
        ringw(cx, cy, SC(430), SC(3), mixc(gz_bg(pal), C_GOLD, 0.3f), 96);
        draw_crescent(cx, cy, SC(235), C_GOLD, gz_bg(pal));
        for (int k = 0; k < 28; k++) {
            float a = hash1(k * 91 + 3) * 6.28318f;
            float rr = SC(260 + hash1(k * 37 + 11) * 360);
            float sx = cx + cosf(a) * rr, sy = cy + sinf(a) * rr * 0.78f;
            float tw = 0.6f + 0.4f * sinf(t * 3.0f + k);
            draw_star4(sx, sy, SC((k % 3 == 0 ? 28 : 15) * tw), k % 4 == 0 ? C_ROSE_H : C_GOLD_H);
        }
        float pa = t * 0.8f;
        ringw(cx + cosf(pa) * SC(430), cy + sinf(pa) * SC(430), SC(22), SC(6), C_ROSE, 24);
        break;
    }
    case G_GIFT: {
        float drop_in = out_back(clamp01((t - 32.73f) / 0.7f));
        float cy = SY(lerpf(260, 520, drop_in));
        draw_gift_icon(SX(960), cy, SC(480), v == 1 ? (110.0f + 12.0f * sinf(t * 6.0f)) * smoothk(clamp01((t - 36.2f) / 0.4f)) : 0.0f, t, v == 1);
        break;
    }
    case G_DROP: {
        /* Dot field of worlds */
        for (int j = 0; j < 12; j++) for (int i = 0; i < 24; i++) {
            float h = hash1((uint32_t)(i * 31 + j * 97));
            float px = SX(120 + i * 72 + (h - 0.5f) * 20), py = SY(120 + j * 72 + (h - 0.5f) * 20);
            circw(px, py, SC(4 + 3 * h), (i + j) % 5 == 0 ? C_GOLD_D : C_ROSE_D);
        }
        float cx = SX(960), cy = SY(520);
        if (v == 0) {
            draw_drop_shape(cx, cy + sinf(t * 3) * SC(24), SC(95), C_DROP_C, C_WHITE);
            ringw(cx, cy, SC(190), SC(3), mixc(gz_bg(pal), C_GOLD, 0.4f), 64);
        } else {
            float fall = fmodf(u_local * 1.4f, 1.0f);
            float dy = (fall < 0.35f) ? SY(lerpf(80, 560, fall / 0.35f)) : SY(560);
            draw_drop_shape(cx, dy, SC(70), C_DROP_C, C_WHITE);
            for (int r = 0; r < 7; r++) {
                float rr = SC(fmodf((t - t0) * 260.0f + r * 120.0f, 840.0f) + 30);
                float al = clamp01(1.0f - rr / SC(880));
                ring_seg(cx, cy + SC(20), rr, SC(4 + 5 * al), 0.1f, 3.04f, mixc(gz_bg(pal), C_GOLD, al), 32);
                ring_seg(cx, cy + SC(20), rr, SC(4 + 5 * al), 3.24f, 6.18f, mixc(gz_bg(pal), C_DROP_C, al), 32);
            }
        }
        break;
    }
    case G_APPROACH: {
        /* Two rings stepping closer in discrete steps ("一点点") */
        int step = (int)(t / (BEAT_SEC * 4.0f)); /* every bar one notch closer */
        float base_sep = 920.0f - step * 46.0f - (v >= 5 ? 140.0f : 0.0f);
        float smooth_sep = base_sep - 22.0f * smoothk(clamp01((t / (BEAT_SEC * 4.0f) - step) * 3.0f));
        float sep = SC(fmaxf(280.0f, smooth_sep));
        float cx = SX(960), cy = SY(490);
        dash_line(cx - SC(640), cy + SC(150), cx + SC(640), cy + SC(150), SC(3), 20, mixc(gz_bg(pal), C_GOLD, 0.35f));
        /* Ribbon connecting rings */
        linew(cx - sep * 0.5f, cy, cx + sep * 0.5f, cy, SC(4), mixc(gz_bg(pal), C_GOLD, 0.5f));
        draw_heart(cx, cy - SC(150), SC(52 + 10 * kp), C_ROSE);
        draw_rings_linked(cx, cy, sep, SC(150), SC(24), C_ROSE, C_GOLD, gz_bg(pal), 0);
        placard_draw(GZ_PL_CLOSER, cx, SY(840), SC(96), 1, 1.0f);
        break;
    }
    case G_WARMTH: {
        float cx = SX(960), cy = SY(500);
        for (int k = 5; k >= 0; k--) {
            float rr = SC(180 + k * 78 + sinf(t * 2.0f - k) * 14);
            ringw(cx, cy, rr, SC(28 - k * 3), mixc(gz_bg(pal), C_GOLD, 0.25f - k * 0.03f), 72);
            ring_seg(cx, cy, rr + SC(18), SC(6), -2.5f + k * 0.2f, 0.6f + k * 0.2f, mixc(gz_bg(pal), C_GOLD_H, 0.65f), 32);
        }
        draw_rings_linked(cx, cy, SC(250), SC(105), SC(18), C_ROSE, C_GOLD, gz_bg(pal), 1);
        for (int h = 0; h < 8; h++) {
            float hx = cx + sinf(h * 2.1f + t) * SC(360), hy = SY(860 - fmodf(t * 70.0f + h * 100, 640));
            draw_heart(hx, hy, SC(20), C_ROSE_H);
        }
        break;
    }
    case G_STRONG: {
        float cx = SX(960), cy = SY(500);
        float closek = 0.5f + 0.5f * sinf(t * 2.2f);
        for (int i = 0; i < 10; i++) {
            float a = i * 0.6283f + t * 0.2f;
            float r0 = SC(lerpf(300, 210, closek));
            float x1 = cx + cosf(a - 0.26f) * r0, y1 = cy + sinf(a - 0.26f) * r0;
            float x2 = cx + cosf(a + 0.26f) * r0, y2 = cy + sinf(a + 0.26f) * r0;
            float x3 = cx + cosf(a) * (r0 + SC(80)), y3 = cy + sinf(a) * (r0 + SC(80));
            triw(x1, y1, x2, y2, x3, y3, i % 2 ? C_GOLD : C_GOLD_H);
        }
        draw_rings_linked(cx, cy, SC(220), SC(95), SC(18), C_ROSE, C_GOLD, gz_bg(pal), 0);
        txt("STRONG FOR YOU", cx, SY(880), 48, fg, 1);
        break;
    }
    case G_SOFT: {
        float cy0 = SY(500);
        for (int band = 0; band < 2; band++) {
            float px = SX(260), py = cy0 + band * SC(50) - SC(25);
            for (int i = 1; i <= 60; i++) {
                float u = i / 60.0f;
                float x = SX(260 + u * 1400);
                float y = cy0 + sinf(u * 9.0f - t * 3.2f + band * 0.6f) * SC(110 - band * 30) + band * SC(50) - SC(25);
                linew(px, py, x, y, SC(band ? 14 : 26), band ? C_GOLD : C_ROSE);
                px = x; py = y;
            }
        }
        draw_rings_linked(SX(960), cy0 + SC(110), SC(280), SC(78), SC(14), C_ROSE, C_GOLD, gz_bg(pal), 0);
        break;
    }
    case G_COVENANT: {
        float cx = SX(960), cy = SY(490);
        /* Engraved concentric circles */
        ringw(cx, cy, SC(360), SC(5), C_GOLD_D, 96);
        ringw(cx, cy, SC(335), SC(2), C_GOLD_D, 96);
        for (int i = 0; i < 60; i++) {
            float a = i * 0.10472f + t * 0.08f;
            linew(cx + cosf(a) * SC(345), cy + sinf(a) * SC(345), cx + cosf(a) * SC(372), cy + sinf(a) * SC(372), SC(3), C_GOLD_D);
        }
        float grow = (v >= 2) ? 1.16f : 1.0f;
        draw_rings_linked(cx, cy, SC(200) * grow, SC(135) * grow, SC(24), C_ROSE, C_GOLD, gz_bg(pal), 1);
        draw_heart(cx, cy - SC(230), SC(34 + 8 * kp), C_SEAL);
        placard_draw(light ? GZ_PL_COVENANT : GZ_PL_COVENANT_K, cx, SY(120), SC(88), 1, 1.0f);
        break;
    }
    case G_ROAD: {
        float vx = SX(960), vy = SY(250); /* vanishing point */
        /* Side sky glow bands */
        for (int k = 0; k < 4; k++) ring_seg(vx, vy, SC(180 + k * 90 + 10 * sinf(t)), SC(3), 3.14f, 6.28f, mixc(gz_bg(pal), C_GOLD, 0.4f), 48);
        /* Road surface trapezoid */
        quadw(SX(120), SY(1080), vx - SC(24), vy, vx + SC(24), vy, SX(1800), SY(1080), mixc(gz_bg(pal), C_GOLD_PAPER, 0.25f));
        /* Gold rails */
        linew(SX(120), SY(1080), vx, vy, SC(10), C_GOLD_D);
        linew(SX(1800), SY(1080), vx, vy, SC(10), C_GOLD_D);
        linew(SX(320), SY(1080), vx, vy, SC(4), C_ROSE);
        linew(SX(1600), SY(1080), vx, vy, SC(4), C_ROSE);
        /* Moving cross ties perspective */
        for (int k = 0; k < 18; k++) {
            float u = fmodf(k / 18.0f + t * 0.35f, 1.0f);
            float p = u * u; /* perspective acceleration */
            float y = lerpf(vy, SY(1080), p);
            float halfw = lerpf(SC(20), SC(830), p);
            linew(vx - halfw, y, vx + halfw, y, SC(2 + 8 * p), mixc(C_GOLD_D, C_GOLD_H, p));
        }
        /* Heart doorway at horizon */
        draw_heart(vx, vy - SC(60), SC(v >= 3 ? 80 + 10 * kp : 40), v >= 3 ? C_ROSE : C_GOLD);
        draw_rings_linked(vx, SY(620), SC(110), SC(52), SC(10), C_ROSE, C_GOLD, gz_bg(pal), 1);
        placard_draw(GZ_PL_WITHYOU, vx, SY(130), SC(78), 1, 1.0f);
        break;
    }
    case G_PAPER_FLOWER: {
        float cx = SX(960), cy = SY(520);
        for (int ring = 0; ring < 3; ring++) {
            int petals = ring == 0 ? 12 : 8;
            float r_base = SC(120 + ring * 105);
            float r_len = SC(170 - ring * 28);
            float rot = t * (ring % 2 ? -0.45f : 0.32f) + ring;
            for (int i = 0; i < petals; i++) {
                float a = rot + i * 6.2831853f / petals;
                float ca = cosf(a), sa = sinf(a), px = -sa, py = ca;
                uint32_t pc = (i + ring) % 2 ? C_ROSE : C_GOLD;
                if (v == 2) pc = (i + ring) % 2 ? C_ROSE_D : C_GOLD_D;
                float w = SC(44 - ring * 6);
                quadw(cx + ca * r_base, cy + sa * r_base,
                      cx + ca * (r_base + r_len * 0.55f) + px * w, cy + sa * (r_base + r_len * 0.55f) + py * w,
                      cx + ca * (r_base + r_len), cy + sa * (r_base + r_len),
                      cx + ca * (r_base + r_len * 0.55f) - px * w, cy + sa * (r_base + r_len * 0.55f) - py * w, pc);
            }
        }
        circw(cx, cy, SC(82), C_GOLD_H);
        circw(cx, cy, SC(48), C_SEAL);
        ringw(cx, cy, SC(510), SC(3), mixc(gz_bg(pal), C_GOLD, 0.4f), 96);
        break;
    }
    case G_MOUNTAIN: {
        /* Layered contour mountain silhouettes */
        uint32_t cols[4] = { mixc(C_PAPER_D, C_ROSE, 0.18f), mixc(C_GOLD_PAPER, C_GOLD, 0.35f), C_ROSE_H, C_PLUM2 };
        for (int layer = 0; layer < 4; layer++) {
            float ybase = SY(520 + layer * 130);
            float px0 = SX(60), py0 = ybase;
            for (int i = 1; i <= 24; i++) {
                float u = i / 24.0f;
                float x = SX(60 + u * 1800);
                float h = (sinf(u * (9.0f + layer * 2.3f) + layer * 2.0f) * 0.5f + 0.5f) * SC(220 - layer * 30)
                        + (hash1((uint32_t)(i * 19 + layer * 101)) - 0.5f) * SC(70);
                float y = ybase - h - SC(40);
                quadw(px0, ybase + SC(400), x, ybase + SC(400), x, y, px0, py0, cols[layer]);
                linew(px0, py0, x, y, SC(3), layer == 3 ? C_GOLD_D : C_PLUM);
                px0 = x; py0 = y;
            }
        }
        /* Dashed gold trail up to summit flag */
        float sx0 = SX(220), sy0 = SY(900), tx = SX(1160), ty = SY(330);
        for (int k = 0; k < 20; k++) {
            float u0 = k / 20.0f, u1 = (k + 0.6f) / 20.0f;
            float x0 = lerpf(sx0, tx, u0) + sinf(u0 * 12) * SC(90);
            float y0 = lerpf(sy0, ty, u0 * u0);
            float x1 = lerpf(sx0, tx, u1) + sinf(u1 * 12) * SC(90);
            float y1 = lerpf(sy0, ty, u1 * u1);
            linew(x0, y0, x1, y1, SC(6), C_GOLD);
        }
        if (v == 1) {
            float plant = out_back(clamp01(u_local / 0.4f));
            float fy = ty + SC(60) * (1.0f - plant);
            linew(tx, fy, tx, fy - SC(150), SC(8), C_INK_D);
            triw(tx, fy - SC(150), tx + SC(110), fy - SC(115), tx, fy - SC(80), C_SEAL);
            for (int r = 0; r < 10; r++) {
                float a = r * 0.6283f + t;
                linew(tx + cosf(a) * SC(40), ty - SC(120) + sinf(a) * SC(40), tx + cosf(a) * SC(85), ty - SC(120) + sinf(a) * SC(85), SC(4), C_GOLD);
            }
        }
        break;
    }
    case G_SPLIT_LINE: {
        /* Left/right halves tinted differently */
        srect(0, 0, g_vw * 0.5f, g_vh, mixc(gz_bg(pal), C_GREY_D, light ? 0.2f : 0.28f));
        srect(g_vw * 0.5f, 0, g_vw * 0.5f, g_vh, mixc(gz_bg(pal), C_ROSE, light ? 0.12f : 0.08f));
        linew(g_vw * 0.5f, 0, g_vw * 0.5f, g_vh, 8, C_GOLD);
        for (int k = 0; k < 7; k++) {
            float y = SY(200 + k * 110);
            linew(SX(200), y, SX(860), y + SC(20), SC(5), C_GREY);
            linew(SX(1060), y + SC(20), SX(1720), y, SC(5), C_ROSE_H);
            if (v == 1) {
                int shown = (int)(u_local / 0.23f);
                if (k <= shown) {
                    ring_seg(SX(960), y + SC(10), SC(110), SC(7), 3.14159f, 6.28318f, C_GOLD_H, 24);
                    linew(SX(850), y + SC(10), SX(1070), y + SC(10), SC(4), C_GOLD_H);
                }
            }
        }
        break;
    }
    case G_REINCARN: {
        float cx = SX(960), cy = SY(500);
        for (int i = 0; i < 14; i++) {
            float a0 = t * 0.9f + i * 0.4488f;
            for (int tr = 0; tr < 4; tr++) {
                float a = a0 - tr * 0.12f;
                ring_seg(cx, cy, SC(160 + tr * 55), SC(10), a, a + 1.5f, mixc(gz_bg(pal), tr % 2 ? C_ROSE : C_GOLD, 0.85f - tr * 0.18f), 20);
            }
        }
        draw_rings_linked(cx, cy, SC(180), SC(80), SC(14), C_ROSE, C_GOLD, gz_bg(pal), 1);
        break;
    }
    case G_CRYSTAL: {
        float cx = SX(960), cy = SY(480), R = SC(290);
        circw(cx, cy, R, mixc(gz_bg(pal), C_CREAM, light ? 0.5f : 0.12f));
        ringw(cx, cy, R, SC(8), C_GOLD, 96);
        ring_seg(cx, cy, R * 0.86f, SC(8), 3.6f, 4.5f, C_WHITE, 24);
        /* Tiny world inside */
        draw_crescent(cx + SC(30), cy - SC(60), SC(90), C_GOLD, mixc(gz_bg(pal), C_CREAM, light ? 0.5f : 0.12f));
        srect(cx - SC(110), cy + SC(80), SC(220), SC(100), C_ROSE);
        triw(cx - SC(130), cy + SC(80), cx - SC(80), cy + SC(10), cx - SC(30), cy + SC(80), C_GOLD_D);
        triw(cx + SC(30), cy + SC(80), cx + SC(80), cy + SC(10), cx + SC(130), cy + SC(80), C_GOLD_D);
        /* Orbiting tokens */
        for (int k = 0; k < 8; k++) {
            float a = k * 0.7854f + t * 0.5f;
            float rr = (v == 0) ? SC(380) : SC(215);
            float x = cx + cosf(a) * rr, y = cy + sinf(a) * rr * 0.8f;
            if (k % 2) draw_heart(x, y, SC(26), C_ROSE);
            else draw_star4(x, y, SC(24), C_GOLD_H);
        }
        srect(cx - SC(150), cy + R - SC(10), SC(300), SC(40), C_GOLD_D);
        break;
    }
    case G_SPARKLE: {
        float cx = SX(960), cy = SY(520);
        int lit = (int)(t / BEAT_SEC * 1.5f);
        for (int k = 0; k < 26; k++) {
            float px = SX(180 + hash1(k * 41 + 7) * 1560), py = SY(130 + hash1(k * 73 + 3) * 780);
            int on = (k < lit) || (pal == PAL_NIGHT && v >= 4);
            if (on) {
                circw(px, py, SC(34), mixc(gz_bg(pal), C_GOLD, 0.22f));
                draw_star4(px, py, SC(22 + (k % 4) * 12 + 8 * kp), k % 3 == 0 ? C_ROSE_H : C_GOLD_H);
            } else {
                ringw(px, py, SC(14), SC(2), C_GREY_D, 16);
            }
        }
        draw_rings_linked(cx, cy, SC(210), SC(95), SC(16), C_ROSE, C_GOLD, gz_bg(pal), 1);
        placard_draw(GZ_PL_SHINE, cx, SY(900), SC(88), 1, 1.0f);
        break;
    }
    case G_PLAIN: {
        float cx = SX(960), cy = SY(500);
        ringw(cx, cy, SC(120), SC(14), C_GREY, 64);
        circw(cx, cy, SC(14), C_ROSE_D);
        txt("just an ordinary me", cx, SY(760), 34, C_GREY_D, 1);
        break;
    }
    case G_RIPPLE: {
        float cx = SX(960), cy = SY(520);
        for (int k = 0; k < 22; k++) {
            float rr = SC(fmodf(t * 180.0f + k * 34.0f, 760.0f) + 20) + sinf(t * 30 + k) * SC(3);
            ringw(cx, cy, rr, SC(2.5), k % 2 ? mixc(gz_bg(pal), C_ROSE, 0.6f) : mixc(gz_bg(pal), C_GOLD, 0.6f), 64);
        }
        draw_heart(cx, cy, SC(56 + 8 * kp), C_ROSE);
        break;
    }
    case G_SOUVENIR: {
        /* 3x2 keepsake cards */
        for (int k = 0; k < 6; k++) {
            int col = k % 3, row = k / 3;
            float x = SX(140 + col * 560), y = SY(130 + row * 440), w = SC(480), h = SC(380);
            srect(x, y, w, h, C_CREAM);
            rframe(x, y, w, h, SC(4), C_PAPER_SH);
            int lit = (u_local > k * 0.9f) || (v >= 1 && u_local > (k - 3) * 0.9f);
            if (lit || v == 2) rframe(x - SC(8), y - SC(8), w + SC(16), h + SC(16), SC(8), C_GOLD);
            float cx = x + w * 0.5f, cy = y + h * 0.44f;
            if (k == 0) draw_env_icon(cx, cy, SC(220), SC(140), C_PAPER, C_ROSE_D, C_SEAL, 0.0f);
            else if (k == 1) draw_crescent(cx, cy, SC(88), C_GOLD, C_CREAM);
            else if (k == 2) draw_gift_icon(cx, cy + SC(20), SC(180), 0.0f, t, 0);
            else if (k == 3) draw_drop_shape(cx, cy, SC(85), C_DROP_C, C_WHITE);
            else if (k == 4) {
                triw(cx - SC(110), cy + SC(90), cx, cy - SC(90), cx + SC(110), cy + SC(90), C_ROSE);
                linew(cx, cy - SC(90), cx, cy - SC(190), SC(5), C_INK_D);
                triw(cx, cy - SC(190), cx + SC(65), cy - SC(170), cx, cy - SC(150), C_SEAL);
            } else draw_rings_linked(cx, cy, SC(80), SC(66), SC(14), C_ROSE, C_GOLD, C_CREAM, 1);
        }
        break;
    }
    case G_FESTIVAL: {
        float cx = SX(960), cy = SY(470);
        for (int k = 0; k < 28; k++) {
            float a = k * 0.2244f + t * 0.2f;
            float rr = SC(320 + 18 * sinf(t * 2 + k));
            draw_star4(cx + cosf(a) * rr, cy + sinf(a) * rr, SC(24), k % 2 ? C_GOLD_D : C_ROSE);
        }
        draw_rings_linked(cx, cy, SC(220), SC(140), SC(26), C_ROSE, C_GOLD, gz_bg(pal), 1);
        draw_bow(cx, cy - SC(205), SC(1.1f), C_ROSE);
        placard_draw(GZ_PL_FOREVER, cx, SY(960), SC(92), 1, 1.0f);
        break;
    }
    case G_CORRIDOR: {
        float vx = SX(960), vy = SY(440);
        for (int k = 10; k >= 1; k--) {
            float z = fmodf(k / 10.0f + t * 0.12f, 1.0f);
            float p = z * z;
            float w = SC(160 + p * 1700), h = SC(130 + p * 950);
            float x = vx - w * 0.5f, y = vy - h * 0.78f;
            uint32_t lc = mixc(C_GOLD_D, C_GOLD_H, p);
            rframe(x, y, w, h, SC(3 + 8 * p), lc);
            /* Lantern lights on posts */
            circw(x, vy, SC(6 + 20 * p), C_GOLD_H);
            circw(x + w, vy, SC(6 + 20 * p), C_GOLD_H);
        }
        draw_rings_linked(vx, vy - SC(20), SC(90 + 20 * kp), SC(56), SC(12), C_ROSE, C_GOLD, gz_bg(pal), 1);
        placard_draw(GZ_PL_PINKY, vx, SY(980), SC(74), 1, 1.0f);
        break;
    }
    default:
        draw_rings_linked(SX(960), SY(520), SC(200), SC(120), SC(20), C_ROSE, C_GOLD, gz_bg(pal), 1);
        break;
    }
}
