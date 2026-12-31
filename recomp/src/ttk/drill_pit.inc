// D45: MINER 69ER's drill pit, the lamp rule (documentation/666-d45-drill-pit.md;
// drill_pit.h). Included by modern_controls.cpp after club_lights.inc; the
// events are in drill_events.inc.
//
// A room holding the drill's cutter head (by model) is a drill pit. In RELIT
// its painted light is dimmed well down (drill_ambient) and lamps added at
// every load (not written by "lamp save") carry it, the warm and cool split
// of the design's "Hellmouth" look (B):
// - the key: a molten red-orange light at the cutter face under the head,
//   breathing with the turn and flaring in a surge, two churn lights on
//   the floor either side of it, flickering like the cut, and a warm crown
//   light over the head (its top faces away from the key);
// - (the wall lamps' teal pools, which set the drill against cool rock, are
//   prop lamps: wall_globe_light in prop_lights.cpp, in any level);
// - the alarm: a red beacon on the column, sweeping round while an event runs;
// - the flash: the arrival blast's fire on the east wall;
// - the shaft: a cold cyan light low in the open shaft at the pit's end
//   (the way on: the monkey bars cross the pit to it), breathing slowly.
// Lighting ORIGINAL draws no lamps; Vanilla and Classic never run this.
// "drill off" (session) reloads the lamps without the rule.
// Developer: DNTTK_DRILL=0 (start with it off), DNTTK_DRILL_AMBIENT=<percent>.
static PSX_RL float drill_ambient=0.10f;
PSX_RL_COPY(drill_ambient)
enum {drill_role_none=0,drill_role_key,drill_role_churn,drill_role_crown,drill_role_alarm,drill_role_flash,drill_role_shaft};
static PSX_RL_OBJ struct DrillPit {
    std::vector<uint8_t> room;                 // per room: 1 = a drill pit
    int pit=-1;                                // the (first) pit room
    uint32_t head=0;std::vector<uint32_t> lobes;
    double head_p[3]={0,0,0},hole[3]={0,0,0},blast[3]={0,0,0},alarm[3]={0,0,0};
    double room_lo[3]={0,0,0},room_hi[3]={0,0,0};
    bool hole_ok=false;unsigned lamps=0;
} drill;
PSX_RL_COPY(drill)
static void drill_tune_once() {
    static bool done=false;
    if(done) return;
    done=true;
    if(const char* e=std::getenv("DNTTK_DRILL");e && e[0]=='0') drill_fx.on.store(false);
    if(const char* e=std::getenv("DNTTK_DRILL_AMBIENT")) drill_ambient=std::clamp((float)std::atof(e),0.0f,100.0f)/100.0f;
}
static void drill_reset() {drill.room.clear();drill.pit=-1;drill.head=0;drill.lobes.clear();drill.hole_ok=false;drill.lamps=0;
                          drill_fx.found.store(false);drill_fx.shaft.o.store(0);drill_fx.blast.o.store(0);drill_fx.lobes.store(0);}
static bool drill_room(int room) {return room>=0 && (size_t)room<drill.room.size() && drill.room[(size_t)room] && drill_fx.on.load(std::memory_order_relaxed);}
static float drill_ambient_now() {drill_tune_once();return drill_ambient;}
// D45C: the way to the pit. One ambient lights the whole image, so the pit seen
// from its bright approach went dark at once as Duke stepped in. Along the
// approach the ambient follows his steps instead, and is the pit's before the
// opening fills the view and the arrival blast plays (1536 out).
static float drill_approach_ambient(int room,float ambient) {
    if(!drill_fx.on.load(std::memory_order_relaxed) || drill.pit<0 || drill_room(room)) return ambient;
    const double x=(int32_t)psx_mod_read_word(player+4),y=(int32_t)psx_mod_read_word(player+8),out=(int32_t)psx_mod_read_word(player+12)-drill.room_hi[2];
    if(x<=drill.room_lo[0] || x>=drill.room_hi[0] || y<=drill.room_lo[1] || y>=drill.room_hi[1] || out>=5000) return ambient;
    if(out<drill.room_lo[2]-drill.room_hi[2]) return ambient;   // in the pit with the camera still behind: the pit's
    const float t=(float)std::clamp((out-1536)/(5000-1536),0.0,1.0),k=t*t*(3-2*t),pit=drill_ambient_now();
    return pit+(ambient-pit)*k;
}
static void drill_add(const double p[3],float r,float g,float b,float k,float radius,int role,const char* note) {
    if(!drill_part("lamps")) return;
    LevelLamp l{};
    for(int i=0;i<3;++i) l.p[i]=std::round(p[i]);
    l.rgb[0]=r;l.rgb[1]=g;l.rgb[2]=b;l.radius=radius;l.k=k;
    l.style=role?lamp_pulse:lamp_steady;   // a role's level is drill_lamp_value (the bake gives it a channel)
    l.note=note;l.room=drill.pit;l.club=2;l.drill=role;l.wall_checked=true;
    level_lamps.push_back(l);++drill.lamps;
}
// The level a role's lamp shows now (lamp_level_value, live and baked).
static float drill_lamp_value(const LevelLamp& l) {
    const uint32_t t=light_ticks;
    const float heat=drill_fx.heat.load(std::memory_order_relaxed);
    const float n=(float)(((t*2654435761u)^((uint32_t)l.drill*40503u))>>24&255)/255.0f;
    switch(l.drill) {
    case drill_role_key: return heat*(0.86f+0.10f*std::sin(t*0.42f)+0.06f*n);
    case drill_role_churn: return heat*(0.70f+0.30f*n);
    case drill_role_crown: return heat*(0.92f+0.08f*n);
    case drill_role_alarm: {
        // A beacon turning: a sharp peak once a turn, a faint floor between.
        const float a=drill_fx.alarm.load(std::memory_order_relaxed);
        if(a<=0.001f) return 0;
        const float c=std::cos(drill_fx.alarm_phase.load(std::memory_order_relaxed));
        return a*(0.18f+0.82f*std::pow(std::max(0.0f,c),6.0f));
    }
    case drill_role_flash: return drill_fx.flash.load(std::memory_order_relaxed)*(0.80f+0.20f*n);
    case drill_role_shaft: return 0.88f+0.12f*std::sin(t*0.07f);
    default: return 1;
    }
}
// The alarm and the flash are dark but for an event: held at 0 where the bake
// has no channel for them (any other mean lit a model the blast leaves on the
// east wall, beside the flash, for good).
static float drill_lamp_mean(int role) {return role==drill_role_alarm||role==drill_role_flash?0.0f:role==drill_role_shaft?0.88f:1.0f;}
static float drill_lamp_swing(int role) {return role==drill_role_alarm||role==drill_role_flash?1.0f:role==drill_role_shaft?0.12f:0.5f;}
// The pit room's open shaft: a horizontal portal in its floor (all four
// corners at one height, below the room's standing floor).
static bool drill_find_hole(uint32_t table,uint32_t rooms,uint32_t r,double out[3]) {
    const uint32_t rec=table+88*r;
    const unsigned cnt=psx_mod_read_byte(rec+0x30);const uint32_t pp=psx_mod_read_word(rec+0x38);
    if(!cnt || cnt>32 || pp<0x80010000u || pp>0x801fff00u-36*cnt) return false;
    double org[3];for(int k=0;k<3;++k) org[k]=(int32_t)psx_mod_read_word(rec+4*k);
    for(unsigned i=0;i<cnt;++i) {
        const uint32_t q=pp+36*i;
        const int to=(int16_t)psx_mod_read_half(q+14);
        if(to<0 || (uint32_t)to>=rooms) continue;
        double v[4][3],c[3]={0,0,0};bool flat=true;
        for(int j=0;j<4;++j) for(int k=0;k<3;++k) {v[j][k]=org[k]+(int16_t)psx_mod_read_half(q+8*j+2*k);c[k]+=v[j][k]/4;}
        for(int j=1;j<4;++j) flat&=std::abs(v[j][1]-v[0][1])<1;
        if(!flat || c[1]<drill.head_p[1]) continue;   // a floor opening: under the head's origin
        for(int k=0;k<3;++k) out[k]=c[k];
        return true;
    }
    return false;
}
// Once a level's rooms are built (club_apply, game thread).
static void drill_apply(uint32_t table,uint32_t rooms) {
    drill_tune_once();
    drill_reset();
    if(!drill_fx.on.load(std::memory_order_relaxed)) return;
    struct Prop {uint32_t o,r;double p[3],yaw;};
    std::vector<Prop> heads,globes,beams;std::vector<std::pair<uint32_t,uint32_t>> lobes;
    for(uint32_t r=0;r<rooms;++r) for(uint32_t head_at:{0x48u,0x4cu}) {
        uint32_t node=psx_mod_read_word(table+88*r+head_at);
        for(unsigned guard=0;node && guard<1024;++guard) {
            if(node<0x80010000u || node>0x801ffff0u || (node&3)) break;
            const uint32_t o=psx_mod_read_word(node+8);node=psx_mod_read_word(node+4);
            if(o<0x80010000u || o>0x801fff00u || (o&3) || psx_mod_read_byte(o+0x14)!=1) continue;
            const uint32_t mesh=psx_mod_read_word(o+0x44);
            Prop p{o,r,{0,0,0},(int16_t)psx_mod_read_half(o+0x1c)*(2*3.14159265358979/4096)};
            for(int k=0;k<3;++k) p.p[k]=(int32_t)psx_mod_read_word(o+4+4*k);
            if(drill_head_mesh(mesh)) heads.push_back(p);
            else if(pit_globe_mesh(mesh)) globes.push_back(p);
            else if(pit_beam_mesh(mesh)) beams.push_back(p);
            else if(drill_lobe_mesh(mesh)) lobes.emplace_back(o,r);
        }
    }
    if(heads.empty()) return;
    drill.room.assign(rooms,0);
    for(const Prop& h:heads) drill.room[h.r]=1;
    const Prop& h=heads[0];
    drill.pit=(int)h.r;drill.head=h.o;
    for(int k=0;k<3;++k) drill.head_p[k]=h.p[k];
    for(const auto& [o,r]:lobes) if(r==h.r) drill.lobes.push_back(o);
    for(size_t i=0;i<4;++i) drill_fx.lobe[i].store(i<drill.lobes.size()?drill.lobes[i]:0);
    drill_fx.lobes.store((unsigned)std::min<size_t>(4,drill.lobes.size()));
    for(int k=0;k<3;++k) drill_fx.head_at[k].store((float)h.p[k]);
    // The room's bounds (its pieces), for the blast's wall.
    {
        const uint32_t a=table+88*h.r;
        const unsigned n=psx_mod_read_byte(a+0x32);const uint32_t list=psx_mod_read_word(a+0x40);
        double lo[3]={1e300,1e300,1e300},hi[3]={-1e300,-1e300,-1e300};
        for(unsigned i=0;n && i<n && list>=0x80010000u && list<=0x80200000u-n*4;++i) {
            const uint32_t piece=psx_mod_read_word(list+4*i);
            if(piece<0x80010000u || piece>0x801f0000u || (piece&3)) continue;
            for(int k=0;k<3;++k) {
                const double o=(int32_t)psx_mod_read_word(a+4*k);
                lo[k]=std::min(lo[k],o+(int16_t)psx_mod_read_half(piece+4+2*k));
                hi[k]=std::max(hi[k],o+(int16_t)psx_mod_read_half(piece+12+2*k));
            }
        }
        if(lo[0]>hi[0]) for(int k=0;k<3;++k) {lo[k]=h.p[k]-4000;hi[k]=h.p[k]+4000;}
        for(int k=0;k<3;++k) {drill.room_lo[k]=lo[k];drill.room_hi[k]=hi[k];}
    }
    const double hx=h.p[0],hy=h.p[1],hz=h.p[2];
    // The key and the churn (B: 6000 and 2600 reach, under the head).
    const double key[3]={hx,hy+855,hz},c0[3]={hx,hy+855,hz-2528},c1[3]={hx,hy+855,hz+2528};
    drill_add(key,1.00f,0.22f,0.04f,2.6f,6000,drill_role_key,"drill key (cutter face)");
    drill_add(c0,1.00f,0.30f,0.05f,0.9f,2600,drill_role_churn,"drill churn");
    drill_add(c1,1.00f,0.30f,0.05f,0.9f,2600,drill_role_churn,"drill churn");
    // The crown: the heat rising off the cut lights the head's top and the
    // column's foot (the key, under the head, cannot reach them).
    const double crown[3]={hx,hy-2600,hz};
    drill_add(crown,1.00f,0.38f,0.10f,1.3f,4800,drill_role_crown,"drill crown (heat over the head)");
    // The wall lamps light their walls as prop lamps (prop_lights.cpp
    // wall_globe_light, in any level), not by this rule.
    // The alarm high on the column, over the gantry (3945 over the head's
    // origin, prototype B's place), reaching the column, the gantry and the
    // head's top (farther, it lit a translucent sheet by the ledge).
    drill.alarm[0]=hx;drill.alarm[1]=hy-3945;drill.alarm[2]=hz;
    drill_add(drill.alarm,1.00f,0.08f,0.05f,1.1f,3000,drill_role_alarm,"drill alarm (column beacon)");
    // The blast: high on the east wall (+x), toward the entrance end (+z).
    drill.blast[0]=drill.room_hi[0]-300;drill.blast[1]=hy-2545;drill.blast[2]=hz+0.6*(drill.room_hi[2]-hz);
    drill_add(drill.blast,1.00f,0.55f,0.20f,3.0f,7000,drill_role_flash,"drill blast (east wall)");
    // The shaft: a light low in the open shaft (the way on).
    drill.hole_ok=drill_find_hole(table,rooms,h.r,drill.hole);
    if(drill.hole_ok) {
        const double p[3]={drill.hole[0],drill.hole[1]-200,drill.hole[2]};
        drill_add(p,0.35f,0.95f,1.00f,1.2f,3600,drill_role_shaft,"drill shaft (the way on)");
    }
    // The column and the flare are drawn with the gantry beam nearest them
    // (a beam's record turns it by its yaw only).
    auto anchor=[&](DrillAnchor& a,const double w[3],const std::vector<Prop>& from) {
        const Prop* best=nullptr;double bd=1e300;
        for(const Prop& g:from) {
            if(g.r!=h.r) continue;
            const double dx=g.p[0]-w[0],dz=g.p[2]-w[2],d=dx*dx+dz*dz;
            if(d<bd) {bd=d;best=&g;}
        }
        if(!best) return;
        double m[3];window_ray_unplace(m,best->p,best->yaw,w);
        for(int k=0;k<3;++k) a.at[k].store((float)m[k]);
        a.o.store(best->o);
    };
    if(drill.hole_ok) {
        anchor(drill_fx.shaft,drill.hole,beams.empty()?globes:beams);
        drill_fx.shaft_h.store((float)std::clamp(drill.hole[1]-(hy-3030),2000.0,9000.0));   // up to the gantry
    }
    anchor(drill_fx.blast,drill.blast,beams.empty()?globes:beams);
    drill_fx.found.store(true);
    std::fprintf(stderr,"[TTK drill] level %u: drill pit room %d (head %08x, %zu lobes), shaft %s, %u lamps added; blast at %.0f %.0f %.0f\n",
                 level_lamps_level,drill.pit,drill.head,drill.lobes.size(),drill.hole_ok?"found":"not found",drill.lamps,drill.blast[0],drill.blast[1],drill.blast[2]);
}
// "drill" state; "drill off|on" (session; reloads the lamps).
static void drill_console_lamps(const char* rest) {
    auto say=[](const char* t){level_lamp_notice("%s",t);};
    while(*rest==' ') ++rest;
    char b[220];
    if(!std::strcmp(rest,"off") || !std::strcmp(rest,"on")) {
        drill_fx.on.store(rest[1]=='n');
        level_lamps_load(level_lamps_level);level_lamp_snapshot();
        std::snprintf(b,sizeof b,"Drill pit %s (session): lamps reloaded",rest[1]=='n'?"on":"off");say(b);
        return;
    }
    const char* why="";const float t=relit_room>=0?relit_room_target(relit_room,&why):0;
    std::snprintf(b,sizeof b,"Drill pit %s: room %d, %zu lobes, shaft %s, %u lamps. Camera room %d %s (ambient %.0f%%)",
                  drill_fx.on.load()?"on":"off",drill.pit,drill.lobes.size(),drill.hole_ok?"found":"none",drill.lamps,relit_room,drill_room(relit_room)?"is the pit":"is not",t*100);
    say(b);
}
