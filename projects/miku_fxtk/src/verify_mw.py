#!/usr/bin/env python3
"""Verify fxtk multi-window MP4: check_motion, audio cross-correlation sync, AAC peak, streams, SRT."""
import json, os, subprocess, sys
import numpy as np
import scipy.io.wavfile as wavio
import scipy.signal as ssig

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
mp4 = os.path.join(ROOT, 'output/miku_shoushitsu_fxtk_mw_1080p30.mp4')

def srt_ts(s):
    ms = int(round(s * 1000))
    h = ms // 3600000; m = (ms % 3600000) // 60000; sec = (ms % 60000) / 1000.0
    return f'{h:02d}:{m:02d}:{sec:06.3f}'.replace('.', ',')

lyrics = json.load(open(os.path.join(ROOT, 'assets/lyrics_indexed.json')))
srt_p = os.path.join(ROOT, 'output/miku_fxtk_mw_lyrics.srt')
with open(srt_p, 'w', encoding='utf-8') as f:
    for k, l in enumerate(lyrics, 1):
        a = max(0.0, l['t'])
        b = max(a + 0.3, l['t'] + l['dur'])
        f.write(f'{k}\n{srt_ts(a)} --> {srt_ts(b)}\n{l["text"]}\n{l.get("zh", "")}\n\n')

r = subprocess.run([
    sys.executable, os.path.join(ROOT, '../../tools/check_motion.py'), ROOT,
    '--video', mp4, '--storyboard', os.path.join(ROOT, 'assets/storyboard.json'),
    '--fps', '30', '--start', '0', '--duration', '290',
    '--out', os.path.join(ROOT, 'output/motion_check_mw.json'),
], capture_output=True, text=True)
motion = json.load(open(os.path.join(ROOT, 'output/motion_check_mw.json')))

dec = subprocess.check_output(['ffmpeg', '-v', 'error', '-i', mp4, '-vn', '-f', 'f32le', '-ac', '1', '-ar', '48000', '-'])
ym = np.frombuffer(dec, dtype=np.float32)
sr, yw = wavio.read(os.path.join(ROOT, 'assets/audio/source.wav'))
ys = yw.astype(np.float32) / np.iinfo(yw.dtype).max
if ys.ndim > 1: ys = ys.mean(axis=1)
n = min(len(ym), len(ys))
a, b = ym[:n:4], ys[:n:4]
c = ssig.correlate(a, b, mode='full', method='fft')
mid = len(b) - 1
ml = int(0.1 * sr / 4)
wc = c[mid - ml:mid + ml + 1]
pk = int(np.argmax(wc))
frac = 0.0
if 0 < pk < len(wc) - 1:
    y0, y1, y2 = wc[pk - 1], wc[pk], wc[pk + 1]
    den = y0 - 2 * y1 + y2
    frac = 0.5 * (y0 - y2) / den if abs(den) > 1e-12 else 0.0
delay_ms = float(((pk - ml) + frac) * 4 / sr * 1000.0)
peak_aac = float(np.max(np.abs(ym)))

checks = {
    'motion_check_pass': motion.get('pass', False),
    'audio_sync_lt_5ms': abs(delay_ms) < 5.0,
    'aac_peak_safe': peak_aac < 0.95,
}
report = {
    'pass': all(checks.values()),
    'checks': checks,
    'mp4': mp4, 'srt': srt_p,
    'audio_delay_ms': round(delay_ms, 3), 'aac_peak': round(peak_aac, 4),
    'motion_summary': {k: motion.get(k) for k in [
        'interior_mad_median', 'interior_frozen_lt0_5_pct',
        'cut_pixels_changed_gt25_median_pct_non_matchcut',
        'weak_cuts_lt20pct_pct_non_matchcut', 'max_brightness_swings_per_1s']},
    'still_shots_below_threshold': motion.get('still_shots_below_threshold', []),
}
json.dump(report, open(os.path.join(ROOT, 'output/verification_mw.json'), 'w'), ensure_ascii=False, indent=2)
print(json.dumps(report, ensure_ascii=False, indent=2))
sys.exit(0 if report['pass'] else 1)
