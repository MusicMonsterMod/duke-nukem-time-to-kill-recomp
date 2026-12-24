// D19: ttk_live_env() is getenv() until the OPTIONS screens confirm a value.
#include "live_env.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

int main() {
    unsetenv("DNTTK_LIVE_TEST_A");
    setenv("DNTTK_LIVE_TEST_B","original",1);
    assert(ttk_live_env("DNTTK_LIVE_TEST_A")==nullptr);              // unset stays unset
    assert(!std::strcmp(ttk_live_env("DNTTK_LIVE_TEST_B"),"original"));
    ttk_live_env_set("DNTTK_LIVE_TEST_B","modern");
    assert(!std::strcmp(ttk_live_env("DNTTK_LIVE_TEST_B"),"modern"));  // the menu wins
    assert(!std::strcmp(std::getenv("DNTTK_LIVE_TEST_B"),"original")); // the environment is untouched
    ttk_live_env_set("DNTTK_LIVE_TEST_A","1");
    ttk_live_env_set("DNTTK_LIVE_TEST_B","original");
    assert(!std::strcmp(ttk_live_env("DNTTK_LIVE_TEST_A"),"1"));
    assert(!std::strcmp(ttk_live_env("DNTTK_LIVE_TEST_B"),"original"));
    assert(ttk_live_env("DNTTK_LIVE_TEST_C")==nullptr);
    // D40: the world renderer starts from the launch choice and follows a switch;
    // a developer switch is explicit only when set.
    setenv("DNTTK_WORLD_RENDERER","classic",1);
    assert(ttk_world_classic()==1);
    ttk_world_classic_set(0);
    assert(ttk_world_classic()==0);
    ttk_world_classic_set(1);
    assert(ttk_world_classic()==1);
    unsetenv("DNTTK_LIVE_TEST_S");
    assert(ttk_env_switch("DNTTK_LIVE_TEST_S")==-1);
    setenv("DNTTK_LIVE_TEST_S","",1);assert(ttk_env_switch("DNTTK_LIVE_TEST_S")==-1);
    setenv("DNTTK_LIVE_TEST_S","0",1);assert(ttk_env_switch("DNTTK_LIVE_TEST_S")==0);
    setenv("DNTTK_LIVE_TEST_S","1",1);assert(ttk_env_switch("DNTTK_LIVE_TEST_S")==1);
    // D53E: the confirmed table travels with a frame and puts a redraw
    // worker's values (its fork-time copy) back to the frame's.
    char pack[256];
    const size_t used=ttk_live_env_pack(pack,sizeof pack);
    assert(used>1 && pack[used-1]=='\0');
    ttk_live_env_set("DNTTK_LIVE_TEST_B","modern");
    ttk_live_env_unpack(pack,used);
    assert(!std::strcmp(ttk_live_env("DNTTK_LIVE_TEST_B"),"original"));
    assert(!std::strcmp(ttk_live_env("DNTTK_LIVE_TEST_A"),"1"));
    std::string text;   // a value from another process's memory, then freed
    text="DNTTK_LIVE_TEST_E";text.push_back('\0');text+="ttk";text.push_back('\0');text.push_back('\0');
    ttk_live_env_unpack(text.data(),text.size());
    text.assign(text.size(),'x');
    assert(!std::strcmp(ttk_live_env("DNTTK_LIVE_TEST_E"),"ttk"));
    assert(ttk_live_env_pack(pack,1)==1 && pack[0]=='\0');   // nothing fits: an empty table
    const char bad[]={'D','N','T','T','K','_','X'};   // no terminator: ignored
    ttk_live_env_unpack(bad,sizeof bad);
    assert(ttk_live_env("DNTTK_X")==nullptr);
    // D08AH7: more names than the menu has rows; none is dropped, and all of
    // them fit the block that travels with a frame.
    static std::string names[90];char big[4096];
    for(int i=0;i<90;++i) {names[i]="DNTTK_LIVE_TEST_MANY_"+std::to_string(i);ttk_live_env_set(names[i].c_str(),"original");}
    for(const auto& n:names)assert(ttk_live_env(n.c_str()) && !std::strcmp(ttk_live_env(n.c_str()),"original"));
    const size_t all=ttk_live_env_pack(big,sizeof big);
    ttk_live_env_set(names[89].c_str(),"modern");
    ttk_live_env_unpack(big,all);
    assert(!std::strcmp(ttk_live_env(names[89].c_str()),"original"));
    std::puts("PASS: live settings start from the environment and follow the menu");
    return 0;
}
