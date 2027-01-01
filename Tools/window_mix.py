"""Compare 16-bit rehearsal mixes at elapsed recording offsets, including pauses.

Cut equal stationary intervals more than a second after any latch or menu change.
Use matched outing times, pose and volume. 'repeat' duplicates the closed route.
Use only A.wav and B.wav for listening, keeping report.json private until scored.
"""
from argparse import ArgumentParser
from array import array
import json
import math
from pathlib import Path
import random
import sys
import wave

REQUIRED = ('closed', 'open', 'paused', 'muted', 'recovered')
OPTIONAL = ('repeat', 'reclosed', 'reopened', 'outdoor')
QUIET = ('paused', 'muted')


def _read(path, start, duration):
    if not math.isfinite(start) or start < 0:
        raise ValueError('Invalid recording offset')
    with wave.open(str(path), 'rb') as wav:
        channels, rate = wav.getnchannels(), wav.getframerate()
        if wav.getsampwidth() != 2 or not rate:
            raise ValueError('Expected 16-bit PCM')
        first, count = round(start * rate), round(duration * rate)
        if count < 1 or first + count > wav.getnframes():
            raise ValueError('Window outside recording')
        wav.setpos(first)
        samples = array('h', wav.readframes(count))
        if sys.byteorder != 'little':
            samples.byteswap()
        if len(samples) != channels * count:
            raise ValueError('Truncated window')
        return (channels, rate), samples


def _db(amplitude):
    # Use JSON null for digital silence.
    return 20 * math.log10(amplitude / 32768) if amplitude else None


def _measure(samples, channels, rate):
    peak = max(map(abs, samples))
    if peak >= 32767:
        raise ValueError('Possible clipping at PCM rail')
    # Simple 250 Hz low-pass per channel for comparing repeated takes.
    weight = 1 - math.exp(-2 * math.pi * 250 / rate)
    low = [0.] * channels
    energy = bass = 0.
    for i, sample in enumerate(samples):
        c = i % channels
        low[c] += weight * (sample - low[c])
        bass += low[c] ** 2
        energy += sample ** 2
    return dict(peak_dbfs=_db(peak), rms_dbfs=_db(math.sqrt(energy / len(samples))),
                low_dbfs=_db(math.sqrt(bass / len(samples))))


def compare(takes, output, duration=1., seed=None):
    """Map state names to (WAV path, elapsed seconds). Write a fresh blind pair."""
    if not math.isfinite(duration) or duration <= 0:
        raise ValueError('Invalid duration')
    if set(REQUIRED) - takes.keys() or takes.keys() - set(REQUIRED + OPTIONAL):
        raise ValueError('Expected ' + ', '.join(REQUIRED) + ' and known controls')
    clips, levels = {}, {}
    layout = None
    for name, (path, start) in takes.items():
        fmt, samples = _read(path, float(start), duration)
        if layout and layout != fmt:
            raise ValueError('Mismatched rate or channel count')
        layout = fmt
        clips[name] = samples
        levels[name] = _measure(samples, *fmt)
        peak = levels[name]['peak_dbfs']
        if name in QUIET:
            if peak is not None and peak > -70:
                raise ValueError(f'{name} exceeds -70 dBFS peak')
        elif levels[name]['rms_dbfs'] is None or levels[name]['rms_dbfs'] < -60:
            raise ValueError(f'{name} below -60 dBFS RMS')

    def delta(a, b):
        return levels[a]['rms_dbfs'] - levels[b]['rms_dbfs']

    if abs(delta('recovered', 'open')) > 3:
        raise ValueError('Recovered mix more than 3 dB from open level')
    if clips['closed'] == clips['open']:
        raise ValueError('Identical open and closed PCM')
    # Suppress subtraction if even the same-state control drifts.
    aligned = clips.get('repeat') == clips['closed']
    report = dict(channels=layout[0], rate=layout[1], duration=duration, levels=levels,
                  open_minus_closed_db=delta('open', 'closed'),
                  recovered_minus_open_db=delta('recovered', 'open'),
                  closed_repeat_exact=aligned if 'repeat' in clips else None,
                  limits='Whole-mix levels cannot prove wind recovery or audibility. '
                         'Check gain logs and blind listening. If repeat drifts or is '
                         'absent compare repeated band levels, not PCM differences.')
    if aligned:
        power = sum((a - b)**2 for a, b in zip(clips['open'], clips['closed']))
        report['difference_dbfs'] = _db(math.sqrt(power / len(clips['open'])))

    output = Path(output)
    output.mkdir(parents=True)
    order = ['open', 'closed']
    random.Random(seed).shuffle(order)
    report['key'] = dict(zip('AB', order))
    channels, rate = layout
    for label, name in report['key'].items():
        samples = clips[name]
        # Fade equally to avoid edit clicks. Preserve the actual level difference.
        fade = min(round(.005 * rate), len(samples) // (2 * channels))
        for i in range(fade * channels):
            gain = (i // channels) / fade
            samples[i] = round(samples[i] * gain)
            samples[-1-i] = round(samples[-1-i] * gain)
        if sys.byteorder != 'little':
            samples.byteswap()
        with wave.open(str(output / (label + '.wav')), 'wb') as wav:
            wav.setparams((channels, 2, rate, 0, 'NONE', 'not compressed'))
            wav.writeframes(samples.tobytes())
    (output / 'report.json').write_text(json.dumps(report, indent=2) + '\n')
    return report


if __name__ == '__main__':
    parser = ArgumentParser(description=__doc__)
    for name in REQUIRED + OPTIONAL:
        parser.add_argument('--' + name, nargs=2, metavar=('WAV', 'SECONDS'), required=name in REQUIRED)
    parser.add_argument('--output', required=True)
    parser.add_argument('--duration', type=float, default=1.)
    parser.add_argument('--seed', type=int)
    args = parser.parse_args()
    compare({k: v for k, v in vars(args).items() if k in REQUIRED + OPTIONAL and v},
            args.output, args.duration, args.seed)
