#!/usr/bin/env python3
"""D74: reproduce the belfry bell toll from the supplied licensed MP3.

  python3 recomp/tools/local/prepare_bell_audio.py SOURCE.mp3 recomp/assets/audio/bell-toll.wav

Source: "Creepy Bell Fx" by IdoBerg (Pixabay Content License), the local copy
research/idoberg-creepy-bell-fx-246592.mp3. Needs FFmpeg and NumPy; the
normal build uses the finished WAV and needs neither.

The source is 3.5 s of 44.1 kHz stereo whose channels are anti-correlated
(a mono fold loses about 5 dB and thins the body), and its ring is cut off
at about -23 dB. The edit:
  1. the right channel alone (the fullest single channel);
  2. the 25 ms lead-in trimmed to 4 ms before the strike;
  3. a 55 Hz high-pass (two one-pole stages) against rumble;
  4. the ring continued past the cut: the 48 strongest partials of the last
     1.2 s, each with its own measured decay, fitted by least squares over
     the last 0.5 s before the cut and continued for 3 s, plus a noise layer
     shaped like the fit's residual (fixed seed), crossfaded over 120 ms;
  5. a 0.6 s raised-cosine release at the end;
  6. peak normalized to -3 dBFS, 16-bit with TPDF dither (fixed seed).
"""
import hashlib
import json
import subprocess
import sys
import wave
from pathlib import Path

import numpy as np

RATE = 44100
PEAK_DBFS = -3.0
EXTEND_SECONDS = 3.0


def one_pole_highpass(x, fc):
    a = np.exp(-2 * np.pi * fc / RATE)
    y = np.empty_like(x)
    px = py = 0.0
    for i, v in enumerate(x):
        py = a * (py + v - px)
        px = v
        y[i] = py
    return y


def partial_amplitude(sig, f):
    t = np.arange(len(sig)) / RATE
    return 2 * abs((sig * np.exp(-2j * np.pi * f * t)).mean())


def main():
    source, output = map(Path, sys.argv[1:3])
    raw = subprocess.check_output(['ffmpeg', '-v', 'error', '-i', str(source), '-ar', str(RATE),
                                   '-f', 'f32le', '-ac', '2', '-'])
    st = np.frombuffer(raw, dtype='<f4').astype(np.float64).reshape(-1, 2)
    left, right = st[:, 0], st[:, 1]
    corr = float(np.corrcoef(left, right)[0, 1])
    m = right.copy()
    onset = int(np.argmax(np.abs(m) > 0.01))
    m = m[max(0, onset - int(0.004 * RATE)):]
    m = one_pole_highpass(one_pole_highpass(m, 55.0), 55.0)

    cut = len(m) - int(0.03 * RATE)           # before the source's own 20 ms fade
    window = int(0.5 * RATE)
    seg = m[cut - window:cut]
    t = np.arange(window) / RATE
    long_window = int(1.2 * RATE)
    lw = m[cut - long_window:cut] * np.hanning(long_window)
    spectrum = np.abs(np.fft.rfft(lw))
    freqs = np.fft.rfftfreq(long_window, 1 / RATE)
    peaks = []
    for i in np.argsort(spectrum)[::-1]:
        if freqs[i] < 60 or freqs[i] > 6000:
            continue
        if all(abs(freqs[i] - p) > 12 for p in peaks):
            peaks.append(float(freqs[i]))
        if len(peaks) >= 48:
            break
    taus, cols = [], []
    for f in peaks:
        starts = range(int(1.0 * RATE), cut - int(0.2 * RATE), int(0.1 * RATE))
        amps = np.array([partial_amplitude(m[s:s + int(0.2 * RATE)], f) for s in starts]) + 1e-9
        k = np.polyfit([s / RATE for s in starts], np.log(amps), 1)[0]
        tau = float(np.clip(-1 / k if k < 0 else 3.0, 0.4, 3.5))
        taus.append(tau)
        d = np.exp(-(t - t[-1]) / tau)
        cols += [np.cos(2 * np.pi * f * t) * d, np.sin(2 * np.pi * f * t) * d]
    basis = np.array(cols).T
    coef, *_ = np.linalg.lstsq(basis, seg, rcond=None)
    residual = seg - basis @ coef
    ext = int(EXTEND_SECONDS * RATE)
    te = np.arange(window, window + ext) / RATE
    tail = np.zeros(ext)
    for j, (f, tau) in enumerate(zip(peaks, taus)):
        tail += (coef[2 * j] * np.cos(2 * np.pi * f * te) + coef[2 * j + 1] * np.sin(2 * np.pi * f * te)) * np.exp(-(te - t[-1]) / tau)
    xf = int(0.12 * RATE)
    ramp = np.linspace(0, 1, xf)
    out = np.concatenate([m[:cut], np.zeros(ext)])
    out[cut - xf:cut] = m[cut - xf:cut] * (1 - ramp) + (basis @ coef)[-xf:] * ramp
    out[cut:cut + ext] += tail
    rng = np.random.default_rng(7)
    n = ext + xf
    shape = np.abs(np.fft.rfft(residual * np.hanning(len(residual))))
    shape = np.interp(np.fft.rfftfreq(n, 1 / RATE), np.fft.rfftfreq(len(residual), 1 / RATE), shape)
    noise = np.fft.irfft(shape * np.exp(2j * np.pi * rng.random(len(shape))), n)
    noise *= np.std(residual) / np.std(noise)
    noise *= np.exp(-np.arange(n) / RATE / 1.1)
    fade_in = np.ones(n)
    fade_in[:xf] = ramp
    out[cut - xf:cut - xf + n] += noise * fade_in
    release = int(0.6 * RATE)
    out[-release:] *= np.cos(np.linspace(0, np.pi / 2, release)) ** 2
    gain = 10 ** (PEAK_DBFS / 20) / np.max(np.abs(out))
    out *= gain
    dither = (np.random.default_rng(11).random(len(out)) - np.random.default_rng(12).random(len(out))) / 32768
    values = np.clip(np.round((out + dither) * 32767), -32768, 32767).astype('<i2')
    values[0] = 0
    values[-1] = 0
    with wave.open(str(output), 'wb') as wav:
        wav.setparams((1, 2, RATE, 0, 'NONE', 'not compressed'))
        wav.writeframes(values.tobytes())
    v = values.astype(np.float64) / 32768
    hop = int(0.1 * RATE)
    loudest = max(np.sqrt(np.mean(v[i:i + hop] ** 2)) for i in range(0, len(v) - hop, hop // 2))
    manifest = {
        'source': source.name, 'source_sha256': hashlib.sha256(source.read_bytes()).hexdigest(),
        'source_url': 'https://pixabay.com/sound-effects/film-special-effects-creepy-bell-fx-246592/',
        'creator': 'IdoBerg', 'title': 'Creepy Bell Fx',
        'license': 'Pixabay Content License', 'license_url': 'https://pixabay.com/service/license-summary/',
        'license_checked': '2026-12-20',
        'source_channel_correlation': round(corr, 3),
        'processing': 'right channel; lead-in trimmed to 4 ms; 55 Hz high-pass (two one-pole stages); '
                      'ring continued 3 s from 48 fitted partials plus a residual-shaped noise layer '
                      '(120 ms crossfade); 0.6 s raised-cosine release; peak -3 dBFS; TPDF dither',
        'partials_hz': [round(p, 1) for p in sorted(peaks)[:12]],
        'frames': int(len(values)), 'sample_rate': RATE, 'channels': 1,
        'duration_seconds': round(len(values) / RATE, 4), 'gain_db': round(20 * np.log10(gain), 2),
        'peak_dbfs': round(20 * np.log10(np.max(np.abs(v))), 2),
        'rms_dbfs': round(20 * np.log10(np.sqrt(np.mean(v ** 2))), 2),
        'loudest_100ms_dbfs': round(20 * np.log10(loudest), 2),
        'asset_sha256': hashlib.sha256(output.read_bytes()).hexdigest(),
        'use': 'Modified belfry bell toll embedded as part of the game (D74); not standalone stock audio.'}
    output.with_suffix('.json').write_text(json.dumps(manifest, indent=2) + '\n')
    print(json.dumps(manifest, indent=2))


if __name__ == '__main__':
    main()
