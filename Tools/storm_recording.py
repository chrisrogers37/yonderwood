"""Compare paired Unreal master recordings. Run with WET_DIR DRY_DIR.

Keep both original sync.wav files. The returned offsets identify steady
audible windows for listening. First differences emphasize the hiss of
direct rain. This comparison measures whole mixes, not isolated stems.
"""
from array import array
import hashlib
import json
import math
from pathlib import Path
import sys
import wave

WINDOWS = ('yard', 'open', 'closed', 'return')
MARKS = ('sync',) + tuple(mark for name in WINDOWS for mark in (name, name + '_end'))


def _require(value, reason):
    if not value:
        raise ValueError(reason)


def _levels(raw):
    samples = array('h', raw)
    if sys.byteorder != 'little':
        samples.byteswap()
    peak = max(map(abs, samples))
    _require(8 <= peak < 32767, 'Silent or clipped recording')
    # Difference adjacent samples in each channel, never across stereo.
    power = sum(x*x for x in samples) / len(samples)
    high = sum((samples[i] - samples[i-2])**2 for i in range(2, len(samples))) / (len(samples)-2)
    _require(high > 0 and power > 1, 'Silent or constant recording')
    return dict(rms=math.sqrt(power)/32768, peak=peak/32768, diff_rms=math.sqrt(high)/32768)


def _measure(directory, states, wet):
    recording = directory / 'sync.wav'
    origin = states['sync']['clock_seconds']
    previous = origin
    windows = {}
    with wave.open(str(recording), 'rb') as audio:
        rate = audio.getframerate()
        _require(audio.getsampwidth() == 2 and audio.getnchannels() == 2 and rate >= 22050,
                 'Expected Unreal stereo PCM16')
        for name in WINDOWS:
            begin, end = states[name], states[name + '_end']
            a, b = begin['clock_seconds'], end['clock_seconds']
            _require(a >= previous + 1 and 2.99 <= b-a <= 3.1, name + ' mistimed window')
            for s in (begin, end):
                _require(s['storm_playing'] == int(wet) and s['menu'] == -1 and
                         abs(s['storm_rain'] - (.85 if wet else 0.)) < .001 and
                         abs((s['elapsed'] - states['sync']['elapsed']) -
                             (s['clock_seconds'] - origin)) < .001, name + ' invalid weather or pause')
            first, last = [round((t-origin)*rate) for t in (a, b)]
            _require(last <= audio.getnframes(), name + ' beyond recording')
            audio.setpos(first)
            raw = audio.readframes(last-first)
            _require(len(raw) == (last-first)*4, name + ' truncated recording')
            windows[name] = dict(offset=first/rate, seconds=(last-first)/rate,
                                 sha256=hashlib.sha256(raw).hexdigest(), **_levels(raw))
            previous = b
        _require(.1 <= audio.getnframes()/rate - (previous-origin) <= .75, 'Wrong recording length')
    _require(len({w['sha256'] for w in windows.values()}) == len(WINDOWS), 'Repeated PCM window')
    return dict(wet=wet, sample_rate=rate, sha256=hashlib.sha256(recording.read_bytes()).hexdigest(),
                script=hashlib.sha256((directory/'walk.txt').read_bytes()).hexdigest(),
                states=hashlib.sha256(json.dumps(states, sort_keys=True, allow_nan=False).encode()).hexdigest(),
                windows=windows)


def bind_recording(directory, states, report, wet):
    """Capture fingerprints during probe validation, before result.json is written."""
    try:
        report['storm_pcm'] = _measure(directory, states, wet)
    except (wave.Error, EOFError) as error:
        raise ValueError('Unreadable game recording') from error


def _load(directory, wet):
    directory = Path(directory)
    result = json.loads((directory/'result.json').read_text())
    _require(result['result'] == 'pass', 'Failed probe')
    states = {m: json.loads((directory/(m+'.json')).read_text()) for m in MARKS}
    fresh = _measure(directory, states, wet)
    _require(fresh == result['storm_pcm'], 'Recording, commands or observations replaced')
    return result, states, fresh


def analyze(wet_dir, dry_dir):
    wet, a, rain = _load(wet_dir, True)
    dry, b, control = _load(dry_dir, False)
    _require(wet['build_id'] == dry['build_id'] and wet['app'] == dry['app'] and
             rain['sample_rate'] == control['sample_rate'], 'Different candidates or audio rates')
    _require(rain['sha256'] != control['sha256'], 'Repeated recording')
    for mark in MARKS:
        for field in ('clock_seconds', 'x', 'y', 'z', 'pitch', 'heading', 'seed', 'volume'):
            _require(abs(a[mark][field] - b[mark][field]) < .001, f'{mark}.{field} unmatched')
    excess = {}
    for name in WINDOWS:
        r, d = rain['windows'][name], control['windows'][name]
        _require(r['sha256'] != d['sha256'], name + ' repeated PCM')
        # Compare energy rather than subtracting samples. The procedural
        # sources need not be phase-locked across independent processes.
        excess[name] = r['diff_rms']**2 - d['diff_rms']**2
    _require(min(excess['yard'], excess['return']) > excess['open'] >
             max(0, excess['closed']), 'No direct rain, opening or roof contrast')
    # The closed room must retain audible roof patter above its own
    # control. Disappearing altogether also makes the direct hiss softer.
    roof = rain['windows']['closed']['rms']**2 - control['windows']['closed']['rms']**2
    _require(roof > 0, 'Missing audible roof above dry control')
    return dict(wet=rain, dry=control, excess_diff_power=excess, roof_excess_power=roof)


def check_quiet(directory, states):
    """Check the recorded master bus during game pause and master mute.

    The rehearsal clock advances while active play is frozen. Discard the
    first half-second after each change for mixer buffering and fades.
    """
    origin = states['sync']['elapsed']
    peaks = {}
    with wave.open(str(Path(directory) / 'sync.wav'), 'rb') as audio:
        hz = audio.getframerate()
        _require(audio.getsampwidth() == 2 and audio.getnchannels() == 2 and hz >= 22050,
                 'Expected Unreal stereo PCM16')
        previous = 0
        for label in ('playing', 'paused', 'resumed', 'muted', 'back'):
            end = round((states[label]['elapsed'] - origin)*hz)
            _require(previous+hz <= end <= audio.getnframes(), label+' missing audio window')
            audio.setpos(end-hz//2)
            samples = array('h', audio.readframes(hz//2))
            if sys.byteorder != 'little':
                samples.byteswap()
            _require(len(samples) == 2*(hz//2), label+' truncated master')
            peak = max(map(abs, samples))
            quiet = label in ('paused', 'muted')
            _require(peak <= 2 if quiet else 8 <= peak < 32767, label+' wrong master level')
            peaks[label] = peak
            previous = end
    return peaks


if __name__ == '__main__':
    print(json.dumps(analyze(*sys.argv[1:]), indent=2, allow_nan=False))
