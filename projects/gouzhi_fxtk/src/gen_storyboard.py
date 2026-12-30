#!/usr/bin/env python3
"""Generate storyboard_draft.json + build/gz_data.h for 《勾指起誓》 6-window fxtk MV."""
import json, os

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
A = os.path.join(ROOT, 'assets')
B = os.path.join(ROOT, 'build')
os.makedirs(B, exist_ok=True)

lyrics = json.load(open(os.path.join(A, 'lyrics_indexed.json'), encoding='utf-8'))
feat = json.load(open(os.path.join(A, 'audio_features.json'), encoding='utf-8'))

BEAT = 0.5293333
HALF = BEAT / 2.0
ORIG = 0.3565
DUR = 181.2

PAL_MAP = {'night': 0, 'paper': 1, 'warm': 2, 'gold': 3, 'pure': 4, 'seal': 5}
MOTIFS = [
    'G_ENV_OPEN', 'G_TRIPTYCH', 'G_MOON', 'G_MIRACLE', 'G_GIFT', 'G_DROP',
    'G_APPROACH', 'G_WARMTH', 'G_STRONG', 'G_SOFT', 'G_COVENANT', 'G_ROAD',
    'G_PAPER_FLOWER', 'G_MOUNTAIN', 'G_SPLIT_LINE', 'G_REINCARN', 'G_CRYSTAL',
    'G_SPARKLE', 'G_PLAIN', 'G_RIPPLE', 'G_SOUVENIR', 'G_FESTIVAL', 'G_CORRIDOR',
]
M_ID = {m: i for i, m in enumerate(MOTIFS)}
ENTER_TYPES = ['cut', 'wipe', 'push', 'zoom', 'scan', 'slices']
E_ID = {e: i for i, e in enumerate(ENTER_TYPES)}
CAM_MODES = ['hold', 'dolly', 'pan_l', 'pan_r', 'pan_up']

raw = []
def snap(t):
    k = round((t - ORIG) / HALF)
    return round(ORIG + k * HALF, 6)

def add(t, sid, scene, motif, pal, sp, v, moment, trigger, end_event, enter='cut', edur=0.0, align='start', emot='beat cut', cam='dolly', cz=(1.0, 1.06), cfx=(960, 960), cfy=(480, 480), allow_still=False, reprise=None):
    ts = snap(t)
    if raw and ts <= raw[-1]['_tx'] + 1e-4:
        ts = round(raw[-1]['t_start'] + HALF, 6)
    raw.append({
        'id': sid, 't_start': ts, '_tx': ts, 'scene': scene, 'kind': scene,
        'motif': motif, 'palette_state': pal, 'layout': sp, 'variant': v, 'lines': [],
        'moment': moment, 'trigger': trigger, 'end_event': end_event,
        'enter': {'type': enter, 'dur': float(edur) if enter != 'cut' else 0.0, 'align': align, 'motivation': emot},
        'transition': enter,
        'camera': {'mode': cam, 'fx0': cfx[0], 'fy0': cfy[0], 'fx1': cfx[1], 'fy1': cfy[1], 'z0': cz[0], 'z1': cz[1], 'rot0': 0.0, 'rot1': 0.0},
        'allowStill': bool(allow_still),
        'visual_spec': {'motif': motif, 'constellation': sp, 'palette_state': pal},
        **({'reprise_of': reprise} if reprise else {}),
    })

# ---- 0-22s Intro: envelope & night sky, windows assemble ----
add(0.0, 'intro_star_0', 'intro', 'G_ENV_OPEN', 'night', 0, 0, 'A quiet plum night desk: one gold seal on a closed envelope, two distant rings.', 'First synth chord', 'Envelope flap begins to open',
    enter='wipe', edur=HALF, cam='dolly', cz=(1.06, 1.12))
add(5.4, 'intro_env_1', 'intro', 'G_ENV_OPEN', 'night', 5, 1, 'Envelope flap opens; letter paper rises a little, gold star motes orbit.', 'Bar 4 downbeat', 'Letter rises higher',
    cam='pan_l', cfx=(1000, 900), cz=(1.06, 1.12))
add(10.6, 'intro_env_2', 'intro', 'G_ENV_OPEN', 'night', 3, 2, 'Letter slides half out of envelope, first faint rose-pink line of writing appears on the sheet.', 'Bar 8 downbeat', 'Riser toward first sung line',
    enter='push', edur=HALF, align='end', emot='letter slides upward on push', cam='pan_up', cfy=(520, 450))
add(16.2, 'intro_assemble', 'intro', 'G_ENV_OPEN', 'night', 6, 3, 'Six windows align into a ceremonial frame around the opening letter; rings drift inward slowly.', 'Pre-verse build bar', '22.07s first vocal line',
    enter='slices', edur=HALF, emot='window constellation settles before first line', cam='dolly', cz=(1.1, 1.0))

# ---- 22.07-43.7s Verse 1 ----
add(22.067, 'v1_letter_start', 'verse1', 'G_TRIPTYCH', 'paper', 6, 0, 'Line 1 你是信的开头诗的内容: cream letter sheet fills the view, three panels begin unfolding (letter / poem).', 'Line 1 vocal onset', 'Line 2 童话的结尾',
    enter='cut', cam='pan_r', cfx=(840, 1020), cz=(1.04, 1.1))
add(25.001, 'v1_fairytale_end', 'verse1', 'G_TRIPTYCH', 'paper', 1, 1, 'Line 2 童话的结尾: third panel flips down revealing geometric castle spires and a crescent arch window.', 'Line 2 onset', 'Line 3 miracle',
    enter='slices', edur=HALF, emot='third panel unfolds down like a paper flap', cam='dolly', cz=(1.1, 1.02))
add(27.19, 'v1_miracle', 'verse1', 'G_MIRACLE', 'night', 5, 0, 'Line 3 你是理所当然的奇迹: night velvet returns, a rose-gold eight-point starburst blooms outward from centre.', 'Line 3 onset', 'Line 4 moon',
    enter='cut', cam='dolly', cz=(1.15, 1.0))
add(30.39, 'v1_moon_beauty', 'verse1', 'G_MOON', 'night', 7, 0, 'Line 4 你是月色真美: golden crescent moon hangs in deep plum sky with orbiting star points and a thin pink ring orbit.', 'Line 4 onset', 'Line 5 Santa gift',
    enter='iris' if False else 'wipe', edur=HALF, cam='dolly', cz=(1.05, 1.14))
add(32.729, 'v1_santa_gift', 'verse1', 'G_GIFT', 'paper', 4, 0, 'Line 5 你是圣诞老人送给我: red-and-gold geometric gift box drops onto paper stage and bounces on beat.', 'Line 5 onset', 'Gift opens on next line',
    enter='cut', cam='pan_l', cfx=(1040, 920), cz=(1.06, 1.14))
add(36.23, 'v1_good_gift', 'verse1', 'G_GIFT', 'paper', 1, 1, 'Line 6 好孩子的礼物: gift lid pops off on the kick and gold star confetti rises out of the box.', 'Line 6 onset', 'Line 7 three thousand worlds',
    enter='push', edur=HALF, align='end', emot='camera pushes slightly as gift lid pops', cam='dolly', cz=(1.06, 1.16))
add(38.588, 'v1_worlds_dots', 'verse1', 'G_DROP', 'night', 6, 0, 'Line 7 你是三千美丽世界里: thousands-feel field of tiny gold and pink dots fills screen, one brighter drop gathers in centre.', 'Line 7 onset', 'Line 8 drop falls',
    enter='cut', cam='dolly', cz=(1.12, 1.0))
add(41.711, 'v1_one_drop', 'verse1', 'G_DROP', 'night', 2, 1, 'Line 8 我的一瓢水: a single luminous water drop falls and strikes concentric ripples that light up gold rings.', 'Line 8 onset', 'Chorus 1 approach rings',
    enter='cut', cam='dolly', cz=(1.06, 1.2))

# ---- 43.73-66.5s Chorus 1 ----
add(43.731, 'c1_closer_1', 'chorus1', 'G_APPROACH', 'warm', 0, 0, 'Line 9 所以让我再靠近一点点: rose ring and gold ring take one discrete step closer on this bar.', 'Line 9 onset', 'Warmth line',
    enter='cut', cam='dolly', cz=(1.05, 1.12))
add(45.4, 'c1_closer_2', 'chorus1', 'G_APPROACH', 'warm', 3, 1, 'Approach continues in a smaller step: distance between rings visibly shrinks by one notch, ribbon between them slackens less.', 'Bar subdivision cue', 'Line 10 因为你太温暖',
    cam='pan_r', cfx=(900, 1020), cz=(1.08, 1.04))
add(47.278, 'c1_warmth', 'chorus1', 'G_WARMTH', 'warm', 1, 0, 'Line 10 因为你太温暖: warm golden concentric glow arcs radiate gently around the pink ring, its colour deepens warmly.', 'Line 10 onset', 'Line 11 坚强一点点',
    enter='wipe', edur=HALF, cam='dolly', cz=(1.06, 1.14))
add(49.711, 'c1_stronger', 'chorus1', 'G_STRONG', 'paper', 5, 0, 'Line 11 我会再变得坚强一点点: faceted polygon armour petals fold around the pink ring one by one on beats.', 'Line 11 onset', 'Softness line',
    enter='cut', cam='dolly', cz=(1.1, 1.04))
add(53.005, 'c1_softer', 'chorus1', 'G_SOFT', 'warm', 7, 0, 'Line 12 因为你太柔软: armour dissolves into soft springy ribbon waves curving gently between the two rings.', 'Line 12 onset', 'Line 13 golden covenant',
    enter='cut', cam='pan_l', cfx=(1020, 940), cz=(1.06, 1.12))
add(55.326, 'c1_covenant', 'chorus1', 'G_COVENANT', 'gold', 4, 0, 'Line 13 交换无名指金色的契约: GOLD COVENANT FIRST TIME — rings interlock, VOW wax-seal modal window pops, gold double frame shines.', 'Line 13 onset', 'Line 14 给彼此岁月',
    enter='zoom', edur=HALF, align='start', emot='golden covenant zooms in on chord accent', cam='dolly', cz=(1.16, 1.0))
add(58.582, 'c1_years', 'chorus1', 'G_COVENANT', 'gold', 6, 1, 'Line 14 给彼此岁月: rings rotate slowly together inside engraved year-ring circles, golden light halo grows.', 'Line 14 onset', 'Line 15 牵着手',
    cam='orbit' if False else 'dolly', cz=(1.0, 1.12))
add(61.127, 'c1_hand_in_hand', 'chorus1', 'G_ROAD', 'paper', 2, 0, 'Line 15 说好从今以后都牵着手: interlocked rings move to start of a golden perspective road stretching to the horizon.', 'Line 15 onset', 'Line 16 因为要走很远',
    enter='wipe', edur=HALF, cam='dolly', cz=(1.04, 1.14))
add(64.164, 'c1_long_way', 'chorus1', 'G_ROAD', 'paper', 5, 1, 'Line 16 因为要走很远: golden road extends far with rhythmic cross-ties and star lanterns rushing gently forward.', 'Line 16 onset', 'Instrumental interlude 1',
    enter='push', edur=HALF, align='end', cam='dolly', cz=(1.08, 1.16))

# ---- 66.5-90.08s Interlude 1: paper flower kaleidoscope ----
add(67.6, 'i1_flower_a', 'interlude1', 'G_PAPER_FLOWER', 'night', 4, 0, 'Interlude 1: six-petal geometric origami flower blooms in rose and gold on deep plum night; windows in four-quadrant symmetry.', 'Instrumental bar after line 17', 'Flower rotation phase 2',
    enter='slices', edur=HALF, cam='orbit' if False else 'dolly', cz=(1.12, 1.0))
add(74.2, 'i1_flower_b', 'interlude1', 'G_PAPER_FLOWER', 'warm', 7, 1, 'Paper flower blooms a second layer of gold petals, counter-rotating slowly; window constellation mirrors.', 'Bar 40 region', 'Paper flower bright phase',
    enter='cut', cam='pan_l', cfx=(1000, 900), cz=(1.04, 1.12))
add(80.8, 'i1_flower_c', 'interlude1', 'G_PAPER_FLOWER', 'paper', 6, 2, 'Paper flower on warm paper plate with fine ink petals and gold veins, spiralling geometry lines around.', 'Bar 44', 'Bridge pre-verse lift',
    enter='wipe', edur=HALF, cam='dolly', cz=(1.12, 1.02))
add(86.0, 'i1_flower_d', 'interlude1', 'G_PAPER_FLOWER', 'night', 1, 3, 'Paper flower folds inward into a small glowing bud that opens into mountain contour lines for verse 2.', 'Verse 2 riser', 'Line 18 万水千山',
    enter='zoom', edur=BEAT, align='end', emot='bud zooms out into mountain contours', cam='dolly', cz=(1.2, 0.94))

# ---- 90.08-111.8s Verse 2 ----
add(90.083, 'v2_adventure', 'verse2', 'G_MOUNTAIN', 'paper', 6, 0, 'Line 18 你是我万水千山的冒险: nested contour mountain ridges appear with a dashed gold trail winding upward.', 'Line 18 onset', 'Line 19 标记点',
    enter='cut', cam='pan_up', cfy=(560, 440), cz=(1.06, 1.12))
add(93.017, 'v2_marker_flag', 'verse2', 'G_MOUNTAIN', 'paper', 1, 1, 'Line 19 要找的标记点: a rose pennant flag plants onto the highest summit on the beat with radiating gold tick marks.', 'Line 19 onset', 'Line 20 分割的线',
    enter='cut', cam='dolly', cz=(1.12, 1.04))
add(95.121, 'v2_divide', 'verse2', 'G_SPLIT_LINE', 'night', 3, 0, 'Line 20 你是分割我人生的线: one bright vertical gold line splits the stage; left half cool grey-pink, right half warm rose.', 'Line 20 onset', 'Line 21 相连',
    enter='scan', edur=HALF, emot='dividing line scans down the centre', cam='dolly', cz=(1.05, 1.12))
add(98.393, 'v2_connect', 'verse2', 'G_SPLIT_LINE', 'warm', 5, 1, 'Line 21 又将它们相连: golden stitch arcs bridge across the dividing line one by one on beats, sewing both halves together.', 'Line 21 onset', 'Line 22 前世回眸',
    enter='cut', cam='pan_r', cfx=(880, 1040), cz=(1.08, 1.04))
add(100.677, 'v2_past_life', 'verse2', 'G_REINCARN', 'night', 0, 0, 'Line 22 你是前世千次的回眸: concentric golden arc fans sweep and rotate like turning pages of a thousand glances.', 'Line 22 onset', 'Line 23 虔诚牵的手',
    enter='wipe', edur=HALF, cam='dolly', cz=(1.06, 1.14))
add(104.083, 'v2_devout_hand', 'verse2', 'G_SOFT', 'night', 6, 2, 'Line 23 虔诚牵的手: two ribbons braid into a single warm rope linking the pink and gold rings in orbit.', 'Line 23 onset', 'Line 24 其余一切',
    enter='cut', cam='pan_l', cfx=(1020, 900), cz=(1.1, 1.04))
add(106.103, 'v2_all_things', 'verse2', 'G_CRYSTAL', 'night', 2, 0, 'Line 24 你是其余所有的一切: small floating rings, stars and letter envelopes drift around a bright centre.', 'Line 24 onset', 'Line 25 我的世界',
    enter='cut', cam='dolly', cz=(1.1, 1.04))
add(109.364, 'v2_my_world', 'verse2', 'G_CRYSTAL', 'paper', 5, 1, 'Line 25 是我的世界: they settle inside a crystal glass orb containing a tiny crescent moon, castle and star.', 'Line 25 onset', 'Chorus 2 sparkle',
    enter='iris' if False else 'zoom', edur=HALF, align='start', cam='dolly', cz=(1.04, 1.16))

# ---- 111.84-134.4s Chorus 2 ----
add(111.838, 'c2_shine_1', 'chorus2', 'G_SPARKLE', 'night', 0, 0, 'Line 26 所以请你再闪亮一点点: four-point diamond stars light up one by one on beats around the pink ring.', 'Line 26 onset', 'Line 27 尽管我太平凡',
    enter='cut', cam='dolly', cz=(1.04, 1.14))
add(115.131, 'c2_plain_me', 'chorus2', 'G_PLAIN', 'pure', 6, 0, 'Line 27 尽管我太平凡: colour deliberately drops to muted blush-grey, one small plain circle on quiet graph paper.', 'Line 27 onset (contrast dip)', 'Line 28 柔软一点点',
    enter='cut', cam='dolly', cz=(1.08, 1.02))
add(117.396, 'c2_soft_again', 'chorus2', 'G_SOFT', 'paper', 3, 2, 'Line 28 我会再变得柔软一点点: colour returns gently as paper-rose, soft pink silk curves wrap around the small ring.', 'Line 28 onset', 'Line 29 太敏感',
    enter='wipe', edur=HALF, cam='pan_l', cfx=(1020, 940), cz=(1.06, 1.12))
add(121.216, 'c2_sensitive', 'chorus2', 'G_RIPPLE', 'warm', 7, 0, 'Line 29 因为你太敏感: fine close-spaced ripple rings tremble delicately outward on every syllable.', 'Line 29 onset', 'Line 30 second golden covenant',
    enter='cut', cam='dolly', cz=(1.08, 1.12))
add(123.123, 'c2_covenant2', 'chorus2', 'G_COVENANT', 'gold', 4, 2, 'Line 30 交换无名指金色的契约 (reprise 2): rings larger and interlocked deeper, VOW modal returns with double wax seal.', 'Line 30 onset', 'Line 31 给彼此岁月',
    enter='zoom', edur=HALF, cam='dolly', cz=(1.16, 1.0), reprise='c1_covenant')
add(126.358, 'c2_years2', 'chorus2', 'G_COVENANT', 'gold', 0, 3, 'Line 31 给彼此岁月: engraved rings of years orbit the interlocked rings.', 'Line 31 onset', 'Line 32 牵着手',
    cam='pan_r', cfx=(900, 1020), cz=(1.02, 1.1), reprise='c1_years')
add(128.754, 'c2_road2', 'chorus2', 'G_ROAD', 'paper', 2, 2, 'Line 32 说好从今以后都牵着手: golden road opens again, warm and brighter.', 'Line 32 onset', 'Line 33 不管要走多远',
    enter='wipe', edur=HALF, cam='dolly', cz=(1.06, 1.14))
add(132.026, 'c2_how_far', 'chorus2', 'G_ROAD', 'paper', 5, 3, 'Line 33 不管要走多远: at the end of the golden road a glowing heart-shaped doorway opens.', 'Line 33 onset', 'Interlude 2 souvenir wall',
    enter='push', edur=HALF, align='end', cam='dolly', cz=(1.1, 1.2))

# ---- 134.4-157.56s Interlude 2: souvenir collection wall ----
add(134.432, 'i2_souvenir_1', 'interlude2', 'G_SOUVENIR', 'paper', 4, 0, 'Interlude 2: keepsake album wall opens; envelope and crescent moon tiles receive gold highlight frames first.', 'Instrumental bridge start', 'Next tiles light up',
    enter='slices', edur=HALF, cam='dolly', cz=(1.06, 1.12))
add(140.2, 'i2_souvenir_2', 'interlude2', 'G_SOUVENIR', 'paper', 7, 1, 'Keepsake wall lights gift box and water drop tiles one by one on beats.', 'Bridge bar progression', 'Next tiles',
    enter='cut', cam='pan_l', cfx=(1020, 920), cz=(1.08, 1.04))
add(146.0, 'i2_souvenir_3', 'interlude2', 'G_SOUVENIR', 'warm', 3, 2, 'Keepsake wall lights mountain flag and interlocked rings tiles; whole wall glows warm berry.', 'Bridge bar progression 2', 'Final souvenir frame',
    enter='wipe', edur=HALF, cam='dolly', cz=(1.06, 1.12))
add(151.8, 'i2_souvenir_rise', 'interlude2', 'G_SPARKLE', 'night', 6, 4, 'Final chorus riser: all keepsake stars lift into the sky as four-point stars; drums build toward 157.56s.', 'Final chorus build', 'Line 35 让我再靠近一点点',
    enter='zoom', edur=BEAT, align='end', emot='riser zoom pulls stars upward before final chorus', cam='dolly', cz=(1.18, 0.96))

# ---- 157.56-181.2s Final chorus & seal ----
add(157.56, 'f_closer_1', 'final_chorus', 'G_APPROACH', 'warm', 0, 5, 'Line 35 让我再靠近一点点: final approach — rings are now only a finger-width apart.', 'Line 35 onset', 'Line 36 温暖',
    enter='cut', cam='dolly', cz=(1.06, 1.14))
add(160.313, 'f_warmth', 'final_chorus', 'G_WARMTH', 'warm', 5, 1, 'Line 36 因为你太温暖: warm glow blooms around both nearly touching rings.', 'Line 36 onset', 'Line 37 坚强',
    enter='wipe', edur=HALF, cam='dolly', cz=(1.06, 1.1))
add(162.519, 'f_strong', 'final_chorus', 'G_STRONG', 'paper', 3, 1, 'Line 37 我会再变得坚强一点点: armour petals form briefly like a gold crown around the pink ring.', 'Line 37 onset', 'Line 38 柔软',
    enter='cut', cam='pan_r', cfx=(900, 1020), cz=(1.1, 1.04))
add(165.986, 'f_soft', 'final_chorus', 'G_SOFT', 'warm', 7, 1, 'Line 38 因为你太柔软: crown melts into a rose ribbon bow tying gently around both rings.', 'Line 38 onset', 'Line 39 最终金色契约',
    enter='cut', cam='dolly', cz=(1.08, 1.1))

add(168.375, 'f_covenant_3', 'final_chorus', 'G_COVENANT', 'gold', 4, 4, 'Line 39 交换无名指金色的契约 (final): full golden festival, VOW modal stamps the largest wax seal, confetti ribbons.', 'Line 39 onset', 'Line 40 给彼此岁月',
    enter='zoom', edur=HALF, cam='dolly', cz=(1.16, 1.0), reprise='c2_covenant2')
add(171.518, 'f_years_3', 'final_chorus', 'G_FESTIVAL', 'gold', 6, 0, 'Line 40 给彼此岁月: interlocked rings inside a wreath of ribbon and four-point stars, golden paper glowing.', 'Line 40 onset', 'Line 41 说好牵着手',
    enter='slices', edur=HALF, cam='dolly', cz=(1.04, 1.12), reprise='c2_years2')
add(174.054, 'f_corridor_a', 'final_chorus', 'G_CORRIDOR', 'seal', 2, 0, 'Line 41 说好从今以后都牵着手: interlocked rings stand at the entrance of a lantern-lit golden corridor.', 'Line 41 onset', 'Line 42 因为要走很远',
    enter='wipe', edur=HALF, cam='dolly', cz=(1.05, 1.12))
add(177.278, 'f_corridor_b', 'final_chorus', 'G_CORRIDOR', 'seal', 5, 1, 'Line 42 因为要走很远: camera glides down the corridor as windows dim one by one into distant golden lanterns.', 'Line 42 onset', 'Seal cools to night loop point',
    enter='push', edur=HALF, align='end', cam='dolly', cz=(1.08, 1.14))
add(180.15, 'f_seal_cool', 'final_chorus', 'G_ENV_OPEN', 'night', 0, 9, 'Outro seal cooling: light dims back to the exact plum night palette of t=0 so the live loop wraps seamlessly.', 'Music fade 180.2s', 'Loop restart at 181.2s',
    enter='wipe', edur=HALF, cam='dolly', cz=(1.08, 1.06))

shots = []
for i, s in enumerate(raw):
    s.pop('_tx', None)
    shots.append(s)

# Auto-assign lyric indices for full [t, t+dur] coverage
for li, l in enumerate(lyrics):
    a_t, b_t = l['t'], l['t'] + l['dur']
    for i, s in enumerate(shots):
        w0 = s['t_start']
        w1 = shots[i + 1]['t_start'] if i + 1 < len(shots) else DUR
        if w1 > a_t + 1e-4 and w0 < b_t - 1e-4:
            s['lines'].append(li)
for li, l in enumerate(lyrics):
    t = l['t']
    wins = [(s['t_start'], shots[i + 1]['t_start'] if i + 1 < len(shots) else DUR)
            for i, s in enumerate(shots) if li in s['lines']]
    wins.sort()
    merged = []
    for w0, w1 in wins:
        if merged and w0 <= merged[-1][1] + 0.018: merged[-1][1] = max(merged[-1][1], w1)
        else: merged.append([w0, w1])
    if not any(w0 - 0.018 <= t and w1 >= t + l['dur'] - 0.018 for w0, w1 in merged):
        for i, s in enumerate(shots):
            w0 = s['t_start']; w1 = shots[i + 1]['t_start'] if i + 1 < len(shots) else DUR
            if w0 <= t + 0.018 and w1 >= t - 0.018:
                if li not in s['lines']: s['lines'].append(li)
                if i + 1 < len(shots) and t + l['dur'] > w1 - 0.018:
                    if li not in shots[i + 1]['lines']: shots[i + 1]['lines'].append(li)

json.dump(shots, open(os.path.join(A, 'storyboard_draft.json'), 'w'), ensure_ascii=False, indent=1)
json.dump(shots, open(os.path.join(A, 'storyboard.json'), 'w'), ensure_ascii=False, indent=1)

# C header build/gz_data.h
def cstr(s): return json.dumps(s or '', ensure_ascii=False)
# Section captions for lyric subline (constant strings per line, chosen by line index section)
def cap_for(i):
    if i < 8: return 'LETTER  /  POEM  /  FAIRYTALE'
    if i < 16: return 'PINKY  PROMISE  /  GOLDEN  VOW'
    if i < 24: return 'ADVENTURE  /  THREAD  /  WORLD'
    if i < 32: return 'SHINE  /  PROMISE  /  FOREVER'
    return 'PINKY  PROMISE  /  ALWAYS'

L = []
L.append('#pragma once')
L.append(f'#define N_SHOTS {len(shots)}')
L.append(f'#define N_LYRICS {len(lyrics)}')
L.append(f'#define N_ENV {feat["n_env"]}')
L.append(f'#define N_KICKS {len(feat["kicks"])}')
L.append(f'#define ENV_HZ {feat["fps"]}')
L.append(f'#define SONG_DUR {DUR}f')
L.append('#define BEAT_SEC 0.5293333f')
L.append('#define HALF_BEAT 0.26466665f')
L.append('#define BEAT_ORIGIN 0.3565f')
for p, i in PAL_MAP.items(): L.append(f'#define PAL_{p.upper()} {i}')
for m, i in M_ID.items(): L.append(f'#define {m} {i}')
for e, i in E_ID.items(): L.append(f'#define E_{e.upper()} {i}')
L.append('''
typedef struct {
    float t0, t1;
    int motif, pal, layout, variant;
    int enter_type; float enter_dur; int enter_align;
    float fx0, fy0, fx1, fy1, z0, z1, rot0, rot1;
    int cam_mode, allow_still, seed;
} Shot;
typedef struct { float en[64]; int nch; } LyricChars;
''')
rows = []
for i, s in enumerate(shots):
    t0 = s['t_start']; t1 = shots[i + 1]['t_start'] if i + 1 < len(shots) else DUR
    c = s['camera']; e = s['enter']
    rows.append('  {%.6ff, %.6ff, %d, %d, %d, %d, %d, %.6ff, %d, %.1ff, %.1ff, %.1ff, %.1ff, %.5ff, %.5ff, 0.0f, 0.0f, %d, %d, %d}' % (
        t0, t1, M_ID[s['motif']], PAL_MAP[s['palette_state']], int(s['layout']), s['variant'],
        E_ID[e['type']], e['dur'], {'start': 0, 'end': 1, 'center': 2}[e['align']],
        c['fx0'], c['fy0'], c['fx1'], c['fy1'], c['z0'], c['z1'], CAM_MODES.index(c['mode']), 1 if s['allowStill'] else 0, (i * 2654435761) & 0xFFFF))
L.append('static const Shot S_SHOTS[N_SHOTS] = {\n' + ',\n'.join(rows) + '\n};')
L.append('static const float LYR_T[N_LYRICS] = {' + ','.join(f"{l['t']:.4f}f" for l in lyrics) + '};')
L.append('static const float LYR_DUR[N_LYRICS] = {' + ','.join(f"{l['dur']:.4f}f" for l in lyrics) + '};')
L.append('static const char *LYR_TXT[N_LYRICS] = {\n' + ',\n'.join(cstr(l['text']) for l in lyrics) + '\n};')
L.append('static const char *LYR_CAP[N_LYRICS] = {\n' + ',\n'.join(cstr(cap_for(l['i'])) for l in lyrics) + '\n};')
envr = ['  {%.4ff, %.4ff, %.4ff, %.4ff}' % (feat['rms'][k], feat['low'][k], feat['mid'][k], feat['high'][k]) for k in range(feat['n_env'])]
L.append('static const float S_ENV[N_ENV][4] = {\n' + ',\n'.join(envr) + '\n};')
L.append('static const float KICK_T[N_KICKS] = {' + ','.join(f"{t:.4f}f" for t in feat['kicks']) + '};')
open(os.path.join(B, 'gz_data.h'), 'w').write('\n'.join(L) + '\n')
print(f'shots={len(shots)} avg={DUR/len(shots):.2f}s')
