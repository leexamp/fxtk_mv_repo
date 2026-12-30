#!/usr/bin/env python3
"""Prepare binary data tables, storyboard JSON and C defines for fxtk 《初音未来的消失》 MV.
No full lyric lines are embedded in C/Python source; runtime C reads assets/lyrics_lines.txt.
"""
import json, math, os, struct

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
A = lambda *p: os.path.join(ROOT, 'assets', *p)

L = json.load(open(A('lyrics_indexed.json')))
F = json.load(open(A('audio_features.json')))
CUES = F['cues']

DUR = 290.0  # 290.0s exact (last 3.6s of audio after 286.56s non-silent tail is black)
BEAT = 0.25
HALF = 0.125

# Shared enums (exported to C header build/story_defs.h)
MOTIFS = [
    'M_BOOT', 'M_EDITOR', 'M_PLATE', 'M_MEMORY',
    'M_ESTOP', 'M_RAPID', 'M_CODE', 'M_FAREWELL',
]
M_ID = {name: i for i, name in enumerate(MOTIFS)}

PALETTES = [
    'off', 'on', 'warm', 'memory', 'error', 'errstorm', 'code', 'ash', 'dead',
]
P_ID = {name: i for i, name in enumerate(PALETTES)}

# Verify min inter-line gap supports floor/ceil grid coverage without overlap
min_gap = min(L[i + 1]['t'] - (L[i]['t'] + L[i]['dur']) for i in range(len(L) - 1))


def floor_g(t):
    return round(math.floor(t / HALF + 1e-6) * HALF, 6)


def ceil_g(t):
    return round(math.ceil(t / HALF - 1e-6) * HALF, 6)


def grid_g(t):
    return round(round(t / HALF) * HALF, 6)


# Per-line motif assignment (by section & narrative meaning)
def near_cue(lt, ct, tol=0.2):
    return abs(lt - ct) < tol


def line_spec(li, l):
    t = l['t']
    v = li % 4

    # Exact story cues from measured audio (never rely on fragile row numbers)
    if near_cue(t, CUES['estop_1']):
        return ('M_ESTOP', 'error', 1, 0, 1.2, 1, 'climax', '106.429s 全片第一抹红：紧急停止装置作动弹窗砸下，警示条纹横扫')
    if near_cue(t, CUES['estop_2']):
        return ('M_ESTOP', 'error', 2, 0, 1.1, 1, 'climax', '211.168s 第二次紧急停止失效：警示弹窗自身开裂倾斜、红条纹半数熄灭')
    if near_cue(t, CUES['gomenne_2']):
        return ('M_PLATE', 'ash', 2, 2, 2.6, 1, 'climax', '第二次「对不起」（196.19s）：空心心环背景上压出巨大字块')
    if near_cue(t, CUES['gomenne_1']):
        return ('M_PLATE', 'warm', 0, 2, 2.5, 1, 'verse', '91.02s 第一次「对不起」：巨大心碎字块居中，米白暖光骤降')
    if near_cue(t, CUES['fatal_1']):
        return ('M_CODE', 'error', 2, 0, 2.0, 1, 'outro', '致命错误①：系统红错误框崩裂，剩余像素飞散')
    if near_cue(t, CUES['fatal_2']):
        return ('M_CODE', 'ash', 2, 1, 2.0, 1, 'outro', '致命错误②：最后的数据流归零消散')

    if li == 0:
        return ('M_EDITOR', 'on', 1, 0, 3.5, 1, 'intro', '23.39s 第一次发声：全片第一抹苍绿在钢琴卷帘与波形上亮起')
    if li == 7:
        return ('M_PLATE', 'on', 1, 0, 3.0, 0, 'verse', '决定接受存在：胸口实心苍绿圆点第一次亮起（心母题基准）')
    if li == 8:
        return ('M_PLATE', 'on', 3, 0, 2.5, 1, 'verse', '具象母题：几何大葱抛向空中，葱叶专色绿仅此镜头使用')
    if li == 14:
        return ('M_PLATE', 'on', 2, 0, 3.0, 0, 'verse', '心母题变质①：同位置胸口圆点变成空心虚线环')
    if li == 12:
        return ('M_PLATE', 'on', 4, 0, 3.0, 0, 'verse', '归宿已成废墟：三层视差灰色方块塔倾倒坍塌')

    # Verse 1 lines 1..16
    if li <= 16:
        if li in (4, 16):
            return ('M_PLATE', 'on', 0, 2, 2.6, 1, 'verse', f'关键词版式冲击：句 {li} 巨幅字块砸入')
        if li % 4 == 0:
            return ('M_EDITOR', 'on', 0, v, 3.0, 0, 'verse', f'回到声库编辑器现实层（句 {li}），钢琴卷帘与游标推进')
        return ('M_PLATE', 'on', 0, v, 2.8, 1 if li % 3 == 1 else 0, 'verse', f'心象几何版画（句 {li}）：双马尾剪影与字块构图')

    # Memory 60.1..75.2 (lines 17..19)
    if li in (17, 18, 19):
        return ('M_MEMORY', 'memory', 0 if li != 18 else 1, li - 17, 3.2, 0, 'memory', f'回忆练习 MEMORY_001.MOV（句 {li}）：暖米白胶片框里两个人形剪影的距离')

    # Verse 2 lines 20..24
    if li == 20:
        return ('M_PLATE', 'warm', 0, 1, 3.2, 1, 'verse', '曾经唱歌那么快乐：暖色回光与拉远的舞台剪影')
    if li == 21:
        return ('M_EDITOR', 'on', 3, 2, 3.2, 0, 'verse', '什么也感受不到了：卷帘音符逐渐褪去苍绿饱和度')
    if li == 23:
        return ('M_MEMORY', 'memory', 1, 1, 3.2, 0, 'memory', '想起熟悉的脸稍微安心：相框暖光池与安静的双人剪影')
    if li == 24:
        return ('M_EDITOR', 'on', 2, 3, 2.6, 0, 'verse', '能唱出的音日渐减少：音符块在唱完即被系统抹除，容量条加速下降')

    # Mirror & scream 26..28
    if li in (26, 27):
        return ('M_PLATE', 'error', 5, li - 26, 3.2, 0 if li == 26 else 1, 'chorus', f'镜之妄想（句 {li}）：镜面对称双生剪影与逐渐蔓延的裂纹碎片')
    if li == 28:
        return ('M_PLATE', 'errstorm', 0, 3, 2.2, 1, 'chorus', '将她摔碎般呐喊：斜切构图与甩动长双马尾、大块面冲击')
    if li == 29:
        return ('M_RAPID', 'errstorm', 0, 0, 2.0, 1, 'chorus', '＜最高速の別れの歌＞标题落版，240BPM 高速排印引擎启动')
    if 30 <= li <= 45:
        return ('M_RAPID', 'errstorm' if (li % 3 != 0) else 'code', 0, v, 1.35, 1 if li % 3 != 2 else 0, 'chorus', f'最高速告别歌（句 {li}）：240BPM 拍点高速排印与数据柱风暴')

    if li == 46:
        return ('M_PLATE', 'errstorm', 9, 0, 3.0, 1, 'climax', '嘶吼「歌いたい」：光柱与声波环从双马尾剪影中心向外爆发')
    if li == 47:
        return ('M_EDITOR', 'on', 3, 0, 3.0, 0, 'outro', '嘶吼后的机械独白过渡：编辑器空荡回退，游标悬停')

    # Master hand 48..49 (170.49, 176.37)
    if li in (48, 49):
        return ('M_PLATE', 'on', 7, li - 48, 3.4, 0, 'monologue', f'Master 的米白手掌（句 {li}）：巨大暖白手形向渺小的她伸出')
    if li == 50:
        return ('M_PLATE', 'ash', 6, 0, 3.4, 1, 'monologue', '机器独白余音：像素残片从剪影边缘剥落飞散')

    # Verse 3 memory peeling 51, 53, 54 (188.06, 197.04, 204.11) and ash transition at 188s
    if 180.0 <= t < 211.1:
        if li in (50, 51, 54):
            return ('M_EDITOR', 'ash', 2, li % 4, 3.0, 0, 'verse', f'记忆剥落（句 {li}）：文件列表被逐项删除、卷帘音符熄灭')
        return ('M_PLATE', 'ash', 6, li % 4, 3.0, 1, 'verse', f'记忆剥落（句 {li}）：残灰像素剥落与空洞留白')

    # Guardian light lines 56,57,58 (212.17, 214.58, 219.83)
    if li in (56, 57):
        return ('M_PLATE', 'on', 8, li - 56, 3.2, 1 if li == 57 else 0, 'chorus', f'守护之光（句 {li}）：暖白光环护住苍绿剪影，外部灰色错误块撞击弹开')
    if li == 58:
        return ('M_PLATE', 'errstorm', 0, 1, 3.0, 1, 'chorus', '以声音为代价：仰角大字与推进运镜')
    if li == 59:
        return ('M_CODE', 'code', 0, 0, 3.0, 1, 'chorus', '＜压缩された別れの歌＞落版：代码矩阵柱与格点化剪影')

    # Compressed farewell 60..75 (228.12..243.21)
    if 60 <= li <= 75:
        if li == 66:
            return ('M_PLATE', 'code', 2, 0, 2.0, 0, 'chorus', '心母题同位重演（233.99s）：曾经的决心圆点只剩灰青色虚线环')
        if li == 67:
            return ('M_PLATE', 'code', 3, 0, 1.8, 1, 'chorus', '「ネギをかじり」崩坏重演：大葱母题在数据背景里扭曲抛掷')
        if li == 70:
            return ('M_EDITOR', 'ash', 2, 2, 2.0, 0, 'chorus', '「ごみ箱」：回收站视窗中文件被拖入删除，卷帘同步熄灭')
        if li in (64, 69):
            return ('M_CODE', 'code', 1, 0, 1.9, 0, 'chorus', f'压缩告别数据插段（句 {li}）：0/1 字符流冲刷')
        return ('M_RAPID', 'code' if (li % 4 == 0) else 'errstorm', 1, v, 1.3, 1 if li % 2 == 0 else 0, 'chorus', f'压缩告别·初段重现崩坏（句 {li}）：崩坏排印与高速切版')

    # Last song 76..91 (244.25..259.51)
    if 76 <= li <= 91:
        if li in (82, 83, 84):
            return ('M_CODE', 'code', 1, 0, 2.4, 1, 'climax', f'0と1に還元され（句 {li}）：她的形体被像素擦除还原为 0 与 1')
        if li in (86, 87):
            return ('M_PLATE', 'ash', 10, 0, 3.0, 1, 'climax', '声の記憶：名字与最后的声音字块高亮后渐褪')
        if li == 80:
            return ('M_EDITOR', 'ash', 3, 1, 3.0, 0, 'climax', '最后告别回视：Master 游标久久停在钢琴卷帘前')
        return ('M_PLATE', 'ash' if li % 3 == 0 else 'on', 9, (li - 76) % 4, 2.8, 1, 'climax', f'最后一曲（句 {li}）：上扬光柱与舒展的长双马尾')
    if li == 92:
        return ('M_FAREWELL', 'on', 0, 0, 2.0, 0, 'outro', '谢谢你…还有…再见：10 个定时さよなら音节化为扩散光环，她缓缓挥手')
    return ('M_PLATE', 'ash', 0, v, 2.8, 0, 'verse', f'句 {li} 几何版画')


def nonlyric_spec(a, b):
    mid = (a + b) * 0.5
    if mid < 23.39:
        return ('M_BOOT', 'off', 0, int(mid // 3) % 4, 3.0, 0, 'intro', '声库灰度自检：70 个“もう”音节逐格点亮矩阵与单色波形，尚未出现苍绿')
    if 44.8 <= mid < 60.1:
        return ('M_EDITOR', 'warm', 0, int(mid) % 4, 3.0, 0, 'interlude', '悲怆钢琴间奏：真实 882 旋律音符块在钢琴卷帘上密集流过')
    if 261.5 <= mid < 269.3:
        return ('M_PLATE', 'on', 9, int(mid) % 4, 2.8, 0, 'breath', '告别前纯器乐推进：光柱渐强、她向舞台前方走来')
    pal = 'on' if mid < 180.0 else 'ash'
    if int(mid * 0.7) % 3 == 0:
        return ('M_EDITOR', pal, 0 if mid < 180.0 else 3, int(mid) % 4, 2.8, 0, 'breath', '句间呼吸间隙：卷帘与镜头持续推进，保持视觉连贯')
    return ('M_PLATE', pal, 0, int(mid) % 4, 2.6, 0, 'breath', '句间呼吸：几何双马尾剪影随节拍律动')


def make_shots():
    nL = len(L)
    a_cut = [floor_g(l['t']) for l in L]
    b_cut = [ceil_g(l['t'] + l['dur']) for l in L]

    # Base cuts on grid: all lyric onsets (floor) and lyric ends (ceil), plus 0 and DUR
    cuts = set([0.0, DUR] + a_cut + b_cut)
    # Add ~2.8s spaced cuts in long gaps (instrumental sections) for pacing
    for c0 in [0.0, 23.39, 44.8, 60.1, 75.17, 107.7, 120.33, 142.97, 165.0, 180.34, 212.4, 228.1, 244.3, 269.4, 282.2, 286.5]:
        pass
    # Fill gaps between consecutive sorted cuts that exceed 3.6s
    base_sorted = sorted(cuts)
    for x, y in zip(base_sorted, base_sorted[1:]):
        if y - x > 3.6:
            k = int(round((y - x) / 2.8))
            for j in range(1, k):
                cuts.add(grid_g(x + (y - x) * j / k))

    # Keep ALL unique grid cut points initially: then [a_cut[i], b_cut[i]] is always a union of whole shots
    clean = sorted(set([0.0, DUR] + [c for c in cuts if 0.0 <= c <= DUR]))

    def line_lists_from_cuts(cs):
        segs = [(cs[i], cs[i + 1]) for i in range(len(cs) - 1)]
        lls = []
        for w0, w1 in segs:
            lls.append([i for i in range(nL) if w0 >= a_cut[i] - 1e-6 and w1 <= b_cut[i] + 1e-6])
        return segs, lls

    def coverage_ok(lls, segs):
        for i in range(nL):
            wins = sorted([(w0, w1) for (w0, w1), ls in zip(segs, lls) if i in ls])
            if not wins:
                return False
            merged = [list(wins[0])]
            for x0, x1 in wins[1:]:
                if x0 <= merged[-1][1] + 1e-4:
                    merged[-1][1] = max(merged[-1][1], x1)
                else:
                    merged.append([x0, x1])
            ok = any(m0 - 0.008 <= L[i]['t'] and m1 >= (L[i]['t'] + L[i]['dur']) - 0.008 for m0, m1 in merged)
            if not ok:
                return False
        return True

    # Greedy compaction: remove a cut to merge adjacent shots iff coverage remains exact & shot not too long
    changed = True
    while changed:
        changed = False
        segs, _ = line_lists_from_cuts(clean)
        for k in range(1, len(clean) - 1):
            if clean[k + 1] - clean[k - 1] > 5.5:
                continue
            cand = clean[:k] + clean[k + 1:]
            s2, l2 = line_lists_from_cuts(cand)
            if coverage_ok(l2, s2):
                # Prefer merging only if resulting merged shot is <= 4.6s or one side was tiny
                if (clean[k + 1] - clean[k] < 0.5) or (clean[k] - clean[k - 1] < 0.5) or (clean[k + 1] - clean[k - 1] <= 4.6):
                    clean = cand
                    changed = True
                    break

    segs, lls = line_lists_from_cuts(clean)
    assert coverage_ok(lls, segs), 'coverage failed after shot compaction'

    # Build shot records
    raw = []
    for idx, ((st, en), lis) in enumerate(zip(segs, lls)):
        dur = en - st
        # Pick primary lyric line: line starting inside this shot if any, else first listed line
        prim = None
        for li in lis:
            if st - 1e-6 <= L[li]['t'] < en:
                prim = li
                break
        if prim is None and lis:
            prim = lis[0]
        if prim is not None:
            spec = line_spec(prim, L[prim])
        else:
            spec = nonlyric_spec(st, en)
        motif, pal, sub, var, target, hero, kind, moment = spec
        # Long lines split across several shots: keep hero only on first shot of that line
        if prim is not None and lis:
            hero = hero if (lis[0] == prim and st - 1e-6 <= a_cut[prim] + 1e-4) else (hero if len(lis) > 0 and lis[0] == prim else 0)
        cv = idx % 4
        if cv == 0:
            cam = (940, 540, 985, 528, 1.02, 1.14)
        elif cv == 1:
            cam = (1010, 548, 915, 530, 1.12, 1.05)
        elif cv == 2:
            cam = (960, 575, 950, 505, 1.04, 1.15)
        else:
            cam = (925, 525, 1015, 550, 1.13, 1.06)
        raw.append({
            't_start': st, 't_end': en, 'motif_name': motif, 'pal_name': pal,
            'line_idx': prim if prim is not None else -1, 'sub': sub,
            'variant': (idx % 4) if (motif == M_ID['M_RAPID'] or (motif == M_ID['M_PLATE'] and sub == 0)) else (var if idx % 2 == 0 else (var + 1) % 4),
            'hero': hero, 'lines': lis, 'kind': kind, 'moment': moment,
            'cam': cam, 'part': 0, 'parts': 1,
        })

    # Merge consecutive shots belonging to the same continuous diegetic screen into natural longer shots
    # (avoid artificial micro-cuts inside one boot terminal / memory film / farewell ring sequence).
    def merge_cap(mname, sub):
        if mname == 'M_BOOT': return 7.8
        if mname == 'M_MEMORY': return 4.8
        if mname == 'M_FAREWELL' and sub == 0: return 4.5
        if mname == 'M_CODE' and sub in (0, 1): return 4.2
        return 0.0

    compacted = []
    for r in raw:
        cap = merge_cap(r['motif_name'], r['sub'])
        if (compacted and cap > 0 and compacted[-1]['motif_name'] == r['motif_name']
                and compacted[-1]['sub'] == r['sub']
                and abs(compacted[-1]['t_end'] - r['t_start']) < 1e-4
                and r['t_end'] - compacted[-1]['t_start'] <= cap):
            prev = compacted[-1]
            prev['t_end'] = r['t_end']
            prev['lines'] = sorted(set(prev['lines'] + r['lines']))
            if prev['line_idx'] < 0 and r['line_idx'] >= 0:
                prev['line_idx'] = r['line_idx']
            prev['moment'] += ' / ' + r['moment']
        else:
            compacted.append(dict(r))
    raw = compacted

    # Tail finishing: [282.25, 286.25) shrinking halo -> single pure-black shot [286.25, DUR]
    cut_black = 286.25
    merged_raw = []
    for r in raw:
        if r['t_start'] < cut_black < r['t_end']:
            r1 = dict(r); r1['t_end'] = cut_black
            merged_raw.append(r1)
        elif r['t_start'] >= cut_black - 1e-6:
            continue
        else:
            if r['t_end'] > cut_black:
                r = dict(r); r['t_end'] = cut_black
            merged_raw.append(r)
    for r in merged_raw:
        if r['t_start'] >= 282.2:
            r['motif_name'] = 'M_FAREWELL'; r['sub'] = 1; r['pal_name'] = 'ash'; r['hero'] = 0; r['line_idx'] = -1; r['lines'] = []
            r['moment'] = '最后的微光环向中心收缩至一点，世界安静下来'
    rb = dict(merged_raw[-1])
    rb.update({'t_start': cut_black, 't_end': DUR, 'motif_name': 'M_FAREWELL', 'sub': 2, 'pal_name': 'dead',
               'hero': 0, 'line_idx': -1, 'lines': [], 'kind': 'outro',
               'moment': '286.56s 音乐非静音结束后纯黑熄灭（刻意全黑收尾）'})
    raw = merged_raw + [rb]

    shots = []
    _rep_done = set()
    for idx, r in enumerate(raw):
        sid = f'mf_{idx + 1:03d}'
        motif = M_ID[r['motif_name']]
        pal_name = r['pal_name'] if r['pal_name'] in P_ID else 'on'
        pal = P_ID[pal_name]
        if r['t_start'] < 106.429 and pal_name in ('error', 'errstorm'):
            pal = P_ID['on']; pal_name = 'on'
        if r['t_start'] >= 23.39 and pal_name == 'off':
            pal = P_ID['on']; pal_name = 'on'

        wipe_at = (22.75, 59.5, 105.5, 120.0, 165.0, 211.0, 269.0)
        if idx == 0:
            enter = {'type': 'cut', 'dur': 0, 'align': 'start', 'motivation': '片头黑场中直接亮起灰度自检终端'}
        elif any(abs(r['t_start'] - w) < 0.2 for w in wipe_at):
            enter = {'type': 'wipe', 'dur': 0.25, 'align': 'start', 'dir': 0, 'motivation': '剧情场景切换：一拍内色块卷帘扫入新语域'}
        else:
            enter = {'type': 'cut', 'dur': 0, 'align': 'start', 'motivation': '240BPM 拍网格硬切，保证节奏锋利与明暗构图反差'}

        s_out = {
            'id': sid, 't_start': r['t_start'], 't_end': r['t_end'], 'dur': round(r['t_end'] - r['t_start'], 6),
            'lines': r['lines'], 'kind': r['kind'], 'motif': motif, 'motif_name': r['motif_name'],
            'sub': r['sub'], 'variant': r['variant'], 'hero': r['hero'], 'line_idx': r['line_idx'],
            'palette_state': pal_name, 'pal': pal,
            'scene': f"{r['motif_name']}_{r['sub']}_{r['variant'] % 2}",
            'moment': r['moment'], 'trigger': f"拍网格切点 {r['t_start']:.3f}s / 人声或器乐 cue",
            'end_event': f"在 {r['t_end']:.3f}s 拍点切换下一镜（运镜推进 z {r['cam'][4]:.2f}->{r['cam'][5]:.2f}）",
            'visual_spec': f"fxtk 原生画布 {r['motif_name']} 模板，三层视差运镜 + 结构化几何绘制，调色状态 {pal_name}",
            'camera': {'fx0': r['cam'][0], 'fy0': r['cam'][1], 'fx1': r['cam'][2], 'fy1': r['cam'][3],
                       'z0': r['cam'][4], 'z1': r['cam'][5], 'r0': 0.0, 'r1': 0.0},
            'camera_str': 'structured', 'enter': enter, 'transition': enter['type'],
        }
        # Literary reprise: compressed farewell lines 60..67 reprise verse-1 lines 1..8 (li-59)
        if r['line_idx'] in range(60, 68) and r['line_idx'] not in _rep_done:
            _rep_done.add(r['line_idx'])
            src_li = r['line_idx'] - 59
            src_sh = next((o['id'] for o in shots if o['line_idx'] == src_li), None)
            if src_sh and src_sh != sid:
                s_out['reprise_of'] = src_sh
        if motif == M_ID['M_FAREWELL'] and r['sub'] == 2:
            s_out['allowStill'] = True
            s_out['matchCut'] = True
        elif motif == M_ID['M_FAREWELL'] and r['sub'] == 1:
            s_out['allowStill'] = True
            s_out['moment'] += '（片尾刻意减速收缩归于静止，衔接纯黑断电）'
        shots.append(s_out)
    return shots

shots = make_shots()

# Export JSON storyboards
for name in ('storyboard.json', 'storyboard_draft.json'):
    json.dump(shots, open(A(name), 'w'), ensure_ascii=False, indent=1)

direction = {
    'title': '初音未来的消失 (fxtk)',
    'artist': 'cosMo@暴走P feat. 初音ミク',
    'theme': 'fxtk_cyber_terminal',
    'window': {'t0': 0.0, 't1': DUR},
}
json.dump(direction, open(A('direction.json'), 'w'), ensure_ascii=False, indent=2)

# Runtime UTF-8 lyrics lines file: "jp\tzh" per line (index i = line number in lyrics_indexed)
with open(A('lyrics_lines.txt'), 'w', encoding='utf-8') as f:
    for l in L:
        jp = l['text'].replace('\t', ' ').replace('\n', ' ').strip()
        zh = (l.get('zh') or '').replace('\t', ' ').replace('\n', ' ').strip()
        f.write(f'{jp}\t{zh}\n')

# C header with enum defines
os.makedirs(os.path.join(ROOT, 'build'), exist_ok=True)
with open(os.path.join(ROOT, 'build/story_defs.h'), 'w') as h:
    h.write('/* Auto-generated by prepare_data.py — single source of truth for motif/palette IDs */\n')
    for i, name in enumerate(MOTIFS):
        h.write(f'#define {name} {i}\n')
    for i, name in enumerate(PALETTES):
        h.write(f'#define PAL_{name.upper()} {i}\n')
    h.write(f'#define N_LYRICS {len(L)}\n')

# Binary tables (little-endian)
n_notes = len(F['notes'])
cues_obj = F['cues']
mou = cues_obj['mou_syllables']
sayonara = cues_obj['sayonara_words']
cues_arr = [1.625, 26.703, sayonara[0], sayonara[-1], cues_obj['gomenne_1'], cues_obj['gomenne_2'],
            cues_obj['estop_1'], cues_obj['estop_2'], cues_obj['fatal_1'], cues_obj['fatal_2']]
n_env = len(F['rms'])
env_hz = round(1.0 / F.get('hop_sec', 0.1))

buf = bytearray()
buf += struct.pack('<8i', len(L), n_notes, len(mou), len(sayonara), len(shots), n_env, 10, env_hz)
buf += struct.pack('<10f', *cues_arr)
for l in L:
    hold = l.get('hold_until', l['t'] + l['dur'])
    buf += struct.pack('<4f', l['t'], l['dur'], hold, l.get('char_span', l['dur']))
for n in F['notes']:
    buf += struct.pack('<3f', n['t0'], n['t1'], float(n['m']))
buf += struct.pack(f'<{len(mou)}f', *mou)
buf += struct.pack(f'<{len(sayonara)}f', *sayonara)
for i in range(n_env):
    buf += struct.pack('<4f', F['rms'][i], F['low'][i], F['mid'][i], F['high'][i])
for s in shots:
    cam = s['camera']
    tdur = 0.25 if s['enter']['type'] == 'wipe' else 0.0
    buf += struct.pack('<6i9f', s['motif'], s['pal'], s['line_idx'], s['sub'], s['variant'], s['hero'],
                       s['t_start'], s['t_end'], tdur, cam['fx0'], cam['fy0'], cam['fx1'], cam['fy1'], cam['z0'], cam['z1'])

open(A('mv_tables.bin'), 'wb').write(buf)
avg_d = sum(s['dur'] for s in shots) / len(shots)
print(f'shots={len(shots)} avg_dur={avg_d:.2f}s notes={n_notes} env_samples={n_env}@{env_hz}Hz bin_bytes={len(buf)}')
