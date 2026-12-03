"""D41AE: the host light uploads reach the OpenGL renderer only when it is the
active backend.

With the software renderer the dynamic lights hook called gl_set_lights, whose
lightmap upload (bk_take) calls GL functions that were never loaded: a SIGSEGV
as play began. The real gpu.c entry points (lights, lamp levels, shadow maps)
are compiled here against stubs whose GL setters abort, once per backend; the
OpenGL renderer's own lightmap upload is pinned to its no-context guard. The
offscreen boot check (software and OpenGL, Modernized and Vanilla, level 0
then level 1) is in documentation/606-d41ae-software-renderer-lights.md.
"""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
GPU = ROOT / 'psxrecomp/runtime/src/gpu.c'
GL = ROOT / 'psxrecomp/runtime/src/gpu_gl_renderer.c'

SHIM = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define PSX_MOD_MAX_LIGHTS 32
#define PSX_MOD_BAKE_LAMPS 255
#define PSX_MOD_SHADOW_SLOTS 16
typedef struct { float x, y, z, radius, r, g, b, flags; } PSXModLight;
typedef struct { float x, y, z, far; uint32_t slot, stamp; } PSXModShadow;
typedef enum { GR_BACKEND_SOFTWARE = 0, GR_BACKEND_OPENGL = 1, GR_BACKEND_VULKAN = 2 } GrBackend;
static GrBackend backend; static int g_render_replay_record;
static int gl_calls, rec_calls;
static GrBackend gr_backend(void) { return backend; }
static void gl_guard(void) { if (backend != GR_BACKEND_OPENGL) { fprintf(stderr, "GL call without OpenGL\n"); abort(); } gl_calls++; }
static void gl_set_lights(const void *l, int n, float a) { (void)l; (void)n; (void)a; gl_guard(); }
static void gl_set_lamp_levels(const float e[3], float g, const float *rgb, int n) { (void)e; (void)g; (void)rgb; (void)n; gl_guard(); }
static void gl_set_shadows(const void *s, int n) { (void)s; (void)n; gl_guard(); }
static void render_replay_record_lights(const PSXModLight *l, int n, float a) { (void)l; (void)n; (void)a; rec_calls++; }
static void render_replay_record_lamp_levels(const float e[3], float g, const float *rgb, int n) { (void)e; (void)g; (void)rgb; (void)n; rec_calls++; }
static void render_replay_record_shadows(const PSXModShadow *s, int n) { (void)s; (void)n; rec_calls++; }
'''

MAIN = r'''
static void all(void) {
    PSXModLight l[2] = {{0}}; PSXModShadow s[1] = {{0}}; const float eye[3] = {0, 0, 0}, rgb[3] = {1, 1, 1};
    psx_mod_gpu_set_lights(l, 2, 1.0f); psx_mod_gpu_set_lights(NULL, 0, 1.0f);
    psx_mod_gpu_set_lamp_levels(eye, 1.0f, rgb, 1);
    psx_mod_gpu_set_shadows(s, 1);
}
int main(void) {
    backend = GR_BACKEND_SOFTWARE; all(); assert(gl_calls == 0);
    backend = GR_BACKEND_VULKAN; all(); assert(gl_calls == 0);
    backend = GR_BACKEND_OPENGL; all(); assert(gl_calls == 4);
    /* A redraw worker records whatever the backend; it never draws. */
    backend = GR_BACKEND_SOFTWARE; g_render_replay_record = 1; gl_calls = 0; all();
    assert(gl_calls == 0 && rec_calls == 4);
    return 0;
}
'''


def function(src, signature):
    a = src.index(signature)
    return src[a:src.index('\n}\n', a) + 3]


class HostLightBackend(unittest.TestCase):
    def test_entry_points_skip_gl_without_opengl(self):
        src = GPU.read_text(errors='replace')
        helper = re.search(r'static inline int host_light_backend\(void\) \{[^\n]*\}\n', src)
        self.assertIsNotNone(helper, 'gpu.c host_light_backend() missing')
        body = helper.group(0)
        for sig in ('void psx_mod_gpu_set_lamp_levels(', 'void psx_mod_gpu_set_lights(',
                    'void psx_mod_gpu_set_shadows('):
            body += function(src, sig)
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)
            (path / 'test.c').write_text(SHIM + body + MAIN)
            subprocess.run(['cc', '-std=c11', '-Wall', '-Werror', str(path / 'test.c'), '-o', str(path / 'test')], check=True)
            subprocess.run([str(path / 'test')], check=True)

    def test_lightmap_upload_needs_a_context(self):
        src = GL.read_text(errors='replace')
        # Both instances: the render thread's copy (PSX_RENDER_COPY) adopts the
        # main instance's textures, the main one uploads them.
        bodies = [function(src[i:], 'static void bk_take(void) {') for i in
                  [m.start() for m in re.finditer(r'static void bk_take\(void\) \{', src)]]
        self.assertEqual(len(bodies), 2)
        for body in bodies:
            code = [ln.strip() for ln in body.splitlines()[1:]
                    if ln.strip() and not ln.strip().startswith(('/*', '*', 'PSXLightmapGL'))]
            self.assertTrue(code[0].startswith('if (!s_raster_ok) return;'), code[0])

if __name__ == '__main__':
    unittest.main()
