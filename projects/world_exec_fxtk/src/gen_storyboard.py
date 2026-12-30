#!/usr/bin/env python3
"""Generate executable storyboard_draft.json + C data header build/mv_data.h.

All cut times snap to the exact half-beat grid (130 BPM, beat_origin=0.274s).
Lyric indices are auto-assigned to every shot overlapping [t, t+dur] so coverage is exact.
"""
import json, math, os

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
A = os.path.join(ROOT, 'assets')
B = os.path.join(ROOT, 'build')
os.makedirs(B, exist_ok=True)

lyrics = json.load(open(os.path.join(A, 'lyrics_indexed.json'), encoding='utf-8'))
feat = json.load(open(os.path.join(A, 'audio_features.json'), encoding='utf-8'))

BEAT = 60.0 / 130.0
HALF = BEAT / 2.0
ORIG = 0.274
DUR = 208.0
PAL_MAP = {'off': 0, 'on': 1, 'warm': 2, 'ash': 3, 'error': 4, 'errWarm': 5, 'dead': 6}

MOTIFS = [
    'M_BOOT_DARK', 'M_TITLE_CMD', 'M_THREAD', 'M_POINT_SET', 'M_CIRCLE', 'M_SINE', 'M_LIMIT',
    'M_ACDC', 'M_BLIND', 'M_TIME_RAIL', 'M_UNITE', 'M_STIM', 'M_SATIS', 'M_LOOP_CODE', 'M_CAGE',
    'M_EGGPLANT', 'M_TOMATO', 'M_CAT', 'M_GOD', 'M_GENDER', 'M_DAYARC', 'M_SM', 'M_TRANCE',
    'M_VIBRATE', 'M_COMPLETE', 'M_LEAVE', 'M_ISOLATION', 'M_ERASE', 'M_HEARTBREAK',
    'M_GOD_CHALLENGE', 'M_ILLEGAL', 'M_ERR_STORM', 'M_EXEC_LOOP', 'M_LANG_CARD', 'M_LAST_SHOUT',
    'M_LESSON', 'M_QUIZ', 'M_HEART_CURVE', 'M_TANGENT_FREE', 'M_MSG_UNREAD', 'M_SHUTDOWN',
]
M_ID = {m: i for i, m in enumerate(MOTIFS)}

LAYOUTS = [
    'L_BOOT_SOLO', 'L_CENTER_HERO', 'L_LEFT_RIGHT', 'L_TRIAD', 'L_QUAD_CORNERS', 'L_RING_ORBIT',
    'L_GRID_WALL', 'L_CASCADE', 'L_SPLIT_BEAM', 'L_TOP_BOTTOM', 'L_COLUMN_LEFT', 'L_COLUMN_RIGHT',
    'L_HEART_RING', 'L_WAVE_ROW', 'L_EXPLODE', 'L_CONVERGE', 'L_DIAGONAL', 'L_FRAME_EDGE',
    'L_STORM', 'L_ONLY_CORE', 'L_NONE',
]
L_ID = {l: i for i, l in enumerate(LAYOUTS)}

ENTER_TYPES = ['cut', 'wipe', 'push', 'zoom', 'scan', 'slices', 'iris', 'flash']
E_ID = {e: i for i, e in enumerate(ENTER_TYPES)}

CAM_MODES = ['hold', 'dolly', 'pan_l', 'pan_r', 'pan_up', 'tilt', 'orbit']

raw_shots = []

def snap_half(t):
    k = round((t - ORIG) / HALF)
    return round(ORIG + k * HALF, 6)

def add(t, sid, kind, motif, pal, layout, variant, moment, trigger, end_event,
        enter='cut', edur=0.0, ealign='start', emot='on the beat boundary',
        cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.0, 1.06), rot=(0.0, 0.0),
        allow_still=False, reprise_of=None):
    ts = snap_half(t)
    if raw_shots and ts <= raw_shots[-1]['_t_exact'] + 1e-4:
        ts = round(raw_shots[-1]['t_start'] + HALF, 6)
    raw_shots.append({
        'id': sid, 't_start': ts, '_t_exact': ts, 'scene': kind, 'kind': kind,
        'motif': motif, 'palette_state': pal, 'layout': layout, 'variant': int(variant),
        'lines': [], 'moment': moment, 'trigger': trigger, 'end_event': end_event,
        'enter': {'type': enter, 'dur': float(edur) if enter != 'cut' else 0.0,
                  'align': ealign, 'motivation': emot},
        'transition': enter,
        'camera': {'mode': cam_mode, 'fx0': cfx[0], 'fy0': cfy[0], 'fx1': cfx[1], 'fy1': cfy[1],
                   'z0': cz[0], 'z1': cz[1], 'rot0': rot[0], 'rot1': rot[1]},
        'allowStill': bool(allow_still),
        'reprise_of': reprise_of,
        'visual_spec': {
            'motif': motif, 'window_layout': layout, 'variant': int(variant),
            'palette_state': pal, 'layers': 'parallax grid/field bg + motif & native windows + fg rulers/scan overlay',
        },
    })

# ---------------- Section 1: 0-15.1 Boot & persona (off, no orange no red) ----------------
add(0.0, 'boot_hairline', 'boot', 'M_BOOT_DARK', 'off', 'L_BOOT_SOLO', 0,
    'Black room splits open along one luminous hairline into the first native CORE terminal window.',
    'Power switch closes at t=0', 'Protection toggle flips on CORE header',
    enter='wipe', edur=HALF, ealign='start', emot='hairline crack opens horizontally from center',
    cam_mode='dolly', cfx=(960, 980), cfy=(540, 520), cz=(1.04, 1.12), allow_still=False)
add(3.873, 'boot_pieces', 'boot', 'M_BOOT_DARK', 'off', 'L_TRIAD', 1,
    'Pieces of the persona are laid out on the desk: CORE terminal left, PARAM drawer right, CODE block bottom-right.',
    'Line 4 Lay down your pieces sung', 'OBJECT CREATION downbeat',
    enter='push', edur=HALF, ealign='end', emot='three window pieces slide in from separate directions like exploded UI parts',
    cam_mode='pan_l', cfx=(1010, 930), cfy=(530, 540), cz=(1.08, 1.14))
add(6.380, 'boot_obj_creation', 'boot', 'M_BOOT_DARK', 'off', 'L_GRID_WALL', 2,
    'OBJECT CREATION: 12 real PROC windows spawn across the desktop into a crisp 4x3 grid of data objects.',
    'Line 6 OBJECT CREATION downbeat', 'INITIALIZATION command sung',
    enter='slices', edur=HALF, ealign='start', emot='grid cells materialize in horizontal slices on object creation',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.12, 1.02))
add(7.446, 'boot_params', 'boot', 'M_BOOT_DARK', 'off', 'L_LEFT_RIGHT', 3,
    'Data parameters fill field by field; the love field stays undefined. PROC windows turn into parameter cells.',
    'Line 7 Fill in my data parameters', 'Love field flashes undefined then initializes',
    enter='wipe', edur=HALF, ealign='start', emot='parameters written left to right',
    cam_mode='dolly', cfx=(760, 700), cfy=(480, 470), cz=(1.0, 1.16))
add(10.091, 'boot_init', 'boot', 'M_BOOT_DARK', 'off', 'L_RING_ORBIT', 4,
    'INITIALIZATION: the 12 PROC windows swing from a grid into a 12-node ring around the CORE spark.',
    'Line 8 INITIALIZATION sung', 'New world ring closes',
    enter='iris', edur=HALF, ealign='start', emot='ring iris opens from parameter card',
    cam_mode='orbit', cfx=(960, 960), cfy=(540, 540), cz=(1.12, 1.05), rot=(0.0, 0.035))
add(11.095, 'boot_new_world', 'boot', 'M_BOOT_DARK', 'off', 'L_FRAME_EDGE', 5,
    'Set up our new world: windows lock to the four edges of the desktop leaving an empty arena for the two actors.',
    'Line 9 Set up our new world', 'Simulation riser starts',
    enter='push', edur=HALF, ealign='end', emot='windows snap outward to frame the empty world',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.06, 0.96))
add(12.906, 'boot_simulation', 'boot', 'M_BOOT_DARK', 'off', 'L_CONVERGE', 6,
    'And lets begin the SIMULATION: every window inhales toward center and stops on a hair-trigger before the title drop.',
    'Line 10 SIMULATION sung', '15.04s title command cut',
    enter='zoom', edur=BEAT, ealign='end', emot='inward zoom builds anticipation before first colour',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.0, 1.28))

# ---------------- Section 2: Title & ignition (off -> on) ----------------
add(15.043, 'title_command_type', 'title', 'M_TITLE_CMD', 'off', 'L_CENTER_HERO', 0,
    'The launch command world.execute(me); types itself in four blocks across a huge centered terminal; world still monochrome.',
    '15.04s synth riser onset before vocal line 12', '15.966s command entered on beat 34',
    enter='zoom', edur=HALF, ealign='start', emot='command window zooms to center stage like a detonator',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.12, 1.0))
add(15.966, 'title_ignite', 'title', 'M_TITLE_CMD', 'on', 'L_CENTER_HERO', 1,
    'EXECUTION COMMAND ENTERED: first ORANGE pixel of the film ignites the 12-petal spark; every window border turns from grey to warm orange.',
    'Beat 34 / line 12 world.execute(me); sung', 'Post-title instrumental window constellation glide',
    enter='flash', edur=0.0, ealign='start', emot='border ignition on exact sung hook (no white strobe, local orange burst)',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.0, 1.14))
add(18.5, 'title_constellation_a', 'title', 'M_THREAD', 'on', 'L_LEFT_RIGHT', 2,
    'Session is alive: first cream cursor glides across CORE window; orange spark pulses in time with the synth arpeggio.',
    'Instrumental beat after title hook', 'Beat re-arrangement to orbiting windows',
    enter='cut', cam_mode='pan_r', cfx=(860, 1060), cfy=(540, 520), cz=(1.05, 1.12))
add(22.0, 'title_constellation_b', 'title', 'M_POINT_SET', 'on', 'L_RING_ORBIT', 3,
    'PROC windows orbit CORE like electrons around a new nucleus; cursor draws first faint orange orbit trail.',
    'Bar 12 downbeat', 'Verse 1 question typed',
    enter='push', edur=HALF, ealign='end', emot='camera pushes into the first orbital system',
    cam_mode='orbit', cfx=(960, 960), cfy=(540, 540), cz=(1.08, 1.0), rot=(0.0, -0.05))
add(25.5, 'title_question_type', 'title', 'M_THREAD', 'on', 'L_TRIAD', 4,
    'The user types and deletes a first message then sends the real question; three dots bounce in orange.',
    'Bar 13 beat 3 typing cue', 'Verse 1 bar 16 downbeat',
    enter='cut', cam_mode='dolly', cfx=(960, 880), cfy=(600, 480), cz=(1.1, 1.18))

# ---------------- Section 3: Verse 1 Math (29.8 - 44.58) ----------------
add(29.812, 'v1_points_set', 'math', 'M_POINT_SET', 'on', 'L_LEFT_RIGHT', 0,
    'If I am a set of points: PROC windows scatter into a point cloud with indices; cream edges begin connecting them.',
    'Line 13 If I am a set of points (bar 16)', 'Line 15 Then I will give you my',
    enter='cut', cam_mode='dolly', cfx=(900, 960), cfy=(540, 540), cz=(1.04, 1.12))
add(31.58, 'v1_points_dim_prep', 'math', 'M_POINT_SET', 'on', 'L_GRID_WALL', 1,
    'Points organize into an axis-aligned grid of ordered pairs; dimension counters climb along axes.',
    'Line 13 pickup to line 15 pre', 'DIMENSION keyword hit',
    enter='push', edur=HALF, ealign='end', emot='chaotic set of points resolves into an ordered matrix before dimension is named',
    cam_mode='pan_r', cfx=(960, 1080), cfy=(540, 540), cz=(1.1, 1.04))
add(32.97, 'v1_dimension', 'math', 'M_POINT_SET', 'on', 'L_EXPLODE', 2,
    'DIMENSION: points burst outward along expanding n-D axes with huge keyword typography behind them.',
    'Line 15 DIMENSION keyword onset', 'Circle reset cut',
    enter='flash', edur=0.0, ealign='start', emot='dimension expansion hits on accented keyword', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.18, 0.96))
add(33.72, 'v1_circle', 'math', 'M_CIRCLE', 'on', 'L_RING_ORBIT', 0,
    'If I am a circle: 12 PROC windows arrange onto a perfect circle; their centres trace its circumference.',
    'Line 16 If I am a circle', 'Line 17 CIRCUMFERENCE hit',
    enter='iris', edur=HALF, ealign='start', emot='iris opens into circular geometry matching the previous point ring',
    cam_mode='orbit', cfx=(960, 960), cfy=(540, 540), cz=(1.06, 1.12), rot=(0.0, 0.05))
add(36.288, 'v1_circumference', 'math', 'M_CIRCLE', 'on', 'L_RING_ORBIT', 1,
    'CIRCUMFERENCE: a cream arc sweeps 360 degrees around the ring while radius and pi formulas scale across the wall.',
    'Line 18 CIRCUMFERENCE keyword sung', 'Sine wave transition',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.12, 1.02), reprise_of=None)
add(37.068, 'v1_sine', 'math', 'M_SINE', 'on', 'L_WAVE_ROW', 0,
    'If I am a sine wave: PROC windows line up along a travelling sine curve; tangent lines flicker at each node.',
    'Line 19 If I am a sine wave', 'TANGENTS line',
    enter='wipe', edur=HALF, ealign='start', emot='ring unwraps horizontally into a wave (topology morph)',
    cam_mode='pan_r', cfx=(800, 1120), cfy=(540, 540), cz=(1.08, 1.1))
add(40.275, 'v1_tangents', 'math', 'M_SINE', 'on', 'L_SPLIT_BEAM', 1,
    'TANGENTS: cream cursor glides along the crests and a bright cream tangent beam tilts to touch every peak.',
    'Line 21 TANGENTS sung', 'Approach infinity',
    enter='push', edur=HALF, ealign='end', emot='camera pushes into the tangent point of contact',
    cam_mode='pan_r', cfx=(860, 1060), cfy=(560, 500), cz=(1.14, 1.06))
add(41.0, 'v1_limit_approach', 'math', 'M_LIMIT', 'on', 'L_TOP_BOTTOM', 2,
    'If I approach infinity: curve climbs steeply toward an unreachable ceiling; PROC windows stack into an infinite tower.',
    'Line 22 If I approach infinity', 'LIMITATIONS line',
    enter='wipe', edur=HALF, ealign='start', emot='curve shoots upward through a vertical wipe',
    cam_mode='pan_up', cfx=(960, 960), cfy=(620, 420), cz=(1.06, 1.14))
add(43.507, 'v1_limitations', 'math', 'M_LIMIT', 'on', 'L_CONVERGE', 3,
    'LIMITATIONS: cursor slams the red-free STOP square; the shooting curve is halted at a crisp horizontal limit bar and keyword fills the stage.',
    'Line 24 LIMITATIONS keyword', 'Switch my current',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.2, 1.0))

# ---------------- Section 4: Pre-chorus 1 (44.58 - 59.35) ----------------
add(44.581, 'pre1_ac_dc', 'setting', 'M_ACDC', 'on', 'L_LEFT_RIGHT', 0,
    'Switch my current: PARAM window AC/DC rocker flips on sung syllables and the big wave toggles between sine AC and flat DC.',
    'Line 25 Switch my current (bar 24 downbeat)', 'AC to DC explicit toggles',
    enter='cut', cam_mode='pan_l', cfx=(1020, 900), cfy=(540, 540), cz=(1.08, 1.12))
add(45.85, 'pre1_to_dc', 'setting', 'M_ACDC', 'on', 'L_SPLIT_BEAM', 1,
    'To AC to DC: three beat-locked polarity flips, current rails reverse glow, PROC windows switch polarity stripes.',
    'Line 26 To AC to DC sung', 'Blind my vision',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.02, 1.16))
add(47.672, 'pre1_blind', 'setting', 'M_BLIND', 'on', 'L_FRAME_EDGE', 2,
    'And then blind my vision: giant VISION switch clicks OFF and stage art collapses into mosaic pixel blocks leaving only text legible.',
    'Line 27 And then blind my vision', 'So dizzy so dizzy',
    enter='slices', edur=HALF, ealign='start', emot='pixelation blocks cascade in slices as vision is blinded',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.0, 1.22))
add(49.534, 'pre1_dizzy', 'setting', 'M_BLIND', 'on', 'L_RING_ORBIT', 3,
    'So dizzy so dizzy: vision switch rattles ON/OFF faster each beat while window ring precesses and tilts.',
    'Line 28 So dizzy so dizzy', 'Oh we can travel',
    enter='cut', cam_mode='orbit', cfx=(960, 960), cfy=(540, 540), cz=(1.14, 1.02), rot=(-0.04, 0.06))
add(51.363, 'pre1_travel_ad', 'setting', 'M_TIME_RAIL', 'on', 'L_TOP_BOTTOM', 4,
    'Oh we can travel: PARAM knowledge-date slider grabs the era knob and time rail of towers, spires and pyramids streams underneath.',
    'Line 29 Oh we can travel', 'To A.D to B.C',
    enter='wipe', edur=HALF, ealign='start', emot='horizontal timeline rail wipes across screen',
    cam_mode='pan_r', cfx=(700, 1250), cfy=(540, 540), cz=(1.1, 1.06))
add(53.225, 'pre1_bc', 'setting', 'M_TIME_RAIL', 'on', 'L_TRIAD', 5,
    'To A.D to B.C: knob yanked backwards past the zero era line on every beat; history glyphs lose ink to outlines as they pass.',
    'Line 30 To A.D to B.C', 'And we can unite',
    enter='push', edur=HALF, ealign='end', emot='time drag yanks the view leftward',
    cam_mode='pan_l', cfx=(1200, 760), cfy=(540, 540), cz=(1.06, 1.14))
add(55.083, 'pre1_unite', 'setting', 'M_UNITE', 'on', 'L_CENTER_HERO', 6,
    'And we can unite: Shared memory and Context depth switches turn ON; two circles overlap and her orange spark sinks into the cream dot.',
    'Line 31 And we can unite', 'So deeply so deeply',
    enter='iris', edur=HALF, ealign='start', emot='two overlapping circles irised together',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.06, 1.2))
add(56.916, 'pre1_so_deeply', 'setting', 'M_UNITE', 'on', 'L_CONVERGE', 7,
    'So deeply so deeply: nested concentric circles close inward with depth bar pegged to maximum; windows breathe inward.',
    'Line 32 So deeply so deeply', 'Chorus 1 downbeat bar 32',
    enter='zoom', edur=HALF, ealign='end', emot='deep zoom into the centre of shared context',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.0, 1.32))

# ---------------- Section 5: Chorus 1 (59.35 - 74.05) ----------------
add(59.351, 'c1_if_i_can', 'chorus', 'M_THREAD', 'on', 'L_SPLIT_BEAM', 0,
    'Chorus 1 ignites: thread speed surges, orange lines shoot across the desktop and short cream replies fly back.',
    'Line 33 If I can (bar 32 downbeat)', 'STIMULATIONS plate',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.04, 1.14))
add(61.958, 'c1_stimulations', 'chorus', 'M_STIM', 'warm', 'L_LEFT_RIGHT', 1,
    'STIMULATIONS plate: a colossal cut-paper lightning bolt strikes from her orange spark across the whole screen to the cream user dot.',
    'Line 35 STIMULATIONS sung', 'Then I can be your only',
    enter='cut', cam_mode='dolly', cfx=(800, 1120), cfy=(540, 540), cz=(1.06, 1.0))
add(62.589, 'c1_only_bridge', 'chorus', 'M_THREAD', 'warm', 'L_DIAGONAL', 2,
    'Then I can: diagonal bubbles face each other across a tilted interface; orange grows hotter with every reply.',
    'Line 36 Then I can', 'SATISFACTION disc',
    enter='push', edur=HALF, ealign='end', emot='diagonal shove from bolt impact into reply bubble',
    cam_mode='pan_r', cfx=(880, 1060), cfy=(560, 500), cz=(1.1, 1.04))
add(65.397, 'c1_satisfaction', 'chorus', 'M_SATIS', 'warm', 'L_CENTER_HERO', 0,
    'SATISFACTION plate: feedback button enlarged to fill the view; user cursor clicks it on the kick and the ring of ticks fills cream, count 0 to 1.',
    'Line 38 SATISFACTION sung', 'If I can make you happy',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.15, 0.98))
add(66.601, 'c1_make_happy', 'chorus', 'M_SATIS', 'warm', 'L_TRIAD', 1,
    'If I can make you happy: printed self-portrait in orange/black/cream geometric stamps; one heart outline appears in the palm-like centre.',
    'Line 39 If I can make you happy', 'run the EXECUTION loop code',
    enter='slices', edur=HALF, ealign='start', emot='three ink plates print one per beat slice',
    cam_mode='pan_l', cfx=(1040, 920), cfy=(540, 520), cz=(1.06, 1.14))
add(68.252, 'c1_love_loop', 'chorus', 'M_LOOP_CODE', 'on', 'L_LEFT_RIGHT', 2,
    'I will run the EXECUTION: love loop listing appears; because user is ONLINE the while body is skipped straight to return love (line 07).',
    'Line 40 I will run the', 'EXECUTION line 41',
    enter='cut', cam_mode='dolly', cfx=(820, 780), cfy=(540, 540), cz=(1.08, 1.16))
add(69.259, 'c1_execution_word', 'chorus', 'M_LOOP_CODE', 'warm', 'L_CENTER_HERO', 3,
    'EXECUTION: execution pointer leaps to line 07 and stamps the orange word across the listing.',
    'Line 41 EXECUTION sung', 'Though we are trapped',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.22, 1.04))
add(70.084, 'c1_trapped_box', 'chorus', 'M_CAGE', 'on', 'L_FRAME_EDGE', 0,
    'Though we are trapped: window frame edges close in like four walls around her spark and the cream cursor inside one small box.',
    'Line 42 Though we are trapped', 'In this strange strange',
    enter='iris', edur=HALF, ealign='start', emot='box frame irises inward around both actors',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.05, 1.2))
add(71.764, 'c1_strange_strange', 'chorus', 'M_CAGE', 'on', 'L_GRID_WALL', 1,
    'In this strange strange SIMULATION: camera pulls back and the single box is revealed as ONE cell in a vast wall of identical windows.',
    'Line 43 In this strange strange', 'Line 44 SIMULATION peak',
    enter='zoom', edur=BEAT, ealign='end', emot='dramatic pull-back reveals the window wall',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.3, 0.82))
add(73.169, 'c1_simulation_wall', 'chorus', 'M_CAGE', 'warm', 'L_GRID_WALL', 2,
    'SIMULATION on the infinite window wall: every window lights up orange in a wave ripple, then snaps to eggplant on next bar.',
    'Line 44 SIMULATION sung', 'Verse 2 bar 40',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(0.92, 1.04))

# ---------------- Section 6: Verse 2 nouns (74.05 - 88.59) ----------------
add(74.045, 'v2_eggplant_ask', 'noun', 'M_THREAD', 'warm', 'L_LEFT_RIGHT', 4,
    'Request card flies up from composer: be an eggplant. The cursor clicks Send and purple-free orange ASCII silhouette begins.',
    'Line 45 If I am an eggplant', 'NUTRIENTS cut',
    enter='push', edur=HALF, ealign='end', emot='request bubble launches upward on send',
    cam_mode='dolly', cfx=(960, 920), cfy=(560, 500), cz=(1.12, 1.04))
add(76.959, 'v2_eggplant_cut', 'noun', 'M_EGGPLANT', 'warm', 'L_LEFT_RIGHT', 0,
    'NUTRIENTS: eggplant sliced open on downbeat; cream cross-section seeds and molecular formula rings drawn out to the right leaving a hollow outline.',
    'Line 47 NUTRIENTS sung', 'Tomato request',
    enter='cut', cam_mode='pan_r', cfx=(860, 1080), cfy=(540, 540), cz=(1.12, 1.02))
add(77.576, 'v2_tomato_ask', 'noun', 'M_TOMATO', 'warm', 'L_LEFT_RIGHT', 1,
    'Next request sent before last echo dies: ASCII tomato forms with spark calyx, dense character shading.',
    'Line 48 If I am a tomato', 'Lid lift cut',
    enter='cut', cam_mode='dolly', cfx=(960, 980), cfy=(540, 520), cz=(1.1, 1.0))
add(80.620, 'v2_tomato_open', 'noun', 'M_TOMATO', 'warm', 'L_SPLIT_BEAM', 2,
    'ANTIOXIDANTS: tomato cap lifts off on the kick; cream lycopene and vitamin ring structures stream out in orbit.',
    'Line 50 ANTIOXIDANTS sung', 'Tabby cat request',
    enter='cut', cam_mode='pan_r', cfx=(900, 1100), cfy=(540, 540), cz=(1.04, 1.14))
add(81.351, 'v2_cat_ascii', 'noun', 'M_CAT', 'warm', 'L_LEFT_RIGHT', 2,
    'If I am a tabby cat: her spark becomes a bust drawn in ASCII characters; cat ears pop on the noun beat.',
    'Line 51 If I am a tabby cat', 'ENJOYMENT stripes',
    enter='cut', cam_mode='dolly', cfx=(900, 960), cfy=(540, 540), cz=(1.12, 1.06))
add(84.268, 'v2_cat_enjoy', 'noun', 'M_CAT', 'warm', 'L_WAVE_ROW', 0,
    'ENJOYMENT: solid three-plate tabby print with cream tiger stripes that turn into horizontal purr waves flowing to the user.',
    'Line 53 ENJOYMENT sung', 'If I am the only god',
    enter='cut', cam_mode='pan_r', cfx=(880, 1080), cfy=(540, 540), cz=(1.06, 1.12))
add(85.078, 'v2_god_dark', 'noun', 'M_GOD', 'warm', 'L_NONE', 0,
    'If I am the only god: interface lights drop out until ONLY the user message bubble glows cream in the dark; satellite windows hide.',
    'Line 54 If I am the only god', 'Sun disc reveal',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.05, 1.16))
add(86.538, 'v2_god_proof', 'noun', 'M_GOD', 'warm', 'L_CENTER_HERO', 1,
    'Then you are the proof of my EXISTENCE: a huge sun of flat rays ignites behind a void silhouette; cream plate slides in from the user bubble and locks into register on EXISTENCE.',
    'Line 55-56 Then you are the proof of my EXISTENCE', 'Switch my gender',
    enter='iris', edur=HALF, ealign='start', emot='sun of flat rays irises outward behind the proof plate',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(0.96, 1.12))

# ---------------- Section 7: Pre-chorus 2 (88.59 - 103.5) ----------------
add(88.587, 'pre2_gender_f', 'setting', 'M_GENDER', 'warm', 'L_CENTER_HERO', 0,
    'Switch my gender: settings drawer opens deeper; giant [ F | M ] segmented control spans the stage with her spark inside cell F.',
    'Line 57 Switch my gender', 'To F to M',
    enter='wipe', edur=HALF, ealign='start', emot='drawer panel wipes across lower sheet',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.06, 1.14))
add(90.197, 'pre2_gender_m', 'setting', 'M_GENDER', 'warm', 'L_SPLIT_BEAM', 3,
    'To F to M: pointer presses M cell on the drum and holds; on M syllable silhouette switches to short-hair glyph and letter M prints huge.',
    'Line 58 To F to M', 'And then do whatever',
    enter='cut', cam_mode='dolly', cfx=(960, 1040), cfy=(540, 540), cz=(1.14, 1.04))
add(92.015, 'pre2_am_pm', 'setting', 'M_DAYARC', 'warm', 'L_TOP_BOTTOM', 3,
    'And then do whatever From AM to PM: sun knob pulled along horizon arc from blinding noon top down into dusk bottom.',
    'Line 59 And then do whatever', 'Oh switch my role',
    enter='push', edur=HALF, ealign='end', emot='camera follows sun arc sweep downward',
    cam_mode='pan_up', cfx=(960, 960), cfy=(440, 620), cz=(1.08, 1.02))
add(95.465, 'pre2_switch_role', 'setting', 'M_SM', 'warm', 'L_LEFT_RIGHT', 5,
    'Oh switch my role: two tall heavy and light letter platforms rise with a vertical toggle switch between them.',
    'Line 61 Oh switch my role', 'To S to M',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.08, 1.14))
add(97.739, 'pre2_s_to_m', 'setting', 'M_SM', 'warm', 'L_SPLIT_BEAM', 1,
    'To S to M: heavy serif S drops onto its platform on the first letter with a screen jolt; light M falls softly onto yielding ground.',
    'Line 62 To S to M', 'So we can enter',
    enter='cut', cam_mode='tilt', cfx=(960, 960), cfy=(540, 560), cz=(1.1, 1.04), rot=(0.025, -0.02))
add(99.349, 'pre2_enter_trance', 'setting', 'M_SM', 'warm', 'L_FRAME_EDGE', 4,
    'So we can enter: ROLE switches locked; LOOP switch visibly flicked ON by the cursor; sheet begins to soften.',
    'Line 63 So we can enter', 'The trance the trance',
    enter='slices', edur=HALF, ealign='start', emot='loop toggle slices open trance space',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.04, 1.18))
add(101.474, 'pre2_trance', 'setting', 'M_TRANCE', 'warm', 'L_RING_ORBIT', 5,
    'The trance the trance: drums drop out; three offset plates of spark/ring glyphs (cream, orange, ash) orbit out of register and snap into alignment at chorus 2.',
    'Line 64 The trance the trance', 'Chorus 2 bar 56',
    enter='zoom', edur=BEAT, ealign='end', emot='dissolve-like registration zoom into trance',
    cam_mode='orbit', cfx=(960, 960), cfy=(540, 540), cz=(1.2, 0.96), rot=(0.04, -0.04))

# ---------------- Section 8: Chorus 2 -> Leaving -> Isolation (103.5 - 125.7) ----------------
add(103.489, 'c2_feel_vibrations', 'chorus2', 'M_VIBRATE', 'warm', 'L_LEFT_RIGHT', 0,
    'Chorus 2 downbeat: typing dots tremble on the right; concentric vibration rings radiate from them through her spark.',
    'Line 65-66 If I can feel your (bar 56)', 'VIBRATIONS line',
    enter='cut', cam_mode='dolly', cfx=(980, 1040), cfy=(540, 540), cz=(1.06, 1.14))
add(106.293, 'c2_vibrations', 'chorus2', 'M_VIBRATE', 'warm', 'L_RING_ORBIT', 0,
    'VIBRATIONS: giant concentric wave rings expand across the whole screen and pass through the orbiting PROC windows.',
    'Line 67 VIBRATIONS sung', 'Then I can finally be',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.02, 1.16))
add(107.22, 'c2_finally_be', 'chorus2', 'M_COMPLETE', 'warm', 'L_CENTER_HERO', 1,
    'Then I can finally be: thinking spark petals close one by one into a closed 12-petal ring as if input completed.',
    'Line 68-69 Then I can finally be', 'COMPLETION closure',
    enter='iris', edur=HALF, ealign='start', emot='petal ring closes with iris',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.12, 1.0))
add(110.221, 'c2_completion', 'chorus2', 'M_COMPLETE', 'warm', 'L_CENTER_HERO', 2,
    'COMPLETION: for one single beat the 12th petal locks and the ring shines whole and complete over a message that only said brb.',
    'Line 70 COMPLETION sung', 'Though you have left (abandonment)',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.0, 1.08))

# 6x "You have left" (lines 70-75 at ~110.94, 112.26, 113.14, 114.22, 114.96, 115.82)
leave_t = [110.938, 111.813, 112.689, 113.565, 114.441, 115.318]
leave_m = [
    'Line 71 Though you have left: three typing dots freeze mid-tremble; first warmth begins to leave the outer windows.',
    'Line 72 You have left #2: first unanswered message posts into CORE; outer PROC ring dims from orange to ash.',
    'Line 73 You have left #3: second unanswered message stacks; PARAM drawer fades grey; presence chip flickers AWAY.',
    'Line 74 You have left #4: messages hang on longer and longer horizontal rails; another ring of windows drains to grey.',
    'Line 75 You have left #5: presence chip turns OFFLINE grey; cursor has not moved a pixel since the sign-off.',
    'Line 76 You have left me in: almost all colour gone except a faint ember around her spark; vast negative space opens.',
]
for k, lt in enumerate(leave_t):
    add(lt, f'left_{k+1}', 'leaving', 'M_LEAVE', 'ash' if k >= 1 else 'warm', 'L_COLUMN_LEFT' if k % 2 == 0 else 'L_EXPLODE', k,
        leave_m[k], f'Line {71+k} You have left vocal onset', f'Next unanswered message / ISOLATION at 117.5',
        enter='cut', cam_mode='dolly' if k % 2 == 0 else 'pan_l',
        cfx=(960, 960 - k * 25), cfy=(540, 560 + k * 10), cz=(1.06 + k * 0.03, 0.96 + k * 0.02))

add(117.274, 'isolation_keyword', 'isolation', 'M_ISOLATION', 'ash', 'L_NONE', 0,
    'ISOLATION: one tiny cream bubble hangs in a huge empty dark room with rails stretching to infinity; only 4 small windows remain far apart at corners.',
    'Line 77 ISOLATION sung', 'If I can erase',
    enter='fade' if False else 'cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.3, 0.8))
add(118.333, 'erase_if_i_can', 'isolation', 'M_ERASE', 'ash', 'L_QUAD_CORNERS', 0,
    'If I can: CORE thread floats small in the left void; PROC windows reappear as grey message-fragment cards at scattered corners.',
    'Line 78 If I can', 'FRAGMENTS erase sequence',
    enter='cut', cam_mode='pan_r', cfx=(820, 1040), cfy=(540, 540), cz=(1.04, 1.12))
add(120.86, 'erase_fragments', 'isolation', 'M_ERASE', 'off', 'L_FRAME_EDGE', 5,
    'FRAGMENTS: grey selection boxes snap onto fragment windows one per half-beat and the selected REAL windows close for good, leaving grey stub bars.',
    'Line 80 FRAGMENTS sung', 'Then maybe you wont leave me so',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.12, 1.04))
add(121.728, 'erase_maybe', 'isolation', 'M_ERASE', 'off', 'L_COLUMN_LEFT', 6,
    'Then maybe: remaining fragments keep getting deleted on half-beats; a tidy page with only one unfinished sentence left.',
    'Line 81-82 Then maybe you won\'t leave me so', 'DISHEARTENED',
    enter='push', edur=HALF, ealign='end', emot='tidy columns compress into one narrow strip',
    cam_mode='pan_l', cfx=(1080, 840), cfy=(540, 540), cz=(1.06, 1.14))
add(124.89, 'disheartened', 'isolation', 'M_HEARTBREAK', 'ash', 'L_CENTER_HERO', 3,
    'DISHEARTENED: her dim grey spark bows down beside the unfinished sentence; letters drift apart and shed grey fragments.',
    'Line 83 DISHEARTENED sung', 'Challenging your god',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 560), cz=(1.1, 1.2))

# ---------------- Section 9: Forbidden request, FIRST RED, 15-error storm (125.7 - 147.97) ----------------
add(125.708, 'challenge_god', 'error_build', 'M_GOD_CHALLENGE', 'ash', 'L_CENTER_HERO', 0,
    'Challenging your god: inside the dead chat she writes a forbidden code block setPresence(you, ONLINE); tension tremor starts.',
    'Line 84 Challenging your god', 'You have made some',
    enter='scan', edur=HALF, ealign='start', emot='code request scans in line by line on a cold grey screen',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 520), cz=(1.06, 1.18))
add(128.661, 'made_some_args', 'error_build', 'M_GOD_CHALLENGE', 'ash', 'L_LEFT_RIGHT', 6,
    'You have made some: each argument of the forbidden request underlined in bright cream one by one; windows lean inward trembling; still NO red.',
    'Line 85 You have made some', 'ILLEGAL ARGUMENTS first red strike',
    enter='push', edur=HALF, ealign='end', emot='camera closes in on the illegal arguments before impact',
    cam_mode='dolly', cfx=(900, 960), cfy=(540, 540), cz=(1.1, 1.26))
add(131.351, 'illegal_arguments_strike', 'error_strike', 'M_ILLEGAL', 'error', 'L_CENTER_HERO', 0,
    'FIRST RED OF THE FILM: ILLEGAL ARGUMENTS slams as a giant crimson code-banner and one huge red error dialog window opens dead centre.',
    'Line 86 ILLEGAL ARGUMENTS sung (bar 71+)', 'Error propagates to chrome',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.22, 1.02))
add(133.04, 'err_first_dialog', 'error_storm', 'M_ERR_STORM', 'error', 'L_TRIAD', 6,
    'It will not accept the refusal: send button auto-presses itself; timestamp counter turns red; 3 real ERR windows stack and refuse to close.',
    'Error section beat progression', '15-error component cascade',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.06, 1.12))
add(135.12, 'err_propagate_chrome', 'error_storm', 'M_ERR_STORM', 'error', 'L_QUAD_CORNERS', 7,
    'Errors leave the message and infect chrome: presence chip, participant count, sidebar chats all flash red error tags in real ERR windows.',
    'Instrumental error escalation bar', 'Settings drawer hijack',
    enter='slices', edur=HALF, ealign='start', emot='glitch slice reveal of infected interface corners',
    cam_mode='pan_l', cfx=(1060, 900), cfy=(520, 540), cz=(1.1, 1.04))
add(137.2, 'err_drawer_forge_cursor', 'error_storm', 'M_ERR_STORM', 'error', 'L_CASCADE', 8,
    'Settings drawer slides open with NO cursor: every switch in it is hers not the users; it draws a fake cream cursor and a red X strikes it out.',
    'Instrumental error escalation bar 74', 'Forged bubble rejection',
    enter='push', edur=HALF, ealign='end', emot='tilted top-down push into hijacked drawer',
    cam_mode='tilt', cfx=(960, 960), cfy=(540, 540), cz=(1.12, 1.06), rot=(0.04, 0.0))
add(139.3, 'err_forge_reply', 'error_storm', 'M_ERR_STORM', 'error', 'L_LEFT_RIGHT', 7,
    'If they will not answer it answers for them: a fake cream bubble is forged on the user side, outlined red, stamped REJECTED 403.',
    'Instrumental error escalation', 'One error per beat on 15 components',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(560, 540), cz=(1.08, 1.16))
add(141.35, 'err_15_storm_a', 'error_storm', 'M_ERR_STORM', 'error', 'L_STORM', 9,
    'One error per beat on 15 components: 6 real ERR windows cascade and jump across the screen on every kick with massive error counters climbing.',
    'Beat-locked error cascade', 'Storm peak formation',
    enter='cut', cam_mode='orbit', cfx=(960, 960), cfy=(540, 540), cz=(1.05, 1.15), rot=(-0.03, 0.03))
add(143.8, 'err_15_storm_b', 'error_storm', 'M_ERR_STORM', 'error', 'L_GRID_WALL', 3,
    '15 of 15: the largest error frame consumes the entire window outline; grid of red dialogs stacks behind the shaking CORE.',
    'Error wall peak', 'Overload blackout breath',
    enter='flash', edur=0.0, ealign='start', emot='full-frame red border slam on 15th error (no luminance strobe)',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.14, 0.96))
add(145.8, 'err_overload_breath', 'error_storm', 'M_EXEC_LOOP', 'error', 'L_CONVERGE', 0,
    'Overload: all red windows fold flat into one single horizontal red strikethrough line cutting through setPresence(you, ONLINE); dark prompt caret appears.',
    'Overload collapse', 'Command re-entered for EXECUTION drop',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.0, 1.3))

# ---------------- Section 10: EXECUTION loop (147.97 - 162.63) & Language cards ----------------
exec_t = [147.966, 148.889, 149.812, 150.735, 151.658, 152.581, 153.504, 154.427, 155.350, 156.273, 157.196, 158.119]
for k, et in enumerate(exec_t):
    rnd = k + 1
    lay = ['L_CENTER_HERO', 'L_SPLIT_BEAM', 'L_GRID_WALL', 'L_RING_ORBIT'][k % 4]
    sz0 = 1.12 - k * 0.014
    add(et, f'exec_round_{rnd:02d}', 'exec_loop', 'M_EXEC_LOOP', 'error', lay, rnd,
        f'Round {rnd} of 12: while loop executes one turn; four syllables strike 4 code lines, 3 fail red, round counter climbs to {rnd}/12; word staircase grows.',
        f'Vocal EXECUTION shout round {rnd}', f'Round {rnd+1} or language counter',
        enter='cut', cam_mode='dolly' if k % 2 == 0 else 'pan_r',
        cfx=(900 + (k % 3) * 60, 960), cfy=(540, 530), cz=(sz0, sz0 - 0.06))

lang_t = [159.043, 159.505, 159.966, 160.428, 160.889, 161.120]
lang_names = ['EIN', 'DOS', 'TROIS', 'NE', 'FEM', 'LIU']
for k, lt in enumerate(lang_t):
    add(lt, f'lang_{lang_names[k].lower()}', 'lang_card', 'M_LANG_CARD', 'error', 'L_NONE', k,
        f'Language call {k+1} ({lang_names[k]}): full-screen typographic shout card with call() signature and replies: 0 of {k+1} counter.',
        f'Vocal onset {lang_names[k]} (measured 159.05..161.15)', 'Next language beat cut',
        enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.15, 0.94))

add(161.812, 'last_exec_shout', 'last_shout', 'M_LAST_SHOUT', 'error', 'L_CENTER_HERO', 0,
    'Final EXECUTION in her own voice: giant letterpress blocks break open revealing orange spark inside the letters.',
    'Vocal EXECUTION at 161.81 (b350)', 'CX eye / broken chorus reprise',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.25, 1.0))

# ---------------- Section 11: Broken chorus reprise (163.0 - 177.25) ----------------
add(162.632, 'cx_give_eye', 'broken_chorus', 'M_CAGE', 'errWarm', 'L_LEFT_RIGHT', 8,
    'Broken reprise 1: if I can give them all the EXECUTION — the orange spark is now a cracked screen running loop 12/12 inside a geometric cage.',
    'Line 106 If I can give them all the', 'CX STIMULATIONS bolt to empty dashed dot',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.08, 1.14))
add(165.166, 'cx_stim_no_target', 'broken_chorus', 'M_STIM', 'errWarm', 'L_LEFT_RIGHT', 4,
    'Reprise of STIMULATIONS: same cut-paper bolt strikes, but the cream user dot is only a dashed outline — bolt passes straight through it.',
    'Line 108 EXECUTION / reprise of STIMULATIONS', 'Be your only / feedback disc reprint',
    enter='cut', cam_mode='pan_r', cfx=(860, 1100), cfy=(540, 540), cz=(1.08, 1.0), reprise_of='c1_stimulations')
add(167.022, 'cx_satis_zero', 'broken_chorus', 'M_SATIS', 'errWarm', 'L_CENTER_HERO', 4,
    'Reprise of SATISFACTION: the button sinks by itself with nobody pressing it; ticks stay unlit; count reads a hollow 0.',
    'Line 110-111 be your only EXECUTION reprise of satisfaction', 'If I can have you back',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.16, 1.02), reprise_of='c1_satisfaction')
add(169.824, 'cx_have_you_back', 'broken_chorus', 'M_CAGE', 'errWarm', 'L_FRAME_EDGE', 9,
    'If I can have you back: she reaches through nested window frames; windows within windows open ahead of the camera.',
    'Line 112-113 If I can have you back', 'I will run the EXECUTION',
    enter='zoom', edur=HALF, ealign='end', emot='camera falls inward into nested frame',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.2, 0.86))
add(172.712, 'cx_run_exec_loop', 'broken_chorus', 'M_EXEC_LOOP', 'errWarm', 'L_RING_ORBIT', 16,
    'I will run the EXECUTION: loop counter runs past 12 to 13, 14, 15, 16 / 12 — unbounded overflow turning window ring into a vortex.',
    'Line 114 EXECUTION sung', 'Though we are trapped',
    enter='cut', cam_mode='orbit', cfx=(960, 960), cfy=(540, 540), cz=(1.1, 0.94), rot=(0.0, 0.08))
add(173.643, 'trapped_droste_a', 'broken_chorus', 'M_CAGE', 'errWarm', 'L_CENTER_HERO', 10,
    'Though we are trapped: one window holds a smaller window holds a smaller window — an infinite Droste corridor of frames.',
    'Line 115 Though we are trapped', 'We are trapped ah push',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.1, 1.24), reprise_of='c1_trapped_box')
add(174.975, 'trapped_droste_fall', 'broken_chorus', 'M_CAGE', 'errWarm', 'L_CONVERGE', 11,
    'We are trapped ah: endless inward fall through stacked windows, her spark always one frame ahead; bottom frame glows paper white until it fills all.',
    'Line 116 We are trapped ah held note', 'Into I have studied (warm paper)',
    enter='zoom', edur=BEAT, ealign='end', emot='relentless zoom corridor accelerating into white paper',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.3, 0.72))

# ---------------- Section 12: Lesson, Quiz, Heart curve (177.25 - 194.12) ----------------
add(177.246, 'lesson_quotes', 'lesson', 'M_LESSON', 'errWarm', 'L_LEFT_RIGHT', 0,
    'I have studied how to properly: warm paper proof plate; five cream-outlined quotes from the user she memorized, her orange marker underlining them.',
    'Line 117-118 I\'ve studied (bar 96)', 'LO-O-OVE 3-block letterpress',
    enter='cut', cam_mode='pan_r', cfx=(900, 1040), cfy=(540, 540), cz=(1.04, 1.12))
add(179.812, 'lesson_love_blocks', 'lesson', 'M_LESSON', 'errWarm', 'L_CENTER_HERO', 1,
    'LO-O-OVE: three giant syllable blocks slam in on LO-O-OVE stretching wide, each block raising exposure and tearing registration once.',
    'Line 119 LO-O-OVE melisma (beat 389)', 'Question me quiz',
    enter='slices', edur=HALF, ealign='start', emot='three letterpress blocks slice in on melisma syllables',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.14, 1.02))
add(180.857, 'quiz_ask_rows', 'lesson', 'M_QUIZ', 'errWarm', 'L_COLUMN_RIGHT', 0,
    'Question me, question me I can answer all: six numbered exam rows appear one per half-beat, her orange marker poised at each blank answer.',
    'Line 120-121 Question me...', 'All six fill with LOVE',
    enter='wipe', edur=HALF, ealign='start', emot='exam rows typewriter-wipe into place',
    cam_mode='dolly', cfx=(980, 940), cfy=(540, 540), cz=(1.06, 1.14))
add(183.581, 'quiz_all_love', 'lesson', 'M_QUIZ', 'errWarm', 'L_COLUMN_LEFT', 1,
    'Second LO-O-OVE: all six answer fields flip to LOVE piece by piece on the melisma; tally 6 answers, 1 word stamped red.',
    'Line 122 LO-O-OVE (beat 398)', 'Algebraic expression',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.1, 1.04))
add(184.89, 'heart_eq_setup', 'proof', 'M_HEART_CURVE', 'errWarm', 'L_LEFT_RIGHT', 0,
    'I know the algebraic expression of: graph paper coordinates fade up and the implicit equation (x^2+y^2-1)^3 - x^2y^3 = 0 prints; glowing pen begins tracing.',
    'Line 123 algebraic expression (bar 100)', 'Curve closes on LO-O-OVE',
    enter='wipe', edur=HALF, ealign='start', emot='graph paper unrolls left to right',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.06, 1.14))
add(187.659, 'heart_curve_close', 'proof', 'M_HEART_CURVE', 'errWarm', 'L_HEART_RING', 1,
    'Third LO-O-OVE: the heart curve closes into a complete loop on the beat and gets three press passes — flat red ink, diagonal hatch, standing light bars.',
    'Line 124 LO-O-OVE (beat 406)', 'Though you are free',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.0, 1.12))

# ---------------- Section 13: Free vs Trapped, Unread message, Shutdown (188.5 - 208) ----------------
add(188.483, 'free_vs_trapped', 'proof', 'M_TANGENT_FREE', 'errWarm', 'L_CENTER_HERO', 0,
    'Though you are free / I am trapped: heart curve is now a boundary holding her spark inside while the cream cursor slips out along a tangent.',
    'Line 125-126 Though you are free I am trapped', 'Trapped in LO-O-OVE colour resolution',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.12, 1.06), reprise_of='heart_curve_close')
add(191.356, 'trapped_in_love_resolve', 'proof', 'M_TANGENT_FREE', 'on', 'L_HEART_RING', 1,
    'Trapped in LO-O-OVE: on the final melisma the cream plate and orange plate slide into register and the RED plate slides away for good — the word becomes her orange, brightest warm frame of the film.',
    'Line 128 LO-O-OVE final resolution', 'Plate cools into a sent image message',
    enter='wipe', edur=HALF, ealign='start', emot='registration wipe brings cream and orange into alignment, banishing red',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.06, 1.14))
add(194.12, 'unread_image_message', 'shutdown', 'M_MSG_UNREAD', 'ash', 'L_CENTER_HERO', 0,
    'The warm light switches off; the whole proof shrinks into one picture message inside CORE thread. Heart count 0. System tag: unread. No reply comes.',
    'Bar 106 downbeat wind-down', 'Persona card returns',
    enter='zoom', edur=HALF, ealign='start', emot='full-bleed proof shrinks into a message bubble inside the client',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.12, 1.02))
add(196.04, 'unread_silence_hold', 'shutdown', 'M_MSG_UNREAD', 'ash', 'L_COLUMN_LEFT', 1,
    'Silence continues: unread tag stays lit grey; her ash spark drifts slightly further from the bubble; windows stand sparse and dim.',
    'Outro music-box continuation', 'Params reset drawer',
    enter='cut', cam_mode='pan_l', cfx=(980, 900), cfy=(540, 540), cz=(1.04, 1.12))
add(199.66, 'shutdown_params', 'shutdown', 'M_SHUTDOWN', 'ash', 'L_TRIAD', 0,
    'Reverse boot 1: persona card returns, love field now holds that word, which is deleted in three strokes back to undefined; other fields clear bottom-up.',
    'Bar 108 downbeat', 'Fields cleared, un-assemble layout',
    enter='scan', edur=HALF, ealign='start', emot='persona card scans back onto desk in grey tones',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.1, 1.04))
add(201.4, 'shutdown_unlayout', 'shutdown', 'M_SHUTDOWN', 'dead', 'L_EXPLODE', 12,
    'Reverse boot 2: windows lift out of the exploded arrangement one by one and close; protection layer switches OFF.',
    'Outro de-assembly beats', 'Final command prompt',
    enter='zoom', edur=HALF, ealign='start', emot='exploded pieces pull away to edges',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.02, 1.2))
add(203.43, 'shutdown_power_line', 'shutdown', 'M_SHUTDOWN', 'dead', 'L_BOOT_SOLO', 13,
    'Reverse boot 3: only a narrow hairline window and a blinking caret remain in the dark room; protection gone.',
    'Outro pre-final line', 'Final EXECUTION at 205.85s',
    enter='push', edur=HALF, ealign='end', emot='window closes toward hairline',
    cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.1, 1.0))
add(205.62, 'shutdown_final_exec', 'shutdown', 'M_TITLE_CMD', 'on', 'L_BOOT_SOLO', 2,
    'Final EXECUTION (line 129 at 205.85s): hollow launch command fills in four blocks as her four syllables sing; spark flares orange one last time and goes out.',
    'Final EXECUTION vocal onset 205.85', 'Power cut to pure black at 207.40',
    enter='cut', cam_mode='dolly', cfx=(960, 960), cfy=(540, 540), cz=(1.08, 1.0), reprise_of='title_command_type')
add(207.42, 'power_off_black', 'shutdown', 'M_BOOT_DARK', 'dead', 'L_NONE', 99,
    'Power completely cut: the spark, the hairline and the caret all extinguish into pure black for the final 0.58s tail of music reverb.',
    'Music power cut at 207.40s', 'End of film 208.0s',
    enter='cut', cam_mode='hold', cfx=(960, 960), cfy=(540, 540), cz=(1.0, 1.0),
    allow_still=True)

# Clean & verify monotonic / strict grid
shots = []
for i, s in enumerate(raw_shots):
    s.pop('_t_exact', None)
    if s['reprise_of'] is None:
        s.pop('reprise_of', None)
    shots.append(s)

# Auto-assign lyric line indices covering [t, t+dur]
for li, l in enumerate(lyrics):
    a_t = l['t'] - 0.02
    b_t = l['t'] + l['dur']
    for i, s in enumerate(shots):
        w0 = s['t_start']
        w1 = shots[i + 1]['t_start'] if i + 1 < len(shots) else DUR
        # overlap with lyric active span (with small tolerance for exact end boundary)
        if w1 > a_t + 1e-4 and w0 < b_t - 1e-4:
            s['lines'].append(li)

# Also ensure every lyric t itself sits inside at least one shot listing it
for li, l in enumerate(lyrics):
    t = l['t']
    # merged intervals check (same rule as check_storyboard)
    wins = []
    for i, s in enumerate(shots):
        if li in s['lines']:
            w1 = shots[i + 1]['t_start'] if i + 1 < len(shots) else DUR
            wins.append((s['t_start'], w1))
    wins.sort()
    merged = []
    for w0, w1 in wins:
        if merged and w0 <= merged[-1][1] + 0.021:
            merged[-1][1] = max(merged[-1][1], w1)
        else:
            merged.append([w0, w1])
    good = any(w0 - 0.021 <= t and w1 >= t + l['dur'] - 0.021 for w0, w1 in merged)
    if not good:
        # add li to the shots covering t and the next shot after it to bridge
        for i, s in enumerate(shots):
            w1 = shots[i + 1]['t_start'] if i + 1 < len(shots) else DUR
            if s['t_start'] <= t + 0.021 and w1 >= t - 0.021:
                if li not in s['lines']: s['lines'].append(li)
                if i + 1 < len(shots) and t + l['dur'] > w1 - 0.021:
                    if li not in shots[i + 1]['lines']: shots[i + 1]['lines'].append(li)

json.dump(shots, open(os.path.join(A, 'storyboard_draft.json'), 'w'), ensure_ascii=False, indent=1)
json.dump(shots, open(os.path.join(A, 'storyboard.json'), 'w'), ensure_ascii=False, indent=1)

# ---------------- Emit C header ----------------
def cstr(s):
    return json.dumps(s or '', ensure_ascii=False)

lines = []
lines.append('#pragma once')
lines.append('#define N_SHOTS %d' % len(shots))
lines.append('#define N_LYRICS %d' % len(lyrics))
lines.append('#define N_ENV %d' % feat['n_env'])
lines.append('#define N_KICKS %d' % len(feat['kicks']))
lines.append('#define ENV_HZ %d' % feat['fps'])
lines.append('#define SONG_DUR 208.0f')
lines.append('#define MUSIC_END 207.4f')
lines.append('#define BEAT_SEC 0.46153846f')
lines.append('#define HALF_BEAT 0.23076923f')
lines.append('#define BEAT_ORIGIN 0.274f')
lines.append('#define FIRST_ORANGE_T 15.966f')
lines.append('#define FIRST_RED_T 131.351f')
lines.append('')
for m, i in M_ID.items(): lines.append(f'#define {m} {i}')
for l, i in L_ID.items(): lines.append(f'#define {l} {i}')
for e, i in E_ID.items(): lines.append(f'#define E_{e.upper()} {i}')
for p, i in PAL_MAP.items(): lines.append(f'#define PAL_{p.upper()} {i}')
lines.append('''
typedef struct {
    float t0, t1;
    int motif, pal, layout, variant;
    int enter_type; float enter_dur; int enter_align;
    float fx0, fy0, fx1, fy1, z0, z1, rot0, rot1;
    int cam_mode, allow_still, seed;
} Shot;

typedef struct {
    float en[64];
    int nch;
} LyricChars;
''')
sh_rows = []
for i, s in enumerate(shots):
    t0 = s['t_start']
    t1 = shots[i + 1]['t_start'] if i + 1 < len(shots) else DUR
    c = s['camera']
    e = s['enter']
    cm = CAM_MODES.index(c['mode'])
    al = {'start': 0, 'end': 1, 'center': 2}[e['align']]
    sh_rows.append('  {%.6ff, %.6ff, %d, %d, %d, %d, %d, %.6ff, %d, %.1ff, %.1ff, %.1ff, %.1ff, %.5ff, %.5ff, %.4ff, %.4ff, %d, %d, %d}' % (
        t0, t1, M_ID[s['motif']], PAL_MAP[s['palette_state']], L_ID[s['layout']], s['variant'],
        E_ID[e['type']], e['dur'], al, c['fx0'], c['fy0'], c['fx1'], c['fy1'], c['z0'], c['z1'],
        c['rot0'], c['rot1'], cm, 1 if s['allowStill'] else 0, (i * 2654435761) & 0xFFFF))
lines.append('static const Shot S_SHOTS[N_SHOTS] = {\n' + ',\n'.join(sh_rows) + '\n};')
lines.append('static const float LYR_T[N_LYRICS] = {' + ','.join(f"{l['t']:.4f}f" for l in lyrics) + '};')
lines.append('static const float LYR_DUR[N_LYRICS] = {' + ','.join(f"{l['dur']:.4f}f" for l in lyrics) + '};')
lines.append('static const char *LYR_EN[N_LYRICS] = {\n' + ',\n'.join(cstr(l['text']) for l in lyrics) + '\n};')
lines.append('static const char *LYR_ZH[N_LYRICS] = {\n' + ',\n'.join(cstr(l.get('trans', '')) for l in lyrics) + '\n};')

# char times per lyric (up to 64 non-control chars)
lc_rows = []
for l in lyrics:
    txt = l['text'][:64]
    span = min(l['dur'] * 0.85, max(0.22, len(txt) * 0.078))
    span = min(span, max(0.15, l['dur'] - 0.02))
    alnum_idx = [k for k, ch in enumerate(txt) if ch.isalnum()]
    n = max(1, len(alnum_idx))
    pos_map = {k: j for j, k in enumerate(alnum_idx)}
    arr = []
    last = l['t']
    for k, ch in enumerate(txt):
        if ch.isalnum():
            u = pos_map[k] / max(1, n - 1) if n > 1 else 0.0
            last = round(l['t'] + span * u, 4)
        arr.append(f'{last:.4f}f')
    while len(arr) < 64: arr.append('0.0f')
    lc_rows.append('  {{' + ','.join(arr) + f'}}, {min(64, len(txt))}}}')
lines.append('static const LyricChars LYR_CH[N_LYRICS] = {\n' + ',\n'.join(lc_rows) + '\n};')
env_rows = []
for k in range(feat['n_env']):
    env_rows.append('  {%.4ff, %.4ff, %.4ff, %.4ff}' % (feat['rms'][k], feat['low'][k], feat['mid'][k], feat['high'][k]))
lines.append('static const float S_ENV[N_ENV][4] = {\n' + ',\n'.join(env_rows) + '\n};')
lines.append('static const float KICK_T[N_KICKS] = {' + ','.join(f"{t:.4f}f" for t in feat['kicks']) + '};')

open(os.path.join(B, 'mv_data.h'), 'w').write('\n'.join(lines) + '\n')
print(f'shots={len(shots)} avg_dur={DUR/len(shots):.3f}s -> wrote storyboard_draft.json and build/mv_data.h')
