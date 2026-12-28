#!/usr/bin/env python3
"""D24N: reading the display's refresh rate at the start never builds SDL's list of display modes.

SDL_GetCurrentDisplayMode fills that list first: on Windows one DXGI search a mode, under Wine
minutes of black window. The framework asks for the stored desktop mode instead."""
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[2]
WRAPPER = ROOT / 'psxrecomp/runtime/include/psx_sdl.h'
# SDL calls that fill the list (SDL_UpdateFullscreenDisplayModes in SDL_video.c)
LIST = r'\b(?:SDL_GetFullscreenDisplayModes|SDL_GetClosestFullscreenDisplayMode|SDL_GetCurrentDisplayMode)\s*\('


def code(text):
    return re.sub(r'/\*.*?\*/|//[^\n]*', ' ', text, flags=re.S)


class StartDisplayMode(unittest.TestCase):
    def test_wrapper_reads_the_stored_mode(self):
        text = code(WRAPPER.read_text())
        body = re.search(r'psx_sdl_get_current_display_mode\([^)]*\)\s*\{(.*?)\n\}', text, re.S)[1]
        self.assertIn('SDL_GetDesktopDisplayMode(display)', body)
        self.assertNotRegex(text, LIST)
        self.assertRegex(text, r'#define SDL_GetCurrentDisplayMode psx_sdl_get_current_display_mode\b')

    def test_no_other_call_fills_the_list(self):
        found = []
        for top in (ROOT / 'src', ROOT / 'psxrecomp/runtime/src'):
            for path in sorted(top.rglob('*')):
                if path.suffix not in ('.c', '.cpp', '.h', '.inc', '.mm', '.m'):
                    continue
                text = code(path.read_text(errors='replace'))
                if not re.search(LIST, text):
                    continue
                direct = re.search(r'\bSDL_Get(?:Fullscreen|ClosestFullscreen)DisplayModes?\s*\(', text)
                # SDL_GetCurrentDisplayMode is fine where the header turns it into the wrapper
                if direct or '#include "psx_sdl.h"' not in text:
                    found.append(str(path.relative_to(ROOT)))
        self.assertEqual(found, [])


if __name__ == '__main__':
    unittest.main()
