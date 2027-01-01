"""Measure a place_sound_mix probe directory. Levels include the whole game mix.

Contact and tail windows follow the visible wheel clock. They are diagnostic
only, since the mixer has latency and other sources remain audible.
"""
from array import array
import hashlib
import json
import math
from pathlib import Path
from statistics import median
import sys
import wave

WINDOWS = ('far', 'near', 'open', 'screened', 'return', 'river', 'farm', 'sign')
PADDLE = .75


def _rms(samples):
    return math.sqrt(sum(x*x for x in samples) / len(samples)) / 32768


def _measure(samples, rate, channels, start):
    peak = max(map(abs, samples))
    if peak < 8:
        raise ValueError('Silent recording')
    rms = _rms(samples)
    # Compare only paired complete intervals. Skip any clipped boundary beat.
    impact, tail = array('h'), array('h')
    beat = math.ceil(start / PADDLE) * PADDLE
    while beat + .70 <= start + len(samples) / channels / rate:
        for target, offset in ((impact, 0), (tail, .55)):
            first = round((beat + offset - start) * rate) * channels
            target.extend(samples[first:first + round(.15 * rate) * channels])
        beat += PADDLE
    return dict(rms=rms, peak=peak / 32768, rms_dbfs=20 * math.log10(rms),
                impact_rms=_rms(impact), tail_rms=_rms(tail))


def analyze(directory, *, verify_paddles=False):
    directory = Path(directory)

    def clock(name):
        value = json.loads((directory / (name + '.json')).read_text())['clock_seconds']
        if not math.isfinite(value):
            raise ValueError(f'{name} invalid clock')
        return value

    origin = clock('sync')
    previous = origin
    levels = {}
    with wave.open(str(directory / 'sync.wav'), 'rb') as source:
        rate, channels = source.getframerate(), source.getnchannels()
        if source.getsampwidth() != 2 or rate < 1000:
            raise ValueError('Expected 16-bit PCM game audio')
        for name in WINDOWS:
            start, end = clock(name), clock(name + '_end')
            if start < previous or not 2.9 <= end - start <= 3.2:
                raise ValueError(f'{name} overlapping or incomplete timed window')
            first, last = (round((t - origin) * rate) for t in (start, end))
            if last > source.getnframes():
                raise ValueError(f'{name} outside sync.wav')
            source.setpos(first)
            raw = source.readframes(last - first)
            if len(raw) != 2 * (last - first) * channels:
                raise ValueError(f'{name} truncated recording')
            samples = array('h', raw)
            if sys.byteorder != 'little':
                samples.byteswap()
            levels[name] = dict(offset=first/rate, seconds=(last-first)/rate,
                                **_measure(samples, rate, channels, start))
            if verify_paddles and name not in ('river', 'farm'):
                # A three-second take has three full search windows. Ambient
                # water by itself already gets louder at the open bank.
                try:
                    phase = _beat_phase(samples, rate, channels, start, required=2, timber=True)
                except ValueError as exc:
                    raise ValueError(f'{name} paddle impacts: {exc}') from exc
                levels[name]['phase'] = phase
            previous = end
    return levels


def recording(directory):
    """Verify the master itself, independently of submitted component gains."""
    try:
        levels = analyze(directory, verify_paddles=True)
        digest = hashlib.sha256((Path(directory) / 'sync.wav').read_bytes()).hexdigest()
    except (OSError, EOFError, wave.Error) as exc:
        raise ValueError(f'Missing or unreadable master recording: {exc}') from exc
    if any(v['peak'] >= 32767 / 32768 for v in levels.values()):
        raise ValueError('Clipped master recording')
    for louder, quieter in [('near', 'far'), ('near', 'return'), ('open', 'screened')]:
        if levels[louder]['rms_dbfs'] - levels[quieter]['rms_dbfs'] < 1:
            raise ValueError(f'No clear level change from {louder} to {quieter}')
    return dict(sha256=digest, levels=levels)


def _timber_power(samples, rate, channels, start):
    """Look for the boards' 128–166 Hz fundamentals, not a louder bird call."""
    # Average to 1 ms bins, then project 40 ms at a time onto the three
    # Fourier bins spanning the wood. Opposite stereo phases cannot cancel.
    edges = [round((start+i/1000)*rate)*channels for i in range(751)]
    if edges[0] < 0 or edges[-1] > len(samples):
        raise ValueError('Incomplete impact window')
    basis = [[fn(math.tau*f*i/1000) for i in range(40)]
             for f in (125, 150, 175) for fn in (math.cos, math.sin)]
    power = [0.] * 72
    for c in range(channels):
        bins = [sum(samples[a+c:b:channels])*channels/(b-a) for a,b in zip(edges, edges[1:])]
        for i in range(len(power)):
            window = bins[10*i:10*i+40]
            power[i] += sum(sum(x*y for x,y in zip(window, v))**2 for v in basis)
    return power


def _beat_phase(samples, rate, channels, start, required=4, *, timber=False):
    """Measure individual attacks against spray time. Ignore partial paddle intervals."""
    beat = math.ceil((start + .25) / PADDLE) * PADDLE
    attacks = []
    strong = []
    while beat + .50 <= start + len(samples) / channels / rate:
        # Search the whole interval, including the wrong side of the paddle.
        if timber:
            windows = _timber_power(samples, rate, channels, beat-start-.25)
        else:
            # The close control recording checks full-band energy.
            edges = [round((beat-start-.25+i/100)*rate)*channels for i in range(76)]
            power = [sum(x*x for x in samples[a:b])/(b-a) for a, b in zip(edges, edges[1:])]
            windows = [sum(power[i:i+6]) for i in range(70)]
        peak = max(windows)
        mean = sum(windows) / len(windows)
        if peak > 1.35 * mean:
            at = windows.index(peak)/100 - .25
            attacks.append(at)
            if peak > 4 * mean:
                strong.append(at)
        beat += PADDLE
    if len(attacks) < required:
        raise ValueError('Missing repeated impacts')
    phase = median(attacks)
    # Retain measured end-to-end latency. Allow mixer buffering, but a
    # consistently late wheel must fail even if both runs agree exactly.
    if abs(phase) > .12:
        raise ValueError(f'Impact drifted from visible spray by {phase:.3f}s')
    if sum(abs(t-phase) <= .06 and abs(t) <= .12 for t in attacks) < required:
        raise ValueError('Inconsistent impact timing')
    # Shallow peaks in ordinary stream noise can align by chance. Require
    # one clear strike (6 dB above its interval) among the aligned contacts.
    if timber and not any(abs(t-phase) <= .06 and abs(t) <= .12 for t in strong):
        raise ValueError('Missing clear timber strike')
    return phase


def controls_recording(directory):
    """Elapsed includes the pause menu. Only use play time for wheel phase."""
    directory = Path(directory)

    def state(key):
        return json.loads((directory / (key + '.json')).read_text())

    origin = previous = state('sync')['elapsed']
    levels = {}
    with wave.open(str(directory / 'sync.wav'), 'rb') as source:
        rate, channels = source.getframerate(), source.getnchannels()
        if source.getsampwidth() != 2 or rate < 1000:
            raise ValueError('Expected 16-bit PCM game audio')
        for key in ('turning', 'paused', 'resumed', 'muted'):
            record = state(key)
            start, end = record['elapsed'], state(key + '_end')['elapsed']
            active = key in ('turning', 'resumed')
            duration = 4.5 if active else 1.
            if start < previous or not duration-.05 <= end-start <= duration+.1:
                raise ValueError(f'{key} invalid duration')
            first, last = (round((t-origin)*rate) for t in (start, end))
            if last > source.getnframes():
                raise ValueError(f'{key} missing recording')
            source.setpos(first)
            samples = array('h', source.readframes(last-first))
            if sys.byteorder != 'little':
                samples.byteswap()
            if len(samples) != (last-first)*channels:
                raise ValueError(f'{key} truncated recording')
            level = levels[key] = dict(rms=_rms(samples), peak=max(map(abs, samples))/32768)
            if active:
                if level['rms'] < .003:
                    raise ValueError(f'{key} too quiet to verify paddle impacts')
                level['phase'] = _beat_phase(samples, rate, channels, record['clock_seconds'])
            elif level['peak'] > .002 or level['rms'] > .0003:
                raise ValueError(f'{key} residual sound')
            previous = end
    shift = math.remainder(levels['resumed']['phase'] - levels['turning']['phase'], PADDLE)
    if abs(shift) > .08:
        raise ValueError(f'Impact drifted by {shift:.3f}s after menu cycles')
    return dict(sha256=hashlib.sha256((directory / 'sync.wav').read_bytes()).hexdigest(),
                shift=shift, levels=levels)


def compare_controls(open_rms, levels):
    """Same listener, volume and bank. Allow 6 dB for variation between takes."""
    for key in ('turning', 'resumed'):
        if not .5 * open_rms <= levels[key]['rms'] <= 2 * open_rms:
            raise ValueError(f'{key} level differs from open bank')


if __name__ == '__main__':
    directory = Path(sys.argv[1])
    result = controls_recording(directory) if (directory/'turning.json').is_file() else analyze(directory)
    print(json.dumps(result, indent=2, allow_nan=False))
