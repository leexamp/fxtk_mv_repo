/* Single-window variant (uses shared engine_draw.h; captures via main_sokol.c). */
#include "engine_draw.h"

static double g_t_fixed = 0.0, g_dt_fixed = 0.0;
static int g_fixed_mode = 0, g_paused = 0;
static uint32_t g_last_ms = 0;

static int find_shot_single(float t) {
    int lo = 0, hi = s_n_shots - 1, ans = 0;
    while (lo <= hi) { int mid = (lo + hi) >> 1; if (s_shots[mid].t0 <= t) { ans = mid; lo = mid + 1; } else hi = mid - 1; }
    return ans;
}

static void on_canvas_single(fx_widget_t *w, void *ud) {
    (void)ud;
    int cw = 0, ch = 0;
    fx_canvas_size(w, &cw, &ch);
    g_vw = 1920.0f; g_vh = 1080.0f;
    setup_canvas_scale(cw, ch);

    float t = (float)g_t_fixed;
    if (!g_fixed_mode) {
        uint32_t now = (uint32_t)fx_time_ms();
        float dt = (now - g_last_ms) / 1000.0f;
        g_last_ms = now;
        if (dt > 0.1f) dt = 0.1f;
        if (!g_paused) g_t_fixed += dt;
        t = (float)g_t_fixed;
        if (t > SONG_END) g_t_fixed = 0;
    } else {
        g_t_fixed += g_dt_fixed;
    }

    stack_reset_clip();
    int idx = find_shot_single(t);
    const Shot *s = &s_shots[idx];
    if (s->tdur > 0.0f && t < s->t0 + s->tdur && idx > 0) {
        float k = clamp01((t - s->t0) / s->tdur);
        draw_scene_full(w, &s_shots[idx - 1], t, 1);
        float cw_v = 1920.0f * k;
        push_clip_px(0, 0, (int)(cw_v * s_kx), s_ch);
        draw_scene_full(w, s, t, 1);
        pop_clip_px();
        srect(cw_v - 8, 0, 16, 1080, C_ME);
    } else {
        draw_scene_full(w, s, t, 1);
    }
}

void app_init(void) {
    fx_set_design_pixel(1920, 1080);
    (void)g_t_shared;
    fx_set_bg(C_DEEP);
    load_data();
    const char *t0e = getenv("MIKU_T0");
    double t0 = t0e ? atof(t0e) : 0.0;
    const char *dte = getenv("MIKU_FIXED_DT");
    if (dte) { g_fixed_mode = 1; g_dt_fixed = atof(dte); g_t_fixed = t0; }
    else { g_fixed_mode = 0; g_t_fixed = t0; g_last_ms = (uint32_t)fx_time_ms(); }
    fx_canvas_new(pixel("0,0", "1920,1080"), name("miku_mv"), anim(1), call(on_canvas_single));
}
