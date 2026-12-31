"""Assemble fixed-step gameplay and the same rehearsal's offline master mix."""
from array import array
import json
import math
import os
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory
import wave

FPS = 30


def _cut(source, dest, groups, states):
    if not groups or not all(groups):
        raise ValueError('Missing film take')
    origin = states['sync']['clock_seconds']
    previous_end = 0
    with wave.open(str(source), 'rb') as mix, wave.open(str(dest), 'wb') as cut:
        cut.setparams(mix.getparams())
        rate, channels = mix.getframerate(), mix.getnchannels()
        if mix.getsampwidth() != 2:
            raise ValueError('Expected the 16-bit PCM rehearsal mix')
        for take in groups:
            first = take[0]
            start = states[first]['clock_seconds']
            for i, name in enumerate(take):
                elapsed = states[name]['clock_seconds'] - start
                if not math.isclose(elapsed, i / FPS, abs_tol=.001):
                    raise ValueError(f'{name} breaks the 30 fps cadence')
            offset = round((start - origin) * rate)
            length = round(len(take) * rate / FPS)
            if offset < previous_end or offset + length > mix.getnframes():
                raise ValueError(f'{first} overlaps another take or falls outside sync.wav')
            previous_end = offset + length
            mix.setpos(offset)
            samples = array('h', mix.readframes(length))
            if len(samples) != length * channels:
                raise ValueError(f'{first} has a truncated recording')
            # Five milliseconds to zero at each edit, without moving contacts.
            fade = round(.005 * rate)
            for i in range(fade * channels):
                gain = (i // channels) / fade
                samples[i] = round(samples[i] * gain)
                samples[-1-i] = round(samples[-1-i] * gain)
            if max(map(abs, samples)) < 8:
                raise ValueError(f'{first} has a silent recording')
            cut.writeframesraw(samples)


def _verify(streams, frames):
    duration = frames / FPS
    if len(streams) != 2 or any(not math.isclose(float(s['duration']), duration, abs_tol=.001)
                                for s in streams):
        raise ValueError(f'Expected two streams of {duration:.6f} seconds')
    video, audio = streams
    if (video['codec_type'] != 'video' or video['codec_name'] != 'h264'
            or video['pix_fmt'] != 'yuv420p' or video['avg_frame_rate'] != '30/1'
            or int(video['nb_read_frames']) != frames):
        raise ValueError(f'Expected {frames} decoded H.264 frames at 30 fps')
    # AAC-LC packs 1024 samples per frame, padding the last one.
    blocks = math.ceil(round(duration * int(audio['sample_rate'])) / 1024)
    if (audio['codec_type'] != 'audio' or audio['codec_name'] != 'aac'
            or int(audio['nb_read_frames']) != blocks):
        raise ValueError(f'Expected {blocks} decoded AAC frames')


def encode(out, dst, groups, states):
    """Publish an MP4 only after decoding and checking both streams."""
    dst.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=dst.parent) as folder:
        work = Path(folder)
        audio, film = work / 'cut.wav', work / 'film.mp4'
        _cut(out / 'sync.wav', audio, groups, states)
        frames = 0
        for take in groups:
            for name in take:
                source, target = out / f'{name}.png', work / f'{frames:06}.png'
                try:
                    os.link(source, target)
                except OSError:
                    shutil.copyfile(source, target)
                frames += 1
        subprocess.run(['ffmpeg', '-v', 'error', '-xerror', '-framerate', str(FPS),
                        '-i', work / '%06d.png', '-i', audio, '-map', '0:v', '-map', '1:a',
                        '-c:v', 'libx264', '-crf', '17', '-pix_fmt', 'yuv420p',
                        '-c:a', 'aac', '-b:a', '192k', '-movflags', '+faststart', film],
                       check=True)
        probe = subprocess.check_output(['ffprobe', '-v', 'error', '-count_frames',
                                         '-show_streams', '-of', 'json', film])
        _verify(json.loads(probe)['streams'], frames)
        film.replace(dst)
