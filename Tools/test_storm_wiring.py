"""Keep renders on one forecast and both ends of a trail on one path."""
from pathlib import Path
import re
import unittest

SOURCE = Path(__file__).resolve().parents[1] / 'Game/Yonderwood/Source/Yonderwood'


class WeatherCallers(unittest.TestCase):
    def test_response_has_no_weather_policy(self):
        consumers = [*SOURCE.glob('Storm*.h'), *SOURCE.glob('Storm*.cpp')]
        self.assertTrue(consumers)
        for f in consumers:
            with self.subTest(path=f.name):
                self.assertNotRegex(f.read_text(),
                                    r'Weather::(At|Draw|ForPlace|Select|Transition)\s*\(|\bBins\b|14400')

    def test_one_history(self):
        # Sky detail keeps its independent unit-speed cloud texture.
        for file in ('FirstWalk.cpp', 'Headwaters.cpp', 'Riverside.cpp', 'WaterMist.cpp',
                     'MarketBreeze.cpp', 'Sounds.cpp', 'GardenLife.cpp', 'Village.cpp',
                     'ValleyRain.h', 'ValleyRainMesh.cpp'):
            with self.subTest(path=file):
                self.assertNotIn('ValleyAir::Sample(', (SOURCE / file).read_text())
        code = '\n'.join(path.read_text() for path in SOURCE.glob('*.cpp'))
        self.assertEqual(len(re.findall(r'\bStorm\.Advance\s*\(', code)), 1)
        self.assertEqual(len(re.findall(r'\bStorm\.History\.Reset\s*\(', code)), 1)
        self.assertIn('Storm.History.At(Day.Time-ValleyRain::TrailSeconds)', code)
        self.assertIn('History.At(Time-6.4*T)', code)
        self.assertNotIn('LinenPanels(Day.Time', code)
        self.assertIn('BreezeResponse::Curtain(Storm.Breeze', code)
        self.assertIn('ShowStormRipples(Storm.Breeze,Amount)', code)

    def test_response_includes_matching_header_first(self):
        # Unreal checks the translation unit's own header before compilation.
        includes = re.findall(r'^#include "([^"]+)"', (SOURCE / 'StormResponse.cpp').read_text(), re.M)
        self.assertEqual(includes[0], 'StormResponse.h')

    def test_wave_queue(self):
        # UE 5.9 declares GetAvailableAudioByteCount non-const.
        audio = (SOURCE / 'StormResponse.cpp').read_text()
        self.assertNotRegex(audio, r'const\s+auto\s*\*\s*wave\s*=')
        self.assertIn('wave->GetAvailableAudioByteCount()', audio)

    def test_independent_current(self):
        creek = (SOURCE / 'Headwaters.cpp').read_text()
        self.assertRegex(creek, r'Fmod\(T/Lane\.Period')
        self.assertIn('T=Day.Time', creek)
        self.assertNotIn('Storm.', (SOURCE / 'MillWheel.cpp').read_text())
        self.assertNotIn('Storm.', (SOURCE / 'BridgeStones.cpp').read_text())
        wet = (SOURCE / 'StormRipples.cpp').read_text()
        self.assertEqual(wet.count('.Mount('), 1)
        self.assertNotIn('SetRelativeLocation', wet)
        self.assertIn('Valley::IsBridge', wet)
        self.assertIn('RainShelter::', wet)
