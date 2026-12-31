/* world_mw.c — 《world.execute(me); 桌面即肉身》实时独立多窗口演出
 * 架构沿用已验证的《初音未来的消失》多窗口模式（6 扇固定尺寸无边框原生窗口 + 阵位表编舞 + 底部固定歌词窗）：
 *   Stage(主几何版画舞台) / Code(循环代码终端) / Param(参数开关抽屉) / Plate(特写版画框) / Alert(关键错误与循环弹窗) / Lyric(底部歌词条)
 * 退出安全：右键任意窗 / Esc / Q / Ctrl+C / 关闭运行终端(SIGHUP) 均可干净退出，退出时显式销毁全部窗口并回收 ffplay。
 * 默认静音：仅当 WORLD_AUDIO=1（run_window.sh --sound）时才 fork/exec ffplay 播放 master.wav。
 */
#define _POSIX_C_SOURCE 200809L
#include "fxtk.h"
#include "fxtk_desktop.h"
#include "fxtk_win.h"
#include "fxtk_mw.h"
#include "fxtk_backends.h"
#include "alert_view.h"

#include <windows.h>
#include <mmsystem.h>
#include <wchar.h>
#include <signal.h>

static volatile sig_atomic_t s_stop_flag = 0;
static double s_ny_wall0 = -1.0;
static BOOL WINAPI on_ctrl_handler(DWORD type) {
    if (type == CTRL_C_EVENT || type == CTRL_CLOSE_EVENT || type == CTRL_BREAK_EVENT) { s_stop_flag = 1; return TRUE; }
    return FALSE;
}
static BOOL CALLBACK enum_strip_topmost(HWND hwnd, LPARAM lp) {
    (void)lp;
    DWORD pid = 0; GetWindowThreadProcessId(hwnd, &pid);
    if (pid != GetCurrentProcessId()) return TRUE;
    char cls[64] = { 0 }; GetClassNameA(hwnd, cls, 63);
    if (strcmp(cls, "fxtk_mw") != 0) return TRUE;
    LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (ex & WS_EX_TOPMOST) {
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex & ~(LONG_PTR)WS_EX_TOPMOST);
        SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
    return TRUE;
}
static void strip_topmost_all(void) { EnumWindows(enum_strip_topmost, 0); }
static BOOL CALLBACK enum_cnt_top(HWND hwnd, LPARAM lp) {
    DWORD pid = 0; GetWindowThreadProcessId(hwnd, &pid);
    if (pid != GetCurrentProcessId()) return TRUE;
    char cls[64] = { 0 }; GetClassNameA(hwnd, cls, 63);
    if (strcmp(cls, "fxtk_mw") == 0 && (GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_TOPMOST)) (*(int *)lp)++;
    return TRUE;
}
static int count_topmost(void) { int n = 0; EnumWindows(enum_cnt_top, (LPARAM)&n); return n; }


static void mci_exec(const wchar_t *cmd) { mciSendStringW(cmd, NULL, 0, NULL); }
static void mci_play_at(double sec) {
    if (sec < 0) sec = 0;
    wchar_t cmd[128]; swprintf(cmd, 128, L"play we_au from %d", (int)(sec * 1000.0));
    mci_exec(cmd);
}
static void mci_pause(int p) { if (p) mci_exec(L"pause we_au"); else { mci_exec(L"resume we_au"); } }
static void mci_stop_close(void) { mci_exec(L"stop we_au"); mci_exec(L"close we_au"); }
static double mci_pos_sec(void) {
    wchar_t buf[64] = L"0"; mciSendStringW(L"status we_au position", buf, 63, NULL);
    return (double)wcstol(buf, NULL, 10) / 1000.0;
}
static void get_exe_dir_a(char *buf, int cap) {
    buf[0] = 0; GetModuleFileNameA(NULL, buf, cap - 1);
    char *p = strrchr(buf, '\\'); if (!p) p = strrchr(buf, '/'); if (p) *p = 0;
}
static int find_we_audio(wchar_t *out_w, size_t cap) {
    char ed[1024], p1[1200];
    FILE *fp = fopen("audio.wav", "rb"); if (fp) { fclose(fp); MultiByteToWideChar(CP_UTF8, 0, "audio.wav", -1, out_w, (int)cap); return 1; }
    get_exe_dir_a(ed, sizeof ed);
    snprintf(p1, sizeof p1, "%s\\audio.wav", ed);
    fp = fopen(p1, "rb"); if (fp) { fclose(fp); MultiByteToWideChar(CP_UTF8, 0, p1, -1, out_w, (int)cap); return 1; }
    snprintf(p1, sizeof p1, "%s\\assets\\audio\\audio.wav", ed);
    fp = fopen(p1, "rb"); if (fp) { fclose(fp); MultiByteToWideChar(CP_UTF8, 0, p1, -1, out_w, (int)cap); return 1; }
    return 0;
}

#define NW 6
enum { W_STAGE = 0, W_CODE = 1, W_PARAM = 2, W_PLATE = 3, W_ALERT = 4, W_LYRIC = 5 };

static const int WIN_W[NW] = { 1152, 640, 480, 640, 760, 1280 };
static const int WIN_H[NW] = { 648, 400, 300, 400, 420, 152 };
static const char *WIN_TITLE[NW] = {
    "world.execute // STAGE", "loop.c // TERMINAL", "settings // PARAM",
    "inner.plate // FRAME", "SYSTEM ALERT", "LYRICS",
};

static int s_win_id[NW];
static fx_widget_t *s_roots[NW];
static int s_sub[NW];
static int s_prev_vis[NW] = { -1, -1, -1, -1, -1, -1 };
static int s_prev_x[NW], s_prev_y[NW];
static int s_last_ord[NW] = { -1, -1, -1, -1, -1, -1 };
static int s_z_dirty = 1, s_vis_gen = 0;
static int s_alert_vis = 0;


static void on_stop_sig(int sig) { (void)sig; s_stop_flag = 1; }

typedef struct { int vis; float x, y; int sub; } WinPos;

/* 8 well-separated desktop constellations on 1920x1080 (lyric bar pinned at bottom y=944)
 * Columns order: STAGE, CODE, PARAM, PLATE, ALERT (all slots leave room above lyric dock y=944) */
static const float SP[8][5][2] = {
    /* 0: Stage upper-left, Plate right, Code lower-right-ish, Param left-bottom */
    { {16, 16},  {1240, 452}, {24, 616}, {1256, 20},  {580, 250} },
    /* 1: Stage right-top, Plate left, Code left-bottom, Param bottom-right */
    { {748, 16}, {16, 452},   {1416, 616},{16, 24},   {580, 250} },
    /* 2: Code top-left, Plate top-right, Stage bottom-center, Param tucked left */
    { {360, 264},{16, 20},    {24, 616}, {1264, 20},  {580, 250} },
    /* 3: Stage center-low, Code top-left, Plate right, Param top-right-high */
    { {384, 272},{16, 16},    {1420, 24},{1256, 512}, {580, 250} },
    /* 4: Stage left, Code right-top, Plate left-bottom flank, Param right-bottom */
    { {16, 44},  {1272, 16},  {1416, 616},{12, 520},  {580, 250} },
    /* 5: Stage top-center, Code bottom-left, Plate bottom-right, Param right-side */
    { {384, 12}, {16, 520},   {1380, 616},{1268, 504},{580, 250} },
    /* 6: Wide left-right split: Code left, Stage right */
    { {768, 96}, {12, 40},    {12, 616}, {12, 520},   {580, 250} },
    /* 7: Stage bottom-left, Code top-right, Plate top-left, Param right-low */
    { {16, 268}, {1268, 16},  {1416, 616},{16, 16},   {580, 250} },
};

static float s_clamp_max_y[NW];

static float glide_k(float u) { return out_cubic(u); }

static void compute_winpos(float t, WinPos wp[NW]) {
    int idx = find_shot(t);
    const Shot *s = &S_SHOTS[idx];
    int L = s->layout;
    /* Map narrative layout -> constellation preset */
    static const int LMAP[21] = { 0, 5, 6, 3, 7, 1, 4, 6, 2, 0, 3, 7, 5, 1, 2, 4, 6, 5, 4, 2, 5 };
    int slot = LMAP[L % 21];
    int pslot = slot;
    if (idx > 0) pslot = LMAP[S_SHOTS[idx - 1].layout % 21];

    float gk = 1.0f;
    if (s->enter_type != E_CUT && s->enter_type != E_FLASH) {
        if (s->enter_align == 0 && s->enter_dur > 0.01f) gk = out_cubic(clamp01((t - s->t0) / fmaxf(0.12f, s->enter_dur)));
        else gk = out_cubic(clamp01((t - s->t0) / 0.18f));
    }

    int hero_vis[5];
    for (int k = 0; k < 5; k++) hero_vis[k] = 1;
    /* Keep visual focus clean: hide some satellites depending on shot layout so constellations differ strongly on cuts */
    if (L == L_CENTER_HERO || L == L_NONE || L == L_BOOT_SOLO) { hero_vis[1] = 0; hero_vis[2] = (L == L_BOOT_SOLO && t < 3.5f) ? 1 : 0; hero_vis[3] = (L == L_NONE) ? 0 : 1; }
    if (L == L_RING_ORBIT || L == L_GRID_WALL || L == L_HEART_RING) { hero_vis[0] = (L == L_RING_ORBIT) ? 1 : 0; hero_vis[1] = 1; hero_vis[3] = 0; hero_vis[2] = 0; }
    if (L == L_WAVE_ROW || L == L_DIAGONAL || L == L_COLUMN_LEFT || L == L_COLUMN_RIGHT) { hero_vis[4] = 0; }
    if (t < 0.6f) { for (int k = 0; k < 5; k++) hero_vis[k] = 0; hero_vis[0] = 1; }

    /* Stage hidden during language shout cards so full-window Stage still? No: Stage IS the big language card canvas -> show Stage big & centered */
    int cur_slot = slot;
    for (int k = 0; k < 4; k++) {
        float bx = lerpf(SP[pslot][k][0], SP[slot][k][0], gk);
        float by = lerpf(SP[pslot][k][1], SP[slot][k][1], gk);
        wp[k].vis = hero_vis[k];
        wp[k].x = bx + sinf(t * 2.4f + k * 1.7f) * 18.0f;
        wp[k].y = by + cosf(t * 1.9f + k * 2.3f) * 12.0f;
        wp[k].sub = 0;
    }
    (void)cur_slot;

    /* Param window is front & centre during setting sections */
    if (L == L_LEFT_RIGHT || L == L_TOP_BOTTOM || s->motif == M_ACDC || s->motif == M_GENDER || s->motif == M_DAYARC || s->motif == M_SM) {
        wp[W_PARAM].vis = 1;
    }

    /* Alert window: hidden before first red; pops as modal in error strike / loop climax / exec overflow */
    wp[W_ALERT].vis = 0;
    if (t >= FIRST_RED_T && t < 133.6f) wp[W_ALERT].vis = 1;            /* ILLEGAL ARGUMENTS modal slam */
    else if (t >= 138.0f && t < 139.3f) wp[W_ALERT].vis = 1;            /* forged error modal */
    else if (t >= 143.6f && t < 145.8f) wp[W_ALERT].vis = 1;            /* 15-error climax modal */
    else if (t >= 149.7f && t < 152.6f) wp[W_ALERT].vis = 1;            /* EXECUTION overflow modal 1 */
    else if (t >= 155.3f && t < 158.2f) wp[W_ALERT].vis = 1;            /* EXECUTION overflow modal 2 */
    else if (t >= 172.6f && t < 173.65f) wp[W_ALERT].vis = 1;           /* run loop overflow reprise */

    if (wp[W_ALERT].vis) {
        float ax = 580.0f + sinf(t * 47.0f) * 6.0f, ay = 240.0f + cosf(t * 39.0f) * 5.0f;
        if (t - S_SHOTS[idx].t0 < 0.35f) { ax += sinf(t * 90.0f) * 16.0f; ay += cosf(t * 80.0f) * 12.0f; }
        wp[W_ALERT].x = ax; wp[W_ALERT].y = ay;
    }

    /* Kick beat hop on non-lyric windows (miku_fxtk style lively desktop dance) */
    float kp = kick_pulse(t);
    float hop = (s->pal == PAL_ERROR || s->pal == PAL_WARM || s->pal == PAL_ERRWARM) ? 18.0f : 8.0f;
    for (int k = 0; k < W_LYRIC; k++) {
        if (!wp[k].vis) continue;
        wp[k].y -= kp * hop;
        s_clamp_max_y[k] = 918.0f - WIN_H[k];
        wp[k].x = clampf(wp[k].x, 4.0f, 1920.0f - WIN_W[k] - 4.0f);
        wp[k].y = clampf(wp[k].y, 4.0f, s_clamp_max_y[k]);
    }

    /* Lyric window pinned bottom dock (exact miku_fxtk discipline) */
    wp[W_LYRIC].vis = (active_lyric(t) >= 0 && t < 207.35f) ? 1 : 0;
    wp[W_LYRIC].x = 320.0f;
    wp[W_LYRIC].y = 926.0f;

    if (t >= 205.6f) {
        /* Shutdown final command: Stage takes center alone, satellites close in waves */
        wp[W_STAGE].vis = 1;
        wp[W_STAGE].x = 384.0f; wp[W_STAGE].y = 150.0f;
        wp[W_CODE].vis = (t < 206.1f) ? 1 : 0;
        wp[W_PARAM].vis = (t < 205.95f) ? 1 : 0;
        wp[W_PLATE].vis = (t < 206.4f) ? 1 : 0;
        wp[W_ALERT].vis = 0;
    }
    if (t >= 207.32f) wp[W_LYRIC].vis = 0;
}

/* ---------- Renderers ---------- */
static void render_shot_bg(const Shot *s, float t) {
    cam_apply = 1;
    cam_for_shot(s, t, NULL, NULL);
    draw_motif_art(s->motif, s->variant, s->pal, t);
}

static void render_pair_transition(const Shot *A, const Shot *B, float k, int type, float t) {
    k = clamp01(k);
    cam_apply = 1;
    render_shot_bg(A, t);
    if (type == E_WIPE || type == E_PUSH) {
        push_clip_v(0, 0, 1920.0f * k, 1080.0f);
        render_shot_bg(B, t);
        pop_clip_px();
        if (k < 0.999f) srect(1920.0f * k - 6, 0, 12, 1080, C_CREAM);
    } else if (type == E_SLICES) {
        for (int j = 0; j < 6; j++) {
            float kj = clamp01((k - j * 0.08f) / 0.6f);
            if (kj <= 0.0f) continue;
            push_clip_v(0, j * 180.0f, 1920.0f, (j + 1) * 180.0f);
            push_clip_v(0, j * 180.0f, 1920.0f * kj, (j + 1) * 180.0f);
            render_shot_bg(B, t);
            pop_clip_px();
            pop_clip_px();
        }
    } else if (type == E_SCAN) {
        push_clip_v(0, 0, 1920.0f, 1080.0f * k);
        render_shot_bg(B, t);
        pop_clip_px();
        if (k < 0.999f) srect(0, 1080.0f * k - 8, 1920, 16, C_ORANGE);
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
    g_t = t;
    int idx = find_shot(t);
    const Shot *s = &S_SHOTS[idx];
    cam_apply = 1;
    int handled = 0;
    int ni = idx + 1;
    if (ni < N_SHOTS) {
        const Shot *nx = &S_SHOTS[ni];
        if (nx->enter_align == 1 && nx->enter_type != E_CUT && nx->enter_type != E_FLASH && nx->enter_dur > 0.01f && t >= nx->t0 - nx->enter_dur) {
            float k = clamp01((t - (nx->t0 - nx->enter_dur)) / nx->enter_dur);
            render_pair_transition(s, nx, k, nx->enter_type, t);
            handled = 1;
        }
    }
    if (!handled) {
        if (s->enter_align == 0 && s->enter_type != E_CUT && s->enter_type != E_FLASH && s->enter_dur > 0.01f && t < s->t0 + s->enter_dur && idx > 0) {
            float k = clamp01((t - s->t0) / s->enter_dur);
            render_pair_transition(&S_SHOTS[idx - 1], s, k, s->enter_type, t);
        } else {
            render_shot_bg(s, t);
        }
    }
    cam_apply = 0;
    if (s->enter_type == E_FLASH && t - s->t0 < 0.22f) {
        float a = 1.0f - (t - s->t0) / 0.22f;
        uint32_t fc = (s->pal == PAL_ERROR) ? C_RED : ((s->pal == PAL_OFF) ? C_GREY_L : C_ORANGE);
        rframe(0, 0, 1920, 1080, 22 * a + 4, mixc(stage_bg(s->motif, s->variant, s->pal), fc, a));
    }
    /* Clean 6px stage frame like miku_fxtk */
    setup_canvas(cw, ch); stack_reset_clip();
    uint32_t fc = (s->pal == PAL_ERROR) ? C_RED : ((s->pal == PAL_OFF || s->pal == PAL_ASH) ? C_GREY_D : C_ORANGE);
    srect(0, 0, cw, 6, fc); srect(0, ch - 6, cw, 6, fc);
    srect(0, 0, 6, ch, fc); srect(cw - 6, 0, 6, ch, fc);
    if (s_ny_elapsed >= 0) draw_ny_finale_card();
}

static void cb_code(fx_widget_t *w, void *ud) {
    (void)ud; int cw, ch; fx_canvas_size(w, &cw, &ch);
    setup_canvas(cw, ch); stack_reset_clip();
    draw_code_window(g_t, &S_SHOTS[find_shot(g_t)]);
}
static void cb_param(fx_widget_t *w, void *ud) {
    (void)ud; int cw, ch; fx_canvas_size(w, &cw, &ch);
    setup_canvas(cw, ch); stack_reset_clip();
    draw_param_window(g_t, &S_SHOTS[find_shot(g_t)]);
}
static void cb_plate(fx_widget_t *w, void *ud) {
    (void)ud; int cw, ch; fx_canvas_size(w, &cw, &ch);
    setup_canvas(cw, ch); stack_reset_clip();
    draw_plate_window(g_t, &S_SHOTS[find_shot(g_t)]);
}
static void cb_alert(fx_widget_t *w, void *ud) {
    (void)ud; int cw, ch; fx_canvas_size(w, &cw, &ch);
    setup_canvas(cw, ch); stack_reset_clip();
    draw_alert_window(g_t, &S_SHOTS[find_shot(g_t)]);
}
static void cb_lyric(fx_widget_t *w, void *ud) {
    (void)ud; int cw, ch; fx_canvas_size(w, &cw, &ch);
    setup_canvas(cw, ch); stack_reset_clip();
    draw_lyric_window(g_t);
}

typedef void (*CbFn)(fx_widget_t *, void *);
static const CbFn WIN_CBS[NW] = { cb_stage, cb_code, cb_param, cb_plate, cb_alert, cb_lyric };

/* apply_win_states: miku_fxtk 验证过的窗口管理（只在显隐/整数位置变化时调用，按 rank 统一重排 z） */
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
    int ord2[NW] = { 0, 1, 2, 3, 4, 5 };
    int rank[NW];
    rank[W_STAGE] = 10; rank[W_PARAM] = 20; rank[W_CODE] = 24; rank[W_PLATE] = 28;
    rank[W_LYRIC] = 40; rank[W_ALERT] = 50;
    int si = find_shot(t);
    if (si % 3 == 1) { rank[W_CODE] = 34; rank[W_STAGE] = 10; }
    if (si % 4 == 2) { rank[W_PLATE] = 36; }
    for (int a = 0; a < NW; a++) for (int b = a + 1; b < NW; b++) {
        if (rank[ord2[b]] < rank[ord2[a]]) { int tmp = ord2[a]; ord2[a] = ord2[b]; ord2[b] = tmp; }
    }
    int changed = 0;
    for (int i = 0; i < NW; i++) if (ord2[i] != s_last_ord[i]) changed = 1;
    static int last_vis_gen = -1;
    if (changed || s_z_dirty || last_vis_gen != s_vis_gen) {
        for (int i = 0; i < NW; i++) {
            int id = ord2[i];
            s_last_ord[i] = id; s_last_ord[id] = ord2[i];
            if (wp[id].vis) fxtk_win_raise(s_win_id[id]);
        }
        for (int i = 0; i < NW; i++) s_last_ord[i] = ord2[i];
        s_z_dirty = 0;
        last_vis_gen = s_vis_gen;
    }
    for (int i = 0; i < NW; i++) s_sub[i] = wp[i].sub;
    s_alert_vis = wp[W_ALERT].vis;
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

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    setvbuf(stdout, NULL, _IONBF, 0);
    {
        if (!getenv("FXTK_FONT")) {
            if (GetFileAttributesA("C:/Windows/Fonts/msyh.ttc") != INVALID_FILE_ATTRIBUTES) SetEnvironmentVariableA("FXTK_FONT", "C:/Windows/Fonts/msyh.ttc");
            else if (GetFileAttributesA("C:/Windows/Fonts/simhei.ttf") != INVALID_FILE_ATTRIBUTES) SetEnvironmentVariableA("FXTK_FONT", "C:/Windows/Fonts/simhei.ttf");
        }
    }
    init_strings();
    placards_init();

    fxtk_mw_register();
    if (fxtk_win_init() != 0) { fprintf(stderr, "[world-mw] fxtk_win_init failed\n"); return 1; }

    for (int i = 0; i < NW; i++) {
        s_win_id[i] = fxtk_win_create_ex(WIN_W[i], WIN_H[i], 40 + i * 60, 40 + i * 50, WIN_TITLE[i], FXTK_WIN_BORDERLESS);
        if (s_win_id[i] < 0) { fprintf(stderr, "[world-mw] create window %d failed\n", i); return 1; }
        s_roots[i] = fx_root_new();
        fx_root_select(s_roots[i]);
        fx_parent(s_roots[i]);
        fx_set_design_pixel(1920, 1080);
        fx_canvas_new(pixel("0,0", "1920,1080"), name("cv"), anim(1), call(WIN_CBS[i]));
        fx_parent(NULL);
        fx_root_select(NULL);
    }


#ifndef _WIN32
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
            s_ny_elapsed = (t >= SONG_DUR - 0.08f) ? (t - (SONG_DUR - 0.08f)) : -1.0;
            WinPos wp[NW]; compute_winpos(t, wp); if (s_ny_elapsed >= 0) { for (int _k = 0; _k < NW; _k++) wp[_k].vis = 0; wp[W_STAGE].vis = 1; wp[W_STAGE].x = 384.0f; wp[W_STAGE].y = 210.0f; wp[W_STAGE].sub = 0; }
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

#endif
    SetConsoleCtrlHandler(on_ctrl_handler, TRUE);
    strip_topmost_all();

    double t_cur = getenv("WORLD_T0") ? atof(getenv("WORLD_T0")) : 0.0;
    int want_audio = (getenv("WORLD_AUDIO") && getenv("WORLD_AUDIO")[0] == '1') || (getenv("DA_AUDIO") && getenv("DA_AUDIO")[0] == '1');
    for (int ai = 1; ai < argc; ai++) if (strcmp(argv[ai], "--sound") == 0) want_audio = 1;
    int audio_ok = 0;
    if (want_audio) {
        wchar_t wp[1300], cmd[1400];
        if (find_we_audio(wp, 1300)) {
            MultiByteToWideChar(CP_UTF8, 0, "", -1, wp + 0, 1); /* keep prefix intact below */
        }
        if (find_we_audio(wp, 1300)) {
            swprintf(cmd, 1400, L"open \"%ls\" type waveaudio alias we_au", wp);
            mci_exec(L"close we_au");
            if (mciSendStringW(cmd, NULL, 0, NULL) == 0) { mci_exec(L"set we_au time format ms"); audio_ok = 1; mci_play_at(t_cur); }
        }
        if (!audio_ok) fprintf(stderr, "[world-win] audio.wav MCI open failed, running silent\n");
    }
    double last_t = fxtk_win_time();
    int paused = 0, lk = -1, prev_b3 = 0, frame_cnt = 0;
    while (!fxtk_win_quit() && !s_stop_flag) {
        fxtk_win_poll();
        double now = fxtk_win_time();
        double dt = now - last_t;
        last_t = now;
        if (dt < 0.0) dt = 0.0; if (dt > 1.0) dt = 1.0;
        if (!paused) t_cur += dt;
        if (s_ny_elapsed < 0) {
            if (t_cur >= SONG_DUR - 0.4f) {
                s_ny_elapsed = 0.0;
                if (audio_ok == 1) { mci_exec(L"stop we_au"); audio_ok = 2; }
            }
        } else {
            s_ny_elapsed += dt;
            t_cur = SONG_DUR - 0.4f;
            if (s_ny_elapsed >= 13.0) break;
        }
        if (audio_ok == 1 && !paused) { double mp = mci_pos_sec(); if (mp > 0.01) { double e = mp - t_cur; if (e > 0.1 || e < -0.1) t_cur += e * 0.2; } }

        fx_keyev_t ev = fx_last_key();
        int ch0 = (int)ev.utf8[0];
        if (ev.down && ev.key != lk) {
            if (ev.key == 32 || ev.key == FX_KEY_RETURN) {
                paused = !paused;
                if (audio_ok == 1) mci_pause(paused);
            } else if (ev.key == FX_KEY_ESCAPE || ch0 == 'q' || ch0 == 'Q') {
                break;
            } else if (ev.key == FX_KEY_LEFT || ev.key == FX_KEY_RIGHT) {
                t_cur += (ev.key == FX_KEY_RIGHT) ? 5.0 : -5.0;
                if (t_cur < 0) t_cur = 0;
                if (t_cur > SONG_DUR - 1) t_cur = SONG_DUR - 1;
                if (audio_ok) { mci_play_at(t_cur); if (paused) mci_pause(1); }
            } else if (ch0 >= '1' && ch0 <= '6') {
                static const float chap[6] = { 0.0f, 15.04f, 59.35f, 125.7f, 147.966f, 177.25f };
                t_cur = chap[ch0 - '1'];
                if (audio_ok) { mci_play_at(t_cur); if (paused) mci_pause(1); }
            }
        }
        if (ev.down && ch0 == '0' && s_ny_elapsed < 0) {
            t_cur = SONG_DUR - 0.5f; s_ny_wall0 = -1.0;
        }
        if (ev.down) lk = ev.key; else lk = -1;

        if ((frame_cnt++ % 30) == 0) strip_topmost_all();
        {
            POINT pt; GetCursorPos(&pt); int over_us = 0;
            for (int i = 0; i < NW; i++) if (s_prev_vis[i] == 1 && pt.x >= s_prev_x[i] && pt.x <= s_prev_x[i] + WIN_W[i] && pt.y >= s_prev_y[i] && pt.y <= s_prev_y[i] + WIN_H[i]) over_us = 1;
            int b3 = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) ? 1 : 0;
            if (b3 && !prev_b3 && over_us) break; prev_b3 = b3;
        }

        WinPos wp[NW];
        compute_winpos((float)t_cur, wp); if (s_ny_elapsed >= 0) { for (int _k = 0; _k < NW; _k++) wp[_k].vis = 0; wp[W_STAGE].vis = 1; wp[W_STAGE].x = 384.0f; wp[W_STAGE].y = 210.0f; wp[W_STAGE].sub = 0; }
        apply_win_states((float)t_cur, wp);
        render_visible_windows((float)t_cur, wp);
        if (getenv("WORLD_DEBUG") && t_cur >= 2.5 && t_cur < 4.5) { static int lg = 0; if (!lg) { lg = 1; fprintf(stderr, "[dbg-world-win] MCI pos=%.3f topmost_left=%d\n", mci_pos_sec(), count_topmost()); } }
        fx_sleep_ms(8);
    }

    if (audio_ok) mci_stop_close();
    for (int i = 0; i < NW; i++) if (fxtk_win_alive(s_win_id[i])) fxtk_win_destroy(s_win_id[i]);
    fxtk_win_poll();
    return 0;
}
