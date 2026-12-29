#!/usr/bin/env python3
"""D24W1: drawing a picture asks OpenGL nothing it can know itself.

A driver with a thread of its own (NVIDIA on Windows) answers a question about
its state only when all its queued work is done, so the game waits for it."""
from pathlib import Path
import re
import unittest

SOURCE = Path(__file__).resolve().parents[2] / 'psxrecomp/runtime/src/gpu_gl_renderer.c'
ONCE = {'load_modern_gl', 'init_gpu_raster', 'sh_init', 'sh_ids_ready'}     # when something is first set up
DEVELOPER = {'sh_render_slot'}                                              # inside a developer's picture dump
ASKS = re.compile(r'\bglGet(?:Integerv|Booleanv|Floatv)\(|\bglIsEnabled\(')
SETS = ('glViewport', 'glScissor', 'glDepthFunc', 'glDepthMask', 'glColorMask', 'glEnable', 'glDisable', 'p_glUseProgram',
        'p_glBindVertexArray', 'p_glBindBuffer', 'p_glBindFramebuffer', 'p_glBlendFuncSeparate', 'p_glDeleteFramebuffers')


class GlQuestions(unittest.TestCase):
    def setUp(self):
        text = SOURCE.read_text(encoding='utf-8', errors='replace')
        self.code = re.sub(r'/\*.*?\*/', lambda m: re.sub(r'[^\n]', ' ', m[0]), text, flags=re.S)

    def test_only_setup_asks(self):
        asking, name = set(), None
        for line in self.code.splitlines():
            if m := re.match(r'(?:static |void |int |const |unsigned |GL)[^;=]*?\b(\w+)\([^;]*\{\s*$', line):
                name = m[1]
            if ASKS.search(line):
                asking.add(name)
        self.assertEqual(asking - ONCE - DEVELOPER, set())

    def test_every_change_is_kept(self):
        """The record holds only if each call below it goes through it."""
        for name in SETS:
            self.assertEqual(len(re.findall(rf'^#define {name}\b', self.code, re.M)), 1, name)
        above = self.code[:self.code.index('static void set_viewport(')]
        for name in SETS:
            self.assertIsNone(re.search(rf'\b{name}\(', above.replace('LOAD(' + name, '')), name)


if __name__ == '__main__':
    unittest.main()
