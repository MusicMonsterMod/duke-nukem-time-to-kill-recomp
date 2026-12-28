"""A changed emitter or hashed header must not silently reject the player's savestates."""
from pathlib import Path
import re
import unittest

RUNTIME = Path(__file__).resolve().parents[2] / 'psxrecomp/runtime'
RELEASED = (0xebce51ea,)   # hashes of versions players have; add one with each release that changes it


class SavestateHash(unittest.TestCase):
    def test_released_saves_stay_loadable(self):
        header = RUNTIME / 'include/overlay_codegen_hash.h'
        if not header.is_file():
            self.skipTest('not built')
        now = int(re.search(r'PSX_OVERLAY_CODEGEN_HASH\s+(0x[0-9a-fA-F]+)', header.read_text())[1], 16)
        text = (RUNTIME / 'src/boot_state.c').read_text(encoding='utf-8')
        block = re.search(r'#if PSX_OVERLAY_CODEGEN_HASH == 0x%08xu?\n(.*?)#endif' % now, text, re.S)
        for old in RELEASED:
            if old != now:
                self.assertIsNotNone(block, 'boot_state.c has no reviewed entry for 0x%08x' % now)
                self.assertIn('0x%08xu' % old, block[1], 'savestates of 0x%08x would be rejected' % old)


if __name__ == '__main__':
    unittest.main()
