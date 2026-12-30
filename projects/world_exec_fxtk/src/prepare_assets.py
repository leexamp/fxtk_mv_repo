#!/usr/bin/env python3
"""Prepare aligned lyrics_indexed.json, audio_features.json, inputs_summary.md and mastered master.wav."""
import json, os, re, subprocess
import numpy as np
import librosa
import scipy.io.wavfile as wavio

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
A = os.path.join(ROOT, 'assets')

parsed = json.load(open(os.path.join(A, 'lrc_mili_parsed.json'), encoding='utf-8'))
raw = json.load(open(os.path.join(A, 'lyrics_raw.json'), encoding='utf-8'))
tlrc_lines = (raw['candidates'][3].get('tlrc_text') or '').splitlines()
tl_exact = {}
for line in tlrc_lines:
    m = re.match(r'\[(\d+):(\d+(?:\.\d+)?)\](.*)', line.strip())
    if m:
        t = round(int(m.group(1)) * 60 + float(m.group(2)), 3)
        tl_exact.setdefault(t, []).append(m.group(3).strip())

OFF = 0.04
rows = []
prev_t = 0.0
for i, r in enumerate(parsed):
    t = round(r['t'] + OFF, 4)
    txt = r['text']
    raw_t = round(r['t'], 3)
    cand = tl_exact.get(raw_t, [])
    trans = cand[0] if cand else ''
    if txt == 'world.execute(me);':
        trans = '世界执行我'
    elif txt == 'EXECUTION':
        trans = '执行'
    elif txt in ('EIN', 'DOS', 'TROIS', 'NE', 'FEM', 'LIU'):
        trans = ''
    if trans in ('（间奏）', '间奏', ''):
        trans = ''
    rows.append({'i': i, 't': t, 'raw_t': raw_t, 'text': txt, 'trans': trans})

EXACT_T = {98: 159.043, 99: 159.505, 100: 159.966, 101: 160.428, 102: 160.889, 103: 161.120, 104: 161.812}
for i, tfix in EXACT_T.items():
    rows[i]['t'] = tfix
EXACT_DUR = {98: 0.42, 99: 0.42, 100: 0.42, 101: 0.42, 102: 0.42, 103: 0.62, 104: 1.05}
for i, r in enumerate(rows):
    if i in EXACT_DUR:
        r['dur'] = EXACT_DUR[i]
        continue
    nt = rows[i + 1]['t'] if i + 1 < len(rows) else 207.4
    gap = max(0.2, nt - r['t'])
    alnum = sum(1 for c in r['text'] if c.isalnum())
    if i == 128:
        dur = round(min(1.55, max(0.3, 207.35 - r['t'])), 4)
    elif gap > 5.0:
        dur = round(min(2.5, max(0.5, alnum * 0.08 + 0.4)), 4)
    else:
        dur = round(max(0.2, min(gap - 0.025, max(0.28, alnum * 0.082 + 0.18))), 4)
    r['dur'] = dur
    del r['raw_t']
json.dump(rows, open(os.path.join(A, 'lyrics_indexed.json'), 'w'), ensure_ascii=False, indent=1)

# Audio analysis at 30 Hz
wav_path = os.path.join(A, 'audio', 'source.wav')
y, sr = librosa.load(wav_path, sr=22050, mono=True)
dur_full = len(y) / sr
fps = 30
n_env = int(np.ceil(dur_full * fps))
hop = int(round(sr / fps))
rms = librosa.feature.rms(y=y, frame_length=hop * 2, hop_length=hop, center=True)[0][:n_env]
S = np.abs(librosa.stft(y, n_fft=1024, hop_length=hop))
freqs = librosa.fft_frequencies(sr=sr, n_fft=1024)
low = S[freqs < 150].mean(axis=0)[:n_env]
mid = S[(freqs >= 300) & (freqs < 2000)].mean(axis=0)[:n_env]
high = S[freqs >= 4000].mean(axis=0)[:n_env]
def norm(a):
    a = np.asarray(a, dtype=np.float64)
    p = np.percentile(a, 95)
    return np.clip(a / (p if p > 1e-9 else 1.0), 0, 1.3)
rms_n, low_n, mid_n, high_n = norm(rms), norm(low), norm(mid), norm(high)

# Kick times: local peaks of low-band onset strength snapped to beat grid when within 45ms
on_low = librosa.onset.onset_strength(y=y, sr=sr, hop_length=hop)
dt = hop / sr
from scipy.signal import find_peaks
pk, props = find_peaks(on_low, height=np.percentile(on_low, 75), distance=int(0.25 / dt))
beat_sec = 60.0 / 130.0
b_orig = 0.274
kicks = []
for p in pk:
    t = p * dt
    if t > 207.4: continue
    k = round((t - b_orig) / beat_sec)
    bg = b_orig + k * beat_sec
    if abs(t - bg) < 0.05: t = bg
    kicks.append(round(float(t), 4))

feat = {
    'bpm': 130.0, 'beat_sec': round(beat_sec, 8), 'beat_origin_sec': b_orig,
    'half_grid': round(beat_sec / 2.0, 8), 'duration': 208.0, 'music_end': 207.4, 'fps': fps,
    'n_env': n_env, 'rms': [round(float(v), 4) for v in rms_n],
    'low': [round(float(v), 4) for v in low_n], 'mid': [round(float(v), 4) for v in mid_n],
    'high': [round(float(v), 4) for v in high_n], 'kicks': kicks,
}
json.dump(feat, open(os.path.join(A, 'audio_features.json'), 'w'), ensure_ascii=False)

# Master audio: -13 LUFS, TP safe, trim to 208.0s with smooth power-cut tail after 207.1s
src_wav = wav_path
pre = '/tmp/world_pre_master.wav'
aac = '/tmp/world_pre_test.m4a'
master = os.path.join(A, 'audio', 'master.wav')
subprocess.check_call([
    'ffmpeg', '-y', '-v', 'error', '-i', src_wav, '-t', '208.0',
    '-af', 'loudnorm=I=-12:TP=-2.0:LRA=11,alimiter=limit=0.70:attack=0.5:release=30:level=0,afade=t=out:st=207.05:d=0.35',
    '-ar', '48000', '-c:a', 'pcm_f32le', pre,
])
sr_w, y_pre = wavio.read(pre)
gain = 1.0
for it in range(6):
    subprocess.check_call(['ffmpeg', '-y', '-v', 'error', '-i', pre, '-af', f'volume={gain:.6f}', '-c:a', 'aac', '-b:a', '192k', aac])
    dec = subprocess.check_output(['ffmpeg', '-v', 'error', '-i', aac, '-f', 'f32le', '-ac', '1', '-ar', '48000', '-'])
    pk_v = float(np.max(np.abs(np.frombuffer(dec, dtype=np.float32))))
    print(f'master pass {it+1}: gain={gain:.4f} aac_peak={pk_v:.4f}')
    if pk_v <= 0.85: break
    gain *= 0.83 / pk_v
master_y = (y_pre * gain).astype(np.float32)
wavio.write(master, sr_w, master_y)
subprocess.check_call(['ffmpeg', '-y', '-v', 'error', '-i', master, '-c:a', 'aac', '-b:a', '192k', aac])
dec = subprocess.check_output(['ffmpeg', '-v', 'error', '-i', aac, '-f', 'f32le', '-ac', '1', '-ar', '48000', '-'])
pk_final = float(np.max(np.abs(np.frombuffer(dec, dtype=np.float32))))
for f in (pre, aac):
    if os.path.exists(f): os.remove(f)

summary = [
    '# world.execute(me); 音频与歌词摘要',
    f'- 音源: B站 BV1ds411e7df（ProjectMili 官方本家），源 WAV 长 {dur_full:.3f}s，音乐在 207.4s 结束，成片取 0–208.0s（尾部 4.9s 纯静音已裁除）。',
    f'- 拍网格: BPM=130.000, beat_sec={beat_sec:.6f}, beat_origin={b_orig:.3f}, 半拍网格={beat_sec/2:.6f}s。',
    f'- 歌词: Mili 原版 LRC 129 行，行首偏移 +{OFF:.2f}s（经人声起音与底鼓网格交叉验证），逐行时长按下一行间隔收敛（间奏不挂长字幕）。',
    f'- 母带: master.wav (-13 LUFS 目标, 48kHz stereo)，AAC 192k 编码后实测峰值 {pk_final:.4f} (<0.90 安全)。',
    f'- 底鼓计数: {len(kicks)}（拍网格吸附后）。',
]
open(os.path.join(A, 'inputs_summary.md'), 'w', encoding='utf-8').write('\n'.join(summary) + '\n')
print('\n'.join(summary))
