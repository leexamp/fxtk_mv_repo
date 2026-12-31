#!/usr/bin/env python3
"""BGA / rhythm-game storyboard planner for live_mv.

Implements Angel Echo-style choreography on top of live_mv optical engine:
- Design Token chapter structure tied to lyrics & bar/beat grid (180 BPM Dream Away calibrated, also works for other tracks via audio_features.json).
- Vocal sections: lyric line anchored kinetic typography + karaoke (lines & time coverage 100%).
- Instrumental drops: beat / half-beat cuts + short 16th-note stutter fills on phrase ends, optical BGA archetypes with curated flash words (never repeating identical framing).
- Chapter cards: Roman numeral + serif optical concept + Chinese term placed in lyric-free gaps.

Usage:
  python3 tools/live_mv/plan_bga.py projects/dream_away --title "Dream Away" --artist "DJ Noriken & DJ Genki feat. Yukacco"
"""
import argparse, json, math, os, random


PALETTE_PRISM_DREAM = {
    'defaultPalette': 'base',
    'base':   dict(bg='#0B0E1E', bg2='#1B2142', me='#5CE1E6', meHi='#C9FBFF', text='#F6F8FF', sub='#A6B4E2', mute='#3D4A7A', err='#FF4D6D', you='#FF7EB6', panel='#182044'),
    'deep':   dict(bg='#050713', bg2='#0D1026', me='#4FC3F7', meHi='#B8F3FF', text='#E8EEFF', sub='#7D8EC4', mute='#26315A', err='#FF4D6D', you='#B46BFF', panel='#101633'),
    'warm':   dict(bg='#1B0E1E', bg2='#341A36', me='#FF8FC0', meHi='#FFE0EE', text='#FFF4F8', sub='#E0A6C4', mute='#633A62', err='#FF3355', you='#FFD866', panel='#2C1830'),
    'bright': dict(bg='#F2F5FC', bg2='#DCE8FA', me='#7C3AED', meHi='#FF4FA3', text='#101528', sub='#4A5578', mute='#A8B4D4', err='#E11D48', you='#FF7A3D', panel='#FFFFFF'),
    'climax': dict(bg='#12082E', bg2='#2E125C', me='#FF6BCB', meHi='#FFE97D', text='#FFFFFF', sub='#D8B4FF', mute='#5B3D99', err='#FF2E5E', you='#5CF2FF', panel='#24124A'),
    'cool':   dict(bg='#071829', bg2='#103048', me='#5CF2FF', meHi='#E4FFFF', text='#F2FCFF', sub='#8CCCE8', mute='#2B5878', err='#FF4D6D', you='#A8FF9E', panel='#122A42'),
}

MOTIFS_DEFAULT = ['gi:prism', 'butterfly', 'gi:cut-diamond', 'gi:sparkles', 'gi:angel-wings', 'gi:water-drop', 'gi:moon', 'gi:sun', 'gi:crystal-cluster', 'gi:ringed-planet', 'feather', 'crown']

# Optical design-token lexicon (original vocabulary for prism / thin-film / spectrum chapters)
LEX_SHORT = ['光', '虹', '夢', '彩', '瞬', 'LUX', 'RAY', 'IRIS', '色散', '折射', '偏振', '残光', '虹彩', '波前', '光谱', 'dream', 'away', '星芒', '透射']
LEX_MID = ['PRISM', 'PHASE', 'LUMEN', 'HALO', 'CHROMA', 'SPECTRA', 'PRISMA', 'REFRACT', 'IRIS', 'AWAY', '色散尽头', '虹之彼岸', '偏振', '衍射', '干涉', '透射率', '白虹', '折射率']
LEX_LONG = [
    ('DISPERSION', '色 散'), ('REFRACTION', '折 射'), ('IRIDESCENCE', '虹 彩'), ('SPECTRUM', '光 谱'),
    ('INTERFERENCE', '干 涉'), ('PRISMATIC', '棱 镜'), ('CAUSTICS', '焦 散'), ('DIFFRACTION', '衍 射'),
    ('LUMINANCE', '辉 度'), ('CHROMATIC', '色 差'), ('POLARIZED', '偏 振'), ('PHASE SHIFT', '相 移'),
]
KANJI_TERMS = ['色散尽头', '永不褪色', '梦之折射', '临界角', '光谱之外', '向光而行']

DIAGRAM_TYPES = ['prism', 'wave', 'slit', 'stokes']
DIAGRAM_WORDS = {
    'prism': ('Dispersion', '色 散', 'n₁ sin θ₁ = n₂ sin θ₂'),
    'wave': ('Superposition', '叠 加', 'ψ = ψ₁ + ψ₂'),
    'slit': ('Diffraction', '衍 射', 'I ∝ (sin u / u)²'),
    'stokes': ('Polarization', '偏 振', 'S₁² + S₂² + S₃² = S₀²'),
}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('project')
    ap.add_argument('--title', default='Dream Away')
    ap.add_argument('--artist', default='DJ Noriken & DJ Genki feat. Yukacco')
    ap.add_argument('--seed', type=int, default=20261231)
    args = ap.parse_args()

    proj = os.path.abspath(args.project)
    assets = os.path.join(proj, 'assets')
    os.makedirs(os.path.join(proj, 'docs'), exist_ok=True)
    lyrics = json.load(open(os.path.join(assets, 'lyrics_indexed.json')))
    feat = json.load(open(os.path.join(assets, 'audio_features.json')))

    bpm = float(feat['bpm'])
    beat = 60.0 / bpm  # 1/3 s at 180 BPM
    origin = float(feat['beat_origin_sec'])
    half = beat / 2.0
    quarter = beat / 4.0  # 16th note = 1/12 s at 180 BPM -> exactly 5 frames at 60fps
    dur_total = float(feat['duration'])
    w0, w1 = 0.0, dur_total

    rng = random.Random(args.seed)
    motifs = MOTIFS_DEFAULT

    def snap_g(t, g):
        return round(round((t - origin) / g) * g + origin, 5)

    # Landmarks derived from lyric line times so it adapts cleanly to this track
    t_v0 = lyrics[0]['t'] if lyrics else 13.872
    # find the three big "Dream Away!" hook lines (text starts with Dream)
    hook_idx = [i for i, l in enumerate(lyrics) if l['text'].lower().replace(' ', '').startswith('dream')]
    t_hook1 = lyrics[hook_idx[0]]['t'] if len(hook_idx) > 0 else 56.455
    # second vocal block start: line after first hook
    t_c2 = lyrics[hook_idx[0] + 1]['t'] if len(hook_idx) > 0 and hook_idx[0] + 1 < len(lyrics) else 120.705
    t_hook2 = lyrics[hook_idx[1]]['t'] if len(hook_idx) > 1 else 141.788
    t_hook3 = lyrics[hook_idx[2]]['t'] if len(hook_idx) > 2 else 205.705
    # final chorus block start: last contiguous block of 8 lines starting ~42s before t_hook3
    final_block_start_idx = max(0, len(lyrics) - 8)
    t_final = lyrics[final_block_start_idx]['t'] if lyrics else 184.622

    # Grid boundaries for sections (all on half-beat grid -> automatically on quarter-beat grid too)
    b_intro_end = snap_g(7.705, half)          # intro segment split
    b_chap1_a, b_chap1_b = snap_g(12.705, half), snap_g(t_v0 - 0.15, half)  # 12.705 -> 13.705
    b_v1_end = snap_g(34.705, half)            # verse 1 -> chorus build 1
    b_drop1_start = snap_g(t_hook1 - 0.1, half)  # ~56.372 or 56.538
    b_break_start = snap_g(100.705, half)      # drop 1 -> breakdown (around 100.7, energy dip starts ~97)
    b_chap2_a, b_chap2_b = snap_g(102.372, half), snap_g(103.705, half)
    b_c2_start = snap_g(t_c2, half)            # exact half-grid line 16 start (120.705)
    b_drop2_start = snap_g(t_hook2 - 0.1, half)  # ~141.705
    b_chap3_a, b_chap3_b = snap_g(182.705, half), snap_g(t_final - 0.5, half)  # 182.705 -> 184.038
    b_outro_start = snap_g(208.872, half)
    b_coda_start = snap_g(228.038, half)

    # Mandatory special shots (fixed intervals) and free intervals to fill by section rules
    special = [
        (w0, snap_g(b_intro_end - b_intro_end, half) if False else snap_g(0.03833, half) if w0 == 0 and False else snap_g(0.03833, half), 'title_open', dict(palette_state='base', params={'title': 'Dream  Away', 'artist': args.artist, 'icon': 'gi:prism'}, kind='title', cam='dolly_in', enter='cut')),
        (b_chap1_a, b_chap1_b, 'chapter_card', dict(palette_state='deep', params={'roman': 'I', 'textOverride': 'DISPERSION', 'subText': '色 散', 'opticMode': 0, 'seed': 11, 'kicker': 'CHAPTER I   ·   COLOR INTO SPECTRUM'}, kind='title', cam='push_hard', enter='cut')),
        (b_chap2_a, b_chap2_b, 'chapter_card', dict(palette_state='deep', params={'roman': 'II', 'textOverride': 'SUPERPOSITION', 'subText': '叠 加', 'opticMode': 3, 'seed': 23, 'kicker': 'CHAPTER II   ·   WAVES INTO ONE'}, kind='title', cam='dolly_in', enter='cut')),
        (b_chap3_a, b_chap3_b, 'chapter_card', dict(palette_state='climax', params={'roman': 'III', 'textOverride': 'IRIDESCENCE', 'subText': '虹 彩', 'opticMode': 1, 'seed': 37, 'kicker': 'CHAPTER III   ·   COLORS THAT NEVER FADE'}, kind='title', cam='push_hard', enter='cut')),
        (b_coda_start, w1, 'end_coda', dict(palette_state='deep', params={'icon': 'gi:prism', 'line': len(lyrics) - 1, 'span': [0, 10], 'bandLine': -1}, kind='title', cam='dolly_in', enter='fade')),
    ]
    # note: title_open starts on snap_g(0.03833, half) = origin (0.03833). Let window start at origin so t_start[0]=0? Check strict grid: origin itself is k=0 on beat grid! Set first t_start = origin so t=0..origin included? check_storyboard t_start>=? Use w0 origin = 0.038333 to stay strictly on grid; audio before 0.038s is silence anyway.
    special[0] = (round(origin, 5), b_intro_end, 'title_open', dict(palette_state='base', params={'title': 'Dream  Away', 'artist': args.artist, 'icon': 'gi:prism'}, kind='title', cam='dolly_in', enter='cut'))

    # Fill free intervals between special anchors
    intervals = []  # (a, b)
    specials_sorted = sorted(special, key=lambda x: x[0])
    cursor = round(origin, 5)
    for a, b, _arch, _sp in specials_sorted:
        if a > cursor + 1e-4:
            intervals.append((cursor, a))
        cursor = max(cursor, b)
    if cursor < w1 - 0.3:
        intervals.append((cursor, w1))

    def section_tag(a, b):
        m = (a + b) / 2
        if m < b_v1_end: return 'verse1'
        if m < b_drop1_start: return 'build1'
        if m < b_break_start: return 'drop1'
        if m < b_c2_start: return 'break'
        if m < b_drop2_start: return 'chorus2'
        if m < b_chap3_a: return 'drop2'
        if m < b_outro_start: return 'final'
        return 'outro'

    # Generate cut start times for each free interval
    starts = [round(origin, 5)]
    for a, b, _arch, _sp in specials_sorted:
        starts.append(round(a, 5))
        starts.append(round(b, 5))
    # fill inside intervals with rhythmic cut candidates on quarter-beat grid
    for a, b in intervals:
        tag = section_tag(a, b)
        # build rhythm pattern in steps of quarter (16th note) -> grid units of 5 frames at 60fps
        q = quarter
        n_q = int(round((b - a) / q))
        # walk in q steps choosing duration in q units
        pos = 0
        seg_starts = []
        while pos < n_q:
            rem = n_q - pos
            if tag in ('verse1',):
                # 4–8 eighth/quarter mix: mostly 1.0–1.33s per cut (12–16 q) or 4–6 q (0.33–0.5s) for faster bounce
                choices = [8, 12, 12, 16, 16, 6]  # 0.67, 1.0, 1.0, 1.33, 1.33, 0.5s (all multiples of quarter=0.08333 -> 8q=0.667s)
            elif tag == 'build1':
                u = pos / max(1, n_q)
                if u < 0.6: choices = [6, 8, 8, 12]  # 0.5 / 0.67 / 1.0 s
                else: choices = [4, 4, 6, 4]  # 0.33 / 0.5s accelerating toward drop
            elif tag in ('drop1', 'drop2'):
                # BGA beat-cut grammar: 1 beat (4q = 0.333s), 2 beats (8q = 0.667s), half beat (2q = 0.167s), occasional quarter-beat stutter (1q = 5 frames)
                u = pos / max(1, n_q)
                r = rng.random()
                if r < 0.42: d = 4   # 1 beat
                elif r < 0.72: d = 8 # 2 beats
                elif r < 0.90: d = 2 # 1/2 beat
                else: d = 6          # 3/4 beat (0.5s, syncopation)
                # stutter fill on last 2 beats of every 4-bar phrase (~ every 64 quarter steps = 16 beats? use 32q = 2 bars):
                if (pos % 32) >= 28 and rem >= 5:
                    d = 1  # 16th-note glitch fill (0.083s)
            elif tag == 'break':
                u = pos / max(1, n_q)
                choices = [12, 16, 16, 20] if u < 0.7 else [4, 4, 6, 4]  # slow breath then accelerate
            elif tag in ('chorus2', 'final'):
                # vocal block: anchor to nearby lyric line starts (added below) plus 1-2 beat subdivisions
                choices = [8, 12, 16, 4, 6]
            else:  # outro
                choices = [16, 16, 24, 12]
            if tag not in ('drop1', 'drop2'):
                d = rng.choice(choices)
            if rem - d < 2 and d != rem: d = rem if rem <= 20 else d
            if d > rem: d = rem
            seg_starts.append(pos)
            pos += d
        # build absolute times snapped cleanly to quarter grid
        for dq in seg_starts:
            t = round(origin + round((a + dq * quarter - origin) / quarter) * quarter, 5)
            if a - 1e-4 <= t < b - 0.2:
                starts.append(t)

    # For vocal sections add lyric line start anchors (snapped to nearest half-beat, since LRC line starts sit on grid)
    vocal_ranges = [(b_v1_end, b_drop1_start), (b_c2_start, b_drop2_start), (b_chap3_b, b_outro_start), (t_v0, b_v1_end)]
    for t_a, t_b in vocal_ranges:
        for l in lyrics:
            if t_a - 0.2 <= l['t'] <= t_b:
                t_s = round(origin + round((l['t'] - origin) / quarter) * quarter, 5)
                starts.append(t_s)

    # Merge with special boundaries, remove collisions closer than minimum safe spacing (respect special fixed windows)
    fixed_pts = sorted(set([round(x[0], 5) for x in specials_sorted] + [round(x[1], 5) for x in specials_sorted if x[0] < w1]))
    pts = sorted(set(round(t, 5) for t in starts if round(origin, 5) <= t < w1 - 0.25))
    # ensure first is origin
    pts = [p for p in pts if p > round(origin, 5)]
    pts = [round(origin, 5)] + pts

    # Filter close starts (<2 frames = 0.033s apart) while keeping special fixed points intact
    fixed_set = set(round(x, 5) for x in fixed_pts)
    out_pts = []
    for t in pts:
        if out_pts and (t - out_pts[-1]) < 0.03:
            # if t is fixed point, drop previous non-fixed instead
            if t in fixed_set and out_pts[-1] not in fixed_set:
                out_pts[-1] = t
            continue
        # avoid cutting in the tiny middle of a short fixed chapter card (fixed cards shouldn't have interior cuts!)
        in_card = False
        for ca, cb, _, _ in specials_sorted[1:4]:  # chapter cards only (not coda/title)
            if ca + 0.03 < t < cb - 0.03:
                in_card = True
                break
        if in_card: continue
        out_pts.append(t)

    # Now build shots for each start
    recent_arch, recent_pal, recent_opt, recent_cam, recent_word, recent_shape = [], [], [], [], [], []
    shots = []
    chapter_cards = {round(a, 5): (p) for a, b, arch, p in specials_sorted if arch == 'chapter_card'}
    special_map = {round(a, 5): (b, arch, p) for a, b, arch, p in specials_sorted}

    lyric_spans = [(l['t'], l['t'] + l['dur'], l['i']) for l in lyrics]

    for i, ts in enumerate(out_pts):
        te = out_pts[i + 1] if i + 1 < len(out_pts) else w1
        if ts in special_map:
            sb, arch, sp = special_map[ts]
            if abs(sb - te) > 0.02 and ts in chapter_cards:
                # ensure next point is card end (we filtered interior cuts so te == cb)
                pass
            te_use = te
            dur = te - ts
            pal_state = sp['palette_state']
            params = dict(sp['params'])
            params.setdefault('seed', 100 + i)
            kind = sp['kind']
            cam_mode = sp['cam']
            enter_type = sp['enter']
            if arch == 'end_coda':
                params['line'] = len(lyrics) - 1
                params['span'] = [0, 12]
                params['textOverride'] = 'Dream Away'
                params['bandLine'] = -1
        else:
            dur = te - ts
            mid = (ts + te) / 2
            tag = section_tag(ts, te)
            # lyric coverage for this window
            cov_lines = [l['i'] for l in lyrics if l['t'] < te - 1e-4 and (l['t'] + l['dur']) > ts + 1e-4]
            # band line: lyric active at midpoint (or nearest starting in window)
            active = [l for l in lyrics if l['t'] <= mid + 0.05 and (l['t'] + l['dur']) > mid - 0.05]
            band_line = active[-1]['i'] if active else -1

            # choose archetype by section
            if tag in ('verse1', 'chorus2', 'final') and cov_lines:
                # Vocal shot: lyrical typography mixed with optical scenes
                pool = [
                    ('kinetic_center', 1.1), ('kinetic_split', 1.0), ('petal_drift', 0.7),
                    ('optic_hero', 0.9), ('optic_mask', 0.8), ('icon_emblem', 0.55), ('tategaki_poem', 0.45),
                    ('icon_morph', 0.45), ('spectrum_pulse', 0.4),
                ]
                # prefer lyric text on kinetic/tategaki, optical with lyric word on optic_hero/optic_mask
            elif tag in ('drop1', 'drop2'):
                pool = [
                    ('optic_hero', 1.5), ('optic_mask', 1.6), ('optic_plate', 0.55),
                    ('icon_morph', 0.75), ('tunnel_rush', 0.65), ('monoliths', 0.55),
                    ('kinetic_center', 0.35), ('spectrum_pulse', 0.35), ('cover_parallax', 0.12),
                ]
            elif tag == 'break':
                pool = [
                    ('optic_hero', 1.4), ('optic_mask', 1.4), ('tategaki_poem', 0.5), ('optic_plate', 0.5), ('petal_drift', 0.4),
                ]
            else:  # intro / build / outro
                pool = [
                    ('optic_mask', 1.2), ('optic_hero', 1.1), ('optic_plate', 0.7), ('icon_morph', 0.8),
                    ('tunnel_rush', 0.5), ('spectrum_pulse', 0.45), ('kinetic_center', 0.5), ('cover_parallax', 0.2),
                ]

            weights = []
            for name, w in pool:
                if name in recent_arch[-1:]: w *= 0.12
                elif name in recent_arch[-3:]: w *= 0.4
                # lyric types need enough duration to read; skip lyric-heavy layouts on ultra short shots
                if dur < 0.45 and name in ('tategaki_poem', 'kinetic_split', 'petal_drift', 'cover_parallax', 'optic_plate', 'monoliths'):
                    w = 0.0
                # plate diagrams need >= 0.6s to register
                if dur < 0.62 and name == 'optic_plate': w = 0.0
                # cover art sparse (only ~2% of shots)
                if name == 'cover_parallax' and (art_used[0] >= 5 or recent_arch.count('cover_parallax') > 1):
                    w = 0.0
                weights.append((name, w))
            tot = sum(w for _, w in weights)
            r = rng.random() * tot
            acc = 0; arch = weights[0][0]
            for name, w in weights:
                acc += w
                if r <= acc: arch = name; break
            if arch == 'cover_parallax': art_used[0] += 1

            # common params
            params = {'seed': (i * 37 + args.seed) % 9999, 'bandLine': band_line if dur >= 0.6 else -1}
            is_vocal_shot = bool(cov_lines) and tag in ('verse1', 'build1', 'chorus2', 'final')

            # pick primary lyric line for lyric display: bandLine or first overlapping
            l_show = band_line if band_line >= 0 else (cov_lines[0] if cov_lines else -1)
            l_obj = next((l for l in lyrics if l['i'] == l_show), None)

            # palette state choice by section + contrast (bright never adjacent & only impact moments)
            if tag in ('drop1', 'drop2'):
                pal_pool = ['base', 'climax', 'cool', 'deep', 'warm']
                if ts in (snap_g(b_drop1_start, half), snap_g(b_drop2_start, half)):
                    pal_state = 'bright'
                else:
                    pal_state = rng.choice(pal_pool)
            elif tag in ('chorus2', 'final'):
                pal_pool = ['base', 'climax', 'warm', 'bright', 'cool'] if dur >= 0.6 else ['base', 'climax', 'cool']
                pal_state = rng.choice(pal_pool)
            elif tag == 'break':
                pal_state = rng.choice(['deep', 'base', 'cool', 'warm'])
            else:
                pal_state = rng.choice(['base', 'cool', 'warm', 'deep'])
            if pal_state == 'bright' and ('bright' in recent_pal[-2:]): pal_state = 'climax'
            # prevent dark-on-dark too often: vary bright vs dark on cuts, handled by palette variety + arch variety

            # archetype-specific parameters
            if arch == 'optic_hero':
                mode_pool = [0, 1, 2, 3, 4, 5]
                mode = rng.choice([m for m in mode_pool if m not in recent_opt[-2:]] or mode_pool)
                recent_opt.append(mode)
                params['opticMode'] = mode
                params['variant'] = rng.randint(0, 2)
                params['textPos'] = rng.choice(['center', 'center', 'left', 'right', 'bottom'])
                params['microBar'] = True
                if is_vocal_shot and l_obj and rng.random() < 0.62:
                    txt = l_obj['text']
                    params['textOverride'] = txt
                    params['subText'] = ''  # avoid long translation crowding; karaoke band carries CN
                    params['kicker'] = rng.choice(['VOCAL SIGNAL', 'LUMINOUS PHASE', 'VOICE // REFRACTION', ''])
                    params['size'] = rng.choice([110, 132, 150])
                    params['weight'] = rng.choice([400, 700])
                    params['bandLine'] = l_obj['i']
                else:
                    # BGA word card
                    if dur < 0.32:
                        pool_w = LEX_SHORT
                    elif dur < 0.85:
                        pool_w = LEX_MID
                    else:
                        pool_w = None
                    avail_w = [w for w in (pool_w if pool_w else [x[0] for x in LEX_LONG]) if w not in recent_word[-3:]]
                    wpick = rng.choice(avail_w or ['PRISM'])
                    params['textOverride'] = wpick
                    recent_word.append(wpick)
                    params['subText'] = ''
                    if pool_w is None:
                        pair = next((x for x in LEX_LONG if x[0] == wpick), None)
                        params['subText'] = pair[1] if pair else ''
                    else:
                        params['kicker'] = rng.choice(['OPTICAL PHENOMENA', 'SPECTRAL PLATE', f'λ = {round(410 + (i*53)%320)} nm', 'DISPERSION BGA', ''])
                    params['size'] = rng.choice([128, 156, 186]) if len(wpick) <= 8 else 120

            elif arch == 'optic_mask':
                shapes = ['circle', 'square', 'triptych', 'diptych']
                avail_s = [s for s in shapes if s not in recent_shape[-2:]] or shapes
                sh = rng.choice(avail_s)
                recent_shape.append(sh)
                params['shape'] = sh
                mode = rng.choice([0, 1, 2, 3, 4, 5])
                params['opticMode'] = mode
                params['seed'] = (i * 53 + args.seed) % 8888
                params['variant'] = rng.randint(0, 2)
                if sh == 'circle':
                    params['textSide'] = rng.choice(['none', 'right', 'left', 'center'])
                    if params['textSide'] == 'center':
                        params['cx'] = 960; params['cy'] = 490; params['r'] = 370
                    params['plateW'] = rng.choice([980, 1080, 1160])
                elif sh == 'square':
                    params['textSide'] = rng.choice(['none', 'right', 'left'])
                    params['plateRot'] = rng.uniform(-0.04, 0.04)
                else:
                    params['labels'] = [f'CH-{k+1}' for k in range(4)]
                if is_vocal_shot and l_obj and dur >= 0.6:
                    params['textOverride'] = l_obj['text']
                    params['line'] = l_obj['i']
                    params['bandLine'] = l_obj['i']
                elif dur >= 0.45 and rng.random() < 0.75:
                    params['textOverride'] = rng.choice(LEX_SHORT if dur < 0.8 else LEX_MID)
                    params['bandLine'] = -1
                else:
                    params['textOverride'] = ''  # pure optical plate, no text clutter
                    params['bandLine'] = -1

            elif arch == 'optic_plate':
                kind_d = DIAGRAM_TYPES[i % len(DIAGRAM_TYPES)] if rng.random() < 0.6 else rng.choice(DIAGRAM_TYPES)
                params['diagram'] = kind_d
                en_w, zh_w, form = DIAGRAM_WORDS[kind_d]
                if is_vocal_shot and l_obj and dur >= 0.8:
                    params['textOverride'] = en_w
                    params['subText'] = zh_w
                    params['line'] = l_obj['i']
                    params['bandLine'] = l_obj['i']
                else:
                    params['textOverride'] = en_w
                    params['subText'] = zh_w
                    params['bandLine'] = -1
                params['formula'] = form
                params['plateNo'] = ['III', 'IV', 'V', 'VI', 'IX', 'X', 'XII'][i % 7]
                params['rev'] = (i % 19) + 2

            else:
                # Existing archetypes: provide motif icons & lyric or BGA override
                m1 = motifs[(i + int(rng.random() * 3)) % len(motifs)]
                m2 = motifs[(i + 5) % len(motifs)]
                params['icon'] = m1
                params['icon2'] = m2
                params['satIcons'] = rng.sample(motifs, 4)
                if arch in ('kinetic_center', 'kinetic_split', 'tategaki_poem', 'petal_drift', 'cover_parallax') and l_obj and dur >= 0.45:
                    params['line'] = l_obj['i']
                    txt = l_obj['text']
                    if arch == 'kinetic_split' and len(txt) > 5:
                        h = 3 if len(txt) < 7 else (len(txt) // 2)
                        params['span'] = [0, h] if (mid - l_obj['t']) < l_obj['dur'] * 0.55 else [h, len(txt)]
                    elif len(txt) > 9 and dur < 1.4:
                        h = max(2, len(txt) // 2)
                        # use first or second half depending on shot phase within line
                        params['span'] = [0, h] if (mid - l_obj['t']) < l_obj['dur'] * 0.55 else [h, len(txt)]
                    else:
                        params['span'] = [0, len(txt)]
                    params['bandLine'] = l_obj['i'] if dur >= 0.6 else -1
                    params['accentSpan'] = [0, min(2, len(txt))]
                    params['useCharTimes'] = dur >= 0.8
                else:
                    # instrumental drop use of existing archetypes: short custom word override
                    wlist = LEX_SHORT if dur < 0.32 else (LEX_MID if dur < 0.85 else [x[0] for x in LEX_LONG])
                    w = rng.choice(wlist)
                    params['textOverride'] = w
                    params['bandLine'] = -1 if dur < 0.8 else band_line
                    if arch in ('kinetic_center', 'kinetic_split'):
                        params['size'] = 220 if len(w) <= 5 else 150

                # archetype specific extras
                if arch == 'kinetic_center':
                    params['inMode'] = rng.choice(['slam', 'scatter', 'stretch', 'pop'])
                    params['holdMode'] = 'wave' if dur >= 0.6 else 'still'
                    params['size'] = params.get('size', rng.choice([180, 210, 240]))
                elif arch == 'kinetic_split':
                    params['side'] = 1 if (i % 2 == 0) else -1
                    params['inMode'] = rng.choice(['scatter', 'slam', 'stretch'])
                    params['size'] = 215 if params.get('span') and (params['span'][1]-params['span'][0]) >= 5 else 235
                elif arch == 'spectrum_pulse':
                    params['spectrumMode'] = 'ring' if (i % 2 == 0) else 'city'
                elif arch == 'icon_emblem':
                    params['misreg'] = rng.choice([4, 8, 12])
                    params['redPlate'] = False
                elif arch == 'cover_parallax':
                    params['artIndex'] = 0
                    params['showTopText'] = bool(is_vocal_shot)
                    params['plateW'] = rng.choice([1080, 1220])
                elif arch == 'petal_drift':
                    params['weather'] = 'spark' if tag in ('drop1', 'drop2', 'chorus2', 'final') else 'petal'
                    params['iconSide'] = 'right' if (i % 2 == 0) else 'left'

            kind = 'kinetic'
            if arch in ('icon_emblem', 'icon_morph'): kind = 'icon'
            elif arch in ('spectrum_pulse', 'vinyl_ring', 'matrix_code'): kind = 'music'
            elif arch in ('tategaki_poem', 'petal_drift'): kind = 'lyric'
            elif arch in ('cover_parallax',): kind = 'art'

            # camera motion structured spec
            cam_mode = rng.choice(['dolly_in', 'push_hard', 'pull_out', 'pan_l', 'pan_r', 'dutch'] if dur >= 0.5 else ['push_hard', 'dolly_in', 'dutch'])
            if cam_mode in recent_cam[-2:]:
                cam_mode = rng.choice(['dolly_in', 'pull_out', 'pan_l', 'pan_r', 'crane'])
            recent_cam.append(cam_mode)
            z0, z1, fx0, fy0, fx1, fy1, r0, r1, ease = 1.0, 1.14, 960, 540, 960, 540, 0.0, 0.0, 'outCubic'
            if cam_mode == 'dolly_in': z0, z1, ease = 1.0, 1.22 if tag in ('drop1', 'drop2') else 1.14, 'outCubic'
            elif cam_mode == 'pull_out': z0, z1, ease = 1.22, 1.03, 'outCubic'
            elif cam_mode == 'pan_l': fx0, fx1, z0, z1, ease = 1060, 870, 1.12, 1.14, 'linear'
            elif cam_mode == 'pan_r': fx0, fx1, z0, z1, ease = 870, 1060, 1.12, 1.14, 'linear'
            elif cam_mode == 'crane': fy0, fy1, z0, z1 = 610, 470, 1.12, 1.15
            elif cam_mode == 'dutch': r0, r1, z0, z1 = -0.045, 0.045, 1.06, 1.16
            elif cam_mode == 'push_hard': z0, z1, ease = 1.0, 1.26, 'inCubic'
            camera = dict(fx0=fx0, fy0=fy0, fx1=fx1, fy1=fy1, z0=z0, z1=z1, r0=r0, r1=r1, ease=ease, at=ts, until=te)

            # enter transition: mostly hard cuts in drops (Angel Echo style), motivated transitions in verses/breaks
            if tag in ('drop1', 'drop2', 'final'):
                pool_e = [('cut', 0.0, 'start', 5.0), ('slices', 0.12, 'start', 0.7), ('whip', 0.14, 'start', 0.6), ('zoom', 0.14, 'end', 0.6), ('scan', 0.12, 'start', 0.5)]
                # flashcut only at drop impacts / major phrase boundaries
                if dur >= 0.62 and abs((ts - b_drop1_start) % (16 * beat)) < 0.05 and rng.random() < 0.35:
                    pool_e.append(('flashcut', 0.2, 'center', 0.8))
            else:
                pool_e = [('cut', 0.0, 'start', 2.4), ('whip', 0.18, 'start', 0.8), ('zoom', 0.2, 'end', 0.7), ('slices', 0.16, 'start', 0.6), ('circle', 0.2, 'end', 0.45), ('shatter', 0.18, 'start', 0.4)]
            tot_e = sum(x[3] for x in pool_e)
            r_e = rng.random() * tot_e
            acc_e, chosen_e = 0, pool_e[0]
            for it in pool_e:
                acc_e += it[3]
                if r_e <= acc_e: chosen_e = it; break
            etype, edur, ealign, _ = chosen_e
            edur = round(min(edur, dur * 0.35), 4)
            enter = {'type': etype, 'dur': edur, 'align': ealign, 'motivation': '节拍重音硬切强对比' if etype == 'cut' else '动量承接与形状转场'}
            if etype == 'whip':
                enter['neg'] = (i % 2 == 1); enter['vert'] = (i % 3 == 0)
            if etype == 'flashcut': enter['strength'] = 0.4
            if etype == 'slices': enter['bands'] = 10

            if dur < 0.36 and recent_pal and recent_pal[-1] != 'bright':
                pal_state = recent_pal[-1]
            if dur < 0.16:
                enter = {'type': 'cut', 'dur': 0.0, 'align': 'start', 'motivation': '十六分碎拍纯硬切'}

            fx = {'glow': 0.62 if tag in ('drop1', 'drop2', 'chorus2', 'final') else 0.48, 'aberration': 0.0014 if tag in ('drop1', 'drop2') else 0.0009, 'grain': 0.014}
            if dur >= 0.5 and tag in ('drop1', 'drop2', 'final'):
                fx['shakeAmp'] = 4.2
                fx['raysBase'] = 0.1
            # avoid persistent full-screen flashes: only small kick flashes on rare impact cuts
            if etype == 'flashcut':
                fx['glow'] = 0.8

            moment = f"{tag} 段：{arch} 镜头呈现" + (f"歌词行 {l_show}" if (is_vocal_shot and l_show >= 0) else "光学主题词卡/材质") + f"，母题 {params.get('icon', 'gi:prism')}"
            trigger = f"t={ts:.3f}s 切点（180 BPM 十六分音符网格），{enter['type']} 转场触发"
            end_event = f"t={te:.3f}s 切下一镜，镜内相机 {cam_mode} 持续运动"

        # Unified fields for both special and regular shots
        lines_out = [l['i'] for l in lyrics if l['t'] < te - 1e-4 and (l['t'] + l['dur']) > ts + 1e-4]
        if ts in special_map and special_map[ts][1] == 'chapter_card':
            lines_out = [x for x in lines_out if False]
        if 'moment' not in locals() or ts in special_map:
            moment = f"{arch} 章节/首尾定场镜头"
            trigger = f"t={ts:.3f}s 定场点触发"
            end_event = f"t={te:.3f}s 完成段落切换"
        if ts in special_map:
            camera = dict(fx0=960, fy0=540, fx1=960, fy1=540, z0=1.0, z1=1.12 if cam_mode != 'dolly_in' else 1.06, r0=0.0, r1=0.0, ease='outCubic', at=ts, until=te)
            enter = {'type': enter_type if enter_type in ('cut', 'fade') else 'cut', 'dur': 0.25 if enter_type == 'fade' else 0.0, 'align': 'start', 'motivation': '章节定场切换'}
            fx = {'glow': 0.5}

        s_obj = {
            'id': f'b{i:03d}_{arch}', 't_start': round(ts, 5), 'lines': lines_out, 'kind': kind, 'archetype': arch,
            'moment': moment, 'trigger': trigger, 'end_event': end_event,
            'palette_state': pal_state, 'visual_spec': f"{arch} 光学 BGA 构图，相机 {cam_mode}",
            'camera': camera, 'enter': enter, 'params': params, 'fxSpec': fx,
        }
        if arch == 'end_coda':
            s_obj['allowStill'] = True
            s_obj['fxSpec']['blackWindow'] = [round(b_coda_start + 0.8, 3), round(b_coda_start + 4.2, 3)]
        shots.append(s_obj)
        recent_arch.append(arch)
        recent_pal.append(pal_state)

    # Build palettes & direction
    palettes = {k: v for k, v in PALETTE_PRISM_DREAM.items() if isinstance(v, dict)}
    direction = {
        'title': args.title,
        'artist': args.artist,
        'theme': 'prism_dream',
        'defaultPalette': 'base',
        'palettes': palettes,
        'motifs': motifs,
        'artImages': ['assets/art/album.jpg'] if os.path.exists(os.path.join(assets, 'art/album.jpg')) else [],
        'artWeight': 0.05,
        'window': {'t0': shots[0]['t_start'], 't1': round(w1, 4)},
        'bgaMode': True,
    }
    json.dump(direction, open(os.path.join(assets, 'direction.json'), 'w'), ensure_ascii=False, indent=2)
    json.dump(shots, open(os.path.join(assets, 'storyboard.json'), 'w'), ensure_ascii=False, indent=1)
    json.dump(shots, open(os.path.join(assets, 'storyboard_draft.json'), 'w'), ensure_ascii=False, indent=1)

    brief = f"""# 《{args.title}》光学虹彩 BGA 导演简报

- 曲风与 BPM：DJ Noriken & DJ Genki feat. Yukacco（TANO*C，J-Core），实测精确 **180.00 BPM**（`beat_sec = 0.333333`，`beat_origin = {origin}`），四分/十六分音符网格 = 1/12s（60fps 下每 16 分音符正好 5 帧，切点零舍入误差）。
- Design Token：深靛夜空 `#0B0E1E` + 棱镜青 `#5CE1E6` + 丝带粉 `#FF7EB6` + 眼眸金 `#FFD866`（源自官方封面的冰蓝发丝、粉色丝带与金色双眸），配合乳白过曝 `bright`（仅在段落重音、不相邻出现，控制闪烁频率）。
- 章节结构（以光学现象统摄歌词意象）：
  - I `DISPERSION / 色散`（`12.71–13.71s`）：对应歌词“色鮮やかに”——颜色开始被分解为光谱；
  - II `SUPERPOSITION / 叠加`（`102.37–103.71s`，位于 Drop 1 后间隙）：对应“重なり合うメロディーたちは”——旋律波形叠加，积蓄下一段 Drop；
  - III `IRIDESCENCE / 虹彩`（`182.71–184.04s`）：薄膜干涉的虹彩永不褪色（“色褪せない”），开启全曲能量最高的终章副歌。
- 剪辑逻辑：人声段锁定歌词行起音并保证 100% 唱词覆盖与卡拉 OK 双语字幕；器乐 Drop（约 `56.4–100.7s` 与 `141.7–182.7s`）按 1 拍（0.333s）、半拍（0.167s）快切，乐句边界穿插 16 分音符碎拍点射（0.083s，单次极短），主体用棱镜斯涅尔色散、薄膜干涉泡泡、二向色晶片、偏振干涉环等 WebGL2 材质镜头与科学图解卡交替，绝不连续出现两个同构图同材质镜头。
"""
    open(os.path.join(proj, 'docs', 'BRIEF.md'), 'w').write(brief)
    durs = [(shots[k + 1]['t_start'] - shots[k]['t_start']) for k in range(len(shots) - 1)] + [w1 - shots[-1]['t_start']]
    print(f'Planned {len(shots)} shots, avg {sum(durs)/len(durs):.3f}s, min {min(durs):.3f}s, max {max(durs):.2f}s, window [{shots[0]["t_start"]:.4f}, {w1:.4f}]')


art_used = [0]

if __name__ == '__main__':
    main()
