#!/usr/bin/env python3
"""Prepare gouzhi_fxtk lyrics_indexed.json, audio_features.json, inputs_summary.md, master.wav."""
import json, os, re, subprocess
import numpy as np
import librosa
import scipy.io.wavfile as wavio

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
A = os.path.join(ROOT, 'assets')
d = json.load(open(os.path.join(A, 'lyrics_raw.json'), encoding='utf-8'))
lrc = d['candidates'][2]['lrc_text']
rows = []
for line in lrc.splitlines():
    m = re.search(r'\[(\d+):(\d+(?:\.\d+)?)\](.*)', line.strip())
    if not m: continue
    t = int(m.group(1)) * 60 + float(m.group(2))
    txt = m.group(3).strip()
    if not txt or '：' in txt[:8] or txt.startswith('作') or txt.startswith('词'): continue
    rows.append({'i': len(rows), 't': round(t, 4), 'text': txt, 'trans': ''})

MUSIC_END = 180.8
DUR = 181.2
for i, r in enumerate(rows):
    nt = rows[i + 1]['t'] if i + 1 < len(rows) else MUSIC_END
    gap = max(0.3, nt - r['t'])
    nch = len(r['text'])
    if gap > 6.0:
        r['dur'] = round(min(2.8, max(0.6, nch * 0.26 + 0.2)), 4)
    else:
        r['dur'] = round(max(0.4, min(gap - 0.03, nch * 0.25 + 0.25)), 4)
json.dump(rows, open(os.path.join(A, 'lyrics_indexed.json'), 'w'), ensure_ascii=False, indent=1)

y, sr = librosa.load(os.path.join(A, 'audio/source.wav'), sr=22050, mono=True)
fps = 30
hop = int(round(sr / fps))
n_env = int(np.ceil(len(y) / sr * fps))
rms = librosa.feature.rms(y=y, frame_length=hop * 2, hop_length=hop)[0][:n_env]
S = np.abs(librosa.stft(y, n_fft=1024, hop_length=hop))
freqs = librosa.fft_frequencies(sr=sr, n_fft=1024)
low = S[freqs < 150].mean(axis=0)[:n_env]
mid = S[(freqs >= 300) & (freqs < 2000)].mean(axis=0)[:n_env]
high = S[freqs >= 4000].mean(axis=0)[:n_env]
def norm(a):
    p = np.percentile(a, 95)
    return np.clip(np.asarray(a, dtype=np.float64) / (p if p > 1e-9 else 1.0), 0, 1.3)
BEAT = 0.5293333
ORIG = 0.3565
on_low = librosa.onset.onset_strength(y=y, sr=sr, hop_length=hop)
from scipy.signal import find_peaks
pk, _ = find_peaks(on_low, height=np.percentile(on_low, 74), distance=int(0.28 / (hop / sr)))
kicks = []
for p in pk:
    t = p * (hop / sr)
    if t > MUSIC_END: continue
    k = round((t - ORIG) / BEAT)
    bg = ORIG + k * BEAT
    if abs(t - bg) < 0.055: t = bg
    kicks.append(round(float(t), 4))
feat = {
    'bpm': 113.35, 'beat_sec': BEAT, 'beat_origin_sec': ORIG, 'half_grid': BEAT / 2,
    'duration': DUR, 'music_end': MUSIC_END, 'fps': fps, 'n_env': n_env,
    'rms': [round(float(v), 4) for v in norm(rms)], 'low': [round(float(v), 4) for v in norm(low)],
    'mid': [round(float(v), 4) for v in norm(mid)], 'high': [round(float(v), 4) for v in norm(high)],
    'kicks': kicks,
}
json.dump(feat, open(os.path.join(A, 'audio_features.json'), 'w'), ensure_ascii=False)

src_wav = os.path.join(A, 'audio/source.wav')
pre = '/tmp/gz_pre_master.wav'; aac = '/tmp/gz_pre_test.m4a'
master = os.path.join(A, 'audio/master.wav')
subprocess.check_call([
    'ffmpeg', '-y', '-v', 'error', '-i', src_wav, '-t', str(DUR),
    '-af', 'loudnorm=I=-12:TP=-2.0:LRA=11,alimiter=limit=0.70:attack=0.5:release=30:level=0,afade=t=out:st=180.2:d=0.9',
    '-ar', '48000', '-c:a', 'pcm_f32le', pre,
])
sr_w, y_pre = wavio.read(pre)
gain = 1.0
for it in range(6):
    subprocess.check_call(['ffmpeg', '-y', '-v', 'error', '-i', pre, '-af', f'volume={gain:.6f}', '-c:a', 'aac', '-b:a', '192k', aac])
    dec = subprocess.check_output(['ffmpeg', '-v', 'error', '-i', aac, '-f', 'f32le', '-ac', '1', '-ar', '48000', '-'])
    pk_v = float(np.max(np.abs(np.frombuffer(dec, dtype=np.float32))))
    if pk_v <= 0.85: break
    gain *= 0.83 / pk_v
wavio.write(master, sr_w, (y_pre * gain).astype(np.float32))
for f in (pre, aac):
    if os.path.exists(f): os.remove(f)

summary = [
    '# 勾指起誓 音频与歌词摘要',
    f'- 音源: ilem 官方本家 B站 BV1Jb411U7u2（洛天依 V3 原版），源长 183.701s，音乐 180.8s 淡出，实时循环时长 181.2s。',
    f'- 拍网格: BPM≈113.35, beat_sec={BEAT:.7f}, beat_origin={ORIG:.4f}, 半拍网格={BEAT/2:.6f}s。',
    f'- 歌词: 官方 LRC（网易 id=1995758478）40 句有效词（剔除 4 个间奏空标记），LRC 行首与实测起音误差 ~20ms 直接用原时间。',
    f'- 母带: master.wav (-12 LUFS 目标 + 限幅闭环, AAC 峰值 {pk_v:.3f} 或低于 0.85)。',
]
open(os.path.join(A, 'inputs_summary.md'), 'w', encoding='utf-8').write('\n'.join(summary) + '\n')
print('\n'.join(summary))
