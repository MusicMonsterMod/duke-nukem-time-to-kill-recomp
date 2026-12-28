// D41AG: sunlight through HOG HEAVEN's bath skylights (level 10, room 18;
// documentation/688-d17ck-wall-art.md). Included by near_clip.cpp inside its
// namespace, after scene_glows.
//
// The bath hall's two skylights are bright painted panes at the top of a stone
// well, with no light under them. Each now lets down a shaft of sun in the
// manner of HOLY TERROR's nave (D57X, note 660): soft additive sheets along and
// across the opening, slanting the way the sun stands, fading from the well to
// the floor; a pale patch where the light lands, on the floor or step under
// it; and dust drifting in it. The shaft is what the well lets through: it
// starts at the pane and is narrowed by the well's far edge. Every quad tests
// the scene's depth and writes none, and is painted after the scene (the D57Y
// late slot).
//
// Drawn in world coordinates once per image, at the first piece of room 18
// drawn, while the room stands as built. Modernized, Polymorph, LIGHTING ENHANCED or RELIT, PROP
// LIGHTS on; LIGHTING ORIGINAL keeps the room as the game drew it. Nothing in
// guest RAM is written but the image's own packets. Developer:
// DNTTK_SKY_RAYS="level floor dust" (0: off), DNTTK_SKY_RAYS_SUN="dx dz"
// (slope per unit of height), DNTTK_SKY_RAYS_RGB="r g b".
struct Skylight {double x0,z0,x1,z1,pane,mouth,foot;};   // heights grow downward
struct SkylightRoom {uint32_t level,room;int32_t org[3],max[3];const Skylight* lights;unsigned count;};
constexpr Skylight bath_skylights[]={
    {-56320,-37888,-53248,-32768,-4096,-3072,256},
    {-56320,-27648,-53248,-22528,-4096,-3072,256},
};
constexpr SkylightRoom skylight_rooms[]={{10,18,{-59392,-4096,-40960},{-49152,256,-20480},bath_skylights,2}};
struct SkyRayTune {float level=17,floor=24,dust=60,sun[2]={0.42f,-0.30f},rgb[3]={1.0f,0.95f,0.80f};};
const SkyRayTune& sky_ray_tune() {
    static const SkyRayTune tune=[] {SkyRayTune t;
        if(const char* e=std::getenv("DNTTK_SKY_RAYS")) std::sscanf(e,"%f %f %f",&t.level,&t.floor,&t.dust);
        if(const char* e=std::getenv("DNTTK_SKY_RAYS_SUN")) std::sscanf(e,"%f %f",&t.sun[0],&t.sun[1]);
        if(const char* e=std::getenv("DNTTK_SKY_RAYS_RGB")) std::sscanf(e,"%f %f %f",&t.rgb[0],&t.rgb[1],&t.rgb[2]);
        return t;}();
    return tune;
}
PSX_RL uint32_t sky_ray_serial=~0u;
PSX_RL_COPY(sky_ray_serial)
// One additive quad of the second bank's light page, corners in the world;
// k0 colors corners 0 and 1, k1 corners 2 and 3.
// sheet: a shaft's sheet, which fades as the eye nears its plane (sheet_fade).
void sky_ray_quad(Frame& f,const double c[4][3],int u,int v,int tw,int th,double k0,double k1,bool sheet=false) {
    const size_t first=f.verts.size();
    bool visible=false;
    for(int j=0;j<4;++j) {double view[3];world_to_view(c[j],view);f.verts.push_back(project_view(f.g,view));visible|=view[2]>=64;}
    if(!visible) {f.verts.resize(first);return;}
    Poly p{};p.count=4;p.actor=false;p.textured=true;p.two_sided=true;p.glow=true;p.foreign=true;p.bias=-1;
    p.command=0x36000000u;p.tpage=prop_light_tpage;p.clut=0;p.glow_depth=true;
    const uint32_t u0=(uint32_t)u,v0=(uint32_t)v,u1=u0+tw-1,v1=v0+th-1;
    p.uv[0]=u0|v0<<8;p.uv[1]=u1|v0<<8;p.uv[2]=u0|v1<<8;p.uv[3]=u1|v1<<8;
    const float* rgb=sky_ray_tune().rgb;
    uint32_t near_col=0,far_col=0;
    for(int a=0;a<3;++a) {
        near_col|=(uint32_t)std::clamp((int)std::lround(k0*rgb[a]),0,255)<<(8*a);
        far_col|=(uint32_t)std::clamp((int)std::lround(k1*rgb[a]),0,255)<<(8*a);
    }
    if(!near_col && !far_col) {f.verts.resize(first);return;}
    double k[4]={1,1,1,1};
    if(sheet) sheet_fade(f,first,k);
    for(unsigned j=0;j<4;++j) {p.idx[j]=(int)(first+j);p.colors[j]=scaled_rgb(j<2?near_col:far_col,k[j]);}
    if(!(p.colors[0]|p.colors[1]|p.colors[2]|p.colors[3])) {f.verts.resize(first);return;}
    const int slot=late_light_slot(f,p,first);
    if(slot>=0) {p.native_order=true;p.native_slot=slot;}
    draw(f,p);
}
void skylight_shaft(Frame& f,const Skylight& s,unsigned index,double secs) {
    const SkyRayTune& t=sky_ray_tune();
    const double well=s.mouth-s.pane,drop=s.foot-s.pane;
    // The light that clears the well: the pane less what the far edges stop.
    const double sx=t.sun[0]*well,sz=t.sun[1]*well;
    const double x0=s.x0+std::max(0.0,-sx),x1=s.x1-std::max(0.0,sx),z0=s.z0+std::max(0.0,-sz),z1=s.z1-std::max(0.0,sz);
    // u across x, v across z, d the height below the pane.
    auto at=[&](double u,double v,double d,double* o) {o[0]=x0+(x1-x0)*u+t.sun[0]*d;o[1]=s.pane+d;o[2]=z0+(z1-z0)*v+t.sun[1]*d;};
    const double sun=0.90+0.10*prop_light_noise(secs*0.11,71);   // thin cloud, as the nave's
    const double cuts[6]={0,well/drop*0.6,well/drop,0.45,0.70,1};
    // Faint in the well, where the sheets lie over each other and the bright
    // stone and pane behind them; fullest under its mouth; then fading out at
    // the floor (D41AG1: to nothing, or each sheet ended in a level edge there).
    const double mouth=well/drop;
    auto along=[mouth](double c) {return c<mouth ? 0.03+0.42*std::pow(c/mouth,1.5) : 0.60*std::pow((1-c)/(1-mouth),0.7)-0.15*std::exp(-(c-mouth)*14);};
    // Sheets across x (0..4) and along z (5..7). Each breathes on its own.
    for(int i=0;i<8 && t.level>0;++i) {
        const bool cross=i<5;
        const double pos=cross ? 0.10+0.20*i : 0.20+0.30*(i-5);
        const double k=t.level*sun*(0.70+0.60*prop_light_noise(secs*0.07+i*3.7,83+index*16+i));
        for(int c=0;c<5;++c) {
            double q[4][3];
            for(int e=0;e<4;++e) {const double w=(e&1)?1:0,d=drop*cuts[c+(e>>1)];if(cross) at(w,pos,d,q[e]);else at(pos,w,d,q[e]);}
            const int v0=(int)std::lround(cuts[c]*prop_shaft_h),v1=(int)std::lround(cuts[c+1]*prop_shaft_h);
            sky_ray_quad(f,q,prop_shaft_u,v0,prop_shaft_w,std::max(1,v1-v0),k*along(cuts[c]),k*along(cuts[c+1]),true);
        }
    }
    // Where it lands: a soft rectangle, cut along the level's 1024 grid so
    // that each piece lies on its own cell's floor (rim, step, pool). A cell
    // whose floor is far below is a grate over a drain: the light lies on it.
    const double lx0=std::min(x0,x0+t.sun[0]*drop),lx1=std::max(x1,x1+t.sun[0]*drop),lz0=std::min(z0,z0+t.sun[1]*drop),lz1=std::max(z1,z1+t.sun[1]*drop);
    for(double gx=std::floor(lx0/1024)*1024;gx<lx1 && t.floor>0;gx+=1024) for(double gz=std::floor(lz0/1024)*1024;gz<lz1;gz+=1024) {
        float fy=0,slope[2]={0,0};
        if(!lamp_bake_floor_height((float)(gx+512),(float)(s.mouth+64),(float)(gz+512),&fy,slope,false) || std::fabs(slope[0])+std::fabs(slope[1])>0.01f) continue;
        if(fy>s.foot+512) fy=(float)s.foot;
        const double d=fy-s.pane,ox=x0+t.sun[0]*d,oz=z0+t.sun[1]*d;
        const double ax=std::max(gx,ox),bx=std::min(gx+1024,ox+x1-x0),az=std::max(gz,oz),bz=std::min(gz+1024,oz+z1-z0);
        if(bx-ax<16 || bz-az<16) continue;
        double q[4][3];
        for(int e=0;e<4;++e) {q[e][0]=(e&1)?bx:ax;q[e][1]=fy-10;q[e][2]=(e>>1)?bz:az;}
        auto texel=[](double v,double from,double span,int size) {return (int)std::lround((v-from)/span*size);};
        const int u0=texel(ax,ox,x1-x0,prop_pane_w),u1=texel(bx,ox,x1-x0,prop_pane_w),v0=texel(az,oz,z1-z0,prop_pane_h),v1=texel(bz,oz,z1-z0,prop_pane_h);
        if(u1<=u0 || v1<=v0) continue;
        sky_ray_quad(f,q,prop_pane_u+u0,v0,u1-u0,v1-v0,t.floor*sun,t.floor*sun);
    }
    // Dust: motes falling slowly down the light, swaying and twinkling.
    for(int i=0;i<18 && t.dust>0;++i) {
        const uint32_t seed=index*977u+i*7919u;
        const double c=std::fmod(prop_light_noise(i*3.1,seed+2)*7+secs*(0.008+0.010*prop_light_noise(i*1.7,seed+1)),1.0);
        const double u=0.10+0.80*prop_light_noise(i*2.3,seed+3)+0.03*std::sin(secs*0.5+i),v=0.08+0.84*prop_light_noise(i*4.1,seed+4)+0.02*std::cos(secs*0.37+i*1.3);
        double w[3],a[3];at(u,v,drop*c,w);world_to_view(w,a);
        if(a[2]<160) continue;
        const double size=30*(0.7+0.6*prop_light_noise(i*0.9,seed+6))/2;
        const double k=t.dust*sun*std::sin(3.14159265358979*c)*(0.5+0.5*prop_light_noise(secs*1.3+i*5.0,seed+5))*std::clamp((a[2]-160)/400,0.0,1.0);   // none pops at the lens
        double q[4][3];
        for(int e=0;e<4;++e) {const double b[3]={a[0]+((e&1)?size:-size),a[1]+((e>>1)?size:-size),a[2]};view_to_world(b,q[e]);}
        sky_ray_quad(f,q,prop_white_halo_u,0,prop_white_halo_w,prop_white_halo_h,k,k);
    }
}
// Is this one of the room's own world pieces (its record's piece list)?
bool skylight_room_piece(uint32_t rec,uint32_t mesh) {
    const uint32_t pieces=psx_mod_read_byte(rec+0x32),list=psx_mod_read_word(rec+0x40);
    if(!pieces || pieces>64 || list<0x80010000u || list>0x801fff00u) return false;
    for(uint32_t i=0;i<pieces;++i) if(psx_mod_read_word(list+4*i)==mesh) return true;
    return false;
}
// At the hall's first piece of an image: the room walk's own list of shown
// rooms is not complete before the walk ends.
void skylight_rays(CPUState* cpu,uint32_t mesh) {
    if(sky_ray_serial==image_serial || !light_eye_valid || !light_frame) return;
    const uint32_t level=psx_mod_read_word(0x800be570u);
    const SkylightRoom* r=nullptr;
    for(const SkylightRoom& c:skylight_rooms) if(c.level==level) r=&c;
    if(!r || r->room>=psx_mod_read_word(0x800da47cu)) return;
    const uint32_t rec=psx_mod_read_word(0x800da454u)+88*r->room;
    if(!skylight_room_piece(rec,mesh)) return;
    sky_ray_serial=image_serial;
    for(int k=0;k<3;++k) if((int32_t)psx_mod_read_word(rec+4*k)!=r->org[k] || (int32_t)psx_mod_read_word(rec+0x20+4*k)!=r->max[k]) return;
    const SkyRayTune& t=sky_ray_tune();
    if((t.level<=0 && t.floor<=0) || !prop_light_visuals || !prop_light_visuals()) return;
    if(const char* l=ttk_live_env("DNTTK_LIGHTS");l && !std::strcmp(l,"off")) return;   // LIGHTING ORIGINAL
    Frame f{};if(!begin(f,cpu,false)) return;
    f.scene=true;
    const double secs=ttk_draw_clock_ms()/1000.0;
    for(unsigned i=0;i<r->count;++i) skylight_shaft(f,r->lights[i],i,secs);
}
