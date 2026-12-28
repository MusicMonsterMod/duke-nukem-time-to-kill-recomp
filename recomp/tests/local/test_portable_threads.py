#!/usr/bin/env python3
"""D24N: the drawing code uses the threads of SDL, on every system the same."""
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[2]
RUNTIME = ROOT / 'psxrecomp/runtime/src'
DRAWING = ('render_thread.c', 'shadow_mesh.c', 'lightmap_store.c', 'savestate.c', 'gpu_gl_renderer.c')


def code(text):
    return re.sub(r'/\*.*?\*/|//[^\n]*', '', text, flags=re.S)


class PortableThreads(unittest.TestCase):
    def test_drawing_code_names_no_system_threads(self):
        for name in DRAWING:
            text = code((RUNTIME / name).read_text(encoding='utf-8'))
            self.assertIsNone(re.search(r'\bpthread_|\bsem_wait|\bCreateThread\(|_beginthread', text), name)

    def test_render_threads_have_one_form(self):
        """No second set of empty functions for a system that is left out."""
        text = code((RUNTIME / 'render_thread.c').read_text(encoding='utf-8'))
        self.assertEqual(len(re.findall(r'^int psx_rt_enabled\(void\)', text, re.M)), 1)

    def test_joins_wait_after_sdl_quit(self):
        """SDL_WaitThread does not wait once SDL_Quit ran: exit handlers join through psx_lock.h."""
        for name in ('render_thread.c', 'savestate.c'):
            text = code((RUNTIME / name).read_text(encoding='utf-8'))
            self.assertNotIn('SDL_WaitThread', text, name)
            self.assertIn('psx_thread_join(', text, name)

    def test_each_thread_has_its_sleep_timer(self):
        """A Windows timer wakes one sleeper: two on the same one, and the other may never wake."""
        text = code((RUNTIME / 'host_time.c').read_text(encoding='utf-8'))
        self.assertRegex(text, r'static PSX_RL HANDLE s_sleep_timer = NULL;')
        self.assertRegex(text, r'static PSX_RL int s_sleep_timer_init = 0;')


if __name__ == '__main__':
    unittest.main()
