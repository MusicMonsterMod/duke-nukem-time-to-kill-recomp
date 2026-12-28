#!/usr/bin/env python3
"""D22K1: guest RAM that points into mod memory survives a savestate load into
a session whose blocks lie in another order. The real memory.c allocator and
snapshot, challenge_era.cpp (Duke's era costume) and hidden_level_look.cpp
(the totem poles' boxes, the valve wheel's and the street lamp's lists)."""
import shutil, struct, subprocess, tempfile, unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SRC = (ROOT / 'psxrecomp/runtime/src/memory.c').read_text()


def cut(start, end):
    a = SRC.index(start)
    return SRC[a:SRC.index(end, a)]


MEMORY = r'''
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "mod_memory.h"
#if __has_include("psx_replay_local.h")   // D24M: one copy per thread; this test has one thread
#include "psx_replay_local.h"
void psx_rl_register(PsxRlVar *v) { (void)v; }
void psx_rl_register_module(PsxRlModule *m) { (void)m; }
#else
#define PSX_RL
#define PSX_RL_COPY(name)
#endif
''' + cut('#define RAM_SIZE', '/* Guest memory image for render replay') \
    + cut('static int mod_memory_offset(', 'uint32_t psx_mod_gpu_dma_memory_alloc(') \
    + cut('uint32_t psx_mod_gpu_dma_memory_alloc(', '\n}\n') + '\n}\n' \
    + cut('static void modmem_fill_extra_end_of_list(void) {', '\n/* Offset into mod_gpu_dma_window') + r'''
static uint8_t main_ram[2u << 20];
PSX_RL uint8_t *g_psx_ram = main_ram;
static uint8_t *at(uint32_t a, uint32_t n) {
    static uint8_t bus[4];
    uint32_t off;
    if (a >= 0x80000000u && a < 0x80200000u) return main_ram + (a - 0x80000000u);
    if (mod_memory_offset(a & 0x1fffffffu, n, &off)) return mod_memory + off;
    memset(bus, 0xff, 4);
    return bus;
}
uint8_t psx_mod_read_byte(uint32_t a) { return *at(a, 1); }
uint16_t psx_mod_read_half(uint32_t a) { uint16_t v; memcpy(&v, at(a, 2), 2); return v; }
uint32_t psx_mod_read_word(uint32_t a) { uint32_t v; memcpy(&v, at(a, 4), 4); return v; }
void psx_mod_write_byte(uint32_t a, uint8_t v) { *at(a, 1) = v; }
void psx_mod_write_half(uint32_t a, uint16_t v) { memcpy(at(a, 2), &v, 2); }
void psx_mod_write_word(uint32_t a, uint32_t v) { memcpy(at(a, 4), &v, 4); }
uint32_t psx_mod_alloc_guest_memory(uint32_t n, uint32_t align) { return psx_mod_memory_alloc(n, align); }
void new_session(void) {
    memset(mod_memory, 0, sizeof mod_memory);
    mod_memory_used = 0;
    memset(&mod_allocs, 0, sizeof mod_allocs);
}
'''

COMMON = r'''
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
#include "cpu_state.h"
#include "mod_memory.h"
#include "mod_plugins.h"
#ifndef PSX_RL
#define PSX_RL
#endif
extern "C" {
void new_session(void);
PSX_RL int g_psx_call_bail=0,g_precise_mode=0,g_ls_mode=0;
int psx_mod_replay_active(void) {return 0;}
int psx_mod_register_function_entry_plugin(const char*,uint32_t,PSXModFunctionEntryCallback) {return 1;}
static uint32_t loads=0;
uint32_t psx_mod_savestate_loads(void) {return loads;}
void gpu_write_gp0(uint32_t) {}
}
static bool modern=true;
namespace ttk {bool input_modernized() {return modern;}}
// A state, and the load as savestate.c does it: RAM, mod memory, the title's call.
struct State {std::vector<uint8_t> ram,mod;};
static State save() {
    State s;s.ram.assign(g_psx_ram,g_psx_ram+(2u<<20));s.mod.resize(psx_mod_memory_snapshot_bytes());
    psx_mod_memory_snapshot_write(s.mod.data());return s;
}
static void restore(const State& s,void (*after)()) {
    std::memcpy(g_psx_ram,s.ram.data(),s.ram.size());
    assert(psx_mod_memory_snapshot_read(s.mod.data(),(uint32_t)s.mod.size()));
    ++loads;
#ifndef WITHOUT_FIX
    after();
#endif
}
static void junk(uint32_t bytes) {const uint32_t a=psx_mod_alloc_guest_memory(bytes,16);for(uint32_t i=0;i<bytes;i+=4) psx_mod_write_word(a+i,0x5a5a5a5au);}
enum Order {same,other,fresh};
'''

COSTUME = r'''
#include "../../src/ttk/challenge_era.cpp"
''' + COMMON + r'''
extern "C" int ttk_world_classic(void) {return 0;}
using namespace ttk;
static constexpr uint32_t models=0x80020000u,table=0x80030000u,first=0x80031000u,second=0x80032000u,mesh0=0x80040000u;
static void stage() {   // CHALLENGE STAGE 2: two hierarchies of 19 joints on the stage's meshes
    std::memset(g_psx_ram,0,2u<<20);
    psx_mod_write_word(level_index,22);psx_mod_write_word(hierarchies,table);psx_mod_write_word(table+4,first);
    psx_mod_write_word(player+0x40,second);psx_mod_write_word(0x800ddb18u,models);
    for(uint32_t r=0;r<19;++r) {
        const uint32_t mesh=mesh0+0x100*r;
        psx_mod_write_half(mesh,uint16_t(100+r));psx_mod_write_word(models+4*(100+r),mesh);
        for(uint32_t d:{first,second}) {psx_mod_write_byte(d,19);psx_mod_write_byte(d+0x44+0x28*r+1,uint8_t(r));psx_mod_write_word(d+0x44+0x28*r+0x24,mesh);}
    }
    psx_mod_write_word(second+0x44+0x28*7+0x24,0x80050000u);   // the held weapon: never touched
}
static void session(Order o) {
    new_session();costume_copy=costume_copy_end=0;written_level=written_loads=~0u;written_era=-1;
    if(o==other) junk(0x10000);
}
static unsigned bad(bool dressed) {
    unsigned n=0;
    for(uint32_t d:{first,second}) for(uint32_t r=0;r<19;++r) {
        const uint32_t m=psx_mod_read_word(d+0x44+0x28*r+0x24);
        if(d==second && r==7) {n+=m!=0x80050000u;continue;}
        n+=dressed ? !(costume_owns(m) && psx_mod_read_half(m)==100+r && psx_mod_read_word(m+0x14)==m+0x18 && psx_mod_read_word(m+0x18)==0xffu) : m!=mesh0+0x100*r;
    }
    return n;
}
int main() {
    session(same);junk(0x40);stage();costume_tick();
    assert(bad(true)==0);
    const State s=save();
    unsigned failed=0;
    for(Order o:{same,other,fresh}) for(bool m:{true,false}) {
        modern=m;session(o);if(o==same) junk(0x40);
        restore(s,costume_after_load);
        unsigned n=bad(m);                    // at once: the state may resume in the middle of a frame
        costume_tick();n+=bad(m);
        std::printf("costume: %s, %s: %u bad joints\n",o==same?"same order":o==other?"another order":"a fresh session",m?"Modernized":"Vanilla",n);
        failed+=n!=0;
    }
    // A level's own state (nothing dressed) is left alone.
    modern=true;session(other);stage();psx_mod_write_word(level_index,3);const State plain=save();
    session(fresh);restore(plain,costume_after_load);failed+=bad(false)!=0;
    return failed?1:0;
}
'''

LOOK = r'''
#include "../../src/ttk/hidden_level_look.cpp"
''' + COMMON + r'''
static constexpr uint32_t models=0x80020000u,types=0x80030000u,mesh=0x80050000u;
struct Case {const char* name;uint32_t level,model,field,bytes;uint32_t* ours;};
int main() {
    const Case cases[]={{"totem pole boxes",4,87,8,64,&pole_array},{"valve wheel list",9,482,0x14,wheel_list_bytes,&wheel_list},
        {"street lamp list",0,160,0x14,lamp_list_bytes,&lamp_list},{"street lamp list",5,160,0x14,lamp_list_bytes,&lamp_list}};
    unsigned failed=0;
    for(const Case& c:cases) {
        auto pattern=[&](uint32_t i) {return 0xc0000000u+c.level*0x10000u+i;};
        new_session();std::memset(g_psx_ram,0,2u<<20);junk(0x40);
        psx_mod_write_word(level_word,c.level);psx_mod_write_word(models_word,models);psx_mod_write_word(0x800d2660u,types);
        psx_mod_write_half(types+28*160+16,160);psx_mod_write_word(models+4*c.model,mesh);
        const uint32_t block=psx_mod_alloc_guest_memory(c.bytes,16);
        for(uint32_t i=0;i<c.bytes;i+=4) psx_mod_write_word(block+i,pattern(i));
        psx_mod_write_word(mesh+c.field,block);
        const State bad=save();   // saved after a bad load: another block's bytes where the list should be
        std::vector<uint32_t> want;
        const bool wheel=c.level==9,list=c.level!=4;
        if(list) {
            psx_mod_write_word(block,0x2cu|(wheel?15u:lamp_quads)<<16);psx_mod_write_word(block+4+(wheel?15u:lamp_quads)*16,0x24u|(wheel?2u:lamp_tris)<<16);
            psx_mod_write_word(block+(wheel?4+15*16+4+32:lamp_disc_bytes),0x2cu|(wheel?2u:lamp_cap_count)<<16);psx_mod_write_word(block+c.bytes-4,0xffu);
        }
        for(uint32_t i=0;i<c.bytes;i+=4) want.push_back(psx_mod_read_word(block+i));
        const State s=save();
        for(Order o:{same,other,fresh}) for(bool owned:{false,true}) {
            new_session();*c.ours=0;
            if(o==same) junk(0x40); else if(o==other) junk(0x10000);
            if(owned) *c.ours=psx_mod_alloc_guest_memory(c.bytes,16);
            restore(s,ttk::hidden_look_after_load);
            const uint32_t at=psx_mod_read_word(mesh+c.field);unsigned n=0;
            for(uint32_t i=0;i<c.bytes;i+=4) n+=psx_mod_read_word(at+i)!=want[i/4];
            if(o==other) n+=at!=*c.ours;
            std::printf("%s, level %u, %s%s: %u bad words\n",c.name,c.level,o==same?"same order":o==other?"another order":"a fresh session",owned?", own block made":"",n);
            failed+=n!=0;
        }
        if(list) for(Order o:{same,other,fresh}) {
            new_session();*c.ours=0;if(o==same) junk(0x40); else if(o==other) junk(0x10000);
            restore(bad,ttk::hidden_look_after_load);
            failed+=(psx_mod_read_word(psx_mod_read_word(mesh+c.field))&0xffffu)!=0xffu;
        }
    }
    return failed?1:0;
}
'''


def costume_pack():
    """Three eras of 19 empty meshes in build_ttk_costume.py's container."""
    mesh = struct.pack('<7I', 0, 0, 0x18, 0, 0x18, 0x18, 0xff)
    out = b'TTKCOS1\0' + struct.pack('<2I', 1, 3)
    for group in (1, 6, 10):
        out += struct.pack('<2I', group, 19)
        for rot in range(19):
            out += struct.pack('<2I', rot, len(mesh)) + mesh
    return out + struct.pack('<I', 0)


@unittest.skipUnless(shutil.which('cc') and shutil.which('c++'), 'needs a C and a C++ compiler')
class SavedGuestPointers(unittest.TestCase):
    def build(self, text, *flags):
        tmp = Path(self.enterContext(tempfile.TemporaryDirectory(prefix='ttk-d22k1-')))
        (tmp / 'SDL.h').write_text('extern "C" char* SDL_GetBasePath(void);\nextern "C" void SDL_free(void*);\nextern "C" char* SDL_strdup(const char*);\nstruct SDL_GameController;\nunion SDL_Event;\nstruct SDL_Window;\n')
        (tmp / 'pack').write_bytes(costume_pack())
        (tmp / 'memory.c').write_text(MEMORY)
        (tmp / 'test.cpp').write_text(text.replace('../../src/ttk/', str(ROOT / 'src/ttk') + '/')
                                      + 'extern "C" char* SDL_GetBasePath(void) {return nullptr;}\nextern "C" void SDL_free(void*) {}\nextern "C" char* SDL_strdup(const char*) {return nullptr;}\n')
        inc = ['-I' + str(tmp), '-I' + str(ROOT / 'src/ttk'), '-I' + str(ROOT / 'psxrecomp/runtime/include')]
        subprocess.run(['cc', '-O1', '-w', *inc, '-c', str(tmp / 'memory.c'), '-o', str(tmp / 'memory.o')], check=True)
        subprocess.run(['c++', '-std=c++20', '-O1', '-w', *flags, *inc, str(tmp / 'test.cpp'), str(tmp / 'memory.o'), '-o', str(tmp / 'test')], check=True)
        return subprocess.run([str(tmp / 'test')], env={'DNTTK_COSTUME_PACK': str(tmp / 'pack')}, capture_output=True, text=True, timeout=60)

    def test_costume(self):
        r = self.build(COSTUME)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_model_lists(self):
        r = self.build(LOOK)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_they_fail_without_the_repair(self):
        for text in (COSTUME, LOOK):
            r = self.build(text, '-DWITHOUT_FIX')
            self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
            self.assertRegex(r.stdout, r'another order[^\n]*: [1-9]')


if __name__ == '__main__':
    unittest.main()
