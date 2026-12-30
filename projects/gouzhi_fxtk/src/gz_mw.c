/* gz_mw.c — 《勾指起誓 — 无名指金约》实时 6 原生窗口演出 (FXTK_MW, miku_fxtk 架构)
 * 默认静音：仅 WORLD_AUDIO=1（run_window.sh --sound）时 fork/exec ffplay 播放 master.wav。
 * 整组退出（关闭全部 6 窗，零残留）：任意窗右键 / Esc / Q / Ctrl+C(SIGINT) / 关终端(SIGHUP) / SIGTERM。
 */
#define _POSIX_C_SOURCE 200809L
#include "fxtk.h"
#include "fxtk_desktop.h"
#include "fxtk_win.h"
#include "fxtk_mw.h"
#include "fxtk_backends.h"
#include "gz_wins.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define NW 6
enum { W_STAGE = 0, W_LETTER = 1, W_PARAM = 2, W_PLATE = 3, W_VOW = 4, W_LYRIC = 5 };

static const int WIN_W[NW] = { 1152, 640, 480, 640, 760, 1280 };
static const int WIN_H[NW] = { 648, 400, 300, 400, 420, 124 };
static const char *WIN_TITLE[NW] = {
    "gouzhi // STAGE", "letter.note // 情书手账", "heart.ledger // 心动计量",
    "keepsake // 信物特写", "金色契约书 // VOW", "LYRICS",
};

static int s_win_id[NW];
static fx_widget_t *s_roots[NW];
static int s_prev_vis[NW] = { -1, -1, -1, -1, -1, -1 };
static int s_prev_x[NW], s_prev_y[NW];
static int s_last_ord[NW] = { -1, -1, -1, -1, -1, -1 };
static int s_z_dirty = 1, s_vis_gen = 0;

static volatile sig_atomic_t s_stop_flag = 0;
static void on_stop_sig(int sig) { (void)sig; s_stop_flag = 1; }

typedef struct { int vis; float x, y; } WinPos;

/* 8 desktop constellations for {STAGE, LETTER, PARAM, PLATE, VOW} on 1920x1080 (Lyric pinned at y=944) */
static const float SP[8][5][2] = {
    { {16, 16},   {1240, 452}, {24, 616},  {1256, 20},  {580, 220} }, /* 0 Stage upper-left */
    { {748, 16},  {16, 452},   {1416, 616},{16, 24},    {580, 220} }, /* 1 Stage right-top */
    { {360, 264}, {16, 20},    {24, 616},  {1264, 20},  {580, 220} }, /* 2 Stage bottom-center */
    { {384, 272}, {16, 16},    {1420, 24}, {1256, 512}, {580, 220} }, /* 3 Stage center-low */
    { {16, 44},   {1272, 16},  {1416, 616},{16, 520},   {580, 220} }, /* 4 Stage left */
    { {384, 12},  {16, 520},   {1380, 616},{1268, 504}, {580, 220} }, /* 5 Stage top-center */
    { {768, 80},  {12, 40},    {12, 616},  {16, 520},   {580, 220} }, /* 6 Wide split */
    { {16, 264},  {1268, 16},  {1416, 616},{16, 16},    {580, 220} }, /* 7 Stage bottom-left */
};

static void compute_winpos(float t, WinPos wp[NW]) {
    int idx = find_shot(t);
    const Shot *s = &S_SHOTS[idx];
    int slot = ((int)s->layout) % 8;
    int pslot = (idx > 0) ? ((int)S_SHOTS[idx - 1].layout % 8) : slot;

    float gk = 1.0f;
    if (s->enter_type != E_CUT) {
        if (s->enter_align == 0 && s->enter_dur > 0.01f) gk = out_cubic(clamp01((t - s->t0) / s->enter_dur));
        else if (s->enter_align == 1) {
            float st = s->t0 - fmaxf(0.12f, s->enter_dur);
            /* before s->t0 we are still in previous shot; keep prev slots */
            if (t >= st) gk = out_cubic(clamp01((t - st) / fmaxf(0.12f, s->enter_dur)));
        }
        if (s->enter_align == 0 && t < s->t0) gk = 0.0f;
    }

    int hv[4] = { 1, 1, 1, 1 }; /* Letter, Param, Plate */
    hv[0] = (s->layout == 2 || s->layout == 5) ? 0 : 1;
    hv[1] = (s->variant % 2 == 0) ? 1 : 0;
    hv[2] = (s->variant % 3 == 2) ? 0 : 1;
    if (s->motif == G_COVENANT || s->motif == G_FESTIVAL) { hv[0] = 0; hv[1] = 0; hv[2] = 1; }
    if (s->motif == G_PLAIN) { hv[0] = 1; hv[1] = 1; hv[2] = 0; }
    if (t < 3.0f) { hv[0] = 0; hv[1] = 1; hv[2] = 0; }

    cam_apply = 1;
    float cdx = 0, cdy = 0;
    cam_for_shot(s, t, &cdx, &cdy);

    for (int k = 0; k < 4; k++) {
        float bx = lerpf(SP[pslot][k][0], SP[slot][k][0], gk);
        float by = lerpf(SP[pslot][k][1], SP[slot][k][1], gk);
        wp[k].vis = 1;
        if (k >= 1) wp[k].vis = hv[k];
        wp[k].x = bx + sinf(t * 2.1f + k * 1.7f) * 16.0f + cdx;
        wp[k].y = by + cosf(t * 1.7f + k * 2.1f) * 11.0f + cdy;
    }

    /* Interlude orbit dance on desktop */
    if (s->motif == G_PAPER_FLOWER || s->motif == G_SOUVENIR) {
        for (int k = 1; k <= 3; k++) {
            if (!wp[k].vis) continue;
            float a = t * 0.9f + k * 2.0944f;
            wp[k].x += cosf(a) * 110.0f;
            wp[k].y += sinf(a) * 75.0f;
        }
    }

    /* VOW wax-seal modal on covenant/festival moments */
    wp[W_VOW].vis = (s->motif == G_COVENANT || s->motif == G_FESTIVAL) ? 1 : 0;
    if (t >= 179.7f) wp[W_VOW].vis = 0;
    wp[W_VOW].x = 580.0f + sinf(t * 31.0f) * 3.0f;
    wp[W_VOW].y = 236.0f + cosf(t * 27.0f) * 3.0f;

    /* Kick pulse hop & screen bounds */
    float kp = kick_pulse(t);
    float hop = (s->pal == PAL_WARM || s->pal == PAL_GOLD) ? 14.0f : 8.0f;
    for (int k = 0; k < W_LYRIC; k++) {
        if (!wp[k].vis) continue;
        wp[k].y -= kp * hop;
        wp[k].x = clampf(wp[k].x, 4.0f, 1920.0f - WIN_W[k] - 4.0f);
        wp[k].y = clampf(wp[k].y, 4.0f, 928.0f - WIN_H[k]);
    }

    wp[W_LYRIC].vis = (active_lyric_gz(t) >= 0 && t < 180.3f) ? 1 : 0;
    wp[W_LYRIC].x = 320.0f;
    wp[W_LYRIC].y = 944.0f;
}

static void render_shot_bg(const Shot *s, float t) {
    cam_apply = 1;
    cam_for_shot(s, t, NULL, NULL);
    draw_gz_stage(s->motif, s->variant, s->pal, t);
}

static void render_pair_transition(const Shot *A, const Shot *B, float k, int type, float t) {
    k = clamp01(k);
    cam_apply = 1;
    render_shot_bg(A, t);
    if (type == E_WIPE || type == E_PUSH) {
        push_clip_v(0, 0, 1920.0f * k, 1080.0f);
        render_shot_bg(B, t);
        pop_clip_px();
        if (k < 0.999f) srect(1920.0f * k - 6, 0, 12, 1080, C_GOLD);
    } else if (type == E_SLICES) {
        for (int j = 0; j < 6; j++) {
            float kj = clamp01((k - j * 0.08f) / 0.6f);
            if (kj <= 0.0f) continue;
            push_clip_v(0, j * 180.0f, 1920.0f, (j + 1) * 180.0f);
            push_clip_v(0, j * 180.0f, 1920.0f * kj, (j + 1) * 180.0f);
            render_shot_bg(B, t);
            pop_clip_px(); pop_clip_px();
        }
    } else if (type == E_SCAN) {
        push_clip_v(0, 0, 1920.0f, 1080.0f * k);
        render_shot_bg(B, t);
        pop_clip_px();
        if (k < 0.999f) srect(0, 1080.0f * k - 8, 1920, 16, C_ROSE);
    } else {
        float hw = 960.0f * k, hh = 540.0f * k;
        push_clip_v(960.0f - hw, 540.0f - hh, 960.0f + hw, 540.0f + hh);
        render_shot_bg(B, t);
        pop_clip_px();
    }
}

static void cb_stage(fx_widget_t *w, void *ud) {
    (void)ud; (void)w;
    int cw, ch; fx_canvas_size(w, &cw, &ch);
    setup_canvas_scaled(cw, ch, 1920.0f, 1080.0f);
    stack_reset_clip();
    float t = g_t;
    int idx = find_shot(t);
    const Shot *s = &S_SHOTS[idx];
    cam_apply = 1;
    if (s->enter_type != E_CUT && s->enter_dur > 0.01f && t < s->t0 + s->enter_dur && idx > 0) {
        float k = clamp01((t - s->t0) / s->enter_dur);
        render_pair_transition(&S_SHOTS[idx - 1], s, k, s->enter_type, t);
    } else {
        render_shot_bg(s, t);
    }
    setup_canvas(cw, ch); stack_reset_clip();
    uint32_t fc = is_light_pal(s->pal) ? C_GOLD_D : (s->pal == PAL_SEAL ? C_GOLD : C_ROSE);
    srect(0, 0, cw, 5, fc); srect(0, ch - 5, cw, 5, fc);
    srect(0, 0, 5, ch, fc); srect(cw - 5, 0, 5, ch, fc);
}

static void cb_letter(fx_widget_t *w, void *ud) {
    (void)ud; int cw, ch; fx_canvas_size(w, &cw, &ch);
    setup_canvas(cw, ch); stack_reset_clip();
    draw_letter_win(g_t, &S_SHOTS[find_shot(g_t)]);
}
static void cb_param(fx_widget_t *w, void *ud) {
    (void)ud; int cw, ch; fx_canvas_size(w, &cw, &ch);
    setup_canvas(cw, ch); stack_reset_clip();
    draw_param_win(g_t, &S_SHOTS[find_shot(g_t)]);
}
static void cb_plate(fx_widget_t *w, void *ud) {
    (void)ud; int cw, ch; fx_canvas_size(w, &cw, &ch);
    setup_canvas(cw, ch); stack_reset_clip();
    draw_plate_win(g_t, &S_SHOTS[find_shot(g_t)]);
}
static void cb_vow(fx_widget_t *w, void *ud) {
    (void)ud; int cw, ch; fx_canvas_size(w, &cw, &ch);
    setup_canvas(cw, ch); stack_reset_clip();
    draw_vow_win(g_t, &S_SHOTS[find_shot(g_t)]);
}
static void cb_lyric(fx_widget_t *w, void *ud) {
    (void)ud; int cw, ch; fx_canvas_size(w, &cw, &ch);
    setup_canvas(cw, ch); stack_reset_clip();
    draw_lyric_win(g_t);
}

typedef void (*CbFn)(fx_widget_t *, void *);
static const CbFn WIN_CBS[NW] = { cb_stage, cb_letter, cb_param, cb_plate, cb_vow, cb_lyric };

static void apply_win_states(float t, WinPos wp[NW]) {
    for (int i = 0; i < NW; i++) {
        int v = wp[i].vis ? 1 : 0;
        if (v != s_prev_vis[i]) {
            fxtk_win_show(s_win_id[i], v);
            s_z_dirty = 1; s_vis_gen++;
            s_prev_vis[i] = v;
            if (v) s_prev_x[i] = -99999;
        }
    }
    for (int i = 0; i < NW; i++) {
        if (!wp[i].vis) continue;
        int x = (int)lroundf(wp[i].x), y = (int)lroundf(wp[i].y);
        if (x != s_prev_x[i] || y != s_prev_y[i]) {
            fxtk_win_move(s_win_id[i], x, y);
            s_prev_x[i] = x; s_prev_y[i] = y;
        }
    }
    int ord2[NW] = { 0, 1, 2, 3, 4, 5 }, rank[NW];
    rank[W_STAGE] = 10; rank[W_PARAM] = 20; rank[W_LETTER] = 24; rank[W_PLATE] = 28;
    rank[W_LYRIC] = 40; rank[W_VOW] = 50;
    int si = find_shot(t);
    if (si % 3 == 1) rank[W_LETTER] = 34;
    if (si % 4 == 2) rank[W_PLATE] = 36;
    for (int a = 0; a < NW; a++) for (int b = a + 1; b < NW; b++) {
        if (rank[ord2[b]] < rank[ord2[a]]) { int tmp = ord2[a]; ord2[a] = ord2[b]; ord2[b] = tmp; }
    }
    int changed = 0;
    for (int i = 0; i < NW; i++) if (ord2[i] != s_last_ord[i]) changed = 1;
    static int last_vis_gen = -1;
    if (changed || s_z_dirty || last_vis_gen != s_vis_gen) {
        for (int i = 0; i < NW; i++) if (wp[ord2[i]].vis) fxtk_win_raise(s_win_id[ord2[i]]);
        for (int i = 0; i < NW; i++) s_last_ord[i] = ord2[i];
        s_z_dirty = 0;
        last_vis_gen = s_vis_gen;
    }
}

static void render_visible_windows(float t, WinPos wp[NW]) {
    g_t = t;
    for (int i = 0; i < NW; i++) {
        if (!wp[i].vis) continue;
        fxtk_win_begin(s_win_id[i]);
        fx_root_select(s_roots[i]);
        fx_repaint();
        fx_poll();
        fxtk_win_end(s_win_id[i]);
    }
}

static void start_ffplay_at(double t, pid_t *pp) {
    if (*pp > 0) { kill(*pp, SIGKILL); waitpid(*pp, NULL, 0); *pp = -1; }
    *pp = fork();
    if (*pp == 0) {
        char ts[32]; snprintf(ts, sizeof(ts), "%.3f", t);
        execlp("ffplay", "ffplay", "-nodisp", "-autoexit", "-loglevel", "error",
               "-ss", ts, "assets/audio/master.wav", (char *)NULL);
        _exit(127);
    }
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    setvbuf(stdout, NULL, _IONBF, 0);
    init_strings();
    placards_init();

    fxtk_mw_register();
    if (fxtk_win_init() != 0) { fprintf(stderr, "[gz-mw] fxtk_win_init failed\n"); return 1; }

    for (int i = 0; i < NW; i++) {
        s_win_id[i] = fxtk_win_create_ex(WIN_W[i], WIN_H[i], 40 + i * 60, 40 + i * 50, WIN_TITLE[i], FXTK_WIN_BORDERLESS);
        if (s_win_id[i] < 0) { fprintf(stderr, "[gz-mw] create win %d failed\n", i); return 1; }
        s_roots[i] = fx_root_new();
        fx_root_select(s_roots[i]);
        fx_parent(s_roots[i]);
        fx_set_design_pixel(1920, 1080);
        fx_canvas_new(pixel("0,0", "1920,1080"), name("cv"), anim(1), call(WIN_CBS[i]));
        fx_parent(NULL);
        fx_root_select(NULL);
    }

    signal(SIGTERM, on_stop_sig);
    signal(SIGINT, on_stop_sig);
    signal(SIGHUP, on_stop_sig);

    /* Offscreen QA still-grab (only when WORLD_STILL_TIMES env explicitly set; silent, writes PPM only) */
    const char *stills_e = getenv("WORLD_STILL_TIMES");
    if (stills_e) {
        Display *cdpy = XOpenDisplay(NULL);
        Window rootw = cdpy ? RootWindow(cdpy, DefaultScreen(cdpy)) : 0;
        if (cdpy) { XSetWindowBackground(cdpy, rootw, 0x000000UL); XClearWindow(cdpy, rootw); XSync(cdpy, False); }
        const char *dirb = getenv("WORLD_STILL_DIR") ? getenv("WORLD_STILL_DIR") : "/tmp";
        char buf[1024]; snprintf(buf, sizeof(buf), "%s", stills_e);
        unsigned char *rgb = malloc((size_t)1920 * 1080 * 3);
        int idx = 0; char *save = NULL;
        for (char *tok = strtok_r(buf, ",", &save); tok; tok = strtok_r(NULL, ",", &save)) {
            float t = (float)atof(tok);
            WinPos wp[NW]; compute_winpos(t, wp);
            apply_win_states(t, wp);
            render_visible_windows(t, wp);
            XSync(cdpy, False); XSync(cdpy, False);
            XImage *im = XGetImage(cdpy, rootw, 0, 0, 1920, 1080, AllPlanes, ZPixmap);
            if (!im) continue;
            for (int y = 0; y < 1080; y++) for (int x = 0; x < 1920; x++) {
                unsigned long px = XGetPixel(im, x, y);
                size_t o = ((size_t)y * 1920 + x) * 3;
                rgb[o] = (unsigned char)((px >> 16) & 255); rgb[o+1] = (unsigned char)((px >> 8) & 255); rgb[o+2] = (unsigned char)(px & 255);
            }
            XDestroyImage(im);
            char path[600]; snprintf(path, sizeof(path), "%s/s_%02d.ppm", dirb, idx);
            FILE *fp = fopen(path, "wb");
            if (fp) { fprintf(fp, "P6\n1920 1080\n255\n"); fwrite(rgb, 1, (size_t)1920 * 1080 * 3, fp); fclose(fp); }
            idx++;
        }
        free(rgb); XCloseDisplay(cdpy);
        for (int i = 0; i < NW; i++) fxtk_win_destroy(s_win_id[i]);
        return 0;
    }

    Display *qdpy = XOpenDisplay(NULL);
    Window qroot = qdpy ? DefaultRootWindow(qdpy) : 0;
    pid_t audio_pid = -1;
    double t_cur = getenv("WORLD_T0") ? atof(getenv("WORLD_T0")) : 0.0;
    int want_audio = getenv("WORLD_AUDIO") && getenv("WORLD_AUDIO")[0] == '1';
    if (want_audio) { start_ffplay_at(t_cur, &audio_pid); t_cur -= 0.10; }

    double last_t = fxtk_win_time();
    int paused = 0, lk = -1, prev_b3 = 0;
    while (!fxtk_win_quit() && !s_stop_flag) {
        fxtk_win_poll();
        double now = fxtk_win_time();
        double dt = now - last_t;
        last_t = now;
        if (dt < 0 || dt > 0.1) dt = 0.0;
        if (!paused) t_cur += dt;
        if (t_cur >= SONG_DUR - 0.05f) {
            t_cur = 0.0;
            if (want_audio && !paused) start_ffplay_at(0.0, &audio_pid);
        }

        fx_keyev_t ev = fx_last_key();
        int ch0 = (int)ev.utf8[0];
        if (ev.down && ev.key != lk) {
            if (ev.key == 32 || ev.key == FX_KEY_RETURN) {
                paused = !paused;
                if (audio_pid > 0) kill(audio_pid, paused ? SIGSTOP : SIGCONT);
            } else if (ev.key == FX_KEY_ESCAPE || ch0 == 'q' || ch0 == 'Q') {
                break;
            } else if (ev.key == FX_KEY_LEFT || ev.key == FX_KEY_RIGHT) {
                t_cur += (ev.key == FX_KEY_RIGHT) ? 5.0 : -5.0;
                if (t_cur < 0) t_cur = 0; if (t_cur > SONG_DUR - 1) t_cur = SONG_DUR - 1;
                if (want_audio) { start_ffplay_at(t_cur, &audio_pid); if (paused) kill(audio_pid, SIGSTOP); }
            } else if (ch0 >= '1' && ch0 <= '6') {
                static const float chap[6] = { 0.0f, 22.07f, 43.73f, 90.08f, 123.12f, 157.56f };
                t_cur = chap[ch0 - '1'];
                if (want_audio) { start_ffplay_at(t_cur, &audio_pid); if (paused) kill(audio_pid, SIGSTOP); }
            }
        }
        if (ev.down) lk = ev.key; else lk = -1;

        if (qdpy && qroot) {
            Window rr = 0, child = 0;
            int rx = 0, ry = 0, wx = 0, wy = 0;
            unsigned int mask = 0;
            if (XQueryPointer(qdpy, qroot, &rr, &child, &rx, &ry, &wx, &wy, &mask)) {
                int over_us = 0;
                for (int i = 0; i < NW; i++) {
                    if (s_win_id[i] < 0 || !fxtk_win_alive(s_win_id[i])) continue;
                    if (rx >= s_prev_x[i] && rx <= s_prev_x[i] + WIN_W[i] &&
                        ry >= s_prev_y[i] && ry <= s_prev_y[i] + WIN_H[i] && s_prev_vis[i] == 1) over_us = 1;
                }
                int b3 = (mask & Button3Mask) ? 1 : 0;
                if (b3 && !prev_b3 && over_us) break;
                prev_b3 = b3;
            }
        }

        WinPos wp[NW];
        compute_winpos((float)t_cur, wp);
        apply_win_states((float)t_cur, wp);
        render_visible_windows((float)t_cur, wp);
        fx_sleep_ms(8);
    }

    if (audio_pid > 0) { kill(audio_pid, SIGTERM); waitpid(audio_pid, NULL, WNOHANG); }
    for (int i = 0; i < NW; i++) if (fxtk_win_alive(s_win_id[i])) fxtk_win_destroy(s_win_id[i]);
    fxtk_win_poll();
    if (qdpy) XCloseDisplay(qdpy);
    return 0;
}
