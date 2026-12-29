"""Keep the resident presentation and behavior edits independent of one another."""
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1] / 'Game/Yonderwood/Source/Yonderwood'


def source(name):
    text = (ROOT / name).read_text(encoding='utf-8')
    return re.sub(r'//[^\n]*|/\*.*?\*/', '', text, flags=re.S)


class ResidentBoundaries(unittest.TestCase):
    def test_art_uses_frame_instead_of_simulation(self):
        for resident, filename in (('Baker', 'Baker.cpp'), ('Fergus', 'Fergus.cpp'),
                                   ('Potter', 'Potter.cpp'), ('Etta', 'EttaPose.cpp')):
            with self.subTest(resident=resident):
                art = source(filename)
                self.assertRegex(art, rf'Show{resident}\s*\(\s*const\s+(Farm::)?{resident}Frame\s*&')
                self.assertNotRegex(art, r'\b(Day|Map|Prefs)\s*\.|\bPosition\b|\bEye\s*->')
                self.assertNotRegex(art, r'#include\s+"[^"]*(Behavior|Lines)\.h"')

    def test_behavior_does_not_animate_components(self):
        for filename in ('BakerBehavior.h', 'EttaBehavior.cpp', 'FergusBehavior.cpp',
                         'PotterBehavior.cpp'):
            with self.subTest(filename=filename):
                self.assertNotRegex(source(filename), r'\bParts\s*\.|->Set(Relative|World|Visibility)|\.Mount\(')

    def test_lines_need_no_engine_or_pose(self):
        for name in ('Etta', 'Fergus', 'Potter'):
            with self.subTest(name=name):
                self.assertNotRegex(source(name+'Lines.h'), r'#include\s+"|\b(AWalker|FVector|FString)\b')


if __name__ == '__main__':
    unittest.main()
