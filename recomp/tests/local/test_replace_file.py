#!/usr/bin/env python3
"""D24N: on Windows rename() does not replace a file. Every finished file of the
game goes through psx_replace_file.h."""
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[2]
# MoveFileEx on Windows, or a name that is new.
KEPT = {'freeze_heartbeat.c', 'overlay_capture.c', 'savestate.c'}


class ReplaceFile(unittest.TestCase):
    def test_no_plain_rename(self):
        files = [*(ROOT / 'src/ttk').rglob('*'), *(ROOT / 'psxrecomp/runtime/src').glob('*')]
        for path in files:
            if path.suffix in ('.c', '.cpp', '.inc', '.h') and path.name not in KEPT:
                text = re.sub(r'/\*.*?\*/|//[^\n]*', '', path.read_text(encoding='utf-8'), flags=re.S)
                self.assertIsNone(re.search(r'(?<![\w:])(std::)?rename\s*\(', text), path.name)


if __name__ == '__main__':
    unittest.main()
