// D23AW: the game's own view composition off the emulated clock (Modernized).
//
// Every update the game builds its picture with the composition 0x80026164
// (rooms 0x80031d10/0x800348d8, props and actors 0x80032e78 and the object
// renderer 0x80010000, water 0x8002ef90, the portal walk 0x8006276c, the
// effect draws D23AS already frees): 75k-530k emulated cycles an update,
// 7-47% of the frame (note 635). Polymorph draws the picture on the host, but
// the original pipeline still has to run: its packets are what Polymorph and
// the redraws read. This file runs it through its entry inside a
// psx_cycles_free span: the same instructions, packets and writes, without
// charging the emulated CPU, so it no longer competes with gameplay for the
// 150% CPU budget.
//
// Gameplay work inside the composition stays billed: the span is closed
// around each carve-out call (bill_calls below) and opened again after it.
// The write audit (DNTTK_VIEW_AUDIT, below; note 637) decides what is
// gameplay.
//
// Not while a redraw worker replays or captures (wrapped writes), not in
// Vanilla (activation), and DNTTK_VIEW_CLOCK=0 keeps it billed (A/B).

namespace viewclk {

PSX_RL bool on=false, in_comp=false;
PSX_RL_COPY(on) PSX_RL_COPY(in_comp)
PSX_RL uint64_t comps=0, cycles_back=0, billed_calls=0;
PSX_RL_COPY(comps) PSX_RL_COPY(cycles_back) PSX_RL_COPY(billed_calls)

// Developer (DNTTK_VIEW_AUDIT=N): for N compositions, every guest byte the
// audited routine writes (the composition, or DNTTK_VIEW_AUDIT_FN) is
// stamped; a load outside it (and outside the composition) of a stamped byte
// that nothing else rewrote since is a reader: gameplay reading what the
// routine made. Reads by the composition itself never count. Ranges, counts
// and the return-address register at the first reads go to stderr.
PSX_RL int audit_left=0;
PSX_RL_COPY(audit_left)
const char* audit_file=nullptr;   // DNTTK_VIEW_AUDIT_FILE: the audit waits until this file exists
bool audit_ready() {
    if(!audit_left) return false;
    if(!audit_file) return true;
    static uint64_t last=~0ull;static bool seen=false;
    if(!seen && last!=s_frame_count) {last=s_frame_count; 
        if(std::FILE* f=std::fopen(audit_file,"r")) {std::fclose(f);seen=true;}}
    return seen;
}
u32 audit_fn=0x80026164u;
CPUState* acpu=nullptr;
constexpr u32 SPACE=0x200000u+0x400u;
std::vector<u32> w_ep, g_ep;     // per byte: update it was written by the routine / by anything else
std::vector<u32> blk_n, blk_ep;  // per 16 bytes: updates the routine wrote it in
u32 ep=0;
PSX_RL int mode=0;                      // 0 ignore, 1 the audited routine, 2 everything else
PSX_RL_COPY(mode)
u32 fn_sp=0;
// Access context: the last function the dispatcher entered (the call ring)
// and the return-address register, as one id.
std::vector<std::pair<u32,u32>> ctxs;std::map<std::pair<u32,u32>,u32> ctx_id;
std::vector<u32> w_ctx;          // per byte: context of the routine's last write
u32 ctx_now() {
    const std::pair<u32,u32> k{g_fntrace_seq?g_fntrace_ring[(g_fntrace_seq-1)%FNTRACE_RING_CAP].target:0u,acpu?acpu->gpr[RA]:0u};
    auto it=ctx_id.find(k);if(it!=ctx_id.end()) return it->second;
    ctxs.push_back(k);return ctx_id[k]=(u32)ctxs.size()-1;
}
struct Hit{uint64_t n=0;u32 first_ep=0;std::set<u32> ras,wr;};
std::map<u32,Hit> hits;
std::map<u32,uint64_t> stack_hits;
inline int idx_of(u32 a) {
    const u32 p=a&0x1fffffffu;
    if(p<0x800000u) return (int)(p&0x1fffffu);
    if(p>=0x1f800000u && p<0x1f800400u) return (int)(0x200000u+(p-0x1f800000u));
    return -1;
}
void audit_hook(uint32_t addr,uint32_t size,int write) {
    if(!mode) return;
    const int i0=idx_of(addr);if(i0<0) return;
    for(u32 k=0;k<size;++k) {
        const u32 i=(u32)i0+k;if(i>=SPACE) break;
        if(mode==1) {
            if(!write) continue;
            w_ep[i]=ep;w_ctx[i]=ctx_now();
            const u32 b=i>>4;if(blk_ep[b]!=ep) {blk_ep[b]=ep;++blk_n[b];}
        } else if(write) g_ep[i]=ep;
        else if(w_ep[i] && g_ep[i]<w_ep[i]) {
            // Below the routine's stack pointer: its own dead frames, read by a
            // later routine before it wrote them (an uninitialized local).
            if(i<0x200000u && i<(fn_sp&0x1fffffu) && i+0x8000u>=(fn_sp&0x1fffffu)) {++stack_hits[i&~3u];continue;}
            Hit& h=hits[i];if(!h.n) h.first_ep=ep;++h.n;
            if(h.ras.size()<6) h.ras.insert(ctx_now());
            if(h.wr.size()<6) h.wr.insert(w_ctx[i]);
        }
    }
}
std::string addr_name(u32 i) {
    char b[32];
    if(i>=0x200000u) std::snprintf(b,sizeof b,"1f8%05x",i-0x200000u);
    else std::snprintf(b,sizeof b,"80%06x",i);
    return b;
}
void audit_report() {
    std::fprintf(stderr,"[view audit] routine %08x, %u updates audited\n",audit_fn,ep);
    // the routine's write set, in ranges of 16-byte blocks written in at least one update
    unsigned ranges=0;
    for(u32 b=0;b<SPACE/16;) {
        if(!blk_n[b]) {++b;continue;}
        u32 e=b;uint64_t mx=0;while(e<SPACE/16 && blk_n[e]) {mx=std::max<uint64_t>(mx,blk_n[e]);++e;}
        if(++ranges<=400) std::fprintf(stderr,"[view audit] writes %s-%s (%u bytes, in up to %llu updates)\n",
            addr_name(b*16).c_str(),addr_name(e*16-1).c_str(),(e-b)*16,(unsigned long long)mx);
        b=e;
    }
    std::fprintf(stderr,"[view audit] %u write ranges\n",ranges);
    // readers: coalesce bytes within 4 of each other
    unsigned groups=0;
    for(auto it=hits.begin();it!=hits.end();) {
        const u32 a0=it->first;u32 a1=a0;uint64_t n=0;u32 fe=it->second.first_ep;std::set<u32> ras,wr;
        while(it!=hits.end() && it->first<=a1+4) {a1=it->first;n+=it->second.n;fe=std::min(fe,it->second.first_ep);
            for(u32 r:it->second.ras) if(ras.size()<8) ras.insert(r);
            for(u32 r:it->second.wr) if(wr.size()<8) wr.insert(r);++it;}
        ++groups;
        std::fprintf(stderr,"[view audit] READ %s-%s %llu loads (first update %u) by:",addr_name(a0).c_str(),addr_name(a1).c_str(),(unsigned long long)n,fe);
        for(u32 r:ras) std::fprintf(stderr," %08x/%08x",ctxs[r].first,ctxs[r].second);
        std::fprintf(stderr," written by:");
        for(u32 r:wr) std::fprintf(stderr," %08x/%08x",ctxs[r].first,ctxs[r].second);
        std::fputc('\n',stderr);
    }
    uint64_t sn=0;for(auto& kv:stack_hits) sn+=kv.second;
    std::fprintf(stderr,"[view audit] %u reader groups; %zu stack words below the routine's frame read first (%llu loads)\n",
        groups,stack_hits.size(),(unsigned long long)sn);
}
void audit_step_begin(CPUState* c) {   // at the audited routine's entry
    if(!ep) {
        w_ep.assign(SPACE,0);g_ep.assign(SPACE,0);w_ctx.assign(SPACE,0);blk_n.assign(SPACE/16,0);blk_ep.assign(SPACE/16,0);
        psx_mem_audit_set(audit_hook);
        std::fprintf(stderr,"[view audit] started at field %llu\n",(unsigned long long)s_frame_count);
    }
    ++ep;acpu=c;fn_sp=c->gpr[SP];mode=1;
}
void audit_step_end() {
    mode=2;
    if(--audit_left==0) {mode=0;psx_mem_audit_set(nullptr);audit_report();}
}

bool writes_plain(CPUState* c) {
    return c->write_word==psx_write_word && c->write_half==psx_write_half && c->write_byte==psx_write_byte;
}

// The audited routine when it is not the composition (developer).
bool audit_busy=false;
int audited(CPUState* c,u32 address) {
    if(!writes_plain(c) || audit_busy || !audit_ready() || in_comp) return 0;
    const u32 ret=c->gpr[RA];
    audit_busy=true;audit_step_begin(c);
    psx_dispatch_call(c,address,ret);
    audit_step_end();audit_busy=false;
    c->pc=ret;
    return 1;
}

// Developer (DNTTK_VIEW_CHECK=N): every Nth composition runs billed, then
// again from the same state with the free span and the carve-outs, and the
// two results are compared (RAM, scratchpad, the enemy pool, registers); the
// billed result is kept.
int check_every=0;uint64_t checks=0,check_diffs=0,check_kernel=0,check_links=0;
std::map<u32,uint64_t>* view_check_hist() {static std::map<u32,uint64_t> h;return &h;}
void report_check();
// Developer (DNTTK_VIEW_CHECK_TRACE=1, with DNTTK_VIEW_CHECK, D23BA): both
// runs of a check record every guest load (address, width, the RAM value
// read, the return-address register); when the drawn result differs, the
// first load whose address or value differs between the runs is reported:
// the input the composition read that changed with timing.
bool check_trace=false;
// DNTTK_VIEW_CHECK_SAME=1 (control): the second run is billed too, so any
// difference comes from running the composition twice in one update (host
// state its hooks keep), not from the span.
bool check_same=false;
struct Ld {u32 a,v,ra,sz;};
std::vector<Ld> tr_run[2];int tr_which=-1;CPUState* tr_cpu=nullptr;
std::thread::id tr_thread;   // the redraw workers run guest code on their own threads: only this one counts
void trace_hook(uint32_t addr,uint32_t size,int write) {
    if(write || tr_which<0 || std::this_thread::get_id()!=tr_thread) return;
    std::vector<Ld>& t=tr_run[tr_which];
    if(t.size()>=(1u<<24)) return;
    u32 v=0;const u32 p=addr&0x1fffffffu;
    if(p<0x800000u) for(u32 k=0;k<size && k<4;++k) v|=(u32)g_psx_ram[(p+k)&0x1fffffu]<<(8*k);
    t.push_back({addr,v,tr_cpu?tr_cpu->gpr[RA]:0u,size});
}
void trace_begin(CPUState* c,int which) {
    if(!check_trace) return;
    tr_run[which].clear();tr_which=which;tr_cpu=c;tr_thread=std::this_thread::get_id();psx_mem_audit_set(trace_hook);
}
void trace_end() {if(check_trace && tr_which>=0) {psx_mem_audit_set(nullptr);tr_which=-1;}}
void trace_report(uint64_t check) {
    if(!check_trace) return;
    const std::vector<Ld>& a=tr_run[0];const std::vector<Ld>& b=tr_run[1];
    const size_t n=std::min(a.size(),b.size());size_t i=0;
    while(i<n && a[i].a==b[i].a && a[i].v==b[i].v) ++i;
    if(i==n && a.size()==b.size()) {std::fprintf(stderr,"[view trace] check %llu: %zu loads, the same in both runs\n",(unsigned long long)check,n);return;}
    std::fprintf(stderr,"[view trace] check %llu: billed %zu loads, span %zu; first difference at load %zu\n",
        (unsigned long long)check,a.size(),b.size(),i);
    for(size_t k=i>3?i-3:0;k<i+6 && k<std::max(a.size(),b.size());++k) {
        std::fprintf(stderr,"[view trace]   %zu%s",k,k==i?" *":"  ");
        if(k<a.size()) std::fprintf(stderr," billed %08X/%u=%08X ra %08X",a[k].a,a[k].sz,a[k].v,a[k].ra); else std::fprintf(stderr," billed -");
        if(k<b.size()) std::fprintf(stderr," | span %08X/%u=%08X ra %08X\n",b[k].a,b[k].sz,b[k].v,b[k].ra); else std::fprintf(stderr," | span -\n");
    }
    // Order-independent: the n-th load of each RAM address in one run against
    // the n-th in the other; mismatches listed by when the billed run made
    // them (values the composition itself rewrote count too).
    {
        std::unordered_map<u32,std::vector<size_t>> oa,ob;
        for(size_t k=0;k<a.size();++k) if((a[k].a&0x1fffffffu)<0x800000u) oa[a[k].a].push_back(k);
        for(size_t k=0;k<b.size();++k) if((b[k].a&0x1fffffffu)<0x800000u) ob[b[k].a].push_back(k);
        std::vector<std::pair<size_t,size_t>> d;   // (billed index, second index)
        for(auto& kv:oa) {auto it=ob.find(kv.first);if(it==ob.end()) continue;
            const size_t m=std::min(kv.second.size(),it->second.size());
            for(size_t q=0;q<m;++q) if(a[kv.second[q]].v!=b[it->second[q]].v) {d.push_back({kv.second[q],it->second[q]});break;}}
        std::sort(d.begin(),d.end());
        for(size_t q=0;q<d.size() && q<24;++q) {const Ld& x=a[d[q].first];const Ld& y=b[d[q].second];
            std::fprintf(stderr,"[view trace]   read differs: %08X/%u billed %08X (load %zu ra %08X) second %08X (load %zu ra %08X)\n",
                x.a,x.sz,x.v,d[q].first,x.ra,y.v,d[q].second,y.ra);}
        std::fprintf(stderr,"[view trace]   %zu addresses read with a different value\n",d.size());
    }
    // Distinct addresses whose first loaded value differs (same address, same position).
    unsigned shown=0;std::set<u32> seen;
    for(size_t k=i;k<n && shown<12;++k) if(a[k].a==b[k].a && a[k].v!=b[k].v && seen.insert(a[k].a).second) {
        ++shown;std::fprintf(stderr,"[view trace]   value differs at load %zu: %08X billed %08X span %08X ra %08X\n",k,a[k].a,a[k].v,b[k].v,a[k].ra);}
}
// D23AW1: the game writes its packets into one ring (0x800d67a8: cursor, start,
// end; 139,744 bytes). In Classic at MODERNIZED draw distances two busy
// pictures do not fit (level 4's tower: 74 to 81 KB each). The original's
// composition took long enough for the GPU to stay ahead; off the clock the
// GPU stands still, so when a list is still being drawn (a page opened from
// play), the new picture wrote over it. The list then ran through program
// memory and could overwrite all of VRAM, the menu font included. So first
// wait, on the clock, until the last picture's lists are drawn: the walking
// one and those in the game library's queue (0x800c8730/0x800c8734), with the
// game's own DrawSync(0) (0x800b0c08), as its flip does.
PSX_RL uint64_t sync_waits=0; PSX_RL_COPY(sync_waits)
void finish_lists(CPUState* c,u32 ret) {
    if(!psx_mod_gpu_list_walking() && psx_mod_read_word(0x800c8730u)==psx_mod_read_word(0x800c8734u)) return;
    ++sync_waits;
    u32 gpr[32];std::memcpy(gpr,c->gpr,sizeof gpr);const u32 hi=c->hi,lo=c->lo;
    c->gpr[4]=0;c->gpr[RA]=ret;
    psx_dispatch_call(c,0x800b0c08u,ret);
    std::memcpy(c->gpr,gpr,sizeof gpr);c->hi=hi;c->lo=lo;
}
void run_span(CPUState* c,u32 ret) {
    psx_cycles_free_begin();debris::free_open=true;
    psx_dispatch_call(c,0x80026164u,ret);
    debris::free_open=false;cycles_back+=psx_cycles_free_end();++comps;
}
void comp_checked(CPUState* c,u32 ret) {
    ++checks;
    const CPUState c0=*c;
    static Image before,orig,mine;
    take(before);
    // The near-clip host packet arena hands out space through a host cursor
    // (near_clip.cpp): the second run starts at the same cursor, and the
    // billed run's cursor is kept afterward.
    const uint32_t cur0=ttk::near_clip_packet_cursor();
    view_check_quake_hold(0,true);   // D23BA: the second run sees the same earthquake tic
    trace_begin(c,0);
    psx_dispatch_call(c,0x80026164u,ret);
    trace_end();
    view_check_quake_hold(1,true);
    const CPUState c1=*c;
    const uint32_t cur1=ttk::near_clip_packet_cursor();
    take(orig);
    put(before);ttk::near_clip_set_packet_cursor(cur0);
    std::memcpy(c->gpr,c0.gpr,sizeof c->gpr);c->hi=c0.hi;c->lo=c0.lo;
    std::memcpy(c->gte_data,c0.gte_data,sizeof c->gte_data);std::memcpy(c->gte_ctrl,c0.gte_ctrl,sizeof c->gte_ctrl);
    view_check_quake_hold(0,false);
    trace_begin(c,1);
    if(check_same) psx_dispatch_call(c,0x80026164u,ret);   // control: billed twice
    else run_span(c,ret);
    trace_end();
    take(mine);
    char what[200]="";unsigned words=0,kernel=0,links=0,drawn=0;
    for(int i=1;i<32;++i) if(i!=26 && i!=27 && c->gpr[i]!=c1.gpr[i] && !*what) std::snprintf(what,sizeof what,"gpr %d %08X vs %08X",i,c->gpr[i],c1.gpr[i]);
    std::map<u32,uint64_t>& hist=*view_check_hist();   // differing words over all checks, in 64-byte blocks
    for(u32 i=0;i<0x200000u;i+=4) if(std::memcmp(&mine.ram[i],&orig.ram[i],4)) {
        if(i<0x10000u) {++kernel;continue;}   // the BIOS kernel's interrupt frame (as D23AS)
        {   // Ordering-table and packet links into the host packet window
            // (0x80D00000-0x80FFFFFF, near_clip.cpp): where host allocators
            // placed a packet, read only by the GPU's DMA walk.
            u32 a,b;std::memcpy(&a,&mine.ram[i],4);std::memcpy(&b,&orig.ram[i],4);
            if(((a&0x00ffffffu)>=0x00d00000u) && ((b&0x00ffffffu)>=0x00d00000u)) {++links;continue;}
        }
        ++words;++hist[0x80000000u+(i&~63u)];
        {   // Detail outside the interrupt-driven words D23AS recorded.
            const u32 a=0x80000000u+i;static int shown=0;
            const bool irq=(a>=0x800c78c0u && a<0x800c7900u) || a==0x800c79d8u || a==0x800e2328u || a==0x800d1610u || a==0x800e20b8u;
            if(!irq) ++drawn;
            if(!irq && shown<40) {++shown;u32 x,y;std::memcpy(&x,&mine.ram[i],4);std::memcpy(&y,&orig.ram[i],4);
                std::fprintf(stderr,"[view check]   word %08X span %08X billed %08X (sp %08X, check %llu)\n",a,x,y,c0.gpr[29],(unsigned long long)checks);}
        }
        if(!*what) {u32 a,b;std::memcpy(&a,&mine.ram[i],4);std::memcpy(&b,&orig.ram[i],4);
            std::snprintf(what,sizeof what,"ram %08X %08X vs %08X",0x80000000u+i,a,b);}
    }
    for(u32 i=0;i<256;++i) if(mine.pad[i]!=orig.pad[i]) {++words;if(!*what) std::snprintf(what,sizeof what,"scratch %08X",0x1f800000u+4*i);}
    for(size_t i=0;i<mine.pool.size() && i<orig.pool.size();++i) if(mine.pool[i]!=orig.pool[i]) {++words;if(!*what) std::snprintf(what,sizeof what,"enemy pool word %zu",i);}
    if(kernel) ++check_kernel;
    if(links) ++check_links;
    if(*what) {++check_diffs;std::fprintf(stderr,"[view check] composition %llu differs: %s (%u words, %u outside the interrupt words)\n",(unsigned long long)checks,what,words,drawn);}
    if(drawn || (check_trace && std::getenv("DNTTK_VIEW_CHECK_TRACE_ALL"))) trace_report(checks);
    put(orig);ttk::near_clip_set_packet_cursor(cur1);view_check_quake_hold(1,false);
    if(checks%100==0) report_check();
    std::memcpy(c->gpr,c1.gpr,sizeof c->gpr);c->hi=c1.hi;c->lo=c1.lo;
    std::memcpy(c->gte_data,c1.gte_data,sizeof c->gte_data);std::memcpy(c->gte_ctrl,c1.gte_ctrl,sizeof c->gte_ctrl);
}

int comp(CPUState* c,u32) {
    if(!writes_plain(c) || in_comp) return 0;
    const u32 ret=c->gpr[RA];
    const bool aud=audit_ready(), aud_me=aud && audit_fn==0x80026164u;
    const bool span=on && !aud && !debris::free_open && !psx_mod_replay_active();
    if(!span && !aud) return 0;
    in_comp=true;psx_mod_host_call_begin();
    const int mode0=mode;
    if(aud_me) audit_step_begin(c); else if(aud) mode=0;   // reads by the composition never count
    if(span) finish_lists(c,ret);
    static uint64_t n=0;
    if(span && check_every && ++n%check_every==0) comp_checked(c,ret);
    else if(span) run_span(c,ret);
    else psx_dispatch_call(c,0x80026164u,ret);
    if(aud_me) audit_step_end(); else if(aud) mode=mode0;
    psx_mod_host_call_end();in_comp=false;
    c->pc=ret;
    return 1;
}

// Gameplay called from inside the composition: billed. The span is closed
// for the call and opened again after it (the write audit, note 637).
constexpr u32 bill_calls[]={
    0x800348d8u,   // Duke's own draw: his weapon muzzle (+0x80c), hand points (+0xbc), aim center and heights, which his update and the water query read
    0x8003cca4u,   // the flamethrower's draw: its flames burn what they touch (0x800a9ee0) and feed Duke's firing logic
    0x8006d264u,   // the projectile pool's deferred free (records flagged 4), read by the pool tick
    0x80032da4u,   // an actor's aim center (+0xec..+0xf4), read by enemy aim and Duke's targeting
    0x80039c7cu,   // the eye position the camera update and Duke's update read (camera +0x14, +0x34)
};
int billed(CPUState* c,u32 address) {
    if(!in_comp || !debris::free_open || !writes_plain(c)) return 0;
    const u32 ret=c->gpr[RA];
    cycles_back+=psx_cycles_free_end();debris::free_open=false;
    psx_dispatch_call(c,address,ret);
    psx_cycles_free_begin();debris::free_open=true;
    ++billed_calls;
    c->pc=ret;
    return 1;
}

void report_check() {
    if(check_every) {
        // Where they differed: 64-byte blocks, coalesced.
        for(auto it=view_check_hist()->begin();it!=view_check_hist()->end();) {
            const u32 a0=it->first;u32 a1=a0;uint64_t n=0;
            while(it!=view_check_hist()->end() && it->first<=a1+64) {a1=it->first;n+=it->second;++it;}
            std::fprintf(stderr,"[view check] differed %08X-%08X: %llu words\n",a0,a1+63,(unsigned long long)n);
        }
    }
    if(check_every) std::fprintf(stderr,"[view check] %llu compositions checked, %llu differ; %llu with BIOS kernel frame words, %llu with packet links placed elsewhere (not counted)\n",
        (unsigned long long)checks,(unsigned long long)check_diffs,(unsigned long long)check_kernel,(unsigned long long)check_links);
}
void report() {
    report_check();
    if(on) std::fprintf(stderr,"[view clock] compositions %llu off the clock, cycles taken back %llu, billed carve-out calls %llu, waits for the last picture %llu, interrupts inside free spans %llu, with the clock standing %llu (VBlanks %llu)\n",
        (unsigned long long)comps,(unsigned long long)cycles_back,(unsigned long long)billed_calls,(unsigned long long)sync_waits,(unsigned long long)psx_cycles_free_holds(0),(unsigned long long)psx_cycles_free_holds(1),(unsigned long long)psx_cycles_free_holds(2));
    if(audit_left>0 && ep) {psx_mem_audit_set(nullptr);audit_report();}
}

}  // namespace viewclk
