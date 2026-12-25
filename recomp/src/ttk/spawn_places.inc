// D22I1: where the spawn tool puts a creature that does not walk. Included by
// spawn.inc after the second cast list. Contract:
// documentation/702-d22i1-spawn-places.md.
//
// Flyers and swimmers (classes 21, 27 and 52: types 44, 847 and 848) share one
// flight engine in their levels' overlays. It holds them only by the level's
// flight zones: boxes at *0x800deb60 (32 bytes: low corner +0, high corner
// +0x10; count 0x800df0e8). Each update 0x800a0a04 lists the zones around the
// creature; it picks its targets inside them, attacks Duke only while he is
// inside one, and is held to them. It never asks the walls. In no zone at all
// nothing holds it, and it leaves for the "middle" of a zone read from
// address 0. So a spawned one gets a zone: the level's own when Duke is in
// one, else a new box of open air around Duke, added to the zone table (moved
// to the horde block, as the cast list's nodes are).
//
// Turrets (class 9: 204, 540, 605) have no mount of their own: the level
// stands each on objects of its own (204 on 205, 540 on 541, 605 on 607 and
// three legs 777) at a fixed height over the floor. A spawned one gets the
// same objects at the same offsets, on the floor in front of Duke.
enum class SpawnPlace {ground,air,stand};
static uint32_t enemy_class(uint32_t type) {
    const uint32_t types=psx_mod_read_word(spawn_types);
    return type<spawn_type_count && cheat_ram(types,28*spawn_type_count)?psx_mod_read_byte(types+28*type+6):0;
}
static SpawnPlace spawn_place(int type) {
    switch(enemy_class(uint32_t(type))) {
    case 21: case 27: case 52: return SpawnPlace::air;
    case 9: return SpawnPlace::stand;
    default: return SpawnPlace::ground;
    }
}
struct SpawnSpot {int32_t x,y,z;};
// Where the live enemies are, so a flyer or a turret keeps its distance from
// those of earlier spawns too.
static std::vector<SpawnSpot> spawn_occupied() {
    std::vector<SpawnSpot> out;
    const uint32_t rows=psx_mod_read_word(0x800de720),count=psx_mod_read_word(0x800c56a0);
    if(!spawner_rows_ok(rows,count)) return out;
    uint32_t first=0,end=0;
    if(!cast_range(first,end)) first=end=0;
    for(uint32_t k=0;k<count+(end-first);++k) {
        const uint32_t row=rows+0x30*(k<count?k:first+(k-count)),actor=psx_mod_read_word(row+4);
        if((psx_mod_read_word(row+0x14)&1) && guest_actor_ok(actor))
            out.push_back({(int32_t)psx_mod_read_word(actor+4),(int32_t)psx_mod_read_word(actor+8),(int32_t)psx_mod_read_word(actor+12)});
    }
    return out;
}

// The level's collision under (x, z) at height y (0x8005d358): the floor and
// the ceiling of the layer there. False where the level has none.
static bool place_layer(const CPUState* cpu,int32_t x,int32_t y,int32_t z,int32_t& floor,int32_t& ceiling) {
    if(!cast_base) return false;
    const uint32_t at=cast_scratch_at();
    psx_mod_write_word(at,uint32_t(x));psx_mod_write_word(at+4,uint32_t(y));psx_mod_write_word(at+8,uint32_t(z));psx_mod_write_word(at+12,0);
    uint32_t code=2;
    if(!sleep_call(cpu,0x8005d358,at,at+16,at+20,at+24,&code) || code==2 || !psx_mod_read_word(at+24)) return false;
    ceiling=(int32_t)psx_mod_read_word(at+16);floor=(int32_t)psx_mod_read_word(at+20);
    return ceiling<floor;
}
// A row's facing (a quaternion, 4096 = 1; 0x8002abec turns it into the actor's
// yaw) toward angle a, 0 = +Z and a quarter turn = +X.
static void place_face(uint32_t row,double a) {
    psx_mod_write_word(row+0x18,0);psx_mod_write_word(row+0x20,0);
    psx_mod_write_word(row+0x1c,uint32_t(int32_t(std::lround(-std::sin(a/2)*4096))));
    psx_mod_write_word(row+0x24,uint32_t(int32_t(std::lround(std::cos(a/2)*4096))));
}

// Flight zones -----------------------------------------------------------
static constexpr uint32_t flight_table=0x800deb60,flight_count=0x800df0e8,flight_magic=0x314e5a46u;   // "FZN1"
static bool flight_live() {
    return cast_base && psx_mod_read_word(cast_base+32)==flight_magic && psx_mod_read_word(flight_table)==cast_zones_at();
}
// The level's zones moved to the horde block, once a level. A level load puts
// its own table back; a savestate carries both the table and the pointer.
static bool flight_begin() {
    if(flight_live()) return true;
    const uint32_t count=psx_mod_read_word(flight_count),zones=psx_mod_read_word(flight_table);
    if(!cast_base || count>=cast_zones_cap || (count && !guest_data_ok(zones,32*count))) return false;
    if(count) cast_copy(cast_zones_at(),zones,32*count);
    psx_mod_write_word(flight_table,cast_zones_at());
    psx_mod_write_word(cast_base+32,flight_magic);
    return true;
}
static FlightBox flight_read(uint32_t index) {
    FlightBox b;const uint32_t at=psx_mod_read_word(flight_table)+32*index;
    for(int k=0;k<3;++k) {b.lo[k]=(int32_t)psx_mod_read_word(at+4*k);b.hi[k]=(int32_t)psx_mod_read_word(at+16+4*k);}
    return b;
}
static bool flight_add(const FlightBox& b) {
    if(!flight_begin()) return false;
    const uint32_t count=psx_mod_read_word(flight_count);
    if(count>=cast_zones_cap) return false;
    const uint32_t at=cast_zones_at()+32*count;
    for(int k=0;k<3;++k) {psx_mod_write_word(at+4*k,uint32_t(b.lo[k]));psx_mod_write_word(at+16+4*k,uint32_t(b.hi[k]));}
    psx_mod_write_word(at+12,0);psx_mod_write_word(at+28,0);
    psx_mod_write_word(flight_count,count+1);
    std::fprintf(stderr,"[TTK spawn] flight zone %u: %d,%d,%d to %d,%d,%d\n",count,b.lo[0],b.lo[1],b.lo[2],b.hi[0],b.hi[1],b.hi[2]);
    return true;
}
// Solid placed objects as tall as Duke: closed doors above all. The level's
// collision does not hold them.
static std::vector<PushBounds> flight_doors() {
    std::vector<PushBounds> doors;
    const uint32_t rooms=psx_mod_read_word(0x800da454),count=psx_mod_read_word(0x800da47c);
    if(!count || count>128 || !cheat_ram(rooms,count*88)) return doors;
    for(unsigned room=0;room<count;++room) {
        uint32_t node=psx_mod_read_word(rooms+88*room+0x48);
        for(unsigned n=0;node && n<1024;++n) {
            if(!cheat_ram(node,12)) break;
            const uint32_t object=psx_mod_read_word(node+8);node=psx_mod_read_word(node+4);
            const uint32_t flags=object_type_flags(object);
            if(object==player || !flags || (flags&8)) continue;
            for(unsigned i=0,boxes=object_box_count(object);i<boxes;++i) {
                PushBounds b;
                if(push_bounds(object,b,i) && b.y1-b.y0>=1024) doors.push_back(b);
            }
        }
    }
    return doors;
}
// A new zone's box around (x, y, z). A cell counts by the nearest floor and
// ceiling over its corners and its middle, and not at all with a door in it.
static bool flight_find(const CPUState* cpu,int32_t x,int32_t y,int32_t z,double view,FlightBox& box) {
    const uint32_t header=psx_mod_read_word(0x800da330);   // LEVELxx.COL: its box starts the grid
    if(!cheat_ram(header,32)) return false;
    const int32_t ox=(int32_t)psx_mod_read_word(header),oz=(int32_t)psx_mod_read_word(header+8);
    const int cx=flight_cell_of(x,ox),cz=flight_cell_of(z,oz);
    const auto doors=flight_doors();
    return flight_grow(x,y,z,ox,oz,view,[&](int dx,int dz) {
        FlightCell c;c.floor=INT32_MAX;c.ceiling=INT32_MIN;
        const int32_t x0=ox+(cx+dx)*flight_cell,z0=oz+(cz+dz)*flight_cell;
        static constexpr int32_t in[5][2]={{512,500},{8,8},{1015,8},{8,1015},{1015,1015}};
        for(const auto& p:in) {
            int32_t floor=0,ceiling=0;
            if(!place_layer(cpu,x0+p[0],y,z0+p[1],floor,ceiling)) return c;
            c.floor=std::min(c.floor,floor);c.ceiling=std::max(c.ceiling,ceiling);
        }
        c.open=true;
        for(const auto& b:doors)
            if(b.x1>x0 && b.x0<x0+flight_cell && b.z1>z0 && b.z0<z0+flight_cell && b.y1>=c.floor-flight_floor && b.y0<=c.floor-1024) c.open=false;
        return c;
    },box);
}
static constexpr double flight_spacing=520;
// The creation starts the flight clip 317, whose first step lifts the
// creature this far above its row.
static constexpr int32_t flight_lift=1050;
// Up to count spots in the air: inside one flight zone with Duke, in his
// sight, nearest the view first. The zone is the level's own when Duke is in
// one (the largest there), else a new one.
static std::vector<SpawnSpot> spawn_air_spots(CPUState* cpu,int count,double view,unsigned& tried) {
    const int32_t px=(int32_t)psx_mod_read_word(player+4),py=(int32_t)psx_mod_read_word(player+8),pz=(int32_t)psx_mod_read_word(player+12);
    std::vector<SpawnSpot> spots;
    const auto taken=spawn_occupied();
    const auto search=[&](const FlightBox& b) {
        spots.clear();
        for(int turn=0;turn<=180 && int(spots.size())<count;turn=turn>0?-turn:15-turn)
            for(int d:{1500,1800,1200,2200,900,2800,3500,600}) for(int up:{150,650,1200}) {
                if(int(spots.size())>=count) break;
                const double a=view+turn*3.141592653589793/180;
                const double x=px+std::sin(a)*d,y=py-up,z=pz+std::cos(a)*d;
                if(!b.has(x,y,z)) continue;
                bool near=false;
                for(const auto& q:spots) near|=std::hypot(q.x-x,q.y-y,q.z-z)<flight_spacing;
                for(const auto& q:taken) near|=std::hypot(q.x-x,q.y-y,q.z-z)<flight_spacing;
                if(near) continue;
                ++tried;
                const double from[3]={double(px),double(py),double(pz)},to[3]={x,y,z};double hit[3];int wall=0;
                if(!view_segment_query(cpu,from,to,hit,wall) || wall==1) continue;
                spots.push_back({int32_t(std::lround(x)),int32_t(std::lround(y)),int32_t(std::lround(z))});
            }
        return !spots.empty();
    };
    std::vector<FlightBox> zones;
    const uint32_t zone_count=psx_mod_read_word(flight_count);
    if(zone_count && zone_count<=cast_zones_cap && guest_data_ok(psx_mod_read_word(flight_table),32*zone_count))
        for(uint32_t i=0;i<zone_count;++i) {const FlightBox b=flight_read(i);if(b.has(px,py,pz)) zones.push_back(b);}
    const auto size=[](const FlightBox& b){return double(b.hi[0]-b.lo[0])*(b.hi[1]-b.lo[1])*(b.hi[2]-b.lo[2]);};
    std::sort(zones.begin(),zones.end(),[&](const FlightBox& a,const FlightBox& b){return size(a)>size(b);});
    for(const auto& b:zones) if(search(b)) return spots;
    FlightBox b;
    if(!flight_find(cpu,px,py,pz,view,b) || !search(b) || !flight_add(b)) spots.clear();
    return spots;
}

// Turret stands ----------------------------------------------------------
struct StandPart {uint32_t row;int32_t dx,dy,dz;};   // dy: down from the turret
struct Stand {int32_t height=0;std::vector<StandPart> parts;};   // the turret's height over its floor
static constexpr int32_t stand_reach=480,stand_drop=700;
static constexpr double stand_distance=1500,stand_spacing=1100;
// How the level stands the turret of this row: every object it places under
// it, between it and its floor.
static bool stand_read(const CPUState* cpu,uint32_t row,Stand& s) {
    const uint32_t table=psx_mod_read_word(0x800de720),count=psx_mod_read_word(0x800c56a0),total=psx_mod_read_word(0x800de724);
    if(!spawner_rows_ok(table,total) || total<count) return false;
    const auto word=[](uint32_t r,int k){return (int32_t)psx_mod_read_word(r+8+4*k);};
    int32_t floor=0,ceiling=0;
    if(!place_layer(cpu,word(row,0),word(row,1),word(row,2),floor,ceiling)) return false;
    s.height=floor-word(row,1);
    if(s.height<=0 || s.height>1024) return false;
    for(uint32_t i=count;i<total;++i) {
        const uint32_t r=table+48*i,type=psx_mod_read_word(r);
        if(!type || type>=spawn_type_count) continue;
        const StandPart p{r,word(r,0)-word(row,0),word(r,1)-word(row,1),word(r,2)-word(row,2)};
        if(std::abs(p.dx)<=stand_reach && std::abs(p.dz)<=stand_reach && p.dy>0 && p.dy<=std::min(s.height,stand_drop)) s.parts.push_back(p);
    }
    return true;
}
// The stand's objects under a turret at (x, y, z), made by the game's own
// creator as the level places them (their facing included).
static unsigned stand_build(CPUState* cpu,const Stand& s,const SpawnSpot& at) {
    unsigned made=0;
    for(const auto& p:s.parts) {
        const uint32_t type=psx_mod_read_word(p.row);
        if(!spawn_model_ready(type) || !psx_mod_read_word(spawn_free)) continue;
        const uint32_t position[4]={uint32_t(at.x+p.dx),uint32_t(at.y+p.dy),uint32_t(at.z+p.dz),0};
        uint32_t object=0;
        if(!cheat_call(cpu,0x80095a74,type,uint32_t(int32_t(int8_t(psx_mod_read_byte(player+0x2e)))),position,4,&object) ||
           !cheat_ram(object,96) || psx_mod_read_half(object+0x2c)!=type) continue;
        sleep_call(cpu,0x8002abec,p.row+0x18,object+0x1c);
        ++made;
    }
    return made;
}
