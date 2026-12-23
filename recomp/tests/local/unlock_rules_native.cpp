// D26O: dnunlock's tables and rules (unlock_rules.h), without the game.
#include "crystal_order_rules.h"
#include "unlock_rules.h"
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>

// D26O: dnunlock's level tables (slots of the level object table, each named
// once) and which doors a use runs.
static void test_unlock_rules() {
    namespace ur=ttk::unlock_rules;
    unsigned doors=0;
    for(const ur::Level& l:ur::levels) {
        uint64_t seen=0,set=0;
        for(unsigned i=0;i<l.door_count;++i) {
            assert(l.doors[i].slot && l.doors[i].slot<64 && !((seen>>l.doors[i].slot)&1));
            seen|=1ull<<l.doors[i].slot;++doors;
        }
        for(unsigned i=0;i<l.solve_count;++i) {
            assert(l.solves[i].slot && l.solves[i].slot<64 && !((set>>l.solves[i].slot)&1));
            set|=1ull<<l.solves[i].slot;
        }
        assert(!(seen&set) && ur::find(l.level)==&l);                     // a lock is not its own door
    }
    assert(doors==93 && !ur::find(4) && !ur::find(12) && !ur::find(21) && !ur::find(29));
    // The puzzles' exit machines hold crystals, never a table state.
    for(unsigned level:{0u,5u,9u}) for(uint8_t slot:ttk::crystal_rules::exit_set(level)->slots) {
        const ur::Level* l=ur::find(level);
        for(unsigned i=0;i<l->solve_count;++i)assert(l->solves[i].slot!=slot);
    }
    using R=ur::Rest;
    assert(ur::swing_rest(0,false)==R::Shut && ur::swing_rest(1,false)==R::Open);
    assert(ur::swing_rest(0,true)==R::Moving && ur::swing_rest(2,false)==R::Moving && ur::swing_rest(3,true)==R::Moving);
    assert(ur::slide_rest(1,false)==R::Shut && ur::slide_rest(5,false)==R::Shut && ur::slide_rest(4,false)==R::Open && ur::slide_rest(0,true)==R::Moving);
    assert(ur::wall_rest(0)==R::Shut && ur::wall_rest(1)==R::Open);
    // Any shut: open those; none shut: shut the rest once all are at rest.
    assert(ur::target(1,0)==R::Shut && ur::target(3,2)==R::Shut && ur::target(0,1)==R::Moving && ur::target(0,0)==R::Open);
    assert(!std::strcmp(ur::notice,"ALL LOCKS TOGGLED"));
    std::printf("PASS: D26O dnunlock level tables, door states and which doors a use runs\n");
}
int main() {test_unlock_rules();}
