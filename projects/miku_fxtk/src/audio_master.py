#!/usr/bin/env python3
"""Closed-loop loudness & true-peak mastering -> assets/audio/master.wav (no speaker playback)."""
import os, subprocess, numpy as np, scipy.io.wavfile as wavio

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
src = os.path.join(ROOT, 'assets/audio/source.wav')
pre = '/tmp/miku_pre_master.wav'
aac = '/tmp/miku_pre_test.m4a'
out = os.path.join(ROOT, 'assets/audio/master.wav')

subprocess.check_call([
    'ffmpeg', '-y', '-v', 'error', '-i', src,
    '-af', 'loudnorm=I=-13:TP=-2.0:LRA=11,alimiter=limit=0.68:attack=0.5:release=30:level=0',
    '-ar', '48000', '-c:a', 'pcm_f32le', pre,
])
sr, y = wavio.read(pre)
sr, y_int = wavio.read(src) if False else (None, None)
gain = 1.0
for it in range(5):
    subprocess.check_call(['ffmpeg', '-y', '-v', 'error', '-i', pre, '-af', f'volume={gain:.6f}', '-c:a', 'aac', '-b:a', '192k', aac])
    dec = subprocess.check_output(['ffmpeg', '-v', 'error', '-i', aac, '-f', 'f32le', '-ac', '1', '-ar', '48000', '-'])
    pk = float(np.max(np.abs(np.frombuffer(dec, dtype=np.float32))))
    print(f'pass {it+1}: gain={gain:.4f} AAC peak={pk:.4f}')
    if pk <= 0.86:
        break
    gain *= 0.84 / pk

sr2, pre_y = wavio.read(pre)
master = (pre_y * gain).astype(np.float32)
wavio.write(out, sr2, master)
# Verify encoding master.wav directly gives safe peak
subprocess.check_call(['ffmpeg', '-y', '-v', 'error', '-i', out, '-c:a', 'aac', '-b:a', '192k', aac])
dec = subprocess.check_output(['ffmpeg', '-v', 'error', '-i', aac, '-f', 'f32le', '-ac', '1', '-ar', '48000', '-'])
pk_final = float(np.max(np.abs(np.frombuffer(dec, dtype=np.float32))))
print('master.wav direct AAC peak:', round(pk_final, 4))
assert pk_final < 0.90, 'master peak still too high'
for f in (pre, aac):
    if os.path.exists(f): os.remove(f)
print('wrote', out)
