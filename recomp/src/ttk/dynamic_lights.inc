// D41A: dynamic lights (documentation/413-d41-lighting-case-study.md).
//
// The original game paints its light into vertex colors (Gouraud) and never
// computes any: there are no light entities, its GTE lighting routines are
// never called, and a blast lights nothing. Polymorph emits every world, prop
// and actor polygon itself with view-space corners (near_clip.cpp); with this
// job each lit corner also carries its world position (relative to the eye),
// and the OpenGL renderer adds the frame's lights per pixel to the original
// vertex color before the PS1 texture multiply: the baked light stays, real
// light lands on top of it, falls off with distance and faces the surfaces it
// reaches (the face normal comes from screen-space derivatives).
//
// Light sources here (game ticks, main process):
// - blasts: the blast sound 0x8006b73c (position in a1) from the projectile,
//   pipe bomb, dynamite and gib blasts (note 370 D39F map), and the barrel
//   0x80097090 (shake request, a1 position): a warm flash that swells over a
//   tic and fades over half a second.
// - D41B shots: every round's launch (0x800718ac, Duke's and the enemies')
//   lights a muzzle flash at its launch point in its type's color, rounds in
//   flight carry light, and a round that meets a wall (0x8006f1b8) lights a
//   short spark; blasts are sized per source. Weapons without rounds (energy
//   beam, flamethrower) light Duke's hand flash (player word 0 bit 3).
// - D41I fire: flames in flight from the flamethrowers and burning objects
//   (enemies, Duke; flag word bit 0x800) as flickering fire lights.
// - D41J upgrades: the HiTemp Flamethrower's flames and hand flash light
//   blue and the Laser Gatling's bolts red (D41J1).
// - D41D level lamps (level_lights.inc): placed lights per level.
// - console "light": a test light at Duke ("light", "light <r> <g> <b>
//   [radius]", "light off").
// The per-image list (LightView) travels to redraw workers in RenderState and
// is sent with each image (psx_mod_gpu_set_lights) where the host walk sets
// the frame's camera (host_visibility.inc). Modernized Polymorph only:
// Vanilla and the Classic renderer draw nothing different. Developer
// DNTTK_LIGHTS=off disables (LIGHTING ORIGINAL), relit dims the painted light
// (D41E, relit.inc); DNTTK_LIGHT_AMBIENT=<percent> fixes the scale of the
// original colors of lit surfaces.
// D41T: chain counts the blasts a blast light has taken in (1 for its own).
struct LightSrc {double p[3];float rgb[3];double radius;int age,life,kind,chain=1;float k=1;double reach=0;};
enum {light_kind_blast=1,light_kind_muzzle=2,light_kind_test=3,light_kind_spark=4};
static PSX_RL_OBJ LightSrc light_srcs[24]; PSX_RL_COPY(light_srcs)
static PSX_RL unsigned light_src_count;
PSX_RL_COPY(light_src_count)
// D41H: smooth tells near_clip.cpp to give model corners smoothed normals
// (console "light smooth on|off", DNTTK_SMOOTH_LIGHT=0 developer default off).
// D41F: nsh shadowed lights (light_shadows.inc); their lights' flags name the slot.
// D41T: LightViewN<64> stages a tick's candidates (every source fits); the
// published LightView holds the 32 that matter (the draw-time state stays small).
template<unsigned N> struct LightViewN {uint32_t n=0;float amb=1;bool smooth=true;PSXModLight l[N];uint32_t nsh=0;PSXModShadow sh[PSX_MOD_SHADOW_SLOTS];
    // D41M: baked lamps (lamp_bake.inc): the gain on their steady light and
    // each lamp's current color (its channel light), bake_n 0 when no bake.
    uint32_t bake_n=0;float bake_gain=1;float bake_rgb[PSX_MOD_BAKE_LAMPS*3];
    // D41S: glow sources (rounds and bolts in flight, flames): x y z, reach, r g b, kind (0 round, 1 flame).
    uint32_t ng=0;float glow[16*8];};
static constexpr unsigned light_stage_max=64;
using LightView=LightViewN<PSX_MOD_MAX_LIGHTS>;
using LightStage=LightViewN<light_stage_max>;
static PSX_RL_OBJ LightView light_view;                 // this image's lights (RenderState)
PSX_RL_COPY(light_view)
static std::atomic<int> light_console{0};    // 1 add test light, 2 clear
static std::atomic<int> light_smooth{-1};     // D41H session override (-1 default)
static bool light_smooth_on() {
    const int o=light_smooth.load(std::memory_order_relaxed);
    if(o>=0) return o!=0;
    static const bool v=[]{const char* t=std::getenv("DNTTK_SMOOTH_LIGHT");return !(t && t[0]=='0');}();return v;
}
static float light_console_rgb[3]={1.0f,0.85f,0.6f};static double light_console_radius=4000;
static bool light_console_at;static double light_console_pos[3];   // D41K: "light at x y z ..."
static PSX_RL uint64_t light_blasts,light_muzzles,light_uploads,light_enemy_muzzles,light_sparks;
PSX_RL_COPY(light_blasts) PSX_RL_COPY(light_muzzles) PSX_RL_COPY(light_uploads) PSX_RL_COPY(light_enemy_muzzles)
PSX_RL_COPY(light_sparks)
static PSX_RL uint32_t light_ticks,light_duke_launch_tick=~0u;  // D41B: game tics; Duke's last launch
PSX_RL_COPY(light_ticks) PSX_RL_COPY(light_duke_launch_tick)
static bool light_duke_flash_pending;
static uint32_t light_loads;
static bool lights_enabled() {
    const char* t=ttk_live_env("DNTTK_LIGHTS");
    return input_modernized() && !ttk_world_classic() && !(t && !std::strcmp(t,"off"));
}
// D41AD: LIGHTING ENHANCED is the budget mode (note 553): the renderer reads
// the bake once a pixel through a chart worked out per vertex, uses the lean
// program wherever nothing lights a batch, and the live lights (flashes,
// blasts, rounds, fires, prop lights) only where they reach; no live shadows.
// RELIT keeps the full pipeline. "light budget on|off" (session, live env
// DNTTK_LIGHT_BUDGET) shows today's ENHANCED as before, for comparisons.
static bool light_budget_on() {
    if(!lights_enabled()) return false;
    const char* t=ttk_live_env("DNTTK_LIGHTS");
    if(t && !std::strcmp(t,"relit")) return false;
    const char* b=ttk_live_env("DNTTK_LIGHT_BUDGET");
    return !(b && !std::strcmp(b,"off"));
}
// D41E (relit.inc): the painted light's scale for this tick: 1 in Enhanced,
// the camera room's eased value in Relit; DNTTK_LIGHT_AMBIENT fixes it.
static PSX_RL float light_relit_amb=1.0f;
PSX_RL_COPY(light_relit_amb)
static void relit_tick();
static bool light_relit_lamp_gain(float& gain,float& reach);
static float light_ambient() {
    static const float v=[]{const char* t=std::getenv("DNTTK_LIGHT_AMBIENT");
        const long n=t?std::atol(t):-1;return n>=0 && n<=200 ? n/100.0f : -1.0f;}();
    return v>=0?v:light_relit_amb;
}
static double light_envelope(const LightSrc& s);
static LightSrc* light_add(const double p[3],float r,float g,float b,double radius,int life,int kind) {
    unsigned at=light_src_count;
    if(at>=std::size(light_srcs)) {
        // D41T: full, replace the dimmest source now (never a test light; with
        // only test lights the new one is dropped). Was: the oldest, so the
        // long blasts went first in a firefight.
        int best=-1;double dim=1e30;
        for(unsigned i=0;i<light_src_count;++i) {
            const LightSrc& o=light_srcs[i];
            if(o.kind==light_kind_test) continue;
            const double k=light_envelope(o)*std::max({o.rgb[0],o.rgb[1],o.rgb[2]})*o.radius;
            if(k<dim) {dim=k;best=(int)i;}
        }
        if(best<0) return nullptr;
        at=(unsigned)best;
    } else ++light_src_count;
    LightSrc& s=light_srcs[at];
    for(int i=0;i<3;++i) s.p[i]=p[i];
    s.rgb[0]=r;s.rgb[1]=g;s.rgb[2]=b;s.radius=radius;s.age=0;s.life=life;s.kind=kind;s.chain=1;s.k=1;s.reach=radius;
    return &s;
}
// D41T: rebuild the light view once a tick (lights_tick), and at the image's
// capture when an event since then changed the sources (render_state_save),
// never once per event: a 20-barrel chain rebuilt it 20 times in one tick.
static PSX_RL bool light_dirty;
PSX_RL_COPY(light_dirty)
// Brightness over a light's life: blasts swell for a tic then fall away,
// the muzzle flash is on for its tic and gone, a test light stays.
static double light_envelope(const LightSrc& s) {
    if(s.kind==light_kind_test || s.life<=0) return 1;
    const double t=(double)s.age/s.life;
    if(t>=1) return 0;
    if(s.kind==light_kind_muzzle || s.kind==light_kind_spark) return s.age==0?1:0.45*(1-t);
    if(s.age==0) return 0.8;
    const double f=1-t;return f*f;
}
// D41B: shot lights by projectile type (note 413 sections 7 and 10). The
// launcher 0x800718ac (a0 shooter, a1 origin, a3 type) starts every round,
// Duke's and the enemies', at its real muzzle point; 0x8006f1b8 (a0 the
// round, a1 the point) is where a round meets a wall or an actor. Rounds in
// flight: the projectile pool 0x800da978 holds 96 records of 0x60 bytes (+0
// flags, 3 while a round flies; +4 position; +0x30 type), read each tick,
// never stored. Values are TTK units (Duke's shoulder is about 620 up) and
// game tics; Quake's muzzle flash (radius 200 for 0.1 s) and EDuke32
// Polymer's orange muzzle light are the reference for the warm guns.
struct ShotLight {
    uint8_t type;
    float mz[3];double mr;int ml;   // muzzle flash at the launch point (life 0: none)
    float im[3];double ir;int il;   // impact where the round stops (life 0: none)
    float fl[3];double fr;          // in flight (radius 0: none)
    // D56: a bolt drawn as a sprite (pool flag bit 0, not the value 3 of
    // rounds): lit in flight on bit 0, and a burst where it vanishes (it
    // hits a character without calling the wall-hit routine).
    bool bolt=false;
};
static constexpr ShotLight shot_lights[]={
    {0,{0.85f,0.58f,0.28f},3400,3,{1.00f,0.78f,0.42f},1500,2,{0,0,0},0},          // Desert Eagle / pistol rounds
    {1,{0.95f,0.62f,0.30f},4400,3,{1.00f,0.78f,0.42f},1100,2,{0,0,0},0},          // shotgun pellets
    {2,{0.85f,0.58f,0.28f},2800,3,{1.00f,0.78f,0.42f},1200,2,{0,0,0},0},          // enemy rounds (pig cops; level 0 probe)
    {6,{1.00f,0.64f,0.30f},4600,3,{1.00f,0.78f,0.42f},1600,2,{0,0,0},0},          // Buffalo Rifle
    {7,{0.85f,0.60f,0.30f},3000,2,{1.00f,0.78f,0.42f},1300,2,{0,0,0},0},          // Gatling rounds
    {8,{1.00f,0.62f,0.30f},4800,4,{0,0,0},0,0,{0.95f,0.55f,0.22f},2800},          // RPG rocket (its blast lights the hit)
    {13,{0.55f,0.50f,1.25f},3000,3,{0.60f,0.60f,1.30f},1900,4,{0.50f,0.45f,1.15f},1800}, // freezer: violet-blue, as its shots
    {15,{0.45f,1.15f,0.40f},3200,3,{0.50f,1.25f,0.45f},2300,4,{0.40f,1.05f,0.35f},2200}, // energy round: green, as the weapon's own glow
    // D41J: the Laser Gatling (record 28) launches type 27, red laser bolts:
    // the Gatling's flash and spark sizes, and each bolt glows. D41J1: the
    // sampled red-pink (1.00 0.18 0.41) read pale pink-white in play. Its
    // fast fire stacks several flashes and bolt glows near the muzzle; red
    // tops out in the shader's soft shoulder while green and blue keep
    // climbing, and the blue-gray street adds blue. Near-pure red keeps the
    // stack red (a single light was already right), as the freezer is blue.
    {27,{1.25f,0.05f,0.02f},3000,2,{1.30f,0.07f,0.03f},1300,2,{1.05f,0.04f,0.02f},1500},
    // D41I enemy guns (lab census, note 413 section 11): the type each enemy
    // launches. Rounds without a colored effect of their own take the warm
    // gun flash, sized by the gun; the gunship's bolts (31, the freezer's
    // model 0x799 in the type table) glow violet. Enemy flashes are scaled by
    // 0.8 at launch.
    {3,{0.85f,0.58f,0.28f},3400,3,{1.00f,0.78f,0.42f},1300,2,{0,0,0},0},          // type 26 enemy rounds (levels 0-11)
    {5,{0.85f,0.60f,0.30f},3200,2,{1.00f,0.78f,0.42f},1300,2,{0,0,0},0},          // gatling turrets 204 and 540
    {29,{0.85f,0.60f,0.30f},3200,2,{1.00f,0.78f,0.42f},1300,2,{0,0,0},0},         // robotic turret 622
    {31,{0.95f,0.55f,1.20f},3800,3,{1.00f,0.60f,1.25f},1600,3,{0,0,0},0},         // gunship 605's bolts (level 3): violet, as their own glow
    // D56: the Necro's blast (type 50 launches 20): a violet ring with blue
    // lightning round a hot core, flying slowly (about 3000 units a
    // second). Violet light in flight, a violet flash at the Necro and a
    // burst where it hits (Duke 3D's Octabrain COOLEXPLOSION1 is the
    // reference, as its D39E screen flash).
    {20,{0.80f,0.36f,1.25f},2800,3,{0.95f,0.45f,1.35f},3000,5,{0.75f,0.34f,1.20f},2600,true},
    // D56A: the flyers' fireballs (enemy 44, GOLD AND GUNS and levels 7 and
    // 11, launch type 19): a small yellow-white ball with an orange rim,
    // drawn as a sprite like the Necro's blast (pool flag bit 0). An orange
    // light follows it, a flash at the flyer and a burst where it hits.
    {19,{1.05f,0.58f,0.22f},2600,3,{1.20f,0.68f,0.26f},3000,4,{1.10f,0.62f,0.24f},3000,true},
    {32,{1.00f,0.62f,0.30f},4400,3,{1.00f,0.78f,0.42f},1600,2,{0,0,0},0},         // boss 61's guns (level 27)
    {34,{0.85f,0.58f,0.28f},3400,3,{1.00f,0.78f,0.42f},1300,2,{0,0,0},0},         // type 95 rounds (levels 7-11)
    {35,{1.00f,0.62f,0.30f},4400,2,{1.00f,0.78f,0.42f},1600,2,{0,0,0},0},         // Moloch's twin gatlings (level 29)
    // Rockets: the RPG's model (0x34b in the type table 0x800c4bc0): robotic
    // turret 623 (33), type 24, and the incendiary RPG (28, a hotter orange).
    {24,{1.00f,0.62f,0.30f},4800,4,{0,0,0},0,0,{0.95f,0.55f,0.22f},2800},
    {33,{1.00f,0.62f,0.30f},4800,4,{0,0,0},0,0,{0.95f,0.55f,0.22f},2800},
    {28,{1.05f,0.55f,0.22f},4800,4,{0,0,0},0,0,{1.05f,0.50f,0.18f},3200},
    // Flames (the flamethrower 14, the hi-temp flamethrower 26): no launch
    // flash (the hand flash lights the nozzle); each flame in flight is a fire
    // light (lights_fire).
    {14,{0,0,0},0,0,{0,0,0},0,0,{0,0,0},0},
    {26,{0,0,0},0,0,{0,0,0},0,0,{0,0,0},0},
    // Throws and bolts (D41B probe): no flash at the hand and no spark; the
    // explosives light through the blast sources. Pipe bomb 4, Holy Hand
    // Grenade 11, dynamite 12, throwing knife 16, throwing axe 17, crossbow
    // bolt 18.
    {4,{0,0,0},0,0,{0,0,0},0,0,{0,0,0},0},
    {11,{0,0,0},0,0,{0,0,0},0,0,{0,0,0},0},
    {12,{0,0,0},0,0,{0,0,0},0,0,{0,0,0},0},
    {16,{0,0,0},0,0,{0,0,0},0,0,{0,0,0},0},
    {17,{0,0,0},0,0,{0,0,0},0,0,{0,0,0},0},
    {18,{0,0,0},0,0,{0,0,0},0,0,{0,0,0},0},
};
// Other types (not seen launched in the D41I census: 847/848/901, which did not fire there) take a warm flash and
// spark.
static constexpr ShotLight shot_light_default={255,{0.80f,0.56f,0.28f},3000,3,{1.00f,0.78f,0.42f},1200,2,{0,0,0},0};
static std::atomic<int> light_bolts_on{1};    // D56 session toggle (console "light bolts on|off": the old warm flash, unlit bolts)
static const ShotLight& shot_light(unsigned type) {
    for(const ShotLight& s:shot_lights) if(s.type==type) return s.bolt && !light_bolts_on.load(std::memory_order_relaxed)?shot_light_default:s;
    return shot_light_default;
}
static unsigned lights_flight(PSXModLight* out,unsigned room) {
    // D41T: the nearest rounds to Duke when more than room fly (was the
    // first in pool order).
    struct F {uint32_t i;double d;} f2[96];unsigned nf=0;
    {
        const double dx0=(int32_t)psx_mod_read_word(player+4),dy0=(int32_t)psx_mod_read_word(player+8),dz0=(int32_t)psx_mod_read_word(player+12);
        for(uint32_t i=0;i<96;++i) {
            const uint32_t a=0x800da978u+i*0x60u;
            const unsigned flag=psx_mod_read_half(a);
            if(!flag) continue;
            const ShotLight& f=shot_light(psx_mod_read_byte(a+0x30));
            if(f.fr<=0 || (f.bolt?!(flag&1u):flag!=3)) continue;
            const double dx=(int32_t)psx_mod_read_word(a+4)-dx0,dy=(int32_t)psx_mod_read_word(a+8)-dy0,dz=(int32_t)psx_mod_read_word(a+12)-dz0;
            f2[nf++]={i,dx*dx+dy*dy+dz*dz};
        }
        if(nf>room) {std::partial_sort(f2,f2+room,f2+nf,[](const F& x,const F& y){return x.d<y.d;});nf=room;}
        std::sort(f2,f2+nf,[](const F& x,const F& y){return x.i<y.i;});   // pool order among the kept
    }
    unsigned n=0;
    for(unsigned j=0;j<nf;++j) {
        const uint32_t i=f2[j].i;
        const uint32_t a=0x800da978u+i*0x60u;
        const ShotLight& f=shot_light(psx_mod_read_byte(a+0x30));
        // D56: bolts throb a little, as their sprite's ring.
        const float k=f.bolt?0.88f+0.24f*(float)(((light_ticks*2654435761u)^(i*40503u))>>24&255)/255.0f:1.0f;
        PSXModLight& l=out[n++];
        l.x=(float)(int32_t)psx_mod_read_word(a+4);l.y=(float)(int32_t)psx_mod_read_word(a+8);l.z=(float)(int32_t)psx_mod_read_word(a+12);
        l.radius=(float)f.fr;l.r=f.fl[0]*k;l.g=f.fl[1]*k;l.b=f.fl[2]*k;l.flags=0;
    }
    return n;
}
// D41I fire. Flames in flight: the flamethrowers' flame records in the pool
// (types 14 and 26, flag bit 0; drawn by 0x8006cfd8 as flame sprites), up to
// 8 at once; three of them, spread along the stream, each carry a flickering
// fire light. Burning objects: an object whose flag word (+0) has bit 0x800
// set (and 0x4 clear, object_burning) is drawn with flame sprites on its joints (actor draw 0x80033868,
// Duke's 0x80032304); enemies, props and Duke each light as a fire while it
// burns. Objects are the level's placement rows (*0x800de720, 48 bytes, +4
// the live object; spawner and object rows up to the count 0x800de724).
// Collected once per game tick into light_fire; the flicker changes per tick.
struct FireLight {float p[3];float k;double radius;bool blue;};
static PSX_RL_OBJ FireLight light_fire[8]; PSX_RL_COPY(light_fire)
static PSX_RL unsigned light_fire_count;
PSX_RL_COPY(light_fire_count)
static uint64_t light_burning_ticks,light_flame_ticks;
static float light_flicker(uint32_t seed) {
    return 0.80f+0.40f*(float)(((light_ticks*2654435761u)^(seed*40503u))>>24&255)/255.0f;
}
// Burning: flag word bit 0x800 while bit 0x4 is clear. Measured: a burning
// pig cop reads 0x803 and a burning tree 0x802; both turn 0x804 when the
// burn is over (the tree has burned away, the body is charred), and some
// props keep 0x804 from the level's start. The flame sprites stop then too.
static bool object_burning(uint32_t flags) {return (flags&0x804u)==0x800u;}
static std::atomic<int> light_fire_on{1};     // D41I session toggle (console "light fire on|off")
static void lights_fire_collect() {
    light_fire_count=0;
    if(!light_fire_on.load(std::memory_order_relaxed)) return;
    const double duke[3]={(double)(int32_t)psx_mod_read_word(player+4),(double)(int32_t)psx_mod_read_word(player+8),(double)(int32_t)psx_mod_read_word(player+12)};
    // Burning objects, nearest first (at most 5).
    struct B {uint32_t a;double d;} burn[16];unsigned nb=0;
    const uint32_t table=psx_mod_read_word(0x800de720),count=psx_mod_read_word(0x800de724);
    auto consider=[&](uint32_t a){
        if(((a<0x80000000u || a>0x801fff00u) && !enemy_pool_has(a,0x100)) || !object_burning(psx_mod_read_word(a))) return;
        for(unsigned j=0;j<nb;++j) if(burn[j].a==a) return;
        const double dx=(int32_t)psx_mod_read_word(a+4)-duke[0],dz=(int32_t)psx_mod_read_word(a+12)-duke[2];
        if(nb<std::size(burn)) burn[nb++]={a,dx*dx+dz*dz};
    };
    consider(player);
    for(uint32_t i=0;table>=0x80000000u && table<0x80200000u && i<count && i<1024;++i) consider(psx_mod_read_word(table+i*0x30+4));
    std::sort(burn,burn+nb,[](const B& x,const B& y){return x.d<y.d;});
    for(unsigned j=0;j<nb && j<5;++j) {
        const uint32_t a=burn[j].a;FireLight& f=light_fire[light_fire_count++];
        // The flames rise from the body: the light sits 450 above its feet.
        f.p[0]=(float)(int32_t)psx_mod_read_word(a+4);f.p[1]=(float)(int32_t)psx_mod_read_word(a+8)-450;f.p[2]=(float)(int32_t)psx_mod_read_word(a+12);
        f.k=light_flicker(a);f.radius=3600*(0.92+0.08*f.k);f.blue=false;
    }
    if(nb) ++light_burning_ticks;
    // Flames in flight: the pool's live flame records, oldest to newest.
    uint32_t fl[8];unsigned nf=0;
    for(uint32_t i=0;i<96 && nf<std::size(fl);++i) {
        const uint32_t a=0x800da978u+i*0x60u;
        const unsigned t=psx_mod_read_byte(a+0x30);
        if((psx_mod_read_half(a)&1u) && (t==14 || t==26)) fl[nf++]=a;
    }
    if(nf) ++light_flame_ticks;
    for(unsigned j=0;j<3 && j<nf && light_fire_count<std::size(light_fire);++j) {
        const uint32_t a=fl[nf<=3?j:(j*(nf-1))/2];FireLight& f=light_fire[light_fire_count++];
        f.p[0]=(float)(int32_t)psx_mod_read_word(a+4);f.p[1]=(float)(int32_t)psx_mod_read_word(a+8);f.p[2]=(float)(int32_t)psx_mod_read_word(a+12);
        f.k=0.75f*light_flicker(a);f.radius=2400*(0.9+0.1*f.k);
        // D41J: the HiTemp Flamethrower's flames (type 26) are drawn blue
        // (0x8006cfd8 picks their own sprites); burns stay orange (same flag
        // word and flame sprites whichever flamethrower lit them).
        f.blue=psx_mod_read_byte(a+0x30)==26;
    }
}
static void light_spark(const double p[3],const ShotLight& s,unsigned type,uint32_t owner);
// D56: bolts that vanish (a hit on Duke or an enemy, or the end of their
// flight) burst where they were last seen, unless a wall hit already lit a
// spark there. Per game tick; a level change or savestate load forgets them.
struct BoltSeen {uint8_t type;bool live;int32_t p[3];uint32_t owner;};
static BoltSeen light_bolts[96];static uint32_t light_bolt_loads=~0u,light_bolt_level=~0u;
static uint64_t light_bolt_bursts;
static void lights_bolts_tick() {
    const uint32_t loads=psx_mod_savestate_loads(),level=psx_mod_read_word(0x800be570u);
    const bool reset=loads!=light_bolt_loads || level!=light_bolt_level;light_bolt_loads=loads;light_bolt_level=level;
    for(uint32_t i=0;i<96;++i) {
        const uint32_t a=0x800da978u+i*0x60u;
        BoltSeen& b=light_bolts[i];
        const unsigned type=psx_mod_read_byte(a+0x30);
        const ShotLight& f=shot_light(type);
        const bool live=f.bolt && (psx_mod_read_half(a)&1u);
        if(b.live && !reset && (!live || type!=b.type)) {
            const double p[3]={(double)b.p[0],(double)b.p[1],(double)b.p[2]};
            bool near=false;
            for(unsigned j=0;j<light_src_count;++j) {
                const LightSrc& o=light_srcs[j];
                if(o.kind!=light_kind_spark || o.age>1) continue;
                const double dx=o.p[0]-p[0],dy=o.p[1]-p[1],dz=o.p[2]-p[2];
                if(dx*dx+dy*dy+dz*dz<1200.0*1200.0) near=true;
            }
            if(!near) {const ShotLight& g=shot_light(b.type);light_spark(p,g,b.type,b.owner);++light_bolt_bursts;}
        }
        b.live=live;b.type=(uint8_t)type;
        if(live) {for(int k=0;k<3;++k) b.p[k]=(int32_t)psx_mod_read_word(a+4+4*k);b.owner=psx_mod_read_word(a+0x10);}
    }
}
static unsigned level_lamps_publish(PSXModLight* out,unsigned room); // D41D (level_lights.inc)
static unsigned prop_lamps_publish(PSXModLight* out,unsigned room);  // D41L (level_lights.inc)
// D41F (light_shadows.inc): which of the image's lights may cast shadows
// (cand, one per light), then slots for the strongest of them near Duke.
static void shadows_assign(LightStage& v,const uint8_t* cand);
static void lamp_bake_levels(LightStage& v,unsigned lamp0,unsigned lamp1);   // D41M (lamp_bake.inc)
static int lamp_bake_d41p(uint8_t* cand,unsigned lamp0,unsigned lamp1);      // D41P developer (lamp_bake.inc)
static float lamp_bake_published_reach(unsigned lamp);                      // D41M (lamp_bake.inc)
static PSX_RL unsigned level_lamps_out_index[PSX_MOD_MAX_LIGHTS];   // D41M: level_lamps_publish's lights, by lamp
PSX_RL_COPY(level_lamps_out_index)
static void lamp_bake_tick();
static std::atomic<int> lamp_bake_override{-1};   // D41M console (lamp_bake.inc)
static void shadow_mesh_tick();
static bool shadow_moving_on();   // D41N (light_shadows.inc)
static PSX_RL double shadow_probe_eye[3];
PSX_RL_COPY(shadow_probe_eye)
static bool shadows_console(const char* arg,void (*say)(const char*));
extern "C" void gl_shadow_counters(uint64_t out[4]);   // D41P2 developer count
static PSX_RL uint32_t light_count_tick=~0u;   // D41T developer count: the tick last printed
PSX_RL_COPY(light_count_tick)
// D41T: a light's importance to this image: brightness times reach over
// distance from Duke (the D41F shadow score).
static double light_importance(const PSXModLight& l,const double duke[3]) {
    const double dx=l.x-duke[0],dy=l.y-duke[1],dz=l.z-duke[2],r2=(double)l.radius*l.radius;
    return std::max({l.r,l.g,l.b})*r2/(dx*dx+dy*dy+dz*dz+r2+1.0);
}
static PSX_RL uint64_t light_cut_dark,light_cut_rank;   // D41T developer counts
PSX_RL_COPY(light_cut_dark) PSX_RL_COPY(light_cut_rank)
static void lights_publish() {
    light_dirty=false;
    LightStage v;v.amb=light_ambient();v.smooth=light_smooth_on();
    uint8_t cand[light_stage_max]={};
    // Placed lamps, TV screens and prop lamps cast shadows; of the sources
    // below, test lights do (not muzzle flashes at a gun next to a wall, or
    // sparks on the wall they hit; D41T: nor blasts, a short flash as in
    // Polymer and Quake). Rounds in flight and fire: D41N.
    v.n=lights_flight(v.l,8);
    const unsigned scene0=v.n;
    v.n+=level_lamps_publish(v.l+v.n,PSX_MOD_MAX_LIGHTS-v.n-8); // D41D: placed lamps (8 slots kept as before; D41T stages the rest and cuts to 32 by importance)
    const unsigned lamps_end=v.n;
    if(security_tv_lights) v.n+=security_tv_lights(v.l+v.n,PSX_MOD_MAX_LIGHTS-v.n-8); // D53: TV screens
    const unsigned screens_end=v.n;
    v.n+=prop_lamps_publish(v.l+v.n,light_stage_max-v.n-8); // D41L: woodburners, chandeliers (D57X: staged; the importance cut below keeps 32)
    // D41E: in Relit the scene's own lights (lamps, signs, screens, prop
    // lamps) are stronger, as they carry the dimmed level (relit.inc).
    if(float g,rr;light_relit_lamp_gain(g,rr))
        for(unsigned i=scene0;i<v.n;++i) {
            // D41M: a baked lamp keeps the reach it was baked with (user choice:
            // fixed per lamp); the others follow the camera's room as before.
            const float fixed=i<lamps_end ? lamp_bake_published_reach(level_lamps_out_index[i-scene0]) : -1.0f;
            v.l[i].r*=g;v.l[i].g*=g;v.l[i].b*=g;v.l[i].radius*=fixed>0 ? fixed : rr;
        }
    const unsigned fire0=v.n;
    for(unsigned i=0;i<light_fire_count && v.n<light_stage_max;++i) {
        const FireLight& f=light_fire[i];PSXModLight& l=v.l[v.n++];
        l.x=f.p[0];l.y=f.p[1];l.z=f.p[2];l.radius=(float)f.radius;
        if(f.blue) {l.r=0.72f*f.k;l.g=0.34f*f.k;l.b=1.18f*f.k;}  // D41J: sampled 0.67 0.24 1.00
        else {l.r=1.15f*f.k;l.g=0.58f*f.k;l.b=0.22f*f.k;}
        l.flags=0;
    }
    // D41N: only lights that hold still cast shadows. A moving light (rounds
    // and bolts in flight, flames in flight, burning objects) needed a new
    // cube map every tick in every renderer (UI slot 6: eight Necro bolts,
    // 61% GPU against 22% without them); unshadowed, as the muzzle flashes
    // and sparks always were, it costs one more light in the shader. Lamps,
    // screens, prop lamps and test lights keep their (cached) maps (D41T: not blasts).
    const bool moving_shadows=shadow_moving_on();
    for(unsigned i=0;i<v.n;++i) cand[i]=moving_shadows || (i>=scene0 && i<fire0);
    // D53H: the TV screens' soft olive light and the power sign's light cast
    // no live shadows (as in Duke 3D). Standing at a TV wall they were among
    // the strongest lights, so every pixel of the wall sampled their shadow
    // maps: on the TV PC (Vega 8, scale 4) that alone took the GPU from about
    // 75 to 95 % busy. DNTTK_SECURITY_LIGHT_SHADOWS=1 (developer) keeps them.
    static const bool screen_shadows=[]{const char* t=std::getenv("DNTTK_SECURITY_LIGHT_SHADOWS");return t && t[0]=='1';}();
    if(!screen_shadows) for(unsigned i=lamps_end;i<screens_end;++i) cand[i]=0;
    for(unsigned i=0;i<light_src_count && v.n<light_stage_max;++i) {
        const LightSrc& s=light_srcs[i];
        const double e=light_envelope(s);
        if(e*std::max({s.rgb[0],s.rgb[1],s.rgb[2]})<0.01) continue;   // D41T: dark, not listed
        PSXModLight& l=v.l[v.n++];
        l.x=(float)s.p[0];l.y=(float)s.p[1];l.z=(float)s.p[2];
        l.radius=(float)(s.radius*(s.kind==light_kind_blast?0.75+0.25*e:1.0));
        l.r=(float)(s.rgb[0]*e);l.g=(float)(s.rgb[1]*e);l.b=(float)(s.rgb[2]*e);
        l.flags=0;
        cand[v.n-1]=s.kind==light_kind_test;
    }
    // D57X: a window shaft's light on Duke (models only, unshadowed).
    if(prop_light_shaft && v.n<light_stage_max) {
        const double duke[3]={(double)(int32_t)psx_mod_read_word(player+4),(double)(int32_t)psx_mod_read_word(player+8),(double)(int32_t)psx_mod_read_word(player+12)};
        if(prop_light_shaft(duke,v.l+v.n,1)) {cand[v.n]=0;++v.n;}
    }
    // D41S: the glows' sources, before the light list changes below.
    v.ng=0;
    auto add_glow=[&](const PSXModLight& l,float kind){
        if(v.ng>=16) return;
        float* g=&v.glow[8*v.ng++];g[0]=l.x;g[1]=l.y;g[2]=l.z;g[3]=l.radius;g[4]=l.r;g[5]=l.g;g[6]=l.b;g[7]=kind;
    };
    for(unsigned i=0;i<scene0;++i) add_glow(v.l[i],0);
    for(unsigned i=fire0;i<fire0+light_fire_count && i<v.n;++i) add_glow(v.l[i],1);
    if(static const bool tr=std::getenv("DNTTK_D41S_TRACE")!=nullptr;tr && v.ng) {static unsigned k;if(k++%30==0) std::fprintf(stderr,"[TTK d41s] publish: %u glow sources (%u in flight, %u flames)\n",v.ng,scene0,light_fire_count);}
    const int d41p=lamp_bake_d41p(cand,scene0,lamps_end);
    shadows_assign(v,cand);
    lamp_bake_levels(v,scene0,lamps_end);   // D41M: after the slots (it marks the baked lamps)
    if(d41p==2 && lamps_end>scene0) {   // D41P2: the baked lamps light only through the bake
        const unsigned k=lamps_end-scene0;
        for(unsigned i=lamps_end;i<v.n;++i) v.l[i-k]=v.l[i];
        v.n-=k;
    }
    // D41T: a light dark this tick (a caster left without a map, a faded one)
    // leaves the list and sets no mask bits; then, over 32, the most
    // important stay (light_importance), in list order.
    const unsigned staged=v.n;
    {
        unsigned k=0;
        for(unsigned i=0;i<v.n;++i) if(std::max({v.l[i].r,v.l[i].g,v.l[i].b})>=0.01f) v.l[k++]=v.l[i];
        light_cut_dark+=v.n-k;v.n=k;
    }
    // D41AD: the budget mode (ENHANCED) keeps the light_budget_max most
    // important (developer DNTTK_LIGHT_BUDGET_MAX, 1..32).
    static const unsigned budget_max=[]{const char* t=std::getenv("DNTTK_LIGHT_BUDGET_MAX");const int n=t?std::atoi(t):8;return (unsigned)std::clamp(n,1,(int)PSX_MOD_MAX_LIGHTS);}();
    const unsigned keep_max=light_budget_on() ? budget_max : (unsigned)PSX_MOD_MAX_LIGHTS;
    if(v.n>keep_max) {
        const double duke[3]={(double)(int32_t)psx_mod_read_word(player+4),(double)(int32_t)psx_mod_read_word(player+8),(double)(int32_t)psx_mod_read_word(player+12)};
        struct R {unsigned i;double s;} rank[light_stage_max];
        for(unsigned i=0;i<v.n;++i) rank[i]={i,light_importance(v.l[i],duke)};
        std::stable_sort(rank,rank+v.n,[](const R& a,const R& b){return a.s>b.s;});
        bool keep[light_stage_max]={};
        for(unsigned j=0;j<keep_max;++j) keep[rank[j].i]=true;
        unsigned k=0;
        for(unsigned i=0;i<v.n;++i) if(keep[i]) v.l[k++]=v.l[i];
        light_cut_rank+=v.n-k;v.n=k;
    }
    // D41P2 developer (DNTTK_SHADOW_COUNT=1): every 300 ticks, the list (lamps,
    // the shadowed lights among them) and the maps this process drew since.
    // D41T: DNTTK_SHADOW_COUNT=<ticks> sets the period (1 = every tick), and the line counts the rebuilds.
    static uint64_t publishes;++publishes;
    if(static const unsigned count=[]{const char* t=std::getenv("DNTTK_SHADOW_COUNT");return t?(std::atoi(t)>1?unsigned(std::atoi(t)):std::atoi(t)==1?1u:300u):0u;}();
       count && light_ticks%count==0 && light_ticks!=light_count_tick) {
        light_count_tick=light_ticks;static uint64_t last_pub;
        static uint64_t last[4];uint64_t g[4];gl_shadow_counters(g);
        unsigned lamp_maps=0;for(unsigned i=0;i<v.n;++i) if(v.l[i].flags>=127.5f && (((int)(v.l[i].flags+0.5f)&127)>>1)) ++lamp_maps;
        // D41T: the list by source (in flight, lamps, screens and prop lamps, fire, sources by kind).
        unsigned kinds[5]={};for(unsigned i=0;i<light_src_count;++i) if(light_srcs[i].kind>=1 && light_srcs[i].kind<=4) ++kinds[light_srcs[i].kind];
        std::fprintf(stderr,"[TTK shadow count] lights %u (fixed lamps %u, %s; with a map %u), shadowed %u, maps drawn %llu (%.1f ms); flight %u, scene %u, fire %u, sources %u (blast %u muzzle %u test %u spark %u)\n",v.n,lamps_end-scene0,
            d41p==2?"left out":"listed",lamp_maps,v.nsh,(unsigned long long)(g[0]-last[0]),(g[2]-last[2])/1000.0,
            scene0,fire0-scene0,light_fire_count,light_src_count,kinds[1],kinds[2],kinds[3],kinds[4]);
        unsigned dark=0;for(unsigned i=0;i<v.n;++i) if(std::max(v.l[i].r,std::max(v.l[i].g,v.l[i].b))<0.02f) ++dark;
        std::fprintf(stderr,"[TTK shadow count] tick %u: %llu rebuilds since the last line, %u dark lights listed (staged %u; left out so far: dark %llu, by importance %llu)\n",light_ticks,(unsigned long long)(publishes-last_pub),dark,staged,(unsigned long long)light_cut_dark,(unsigned long long)light_cut_rank);last_pub=publishes;
        std::memcpy(last,g,sizeof g);
    }
    LightView out;
    out.n=std::min<uint32_t>(v.n,PSX_MOD_MAX_LIGHTS);out.amb=v.amb;out.smooth=v.smooth;
    std::copy(v.l,v.l+out.n,out.l);
    out.nsh=v.nsh;std::copy(v.sh,v.sh+v.nsh,out.sh);
    out.bake_n=v.bake_n;out.bake_gain=v.bake_gain;std::memcpy(out.bake_rgb,v.bake_rgb,sizeof out.bake_rgb);
    out.ng=v.ng;std::memcpy(out.glow,v.glow,sizeof out.glow);
    light_view=out;
}

// D41I probe (developer, DNTTK_LIGHT_PROBE=<hex addr>[,<hex addr>...]):
// function entries counted per address, caller and a0, with a1's first three
// words when a1 points into RAM; printed every 60 Duke updates.
struct LightProbeKey {uint32_t fn,ra,a0,a2,s10;uint64_t n;int32_t p[3];};
static LightProbeKey light_probe_keys[96];static unsigned light_probe_n;
static void lights_probe_entry(CPUState* cpu,uint32_t fn) {
    const uint32_t ra=cpu->gpr[31],a0=cpu->gpr[4],a1=cpu->gpr[5];
    for(unsigned i=0;i<light_probe_n;++i) {LightProbeKey& k=light_probe_keys[i];if(k.fn==fn && k.ra==ra && k.a0==a0) {++k.n;return;}}
    if(light_probe_n<std::size(light_probe_keys)) {
        LightProbeKey& k=light_probe_keys[light_probe_n++];k.fn=fn;k.ra=ra;k.a0=a0;k.a2=cpu->gpr[6];k.s10=psx_mod_read_word(cpu->gpr[29]+0x10);k.n=1;
        for(int i=0;i<3;++i) k.p[i]=(a1>=0x80000000u && a1<0x801ffff0u)?(int32_t)psx_mod_read_word(a1+4*i):0;
    }
}
static void lights_probe_report() {
    static uint32_t t;if(++t%60) return;
    for(unsigned i=0;i<light_probe_n;++i) {const LightProbeKey& k=light_probe_keys[i];
        std::fprintf(stderr,"[TTK light] probe fn %08x ra %08x a0 %08x a2 %08x s10 %08x n %llu a1 %d %d %d\n",k.fn,k.ra,k.a0,k.a2,k.s10,(unsigned long long)k.n,k.p[0],k.p[1],k.p[2]);}
    light_probe_n=0;
}
// D41I probe (developer, DNTTK_PARTICLE_TRACE=1): the live particle list
// (head 0x800dd7f0, +0 next; +8 the kind word from the spawn descriptor, +0x10
// position) summarized once a second: count per kind and the first position.
static void lights_particle_trace() {
    static uint32_t t;if(++t%30) return;
    struct K {uint32_t k,n;int32_t p[3];} ks[16];unsigned nk=0,total=0;
    uint32_t r=psx_mod_read_word(0x800dd7f0u);
    for(unsigned i=0;i<400 && r>=0x80000000u && r<0x801fff80u;++i,r=psx_mod_read_word(r)) {
        ++total;const uint32_t k=psx_mod_read_word(r+8);unsigned j=0;
        while(j<nk && ks[j].k!=k) ++j;
        if(j==nk && nk<16) {ks[nk].k=k;ks[nk].n=0;for(int c=0;c<3;++c) ks[nk].p[c]=(int32_t)psx_mod_read_word(r+0x10+4*c);++nk;}
        if(j<nk) ++ks[j].n;
    }
    {   // Burning objects: flag word +0 bit 0x800 (the draw adds flame sprites per joint).
        const uint32_t table=psx_mod_read_word(0x800de720),count=psx_mod_read_word(0x800de724);
        unsigned burning=0;char bb[256];int bn=0;
        for(uint32_t i=0;table>=0x80000000u && i<count && i<spawner_rows_max;++i) {
            const uint32_t a=psx_mod_read_word(table+i*0x30+4);
            if(((a<0x80000000u || a>0x801fff00u) && !enemy_pool_has(a,0x100)) || !object_burning(psx_mod_read_word(a))) continue;
            ++burning;if(bn<200) bn+=std::snprintf(bb+bn,sizeof bb-bn," %08x@%d,%d,%d",a,(int32_t)psx_mod_read_word(a+4),(int32_t)psx_mod_read_word(a+8),(int32_t)psx_mod_read_word(a+12));
        }
        if(burning || object_burning(psx_mod_read_word(player))) std::fprintf(stderr,"[TTK light] burning %u%s duke %u\n",burning,bn?bb:"",object_burning(psx_mod_read_word(player))?1u:0u);
    }
    char b[512];int n=std::snprintf(b,sizeof b,"[TTK light] particles %u:",total);
    for(unsigned j=0;j<nk && n<(int)sizeof b-64;++j) n+=std::snprintf(b+n,sizeof b-n," %x x%u @%d,%d,%d",ks[j].k,ks[j].n,ks[j].p[0],ks[j].p[1],ks[j].p[2]);
    std::fprintf(stderr,"%s\n",b);
}
// Once per Duke update (game tick).
static void lights_tick() {
    if(!lights_enabled() || !world_lit_context()) {
        light_src_count=0;light_fire_count=0;light_view=LightView{};light_relit_amb=1.0f;light_bolt_loads=~0u;return;
    }
    // A loaded savestate starts with no lights in flight.
    if(light_loads!=psx_mod_savestate_loads()) {
        light_loads=psx_mod_savestate_loads();
        unsigned k=0;for(unsigned i=0;i<light_src_count;++i) if(light_srcs[i].kind==light_kind_test) light_srcs[k++]=light_srcs[i];
        light_src_count=k;
    }
    unsigned k=0;
    for(unsigned i=0;i<light_src_count;++i) {
        LightSrc& s=light_srcs[i];
        if(s.kind!=light_kind_test && ++s.age>=s.life) continue;
        light_srcs[k++]=s;
    }
    light_src_count=k;
    const double duke[3]={(double)(int32_t)psx_mod_read_word(player+4),(double)(int32_t)psx_mod_read_word(player+8),(double)(int32_t)psx_mod_read_word(player+12)};
    switch(light_console.exchange(0)) {
    case 1: {
        const double p[3]={light_console_at?light_console_pos[0]:duke[0],light_console_at?light_console_pos[1]:duke[1]-900,light_console_at?light_console_pos[2]:duke[2]};
        light_add(p,light_console_rgb[0],light_console_rgb[1],light_console_rgb[2],light_console_radius,0,light_kind_test);
        break;
    }
    case 2: {
        unsigned j=0;for(unsigned i=0;i<light_src_count;++i) if(light_srcs[i].kind!=light_kind_test) light_srcs[j++]=light_srcs[i];
        light_src_count=j;break;
    }
    }
    ++light_ticks;
    relit_tick();         // D41E
    shadow_mesh_tick();   // D41F
    lamp_bake_tick();     // D41M
    lights_fire_collect();
    lights_bolts_tick();  // D56
    if(std::getenv("DNTTK_LIGHT_PROBE")) lights_probe_report();
    if(std::getenv("DNTTK_PARTICLE_TRACE")) lights_particle_trace();
    // Duke's muzzle flash without a round (word 0 bit 3, the flash his hand
    // draws): weapons that launch light their muzzle in lights_launch, so a
    // flash is only lit here when no launch of Duke's came within a tic of it.
    if(light_duke_flash_pending && light_ticks-light_duke_launch_tick>2) {
        double f[3];for(int i=0;i<3;++i) f[i]=(int16_t)psx_mod_read_half(camera+0x20+2*(6+i))/4096.0;
        const double fl=std::sqrt(f[0]*f[0]+f[2]*f[2]);
        double p[3]={duke[0]+(fl>1e-3?f[0]/fl*260:0),duke[1]-620,duke[2]+(fl>1e-3?f[2]/fl*260:0)};
        // The gun's muzzle point (player +0xbc, where rounds launch) when near him.
        const double m[3]={(double)(int32_t)psx_mod_read_word(player+0xbc),(double)(int32_t)psx_mod_read_word(player+0xc0),(double)(int32_t)psx_mod_read_word(player+0xc4)};
        const double dm=std::sqrt((m[0]-duke[0])*(m[0]-duke[0])+(m[1]-duke[1])*(m[1]-duke[1])+(m[2]-duke[2])*(m[2]-duke[2]));
        if(dm>50 && dm<1500) for(int i=0;i<3;++i) p[i]=m[i];
        // Weapons without rounds (D41B probe): the energy weapon's beam is
        // green like its own glow; the flamethrower's jet is a flickering fire light carried
        // ahead of the nozzle, toward the middle of the flame.
        const unsigned held=psx_mod_read_byte(player+0x3b9),w=base_weapon(held);
        if(w==10) light_add(p,0.45f,1.15f,0.40f,3200,3,light_kind_muzzle);
        else if(w==9) {
            const float k=0.85f+0.3f*(float)((light_ticks*2654435761u>>24)&255)/255.0f;
            if(fl>1e-3) {p[0]+=f[0]/fl*700;p[2]+=f[2]/fl*700;}
            // D41J: the HiTemp Flamethrower (0x8003df40 resolves 9 with the
            // upgrade bit 8 to record 27; its hand draw picks the blue
            // flame sprites) lights blue.
            const bool hitemp=held==27 || (held==9 && (psx_mod_read_half(player+0x2c4+4*9)&8));
            if(hitemp) light_add(p,0.75f*k,0.38f*k,1.20f*k,5200,2,light_kind_muzzle);
            else light_add(p,1.15f*k,0.62f*k,0.24f*k,5200,2,light_kind_muzzle);
        } else light_add(p,0.80f,0.56f,0.28f,3400,3,light_kind_muzzle);
        ++light_muzzles;
        if(std::getenv("DNTTK_LIGHT_TRACE")) std::fprintf(stderr,"[TTK light] flash (no round) weapon %u at %.0f %.0f %.0f\n",psx_mod_read_byte(player+0x3b9),p[0],p[1],p[2]);
    }
    light_duke_flash_pending=(psx_mod_read_word(player)&8u) && light_ticks-light_duke_launch_tick>1;
    lights_publish();
}
// D41B: blast sizes per source (radius, life in tics, brightness): the TNT
// barrel and dynamite are the biggest bangs, a rocket or grenade the D41A
// first value, a gib burst a short, smaller flash.
struct BlastLight {double radius;int life;float k;};
static constexpr BlastLight blast_barrel{9000,20,1.10f},blast_dynamite{8500,18,1.05f},blast_pipe{7600,16,1.0f},blast_round{7000,16,1.0f},blast_gib{3800,8,0.65f};
// D41T: one light per explosion chain, every explosive (barrels, dynamite,
// pipe bombs and grenades, rockets, gib bursts). A blast within chain_reach
// of a blast light still in its first chain_window tics feeds that light
// instead of adding one: the light rolls most of the way toward the newer
// blast, grows brighter and a little wider with each (capped) and lives a
// little longer, so a chain reads as one fireball moving through the room.
static constexpr double chain_reach=4500;
static constexpr int chain_window=12;
static constexpr float chain_gain_step=0.12f,chain_gain_max=1.6f;
static constexpr double chain_reach_step=0.05,chain_reach_max=1.35;
static constexpr int chain_life_step=2,chain_life_max=32;
static uint64_t light_chain_feeds;
static void light_chain_rgb(LightSrc& s) {
    const float g=std::min(1.0f+chain_gain_step*(float)(s.chain-1),chain_gain_max);
    s.rgb[0]=1.30f*s.k*g;s.rgb[1]=0.78f*s.k*g;s.rgb[2]=0.36f*s.k*g;
    s.radius=s.reach*std::min(1.0+chain_reach_step*(s.chain-1),chain_reach_max);
}
static void light_chain_blast(const double p[3],const BlastLight& b) {
    LightSrc* best=nullptr;double bd=chain_reach*chain_reach;
    for(unsigned i=0;i<light_src_count;++i) {
        LightSrc& o=light_srcs[i];
        if(o.kind!=light_kind_blast || o.age>chain_window) continue;
        const double dx=o.p[0]-p[0],dy=o.p[1]-p[1],dz=o.p[2]-p[2],d2=dx*dx+dy*dy+dz*dz;
        if(d2<bd) {bd=d2;best=&o;}
    }
    if(!best) {
        if(LightSrc* s=light_add(p,1.30f*b.k,0.78f*b.k,0.36f*b.k,b.radius,b.life,light_kind_blast)) {s->k=b.k;s->reach=b.radius;}
        return;
    }
    LightSrc& s=*best;
    ++s.chain;++light_chain_feeds;
    for(int i=0;i<3;++i) s.p[i]+=(p[i]-s.p[i])*0.65;
    s.k=std::max(s.k,b.k);s.reach=std::max(s.reach,b.radius);
    light_chain_rgb(s);
    s.age=std::min(s.age,1);s.life=std::min(std::max(s.life,b.life)+chain_life_step,chain_life_max);
}
static void light_blast_at(uint32_t pos,const char* why,const BlastLight& b=blast_round) {
    if(!lights_enabled() || !world_lit_context() || ((pos<0x80000000u || pos>0x801ffff0u) && !enemy_pool_has(pos,16))) return;
    const double p[3]={(double)(int32_t)psx_mod_read_word(pos),(double)(int32_t)psx_mod_read_word(pos+4)-400,(double)(int32_t)psx_mod_read_word(pos+8)};
    light_chain_blast(p,b);++light_blasts;
    light_dirty=true;
    // D41T: the object's type when a1 is an object's position (+4).
    if(std::getenv("DNTTK_LIGHT_TRACE")) std::fprintf(stderr,"[TTK light] blast %s at %.0f %.0f %.0f (object type %u)\n",why,p[0],p[1],p[2],pos>=0x80000004u?psx_mod_read_half(pos-4+0x2c):0u);
}
// D41B: every round's launch (0x800718ac entry: a0 shooter, a1 origin, a3
// type). One muzzle light per shooter and tic (a shotgun's pellets share it).
static void lights_launch(CPUState* cpu) {
    if(!lights_enabled() || !world_lit_context()) return;
    const uint32_t shooter=cpu->gpr[4],origin=cpu->gpr[5],type=cpu->gpr[7];
    if((origin<0x80000000u || origin>0x801ffff0u) && !enemy_pool_has(origin,16)) return;
    const bool duke=shooter==player;
    if(duke) {if(light_duke_launch_tick==light_ticks) return;light_duke_launch_tick=light_ticks;light_duke_flash_pending=false;}
    else {
        static uint32_t recent[8],recent_tick[8];static unsigned next;
        for(unsigned i=0;i<8;++i) if(recent[i]==shooter && recent_tick[i]==light_ticks) return;
        recent[next]=shooter;recent_tick[next]=light_ticks;next=(next+1)&7;
    }
    const ShotLight& s=shot_light(type);
    if(s.ml<=0) return;
    const double p[3]={(double)(int32_t)psx_mod_read_word(origin),(double)(int32_t)psx_mod_read_word(origin+4),(double)(int32_t)psx_mod_read_word(origin+8)};
    // Enemies' flashes are a little smaller than Duke's own.
    const double k=duke?1.0:0.8;
    light_add(p,s.mz[0],s.mz[1],s.mz[2],s.mr*k,s.ml,light_kind_muzzle);
    if(duke) ++light_muzzles;else ++light_enemy_muzzles;
    light_dirty=true;   // D41T: rebuilt once (lights_tick or the image's capture)
    if(std::getenv("DNTTK_LIGHT_TRACE")) std::fprintf(stderr,"[TTK light] launch %s %08x type %u weapon %u at %.0f %.0f %.0f\n",duke?"duke":"enemy",shooter,type,duke?psx_mod_read_byte(player+0x3b9):255u,p[0],p[1],p[2]);
}
// D41B: a round meets a wall (0x8006f1b8 entry: a0 the round, a1 the point;
// rounds that hit a character do not call it). Sparks closer than 600 units
// to one already lit this tic are one spark (shotgun pellets).
static void lights_impact(CPUState* cpu) {
    if(!lights_enabled() || !world_lit_context()) return;
    const uint32_t a=cpu->gpr[4],at=cpu->gpr[5];
    if(a<0x800da978u || a>=0x800dcd78u || (a-0x800da978u)%0x60u || at<0x80000000u || at>0x801ffff0u) return;
    const unsigned type=psx_mod_read_byte(a+0x30);
    const ShotLight& s=shot_light(type);
    if(s.il<=0) return;
    const double p[3]={(double)(int32_t)psx_mod_read_word(at),(double)(int32_t)psx_mod_read_word(at+4),(double)(int32_t)psx_mod_read_word(at+8)};
    light_spark(p,s,type,psx_mod_read_word(a+0x10));
}
static void light_spark(const double p[3],const ShotLight& s,unsigned type,uint32_t owner) {
    for(unsigned i=0;i<light_src_count;++i) {
        const LightSrc& o=light_srcs[i];
        if(o.kind!=light_kind_spark || o.age) continue;
        const double dx=o.p[0]-p[0],dy=o.p[1]-p[1],dz=o.p[2]-p[2];
        if(dx*dx+dy*dy+dz*dz<600.0*600.0) return;
    }
    light_add(p,s.im[0],s.im[1],s.im[2],s.ir,s.il,light_kind_spark);++light_sparks;
    light_dirty=true;
    if(std::getenv("DNTTK_LIGHT_TRACE")) std::fprintf(stderr,"[TTK light] impact type %u owner %08x at %.0f %.0f %.0f\n",type,owner,p[0],p[1],p[2]);
}
// Entry of the sound routine 0x8006b73c: the blast calls (return addresses
// from the D39F map) carry the position in a1.
static void lights_sound(CPUState* cpu) {
    switch(cpu->gpr[31]) {
    case 0x80070418u: light_blast_at(cpu->gpr[5],"projectile");break;
    case 0x800708e4u: light_blast_at(cpu->gpr[5],"pipe bomb or grenade",blast_pipe);break;
    case 0x80071044u: light_blast_at(cpu->gpr[5],"dynamite",blast_dynamite);break;
    case 0x8006413cu: light_blast_at(cpu->gpr[5],"gib",blast_gib);break;
    }
}
// Under water the same blasts use 0x8006b270.
static void lights_sound_water(CPUState* cpu) {
    switch(cpu->gpr[31]) {
    case 0x80070858u: light_blast_at(cpu->gpr[5],"pipe bomb or grenade (water)",blast_pipe);break;
    case 0x80070ff8u: light_blast_at(cpu->gpr[5],"dynamite (water)",blast_dynamite);break;
    }
}
// The barrel blast has no sound call of its own (D39F): its shake request.
static void lights_shake(CPUState* cpu) {
    if(cpu->gpr[31]==0x800973e0u) light_blast_at(cpu->gpr[5],"barrel",blast_barrel);
}
// Host walk (draw time, live process and redraw workers): this image's
// lights relative to the eye that the corners are given in.
static void lights_upload(bool valid,const double m[9],const double eye[3]) {
    // D41H: normals only matter where the shader lights (a light or a dimmed
    // ambient); otherwise lit triangles keep their original color.
    near_clip_light_frame(valid && lights_enabled(),m,light_view.smooth && (light_view.n>0 || light_view.amb!=1.0f),eye);
    // D23AF6: every image carries its whole light state, the bake's lamp
    // levels too. Without them (no camera yet: a loading screen; no bake) a
    // renderer kept the levels and steady gain of the last image it drew, so
    // the same image came out differently on the render thread and on the
    // emulation thread (the loading logo up to 11 levels apart at RELIT).
    // None here is the bake's own inactive state: no channel lamps, gain 1.
    static const float no_eye[3]={0,0,0};
    psx_mod_gpu_set_light_budget(light_budget_on() ? 1 : 0);   // D41AD
    if(!valid || !lights_enabled()) {psx_mod_gpu_set_shadows(nullptr,0);psx_mod_gpu_set_lights(nullptr,0,1.0f);psx_mod_gpu_set_lamp_levels(no_eye,1.0f,nullptr,0);near_clip_glow_sources(nullptr,0);return;}
    for(int i=0;i<3;++i) shadow_probe_eye[i]=eye[i];   // D41F developer probe
    PSXModLight l[PSX_MOD_MAX_LIGHTS];
    const unsigned n=std::min<unsigned>(light_view.n,PSX_MOD_MAX_LIGHTS);
    for(unsigned i=0;i<n;++i) {
        l[i]=light_view.l[i];
        l[i].x=(float)(light_view.l[i].x-eye[0]);l[i].y=(float)(light_view.l[i].y-eye[1]);l[i].z=(float)(light_view.l[i].z-eye[2]);
    }
    {const char* t=ttk_live_env("DNTTK_SHADOW_EDGES");   // D41F1: SHADOW EDGES (light_shadows.inc)
     psx_mod_gpu_set_shadow_edges(t && !std::strcmp(t,"simple") ? 0 : t && !std::strcmp(t,"reference") ? 2 : 1);}
    psx_mod_gpu_set_shadows(light_view.sh,(int)light_view.nsh);   // D41F: before the lights that name them
    psx_mod_gpu_set_lights(l,(int)n,light_view.amb);++light_uploads;
    if(light_view.bake_n) {const float e[3]={(float)eye[0],(float)eye[1],(float)eye[2]};psx_mod_gpu_set_lamp_levels(e,light_view.bake_gain,light_view.bake_rgb,(int)light_view.bake_n);}
    else psx_mod_gpu_set_lamp_levels(no_eye,1.0f,nullptr,0);   // D23AF6
    near_clip_light_probe_lights(l,(int)n,light_view.amb);
    near_clip_glow_sources(light_view.glow,(int)light_view.ng);   // D41S
}
// Backtick console: "light" (a test light at Duke), "light <r> <g> <b>
// [radius]" (color 0..4 each, radius 500..30000), "light off" (test lights
// cleared).
bool lights_console_command(const char* line,void (*say)(const char*),bool& close) {
    close=false;
    if(std::strncmp(line,"light",5) || (line[5] && line[5]!=' '))return false;
    if(!input_modernized()) {say("Light: Modernized profile only (Vanilla is unchanged)");return true;}
    if(ttk_world_classic()) {say("Light: dynamic lights need the Polymorph renderer");return true;}
    const char* arg=line+5;while(*arg==' ')++arg;
    if(!std::strcmp(arg,"off")) {light_console.store(2);say("Light: test lights removed");return true;}
    // D41M prototype: "light bake on|off|default" - baked fixed lamps this session.
    if(!std::strncmp(arg,"bake",4) && (!arg[4] || arg[4]==' ')) {
        const char* v=arg+4;while(*v==' ')++v;
        if(!std::strcmp(v,"on")) lamp_bake_override.store(1);else if(!std::strcmp(v,"off")) lamp_bake_override.store(0);else if(!std::strcmp(v,"default")) lamp_bake_override.store(-1);
        say(lamp_bake_override.load()==1?"Light: baked lamps on":lamp_bake_override.load()==0?"Light: baked lamps off":"Light: baked lamps default");
        return true;
    }
    // D41E: "light mode enhanced|relit|original" - LIGHTING for this session
    // (matched comparisons; OPTIONS > DISPLAY > LIGHTING saves it).
    if(!std::strncmp(arg,"mode",4) && (!arg[4] || arg[4]==' ')) {
        const char* v=arg+4;while(*v==' ')++v;
        const char* env=!std::strcmp(v,"enhanced")||!std::strcmp(v,"on")?"on":!std::strcmp(v,"relit")?"relit":!std::strcmp(v,"original")||!std::strcmp(v,"off")?"off":nullptr;
        if(env) ttk_live_env_set("DNTTK_LIGHTS",env);
        else if(*v) {say("Light: light mode enhanced|relit|original");return true;}
        const char* t=ttk_live_env("DNTTK_LIGHTS");
        say(!t||!std::strcmp(t,"on")?"Light: LIGHTING enhanced":!std::strcmp(t,"relit")?"Light: LIGHTING relit (this session; the menu saves it)":"Light: LIGHTING original (this session; the menu saves it)");
        return true;
    }
    // D41AD: "light budget [on|off]" - LIGHTING ENHANCED as the budget mode
    // (default) or the full pipeline as before, this session.
    if(!std::strncmp(arg,"budget",6) && (!arg[6] || arg[6]==' ')) {
        const char* v=arg+6;while(*v==' ')++v;
        if(!std::strcmp(v,"on")) ttk_live_env_set("DNTTK_LIGHT_BUDGET","on");   // literals: the live env keeps the pointer
        else if(!std::strcmp(v,"off")) ttk_live_env_set("DNTTK_LIGHT_BUDGET","off");
        else if(*v) {say("Light: light budget [on|off]");return true;}
        const char* b=ttk_live_env("DNTTK_LIGHT_BUDGET");
        say(b && !std::strcmp(b,"off")?"Light: ENHANCED draws the full pipeline (this session)":"Light: ENHANCED is the budget mode (Relit keeps the full pipeline)");
        return true;
    }
    // D41F: "light shadows [on|off|default]" (light_shadows.inc).
    if(!std::strncmp(arg,"shadows",7) && (!arg[7] || arg[7]==' ')) return shadows_console(arg+7,say);
    // D41H: "light smooth [on|off|default]" - smooth or faceted light on
    // models for this session (matched comparisons).
    if(!std::strncmp(arg,"smooth",6) && (!arg[6] || arg[6]==' ')) {
        const char* v=arg+6;while(*v==' ')++v;
        if(!std::strcmp(v,"on")) light_smooth.store(1);
        else if(!std::strcmp(v,"off")) light_smooth.store(0);
        else if(!std::strcmp(v,"default")) light_smooth.store(-1);
        else if(*v) {say("Light: light smooth [on|off|default]");return true;}
        say(light_smooth_on()?"Light: smooth light on models":"Light: faceted light on models (session only)");
        return true;
    }
    // D41I: "light fire on|off" - fire lights (flames, burning objects) for
    // this session (matched comparisons).
    if(!std::strncmp(arg,"fire",4) && (!arg[4] || arg[4]==' ')) {
        const char* v=arg+4;while(*v==' ')++v;
        if(!std::strcmp(v,"on")) light_fire_on.store(1);
        else if(!std::strcmp(v,"off")) light_fire_on.store(0);
        else if(*v) {say("Light: light fire [on|off]");return true;}
        say(light_fire_on.load()?"Light: fire lights on":"Light: fire lights off (session only)");
        return true;
    }
    // D56: "light bolts on|off" - the Necro's blast and (D56A) the flyers' fireball lights (matched comparisons).
    if(!std::strncmp(arg,"bolts",5) && (!arg[5] || arg[5]==' ')) {
        const char* v=arg+5;while(*v==' ')++v;
        if(!std::strcmp(v,"on")) light_bolts_on.store(1);
        else if(!std::strcmp(v,"off")) light_bolts_on.store(0);
        else if(*v) {say("Light: light bolts [on|off]");return true;}
        say(light_bolts_on.load()?"Light: bolt lights on (Necro blasts, flyer fireballs)":"Light: bolt lights off (session only)");
        return true;
    }
    // D41K: "light at <x> <y> <z> <r> <g> <b> [radius]" - a test light at a
    // world position (color 0-32, for measurements).
    light_console_at=false;
    if(!std::strncmp(arg,"at ",3)) {
        double x,y,z;float r,g,b;double radius=light_console_radius;
        const int got=std::sscanf(arg+3,"%lf %lf %lf %f %f %f %lf",&x,&y,&z,&r,&g,&b,&radius);
        if(got<6 || r<0 || g<0 || b<0 || r>32 || g>32 || b>32 || radius<100 || radius>30000) {say("Light: light at <x> <y> <z> <r> <g> <b> [radius] (color 0-32, radius 100-30000)");return true;}
        light_console_rgb[0]=r;light_console_rgb[1]=g;light_console_rgb[2]=b;light_console_radius=radius;
        light_console_pos[0]=x;light_console_pos[1]=y;light_console_pos[2]=z;light_console_at=true;
        light_console.store(1);
        char reply[128];std::snprintf(reply,sizeof reply,"Light: %.2f %.2f %.2f radius %.0f at %.0f %.0f %.0f",r,g,b,radius,x,y,z);
        say(reply);close=true;return true;
    }
    if(*arg) {
        float r,g,b;double radius=light_console_radius;
        const int got=std::sscanf(arg,"%f %f %f %lf",&r,&g,&b,&radius);
        if(got<3 || r<0 || g<0 || b<0 || r>4 || g>4 || b>4 || radius<500 || radius>30000) {say("Light: light [<r> <g> <b> [radius]] or light off (color 0-4, radius 500-30000)");return true;}
        light_console_rgb[0]=r;light_console_rgb[1]=g;light_console_rgb[2]=b;light_console_radius=radius;
    }
    light_console.store(1);
    char reply[96];std::snprintf(reply,sizeof reply,"Light: %.2f %.2f %.2f radius %.0f at Duke",light_console_rgb[0],light_console_rgb[1],light_console_rgb[2],light_console_radius);
    say(reply);close=true;
    return true;
}
