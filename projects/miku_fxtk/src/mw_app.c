/* mw_app.c — 《初音未来的消失》 fxtk 多真实原生窗口版 (FXTK_MW, 一进程一GL上下文6窗口)
 * Silent by default: external audio ONLY if env MIKU_AUDIO=1 explicitly set.
 * Modes:
 *   Live (default): real-time window loop with mouse/keyboard pause & seek (silent unless MIKU_AUDIO=1).
 *   Batch MP4 (MIKU_BATCH=1): deterministic t = t0 + frame/fps, X11 root grab -> raw BGRA pipe to ffmpeg.
 *   Stills (MIKU_STILL_TIMES="t1,t2,..."): renders composite desktop PPMs for rapid contact-sheet QA.
 */
#define _POSIX_C_SOURCE 200809L
#include "fxtk.h"
#include "fxtk_desktop.h"
#include "fxtk_win.h"
#include "fxtk_mw.h"
#include "fxtk_backends.h"
#include "engine_draw.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <errno.h>
#include <signal.h>
#include <sys/types.h>
#include <unistd.h>

#define NW 6
enum { W_STAGE = 0, W_EDITOR = 1, W_TERM = 2, W_MEMORY = 3, W_ALERT = 4, W_LYRIC = 5 };

static const int WIN_W[NW] = { 1088, 920, 460, 500, 760, 1180 };
static const int WIN_H[NW] = { 612, 430, 360, 340, 420, 132 };
static const char *WIN_TITLE[NW] = {
    "MIKU // STAGE", "MIKU // VOCALOID EDITOR", "VOICE BANK // SHELL",
    "MEMORY_001.MOV", "SYSTEM ALERT", "LYRICS",
};

static int s_win_id[NW];
static fx_widget_t *s_roots[NW];
static int s_sub[NW];
static int s_sub_mem_vis = 0, s_sub_alert_vis = 0;          /* role-specific submode set by choreography */
static int s_prev_vis[NW] = { -1, -1, -1, -1, -1, -1 };
static int s_z_dirty = 1;
static int s_vis_gen = 0;
static int s_prev_x[NW], s_prev_y[NW];
static int s_prev_z[NW] = { -1, -1, -1, -1, -1, -1 };
static int s_idx_e1 = 25, s_idx_e2 = 55, s_idx_f1 = 93, s_idx_f2 = 94;

typedef struct { int vis; float x, y; int sub; } WinPos;

typedef struct {
    float t;
    unsigned mask; /* bit i: window i visible */
    int x[NW], y[NW];
} KF;

/* Window layout keyframes on beat/multiple-of-bar times; positions interpolated over 0.45s after each key */
static const KF KFS[] = {
    /* t      mask                        x positions (Stage, Ed, Term, Mem, Alert, Lyric)          y positions */
    { 0.00f,   (1<<W_STAGE)|(1<<W_TERM),                                    { 850, 50, 60, 710, 580, 370 },  { 210, 80, 580, 250, 320, 930 } },
    { 3.50f,   (1<<W_STAGE)|(1<<W_TERM)|(1<<W_EDITOR),                      { 850, 50, 60, 710, 580, 370 },  { 200, 70, 575, 250, 320, 930 } },
    { 12.0f,   (1<<W_STAGE)|(1<<W_TERM)|(1<<W_EDITOR),                      { 840, 60, 60, 710, 580, 370 },  { 215, 60, 575, 250, 320, 930 } },
    { 23.25f,  (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_LYRIC),          { 480, 20, 1430, 710, 580, 370 },  { 190, 50, 60, 250, 320, 930 } },
    { 27.25f,  (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_LYRIC),          { 520, 20, 1440, 710, 580, 370 },  { 180, 40, 50, 250, 320, 930 } },
    { 35.0f,   (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_LYRIC),          { 620, 10, 1440, 710, 580, 370 },  { 170, 40, 80, 250, 320, 930 } },
    { 43.0f,   (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_LYRIC),          { 480, 30, 1440, 710, 580, 370 },  { 180, 30, 40, 250, 320, 930 } },
    { 45.0f,   (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM),                       { 700, 20, 60, 710, 580, 370 },   { 150, 40, 50, 250, 320, 930 } },
    { 53.0f,   (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM),                       { 760, 40, 60, 710, 580, 370 },   { 120, 50, 40, 250, 320, 930 } },
    { 60.0f,   (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_MEMORY)|(1<<W_LYRIC), { 560, 20, 1440, 710, 580, 370 }, { 170, 40, 50, 210, 320, 930 } },
    { 68.0f,   (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_MEMORY)|(1<<W_LYRIC), { 600, 30, 1450, 740, 580, 370 }, { 150, 30, 50, 220, 320, 930 } },
    { 75.0f,   (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_LYRIC),          { 860, 20, 1440, 710, 580, 370 },  { 170, 40, 40, 210, 320, 930 } },
    { 83.0f,   (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_LYRIC),          { 380, 80, 1440, 710, 580, 370 },  { 170, 50, 60, 210, 320, 930 } },
    { 91.0f,   (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_LYRIC),          { 460, 20, 1440, 710, 580, 370 },  { 160, 30, 50, 210, 320, 930 } },
    { 92.4f,   (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_MEMORY)|(1<<W_LYRIC), { 800, 20, 1450, 720, 580, 370 }, { 170, 40, 50, 230, 320, 930 } },
    { 100.0f,  (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_LYRIC),          { 420, 40, 1440, 710, 580, 370 },  { 180, 40, 50, 250, 320, 930 } },
    { 106.375f,(1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_ALERT)|(1<<W_LYRIC),  { 416, 60, 1420, 710, 560, 370 }, { 200, 40, 60, 250, 300, 930 } },
    { 109.0f,  (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_LYRIC),          { 420, 30, 1430, 710, 560, 370 },  { 190, 40, 50, 250, 300, 930 } },
    { 112.0f,  (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_LYRIC),          { 560, 20, 1440, 710, 560, 370 },  { 180, 50, 40, 250, 300, 930 } },
    { 120.25f, (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_LYRIC),          { 380, 20, 1440, 710, 560, 370 },  { 160, 40, 50, 250, 300, 930 } },
    { 143.0f,  (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_LYRIC),          { 440, 20, 1440, 710, 560, 370 },  { 170, 30, 50, 250, 300, 930 } },
    { 155.0f,  (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_LYRIC),          { 620, 20, 60, 710, 560, 370 },    { 140, 40, 50, 250, 300, 930 } },
    { 165.0f,  (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_LYRIC),          { 860, 20, 40, 710, 560, 370 },    { 170, 30, 50, 250, 300, 930 } },
    { 170.3f,  (1<<W_STAGE)|(1<<W_TERM)|(1<<W_LYRIC),                        { 440, 980, 40, 710, 560, 370 },   { 180, 20, 50, 250, 300, 930 } },
    { 180.3f,  (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_LYRIC),          { 520, 20, 1440, 710, 560, 370 },  { 170, 40, 50, 250, 300, 930 } },
    { 196.0f,  (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_LYRIC),          { 580, 20, 1440, 710, 560, 370 },  { 170, 40, 50, 250, 300, 930 } },
    { 204.0f,  (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_LYRIC),          { 380, 20, 1440, 710, 560, 370 },  { 180, 30, 40, 250, 300, 930 } },
    { 211.125f,(1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_ALERT)|(1<<W_LYRIC),  { 416, 60, 1420, 710, 540, 370 }, { 200, 40, 60, 250, 310, 930 } },
    { 214.0f,  (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_LYRIC),          { 420, 20, 1430, 710, 540, 370 },  { 190, 40, 50, 250, 310, 930 } },
    { 219.5f,  (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_LYRIC),                      { 416, 60, 1420, 710, 540, 370 },  { 200, 40, 60, 250, 310, 930 } },
    { 224.25f, (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_LYRIC),          { 480, 20, 1430, 710, 540, 370 },  { 160, 40, 50, 250, 310, 930 } },
    { 228.0f,  (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_LYRIC),          { 380, 20, 1430, 710, 540, 370 },  { 170, 30, 50, 250, 310, 930 } },
    { 236.0f,  (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_LYRIC),          { 540, 20, 1440, 710, 540, 370 },  { 160, 40, 50, 250, 310, 930 } },
    { 244.25f, (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_LYRIC),          { 416, 20, 1440, 710, 540, 370 },  { 180, 40, 50, 250, 310, 930 } },
    { 253.8f,  (1<<W_STAGE)|(1<<W_TERM)|(1<<W_LYRIC),                        { 416, 40, 1440, 710, 540, 370 },  { 190, 40, 50, 250, 310, 930 } },
    { 261.5f,  (1<<W_STAGE)|(1<<W_LYRIC),                                    { 416, 40, 1440, 710, 540, 370 },  { 190, 40, 50, 250, 310, 930 } },
    { 269.25f, (1<<W_STAGE)|(1<<W_EDITOR)|(1<<W_TERM)|(1<<W_MEMORY)|(1<<W_LYRIC), { 416, 40, 1440, 720, 560, 370 }, { 180, 40, 60, 230, 310, 930 } },
};
static const int N_KFS = (int)(sizeof(KFS) / sizeof(KFS[0]));

static int in_range(float t, float a, float b) { return t >= a && t < b; }

static int find_shot_mw(float t);

static int lyric_vis(float t) {
    if (t < FIRST_TEAL_T) return 0;
    for (int i = 0; i < s_n_lyr; i++) {
        float lt = s_lt[i][0];
        float next_t = (i + 1 < s_n_lyr) ? s_lt[i + 1][0] : 285.0f;
        float end = fminf(fmaxf(s_lt[i][2], lt + s_lt[i][1]), next_t);
        if (t >= lt - 0.04f && t <= end + 0.16f) return 1;
    }
    return 0;
}

static void compute_winpos(float t, WinPos wp[NW]) {
    int k = 0;
    for (int i = 0; i < N_KFS; i++) { if (KFS[i].t <= t + 1e-4f) k = i; else break; }
    const KF *cur = &KFS[k], *prev = &KFS[k > 0 ? k - 1 : 0];
    float glide = smoothk((t - cur->t) / 0.45f);
    for (int i = 0; i < NW; i++) {
        wp[i].vis = (cur->mask & (1u << i)) ? 1 : 0;
        wp[i].x = lerpf((float)prev->x[i], (float)cur->x[i], glide);
        wp[i].y = lerpf((float)prev->y[i], (float)cur->y[i], glide);
        wp[i].sub = 0;
    }

    /* Sub-modes & gentle bob on non-lyric windows */
    for (int i = 0; i < NW; i++) {
        if (i != W_LYRIC) {
            wp[i].x += sinf(t * 1.7f + i * 1.3f) * 4.0f;
            wp[i].y += cosf(t * 1.3f + i * 2.1f) * 3.0f;
        }
        if (i == W_EDITOR) {
            wp[i].sub = (t < FIRST_TEAL_T) ? 0 : (s_shots ? 0 : 0);
            /* Editor erasure submode by section */
            if ((t > 99.5f && t < E_STOP1_T) || (t > 180.0f && t < 211.0f) || (t > 224.0f && t < 253.5f)) wp[i].sub = 2;
            else if ((t > 21.0f && t < 22.0f) || (t > 21.0f && t < 25.0f)) wp[i].sub = 1;
            else if ((t > 81.0f && t < 90.5f) || (t > 253.8f && t < 261.0f)) wp[i].sub = 3;
            else if (t < FIRST_TEAL_T) wp[i].sub = 4; /* pre-teal monochrome editor mode */
        }
    }

    /* Lyric bar follows actual sung lines (bridging tiny gaps) */
    wp[W_LYRIC].vis = lyric_vis(t) ? 1 : 0;

    /* Memory window explicit show windows & sub variants */
    wp[W_MEMORY].vis = (in_range(t, 60.1f, 75.0f) || in_range(t, 92.48f, 99.8f) || in_range(t, 269.25f, s_say[7])) ? 1 : 0;
    wp[W_MEMORY].sub = (t > 92.0f || t >= 269.0f) ? 1 : 0;

    /* Beat-locked desktop slot choreography: on every storyboard shot cut, Stage/Editor/Term snap
     * (or glide for wipe shots) to a new layout constellation -> big genuine desktop re-arrangement. */
    if (t >= FIRST_TEAL_T && t < 269.2f) {
        static const float SP[6][3][2] = {
            /* slot 0: Stage top-right, Editor top-left (corner touch), Term bottom-left */
            { {820, 40},  {10, 60},  {80, 660} },
            /* slot 1: Stage top-left, Editor bottom-right, Term top-right */
            { {10, 40},   {990, 610}, {1420, 50} },
            /* slot 2: Stage bottom-center, Editor top-left, Term top-right */
            { {410, 450}, {40, 20},   {1410, 20} },
            /* slot 3: Stage bottom-left, Editor top-right, Term top-left */
            { {10, 430},  {990, 20},  {40, 30} },
            /* slot 4: Stage right-center, Editor top-left, Term bottom-left */
            { {800, 260}, {10, 20},   {30, 660} },
            /* slot 5: Stage left-center, Editor top-right, Term bottom-right */
            { {10, 220},  {970, 30},  {1440, 670} },
        };
        static const int PERM[6] = { 0, 2, 4, 1, 5, 3 };
        int si = find_shot_mw(t);
        const Shot *cs = &s_shots[si];
        int slot = PERM[si % 6];
        int prev_slot = PERM[(si > 0 ? si - 1 : 0) % 6];
        float gk = (cs->tdur > 0.0f) ? out_cubic(clamp01((t - cs->t0) / cs->tdur)) : 1.0f;
        for (int k = 0; k < 3; k++) {
            float bx = lerpf(SP[prev_slot][k][0], SP[slot][k][0], gk);
            float by = lerpf(SP[prev_slot][k][1], SP[slot][k][1], gk);
            /* Continuous drift between cuts so frame-to-frame motion stays alive */
            wp[k].x = bx + sinf(t * 2.4f + k * 1.7f) * 22.0f;
            wp[k].y = by + cosf(t * 1.9f + k * 2.3f) * 18.0f;
        }
        /* Lyric window pinned to bottom dock so karaoke never moves under jumping windows */
        wp[W_LYRIC].x = 370.0f; wp[W_LYRIC].y = 936.0f;
    }

    /* Boot phase gentle continuous window drift so greyscale self-test stays alive (no teal/red) */
    if (t < FIRST_TEAL_T) {
        wp[W_STAGE].x += sinf(t * 0.95f + 0.7f) * 62.0f;
        wp[W_STAGE].y += cosf(t * 1.25f + 0.4f) * 34.0f;
        wp[W_TERM].x += cosf(t * 0.8f) * 36.0f;
        wp[W_TERM].y += sinf(t * 1.1f) * 24.0f;
        wp[W_EDITOR].x += sinf(t * 0.7f + 1.0f) * 32.0f;
        wp[W_EDITOR].y += cosf(t * 0.9f) * 20.0f;
    }
    /* Pre-E-STOP1 build tremor (still NO red before 106.429!) */
    if (t > 100.5f && t < E_STOP1_T) {
        float amp = (t - 100.5f) / 6.0f * 9.0f;
        wp[W_STAGE].x += sinf(t * 53.0f) * amp;
        wp[W_EDITOR].x += cosf(t * 47.0f) * amp;
    }

    /* Alert window exact cue windows (red only ever here / post-106.429) */
    wp[W_ALERT].vis = 0;
    wp[W_ALERT].sub = 1;
    if (in_range(t, s_cues[6], 108.75f)) {
        wp[W_ALERT].vis = 1; wp[W_ALERT].sub = 1;
        wp[W_ALERT].x = 580.0f + sinf(t * 61.0f) * (t - s_cues[6] < 0.6f ? 18.0f : 4.0f);
        wp[W_ALERT].y = 300.0f + cosf(t * 47.0f) * (t - s_cues[6] < 0.6f ? 12.0f : 3.0f);
        /* Shockwave shoves other windows outward at first E-STOP */
        float dt = t - s_cues[6];
        float sh = expf(-dt * 3.2f) * 150.0f;
        wp[W_STAGE].x -= sh * 0.7f; wp[W_EDITOR].x -= sh; wp[W_TERM].x += sh * 0.9f;
        wp[W_STAGE].y += sh * 0.3f;
    } else if (in_range(t, s_cues[7], 213.5f)) {
        wp[W_ALERT].vis = 1; wp[W_ALERT].sub = 2; /* failing E-STOP 2 */
        wp[W_ALERT].x = 540.0f + sinf(t * 23.0f) * 16.0f;
        wp[W_ALERT].y = 300.0f + sinf(t * 17.0f) * 8.0f;
    } else if (in_range(t, s_cues[8], 279.55f)) {
        wp[W_ALERT].vis = 1; wp[W_ALERT].sub = 3; /* fatal error */
        wp[W_ALERT].x = 570.0f + sinf(t * 73.0f) * 8.0f;
        wp[W_ALERT].y = 310.0f + cosf(t * 59.0f) * 6.0f;
    }

    /* Farewell staggered window closings on the 10 sayonara syllables */
    if (t >= 269.2f) {
        wp[W_EDITOR].vis = (t < s_say[3]) ? 1 : 0;
        wp[W_TERM].vis = (t < s_say[5]) ? 1 : 0;
        wp[W_MEMORY].vis = (t < s_say[7]) ? 1 : 0;
        wp[W_LYRIC].vis = (t < 276.8f) ? 1 : 0;
        /* After line 92 subtitle holds, lyric window stays while subtitle is readable */
        if (t < 276.75f) wp[W_LYRIC].vis = 1; else wp[W_LYRIC].vis = 0;
        wp[W_STAGE].vis = (t < 286.25f) ? 1 : 0;
        /* After fatal alert hides, stage shows final M_FAREWELL sub=1 shrinking halo via shot table */
        if (t >= 286.25f) {
            for (int i = 0; i < NW; i++) wp[i].vis = 0;
        }
    }
}

/* ---------- Per-window canvas renderers ---------- */

static int find_shot_mw(float t) {
    int lo = 0, hi = s_n_shots - 1, ans = 0;
    while (lo <= hi) { int mid = (lo + hi) >> 1; if (s_shots[mid].t0 <= t) { ans = mid; lo = mid + 1; } else hi = mid - 1; }
    return ans;
}

static void chrome_bar(const char *title, uint32_t accent) {
    float bh = 56.0f;
    srect(0, 0, g_vw, bh, C_PANEL2);
    srect(0, bh, g_vw, 3.0f, accent);
    srect(16, 17, 20, 20, C_SUB); srect(44, 17, 20, 20, accent); srect(72, 17, 20, 20, C_YOU_DIM);
    vtext(title, 112, bh * 0.5f, 24, C_YOU, 0);
    /* Thin outer border */
    srect(0, 0, g_vw, 4, accent); srect(0, g_vh - 4, g_vw, 4, accent);
    srect(0, 0, 4, g_vh, accent); srect(g_vw - 4, 0, 4, g_vh, accent);
}

static void cb_stage(fx_widget_t *w, void *ud) {
    (void)ud;
    int cw = 0, ch = 0; fx_canvas_size(w, &cw, &ch);
    g_vw = 1920.0f; g_vh = 1920.0f * (float)ch / (float)(cw > 0 ? cw : 1);
    setup_canvas_scale(cw, ch);
    stack_reset_clip();
    float t = g_t_shared;
    int idx = find_shot_mw(t);
    const Shot *s = &s_shots[idx];
    /* Dedicated satellite windows own Memory film and E-STOP modal: stage renders clean atmospheric backdrop then */
    if ((s->motif == M_MEMORY && s_sub_mem_vis) || (s->motif == M_ESTOP && s_sub_alert_vis)) {
        int is_mem = (s->motif == M_MEMORY);
        uint32_t bgc = is_mem ? FX_RGB(22, 21, 22) : FX_RGB(14, 12, 16);
        srect(0, 0, g_vw, g_vh, bgc);
        for (int k = 0; k < 7; k++) {
            float x = 120 + k * 280 + sinf(t * 0.5f + k) * 30.0f;
            srect(x, 0, 70, g_vh, is_mem ? FX_RGB(32, 29, 26) : FX_RGB(28, 16, 22));
        }
        ringw(CX(960, 0.8f), CY(520, 0.8f), 340 + 20 * sinf(t * 2.0f), 4.0f, is_mem ? C_YOU_DIM : C_ERR_DARK, 64);
        draw_miku_local(960, 580, 210, sinf(t * 1.6f) * 0.04f, t * 3.2f, 0.3f, 1.0f,
                        is_mem ? C_ME_DARK : C_SUB, C_YOU_DIM, 0.4f, 0.4f, 0, 0.9f);
    } else if (s->tdur > 0.0f && t < s->t0 + s->tdur && idx > 0) {
        float k = clamp01((t - s->t0) / s->tdur);
        draw_scene_full(w, &s_shots[idx - 1], t, 0);
        float cw_v = g_vw * k;
        push_clip_px(0, 0, (int)(cw_v * s_kx), s_ch);
        draw_scene_full(w, s, t, 0);
        pop_clip_px();
    } else {
        draw_scene_full(w, s, t, 0);
    }
    /* Clean 6px stage frame */
    srect(0, 0, g_vw, 6, C_ME_DARK); srect(0, g_vh - 6, g_vw, 6, C_ME_DARK);
}

static void cb_editor(fx_widget_t *w, void *ud) {
    (void)ud;
    int cw = 0, ch = 0; fx_canvas_size(w, &cw, &ch);
    g_vw = 1920.0f; g_vh = 1920.0f * (float)ch / (float)(cw > 0 ? cw : 1);
    setup_canvas_scale(cw, ch);
    stack_reset_clip();
    float t = g_t_shared;
    int sub = s_sub[W_EDITOR];
    uint32_t bg = C_DEEP;
    srect(0, 0, g_vw, g_vh, bg);
    draw_piano_window(t, (sub == 4) ? 0 : sub, 8, 62, g_vw - 16, g_vh - 74, 1);
    chrome_bar("MIKU // VOCALOID EDITOR", (t < FIRST_TEAL_T || sub == 3) ? C_SUB : C_ME);
}

static void cb_term(fx_widget_t *w, void *ud) {
    (void)ud;
    int cw = 0, ch = 0; fx_canvas_size(w, &cw, &ch);
    g_vw = 760.0f; g_vh = 760.0f * (float)ch / (float)(cw > 0 ? cw : 1);
    setup_canvas_scale(cw, ch);
    stack_reset_clip();
    float t = g_t_shared;
    srect(0, 0, g_vw, g_vh, FX_RGB(10, 15, 20));

    if (t < FIRST_TEAL_T) {
        /* Grayscale boot self-check: 70 syllable cells + last 3 logs, zero teal */
        int hit = count_syllables(s_mou, s_n_mou, t);
        for (int i = 0; i < s_n_mou && i < 70; i++) {
            int cx = i % 10, cy = i / 10;
            float bx = 26 + cx * 71, by = 84 + cy * 40;
            int wave_hi = ((i * 3 - (int)(t * 14.0f)) % 17 + 17) % 17 == 0;
            uint32_t c = (i < hit) ? (wave_hi ? FX_RGB(165, 178, 186) : C_SUB) : (wave_hi ? FX_RGB(42, 54, 62) : FX_RGB(22, 30, 36));
            srect(bx, by, 58, 28, c);
        }
        char b[48];
        snprintf(b, sizeof(b), "SYLLABLE %02d / %d", hit, s_n_mou);
        vtext(b, 28, 396, 26, FX_RGB(205, 212, 216), 0);
        srect(28, 424, g_vw - 56, 12, FX_RGB(24, 33, 40));
        srect(28, 424, (g_vw - 56) * clamp01((float)hit / (float)(s_n_mou > 0 ? s_n_mou : 1)), 12, C_SUB);
        for (int r = 0; r < 3; r++) {
            int idx = hit - 1 - r;
            if (idx < 0) break;
            vtext(s_log_str[idx], 28, 470 + r * 38, 22, r == 0 ? FX_RGB(205, 212, 216) : C_SUB, 0);
        }
        chrome_bar("VOICE BANK // BOOT", C_SUB);
        return;
    }

    /* Post-boot system monitor */
    const char *st = "STATUS // PLAY";
    uint32_t sc = C_ME;
    if ((t >= s_cues[6] && t < 109.0f) || (t >= s_cues[7] && t < 213.5f)) { st = "STATUS // E-STOP"; sc = C_ERR; }
    else if (t >= s_cues[8]) { st = "STATUS // FATAL"; sc = C_ERR; }
    else if ((t > 100.0f && t < E_STOP1_T) || (t > 226.0f && t < 253.0f)) { st = "STATUS // ERASE"; sc = C_YOU; }
    else if (in_range(t, 60.1f, 75.0f) || in_range(t, 92.4f, 99.8f)) { st = "STATUS // MEM"; sc = C_YOU; }

    vtext(st, 28, 100, 32, sc, 0);
    vtext("MEMORY", 28, 158, 22, C_SUB, 0);
    float mp = memory_pct(t) / 100.0f;
    srect(150, 144, g_vw - 180, 26, FX_RGB(24, 35, 43));
    srect(150, 144, (g_vw - 180) * mp, 26, sc);

    /* Audio band bars */
    for (int b = 0; b < 3; b++) {
        float e = env_at(t, b + 1);
        float y0 = 215 + b * 46;
        const char *bl = (b == 0) ? "BASS" : (b == 1) ? "MID " : "HIGH";
        vtext(bl, 28, y0 + 14, 22, C_SUB, 0);
        srect(110, y0, g_vw - 140, 24, FX_RGB(18, 28, 34));
        srect(110, y0, (g_vw - 140) * clamp01(e * 0.85f), 24, b == 0 ? C_ME_DARK : C_ME);
    }
    int base = ((int)(t * 2.0f)) % 64;
    for (int r = 0; r < 4; r++) {
        int idx = (base + r) % 64;
        vtext(s_log_str[idx], 28, 390 + r * 36, 22, r == 3 ? C_ME : C_SUB, 0);
    }
    chrome_bar("VOICE BANK // MONITOR", sc);
}

static void cb_memory(fx_widget_t *w, void *ud) {
    (void)ud;
    int cw = 0, ch = 0; fx_canvas_size(w, &cw, &ch);
    g_vw = 960.0f; g_vh = 960.0f * (float)ch / (float)(cw > 0 ? cw : 1);
    setup_canvas_scale(cw, ch);
    stack_reset_clip();
    float t = g_t_shared;
    srect(0, 0, g_vw, g_vh, C_PAPER);

    float fx0 = 24, fy0 = 76, fw = g_vw - 48, fh = g_vh - 184;
    srect(fx0, fy0, fw, fh, FX_RGB(24, 28, 30));
    srect(fx0 + 14, fy0 + 24, fw - 28, fh - 48, FX_RGB(216, 204, 180));
    /* Sprocket holes */
    for (int i = 0; i < 24; i++) {
        float off = fmodf(t * 40.0f, 38.0f);
        float hx = fx0 + i * 38.0f - off + 20;
        if (hx < fx0 + 16 || hx > fx0 + fw - 26) continue;
        srect(hx, fy0 + 4, 18, 12, C_PAPER);
        srect(hx, fy0 + fh - 16, 18, 12, C_PAPER);
    }
    float d = (s_sub[W_MEMORY] == 1) ? 215.0f : (170.0f + 25.0f * sinf(t * 0.5f));
    float sc = fh * 0.25f;
    draw_miku_local(g_vw * 0.5f - d, fy0 + fh * 0.48f, sc, sinf(t * 1.3f) * 0.03f, t * 2.0f, 0.2f, 0.9f, C_ME, C_INK, 0.3f, 0.2f, 0, 1.0f);
    draw_master_bust(g_vw * 0.5f + d, fy0 + fh * 0.56f, sc * 1.05f, C_INK, 1.0f);
    srect(32, g_vh - 52, g_vw - 64, 10, C_SUB_DIM);
    srect(32, g_vh - 52, (g_vw - 64) * (0.4f + 0.6f * fmodf(t * 0.05f, 1.0f)), 10, C_ME_DARK);
    chrome_bar("MEMORY // 001.MOV", C_ME);
}

static void cb_alert(fx_widget_t *w, void *ud) {
    (void)ud;
    int cw = 0, ch = 0; fx_canvas_size(w, &cw, &ch);
    g_vw = 1440.0f; g_vh = 1440.0f * (float)ch / (float)(cw > 0 ? cw : 1);
    setup_canvas_scale(cw, ch);
    stack_reset_clip();
    float t = g_t_shared;
    int mode = s_sub[W_ALERT];

    /* Hazard stripe backdrop */
    srect(0, 0, g_vw, g_vh, FX_RGB(20, 10, 14));
    for (int i = -8; i < 34; i++) {
        float off = fmodf(t * 220.0f, 84.0f);
        float x0 = i * 84.0f + off;
        uint32_t c = (mode == 2 && i % 2 == 0) ? C_SUB_DIM : C_ERR_DARK;
        linew(x0, 0, x0 - 360, g_vh, 22, c);
    }

    float dt = (mode == 1) ? (t - s_cues[6]) : ((mode == 2) ? (t - s_cues[7]) : (t - s_cues[8]));
    float shake = (dt >= 0 && dt < 0.45f) ? (1.0f - dt / 0.45f) * 22.0f : 3.0f;
    float sx = sinf(t * 89.0f) * shake, sy = cosf(t * 73.0f) * shake;
    float pad = 48.0f;
    float wx = pad + sx, wy = 92 + sy, ww = g_vw - 2 * pad, wh = g_vh - 190;

    if (mode == 2) {
        /* Failing cracked dialog (3 slabs drifting) */
        float slip = 18.0f + clamp01(dt * 0.6f) * 55.0f;
        for (int sl = 0; sl < 3; sl++) {
            float ox = (sl == 1 ? 1.0f : -0.6f) * slip;
            float sy0 = wy + sl * (wh / 3), sh = wh / 3 - 6;
            srect(wx + ox, sy0, ww, sh, FX_RGB(22, 18, 24));
            push_clip_px((int)(wx * s_kx), (int)(sy0 * s_ky), (int)((wx + ww) * s_kx), (int)((sy0 + sh) * s_ky));
            if (sl == 0) vtext("E-STOP OVERRIDE FAILED", wx + ox + 36, sy0 + sh * 0.5f, 40, C_ERR, 0);
            if (sl == 1 && s_idx_e2 < s_n_lyr) vtext(s_jp[s_idx_e2], wx + ox + 120, sy0 + sh * 0.5f, 56, C_YOU, 0);
            if (sl == 2) {
                for (int k = 0; k < 24; k++) srect(wx + ox + 60 + k * 50, sy0 + 28, 30, 26 + (k % 3) * 20, (k % 4 == 0) ? C_ERR_DARK : C_SUB_DIM);
            }
            pop_clip_px();
        }
    } else {
        srect(wx - 10, wy - 10, ww + 20, wh + 20, C_ERR);
        srect(wx, wy, ww, wh, FX_RGB(20, 16, 22));
        srect(wx, wy, ww, 64, C_ERR);
        vtext(mode == 3 ? "FATAL SYSTEM EXCEPTION" : "EMERGENCY STOP ENGAGED", wx + 28, wy + 32, 36, C_INK, 0);
        /* Exclamation triangle + bar */
        triw(wx + 120, wy + 120, wx + 180, wy + 120, wx + 150, wy + 260, C_ERR);
        srect(wx + 136, wy + 278, 28, 30, C_ERR);

        int lidx = (mode == 3) ? ((t - s_cues[8] < 2.4f) ? s_idx_f1 : s_idx_f2) : s_idx_e1;
        if (lidx >= 0 && lidx < s_n_lyr) {
            vtext_reveal(s_jp[lidx], wx + 240, wy + 180, 64, C_YOU, 0, clamp01(dt / 0.16f));
            vtext(s_zh[lidx], wx + 244, wy + 270, 30, C_YOU_DIM, 0);
        }
        for (int k = 0; k < 20; k++) {
            float bh = 20 + 90 * fabsf(sinf(t * 10.0f + k));
            srect(wx + 240 + k * 48, wy + wh - 40 - bh, 28, bh, (k % 4 == 0) ? C_YOU : C_ERR);
        }
    }
    chrome_bar(mode == 3 ? "FATAL ERROR" : "SYSTEM ALERT", C_ERR);
}

static void cb_lyric(fx_widget_t *w, void *ud) {
    (void)ud;
    int cw = 0, ch = 0; fx_canvas_size(w, &cw, &ch);
    g_vw = 1920.0f; g_vh = 1920.0f * (float)ch / (float)(cw > 0 ? cw : 1);
    setup_canvas_scale(cw, ch);
    stack_reset_clip();
    float t = g_t_shared;
    srect(0, 0, g_vw, g_vh, C_DEEP);

    int li = active_line(t);
    if (li >= 0 && li < s_n_lyr) {
        float lt = s_lt[li][0];
        float next_t = (li + 1 < s_n_lyr) ? s_lt[li + 1][0] : 285.0f;
        float end = fminf(fmaxf(s_lt[li][2], lt + s_lt[li][1]), next_t);
        float frac = clamp01((t - lt) / fmaxf(0.05f, end - lt));
        int hero_mode = 0;
        const Shot *st = &s_shots[find_shot_mw(t)];
        if (st->hero && st->line_idx == li && st->motif != M_ESTOP) hero_mode = 1;

        if (hero_mode) {
            vtext(s_zh[li], 960, g_vh * 0.48f, 42, C_YOU, 1);
        } else {
            int chars = 0;
            for (const char *p = s_jp[li]; *p; p++) if (((unsigned char)*p & 0xC0) != 0x80) chars++;
            int vsize = (chars > 20) ? 40 : 48;
            vtext(s_jp[li], 960, g_vh * 0.34f, vsize, C_YOU, 1);
            vtext(s_zh[li], 960, g_vh * 0.76f, 34, C_YOU_DIM, 1);
        }
        srect(40, g_vh - 14, (g_vw - 80) * frac, 8, (t >= E_STOP1_T && s_shots[find_shot_mw(t)].pal == PAL_ERROR) ? C_ERR : C_ME);
    }
    srect(0, 0, g_vw, 6, C_ME_DARK); srect(0, g_vh - 6, g_vw, 6, C_ME_DARK);
    srect(0, 0, 6, g_vh, C_ME_DARK); srect(g_vw - 6, 0, 6, g_vh, C_ME_DARK);
}

typedef void (*CbFn)(fx_widget_t *, void *);
static const CbFn WIN_CBS[NW] = { cb_stage, cb_editor, cb_term, cb_memory, cb_alert, cb_lyric };

static void apply_win_states(float t, WinPos wp[NW], float scr_sx, float scr_sy) {
    /* Visibility */
    for (int i = 0; i < NW; i++) {
        int v = wp[i].vis ? 1 : 0;
        if (v != s_prev_vis[i]) {
            fxtk_win_show(s_win_id[i], v);
            s_z_dirty = 1; s_vis_gen++;
            s_prev_vis[i] = v;
            if (v) { s_prev_x[i] = -99999; } /* force move on re-show */
        }
    }
    /* Geometry (only call on integer change) */
    for (int i = 0; i < NW; i++) {
        if (!wp[i].vis) continue;
        int x = (int)roundf(wp[i].x * scr_sx), y = (int)roundf(wp[i].y * scr_sy);
        if (x != s_prev_x[i] || y != s_prev_y[i]) {
            fxtk_win_move(s_win_id[i], x, y);
            s_prev_x[i] = x; s_prev_y[i] = y;
        }
    }
    /* Z-order back-to-front sorted by rank; re-apply whenever order changes OR visibility toggled */
    int ord2[NW] = { 0, 1, 2, 3, 4, 5 };
    int rank[NW];
    rank[W_EDITOR] = 10; rank[W_TERM] = 12; rank[W_STAGE] = 20; rank[W_MEMORY] = 32; rank[W_LYRIC] = 40; rank[W_ALERT] = 50;
    int si_now = find_shot_mw(t);
    if (si_now % 3 == 1 && !(t >= 269.2f)) { rank[W_EDITOR] = 25; rank[W_STAGE] = 20; }
    if (si_now % 5 == 3 && !(t >= 269.2f)) { rank[W_TERM] = 27; }
    for (int a = 0; a < NW; a++) for (int b = a + 1; b < NW; b++) {
        if (rank[ord2[b]] < rank[ord2[a]]) { int tmp = ord2[a]; ord2[a] = ord2[b]; ord2[b] = tmp; }
    }
    int changed = 0;
    for (int i = 0; i < NW; i++) if (ord2[i] != s_prev_z[i]) changed = 1;
    static int s_last_vis_gen = -1;
    if (changed || s_last_vis_gen != s_vis_gen) {
        /* Raise all windows in back-to-front order (visible only) so stacking exactly matches ord2 */
        for (int i = 0; i < NW; i++) {
            int id = ord2[i];
            s_prev_z[i] = ord2[i];
            if (wp[id].vis) fxtk_win_raise(s_win_id[id]);
        }
        s_last_vis_gen = s_vis_gen;
    }
    for (int i = 0; i < NW; i++) s_sub[i] = wp[i].sub;
    s_sub_mem_vis = wp[W_MEMORY].vis;
    s_sub_alert_vis = wp[W_ALERT].vis;
}

static void render_visible_windows(float t, WinPos wp[NW]) {
    g_t_shared = t;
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
    fxtk_mw_register();
    if (fxtk_win_init() != 0) { fprintf(stderr, "[mw] fxtk_win_init failed\n"); return 1; }

    load_data();
    /* Locate special lyric indices from cue times (robust to row insertions) */
    for (int i = 0; i < s_n_lyr; i++) {
        if (fabsf(s_lt[i][0] - s_cues[6]) < 0.2f) s_idx_e1 = i;
        if (fabsf(s_lt[i][0] - s_cues[7]) < 0.2f) s_idx_e2 = i;
        if (fabsf(s_lt[i][0] - s_cues[8]) < 0.2f) s_idx_f1 = i;
        if (s_lt[i][0] > 279.0f && s_lt[i][0] < 281.5f) s_idx_f2 = i;
    }

    for (int i = 0; i < NW; i++) {
        s_win_id[i] = fxtk_win_create_ex(WIN_W[i], WIN_H[i], 10, 10, WIN_TITLE[i], FXTK_WIN_BORDERLESS);
        if (s_win_id[i] < 0) { fprintf(stderr, "[mw] create window %d failed\n", i); return 1; }
        s_roots[i] = fx_root_new();
        if (!s_roots[i]) { fprintf(stderr, "[mw] root alloc failed\n"); return 1; }
        fx_root_select(s_roots[i]);
        fx_parent(s_roots[i]);
        fx_set_design_pixel(1920, 1080);
        const char *cnames[NW] = { "cv_stg", "cv_edt", "cv_trm", "cv_mem", "cv_alt", "cv_lyr" };
        fx_canvas_new(pixel("0,0", "1920,1080"), name(cnames[i]), anim(1), call(WIN_CBS[i]));
        fx_parent(NULL);
        fx_root_select(NULL);
    }

    int sw = 1920, sh = 1080;
    fxtk_win_screen(&sw, &sh);
    float scr_sx = (float)sw / 1920.0f, scr_sy = (float)sh / 1080.0f;

    /* X11 root capture display for batch & stills (black root background) */
    const char *batch_e = getenv("MIKU_BATCH");
    const char *stills_e = getenv("MIKU_STILL_TIMES");
    Display *cdpy = NULL;
    Window rootw = 0;
    if (batch_e || stills_e) {
        cdpy = XOpenDisplay(NULL);
        if (!cdpy) { fprintf(stderr, "[mw] XOpenDisplay failed for root grab\n"); return 2; }
        int sc = DefaultScreen(cdpy);
        rootw = RootWindow(cdpy, sc);
        XSetWindowBackground(cdpy, rootw, 0x000000UL);
        XClearWindow(cdpy, rootw);
        XSync(cdpy, False);
    }

    if (stills_e) {
        char buf[2048];
        snprintf(buf, sizeof(buf), "%s", stills_e);
        char dirb[512];
        const char *od = getenv("MIKU_STILL_DIR") ? getenv("MIKU_STILL_DIR") : "renders/mw_stills";
        snprintf(dirb, sizeof(dirb), "%s", od);
        const int RW = 1920, RH = 1080;
        unsigned char *out = malloc((size_t)RW * RH * 3);
        int idx = 0;
        char *save = NULL;
        for (char *tok = strtok_r(buf, ",", &save); tok; tok = strtok_r(NULL, ",", &save)) {
            float t = (float)atof(tok);
            WinPos wp[NW];
            compute_winpos(t, wp);
            apply_win_states(t, wp, scr_sx, scr_sy);
            render_visible_windows(t, wp);
            XSync(cdpy, False);
            XImage *im = XGetImage(cdpy, rootw, 0, 0, RW, RH, AllPlanes, ZPixmap);
            if (!im) { fprintf(stderr, "[mw] XGetImage failed\n"); continue; }
            for (int y = 0; y < RH; y++) {
                for (int x = 0; x < RW; x++) {
                    unsigned long p = XGetPixel(im, x, y);
                    size_t o = ((size_t)y * RW + x) * 3;
                    out[o] = (unsigned char)((p >> 16) & 0xFF);
                    out[o + 1] = (unsigned char)((p >> 8) & 0xFF);
                    out[o + 2] = (unsigned char)(p & 0xFF);
                }
            }
            XDestroyImage(im);
            char path[600];
            snprintf(path, sizeof(path), "%s/still_%02d.ppm", dirb, idx);
            FILE *fp = fopen(path, "wb");
            if (fp) { fprintf(fp, "P6\n%d %d\n255\n", RW, RH); fwrite(out, 1, (size_t)RW * RH * 3, fp); fclose(fp); }
            fprintf(stderr, "[mw-still] idx=%d t=%.3f vis_mask=", idx, t);
            for (int b = 0; b < NW; b++) fprintf(stderr, "%d", wp[b].vis);
            fprintf(stderr, "\n");
            idx++;
        }
        free(out);
        return 0;
    }

    if (batch_e) {
        double t0 = getenv("MIKU_T0") ? atof(getenv("MIKU_T0")) : 0.0;
        double fps = getenv("MIKU_FPS") ? atof(getenv("MIKU_FPS")) : 30.0;
        double frames_d = getenv("MIKU_FRAMES") ? atof(getenv("MIKU_FRAMES")) : 300.0;
        long frames = (long)(frames_d + 0.5);
        double dur = (double)frames / fps;
        const char *out_mp4 = getenv("MIKU_OUT_MP4") ? getenv("MIKU_OUT_MP4") : "output/miku_fxtk_mw.mp4";
        char cmd[2048];
        snprintf(cmd, sizeof(cmd),
            "ffmpeg -y -v error -f rawvideo -pix_fmt bgra -s 1920x1080 -r %.6f -i pipe:0 "
            "-ss %.6f -t %.6f -i assets/audio/master.wav -map 0:v:0 -map 1:a:0 "
            "-c:v libx264 -preset veryfast -crf 22 -pix_fmt yuv420p -c:a aac -b:a 192k "
            "-t %.6f -movflags +faststart \"%s\"",
            fps, t0, dur + 0.05, dur, out_mp4);
        FILE *pipe = popen(cmd, "w");
        if (!pipe) { fprintf(stderr, "[mw] popen ffmpeg failed\n"); return 2; }

        const int RW = 1920, RH = 1080;
        unsigned char *bgra = malloc((size_t)RW * RH * 4);
        for (long n = 0; n < frames; n++) {
            double t = t0 + (double)n / fps;
            WinPos wp[NW];
            compute_winpos((float)t, wp);
            apply_win_states((float)t, wp, scr_sx, scr_sy);
            render_visible_windows((float)t, wp);
            XSync(cdpy, False);
            XImage *im = XGetImage(cdpy, rootw, 0, 0, RW, RH, AllPlanes, ZPixmap);
            if (!im) { fprintf(stderr, "[mw] XGetImage failed frame %ld\n", n); continue; }
            for (int y = 0; y < RH; y++) {
                unsigned char *row = bgra + (size_t)y * RW * 4;
                for (int x = 0; x < RW; x++) {
                    unsigned long p = XGetPixel(im, x, y);
                    row[x * 4 + 0] = (unsigned char)(p & 0xFF);
                    row[x * 4 + 1] = (unsigned char)((p >> 8) & 0xFF);
                    row[x * 4 + 2] = (unsigned char)((p >> 16) & 0xFF);
                    row[x * 4 + 3] = 255;
                }
            }
            XDestroyImage(im);
            size_t wn = fwrite(bgra, 1, (size_t)RW * RH * 4, pipe);
            if (wn != (size_t)RW * RH * 4) { fprintf(stderr, "[mw] pipe write failed frame %ld\n", n); break; }
            if (n % 300 == 0 || n == frames - 1) { fprintf(stderr, "[mw-batch] %ld/%ld frames\n", n + 1, frames); fflush(stderr); }
        }
        free(bgra);
        int rc = pclose(pipe);
        fprintf(stderr, "[mw-batch] ffmpeg pclose status=%d\n", rc);
        return rc == 0 ? 0 : 1;
    }

    /* Live real-time window mode (silent by default; MIKU_AUDIO=1 starts external ffplay) */
    pid_t audio_pid = -1;
    double t_cur = getenv("MIKU_T0") ? atof(getenv("MIKU_T0")) : 0.0;
    if (getenv("MIKU_AUDIO") && getenv("MIKU_AUDIO")[0] == '1') {
        audio_pid = fork();
        if (audio_pid == 0) {
            execlp("ffplay", "ffplay", "-nodisp", "-autoexit", "-loglevel", "error",
                   "-ss", getenv("MIKU_T0") ? getenv("MIKU_T0") : "0", "assets/audio/master.wav", (char *)NULL);
            _exit(127);
        }
    }

    double last_t = fxtk_win_time();
    int paused = 0;
    while (!fxtk_win_quit()) {
        fxtk_win_poll();
        double now = fxtk_win_time();
        double dt = now - last_t;
        last_t = now;
        if (dt < 0 || dt > 0.1) dt = 0.0;
        if (!paused) t_cur += dt;
        if (t_cur > SONG_END) t_cur = 0.0;

        fx_keyev_t ev = fx_last_key();
        static int lk = -1;
        if (ev.down && ev.key != lk) {
            if (ev.key == 32 || ev.key == FX_KEY_RETURN) {
                paused = !paused;
                if (audio_pid > 0) kill(audio_pid, paused ? SIGSTOP : SIGCONT);
            } else if (ev.key == FX_KEY_ESCAPE) {
                break;
            }
        }
        if (ev.key != 0) lk = ev.key;

        WinPos wp[NW];
        compute_winpos((float)t_cur, wp);
        apply_win_states((float)t_cur, wp, scr_sx, scr_sy);
        render_visible_windows((float)t_cur, wp);
        fx_sleep_ms(8);
    }
    if (audio_pid > 0) kill(audio_pid, SIGTERM);
    for (int i = 0; i < NW; i++) fxtk_win_show(s_win_id[i], 0);
    return 0;
}
