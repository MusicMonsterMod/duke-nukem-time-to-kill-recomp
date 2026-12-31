// D24J: the first start's window. The setup itself (finding the disc, making
// the game code and the disc packs) is tools/local/setup_engine.py; it starts
// this program with --setup-ui and talks to it over stdin and stdout, one line
// a message, fields separated by tabs, "\n" for a line break inside a field and "\\" for a backslash:
//
//   in:  step <text>                     what is being done, in plain words
//        note <text>                     a smaller line below it
//        progress <0..1>
//        page <title> <body> <id=label>...   a message with one to four buttons
//        game <process>                  the game starts (Windows): stay until its window is there
//        quit
//   out: cancel                          the player wants to stop (Esc, the button, the window)
//        button <id>                     a page's button. "pick" opens a file dialog, "image" one
//                                        without .cue and .ccd, "folder" one for a folder; they answer
//        file <path>                     with this
//
// No disc art and no letters of the original here, since the disc is not read
// yet: our icon, our background and two open fonts in the game's colors, all in
// italic capitals (tools/local/build_setup_art.py makes assets/ui/setup). Without
// those pictures the window still works, with SDL's own 8x8 letters. Mouse,
// keyboard and controller all work.
#include "psx_sdl.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <iterator>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include "focus_handover.h"
#include "menu_stick.h"
#include "psx_window_icon.h"

#if defined(PSX_SDL3)
#undef SDL_Init   // psx_sdl.h gives it SDL 2's result
namespace {
constexpr float W=960,H=540;
struct Button {std::string id,label;SDL_FRect r{};};
struct Page {std::string title,body;std::vector<Button> buttons;};

std::mutex lock;
std::deque<std::string> inbox;
std::atomic<bool> closed{false};

void say(const std::string& line) {
    std::fputs((line+"\n").c_str(),stdout);std::fflush(stdout);
}
void read_stdin() {
    std::string line;int c;
    while((c=std::fgetc(stdin))!=EOF) {
        if(c=='\n') {std::lock_guard<std::mutex> g(lock);inbox.push_back(line);line.clear();}
        else if(c!='\r') line+=char(c);
    }
    closed=true;   // the engine is gone: nothing left to show
}
std::vector<std::string> fields(const std::string& line) {
    std::vector<std::string> out(1);
    for(size_t i=0;i<line.size();++i) {
        if(line[i]=='\t') out.emplace_back();
        else if(line[i]=='\\' && i+1<line.size()) out.back()+=line[++i]=='n' ? '\n' : line[i];
        else out.back()+=line[i];
    }
    return out;
}
#include "setup_letters.inc"
struct Font {const Letter* letters;size_t count;int size;};
constexpr Font small{letters_21,std::size(letters_21),21},medium{letters_25,std::size(letters_25),25},
    large{letters_28,std::size(letters_28),28},number{letters_30,std::size(letters_30),30};
SDL_Texture* sheet=nullptr;   // the letters, white; null: SDL's own

Uint32 capital(Uint32 c) {
    if((c>='a' && c<='z') || (c>=0xe0 && c<=0xfe && c!=0xf7)) return c-32;
    if(c==0xff) return 0x178;
    if(c==0x131) return 'I';
    if((c>=0x100 && c<=0x137) || (c>=0x14a && c<=0x177)) return c&~1u;
    if((c>=0x139 && c<=0x148) || (c>=0x179 && c<=0x17e)) return c%2 ? c : c-1;
    return c;
}
const Letter& letter(const Font& f,Uint32 c) {
    c=capital(c);
    const Letter *end=f.letters+f.count,*l=std::lower_bound(f.letters,end,c,[](const Letter& a,Uint32 b){return a.c<b;});
    if(l==end || l->c!=c) l=std::lower_bound(f.letters,end,Uint32('?'),[](const Letter& a,Uint32 b){return a.c<b;});
    return *l;
}
float width(const Font& f,const std::string& s) {
    float w=0;const char* p=s.c_str();
    while(Uint32 c=SDL_StepUTF8(&p,nullptr)) w+=sheet ? letter(f,c).advance/2 : 16;
    return w;
}
void text(SDL_Renderer* r,float x,float y,const Font& f,SDL_Color c,const std::string& s) {
    if(!sheet) {
        SDL_SetRenderDrawColor(r,c.r,c.g,c.b,255);
        SDL_SetRenderScale(r,2,2);
        SDL_RenderDebugText(r,x/2,(y+float(f.size)/2-5)/2,s.c_str());
        SDL_SetRenderScale(r,1,1);
        return;
    }
    SDL_SetTextureColorMod(sheet,c.r,c.g,c.b);
    const char* p=s.c_str();
    while(Uint32 u=SDL_StepUTF8(&p,nullptr)) {
        const Letter& l=letter(f,u);
        const SDL_FRect from{float(l.x),float(l.y),float(l.w),float(l.h)};
        const SDL_FRect to{SDL_roundf(x*2+l.left)/2,y+float(l.top)/2,float(l.w)/2,float(l.h)/2};
        if(l.w) SDL_RenderTexture(r,sheet,&from,&to);
        x+=l.advance/2;
    }
}
void title(SDL_Renderer* r,size_t i,float x,float y,SDL_Color c) {
    SDL_SetTextureColorMod(sheet,c.r,c.g,c.b);
    const SDL_FRect to{x,y,title_at[i].w/2,title_at[i].h/2};
    SDL_RenderTexture(r,sheet,&title_at[i],&to);
}
void fill(SDL_Renderer* r,const SDL_FRect& at,SDL_Color c) {SDL_SetRenderDrawColor(r,c.r,c.g,c.b,255);SDL_RenderFillRect(r,&at);}

std::vector<std::string> wrap(const Font& f,const std::string& text,float room) {
    std::vector<std::string> out;std::string row,word;
    auto put=[&]{
        while(width(f,word)>room) {   // a long path: cut it
            if(!row.empty()) {out.push_back(row);row.clear();}
            size_t cut=word.size();
            do {
                --cut;
                while(cut>1 && (static_cast<unsigned char>(word[cut])&0xC0)==0x80) --cut;   // never inside a letter
            } while(cut>1 && width(f,word.substr(0,cut))>room);
            if(!cut) break;
            out.push_back(word.substr(0,cut));word.erase(0,cut);
        }
        if(!row.empty() && width(f,row+" "+word)>room) {out.push_back(row);row.clear();}
        if(!word.empty()) row+=(row.empty() ? "" : " ")+word;
        word.clear();
    };
    for(char c:text) {
        if(c==' ') put();
        else if(c=='\n') {put();out.push_back(row);row.clear();}
        else word+=c;
    }
    put();out.push_back(row);
    return out;
}
// D76: what people who record have to know before the first INTRO, beside
// CANCEL. test_setup_window.py holds both lines to the room there is.
constexpr const char* notice_ask="Recording or streaming? The intro has a licensed song.";
constexpr const char* notice_how="Skip the intro with Enter, then turn on STREAMER MODE in OPTIONS, SOUND.";
constexpr float notice_room=718;
void notice(SDL_Renderer* r,SDL_Color ask,SDL_Color how) {
    float y=sheet ? 456 : 444;   // SDL's own letters are wide: two rows each
    const float step=sheet ? 28 : 18;
    for(const auto& row:wrap(medium,notice_ask,notice_room)) {text(r,48,y,medium,ask,row);y+=step;}
    if(!sheet) y+=4;
    for(const auto& row:wrap(small,notice_how,notice_room)) {text(r,48,y,small,how,row);y+=step;}
}
void SDLCALL picked(void*,const char* const* files,int) {
    if(!files) say(std::string("nodialog\t")+SDL_GetError());
    else if(*files) say(std::string("file\t")+*files);
}
// Our pictures lie beside the icon.
SDL_Texture* load(SDL_Renderer* r,const char* argv0,const char* name) {
    std::string path=psx_window_icon_path(argv0);
    if(name) path=path.substr(0,path.find_last_of("/\\")+1)+"ui/setup/"+name;
    SDL_Surface* s=SDL_LoadPNG(path.c_str());
    SDL_Texture* t=s ? SDL_CreateTextureFromSurface(r,s) : nullptr;
    SDL_DestroySurface(s);
    return t;
}
}

extern "C" int ttk_setup_ui_main(int argc,char** argv) {
    (void)argc;
    SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER,"1");
    SDL_SetAppMetadata("Duke Nukem: Time to Kill - Recompiled",nullptr,PSX_APP_ID);
    if(!SDL_Init(SDL_INIT_VIDEO)) {std::fprintf(stderr,"setup window: %s\n",SDL_GetError());return 1;}
    SDL_InitSubSystem(SDL_INIT_GAMEPAD);
    SDL_Window* window=nullptr;SDL_Renderer* r=nullptr;
    if(!SDL_CreateWindowAndRenderer("Duke Nukem: Time to Kill - Recompiled",int(W),int(H),SDL_WINDOW_RESIZABLE,&window,&r)) {
        std::fprintf(stderr,"setup window: %s\n",SDL_GetError());SDL_Quit();return 1;
    }
    SDL_SetRenderVSync(r,1);
    SDL_SetRenderLogicalPresentation(r,int(W),int(H),SDL_LOGICAL_PRESENTATION_LETTERBOX);
    psx_apply_window_icon(window,argv[0]);
    SDL_Texture *icon=load(r,argv[0],nullptr),*back_art=load(r,argv[0],"background.png");
    sheet=load(r,argv[0],"letters.png");
    say("ready");
    std::thread(read_stdin).detach();

    // The game's colors: Console steel, the title's red, LEVEL STATS' beige, orange.
    const SDL_Color white{255,255,255,255},steel{164,196,228,255},orange{248,152,24,255},red{188,24,24,255},
        sand{220,194,152,255},dim{204,164,122,255},ground{16,12,10,255},empty{67,40,26,255};
    std::string step="Getting ready",note,head="Setting up the game from your disc",under="This happens once.";
    // Another window of ours hands over to this one. Windows lets it only after that
    // window has said yes, which may be a moment from now: asked again until it is there.
    bool to_front=std::getenv("DNTTK_TAKE_FOCUS")!=nullptr;
    const Uint64 opened=SDL_GetTicks();
    Uint64 raised=0;
    float progress=0,shown=0;
    Page page;bool paged=false,canceling=false;
    size_t focus=0;
    unsigned long game=0;
    Button cancel{"cancel","CANCEL",{}};
    // Developer DNTTK_SETUP_SHOT=PREFIX: each state as PREFIX-N.bmp (offscreen tests).
    const char* shot=std::getenv("DNTTK_SETUP_SHOT");
    int shots=0;std::string shot_of;
    Uint64 shot_at=0;
    bool run=true;
    struct Pad {SDL_Gamepad* pad;ttk::MenuStick stick;ttk::MenuStick::Dir was=ttk::MenuStick::none;};
    std::vector<Pad> pads;
    auto press=[&](const Button& b) {
        if(b.id=="cancel" && !paged) {if(!canceling) {canceling=true;say("cancel");}return;}
        if(b.id=="folder") {SDL_ShowOpenFolderDialog(picked,nullptr,window,nullptr,false);return;}
        if(b.id=="image") {
            static const SDL_DialogFileFilter filters[]={{"Disc images","bin;img;chd;BIN;IMG;CHD"},{"All files","*"}};
            SDL_ShowOpenFileDialog(picked,nullptr,window,filters,2,nullptr,false);
            return;
        }
        if(b.id=="pick") {
            static const SDL_DialogFileFilter filters[]={{"Disc images","cue;bin;img;ccd;chd;iso;CUE;BIN;IMG;CCD;CHD;ISO"},{"All files","*"}};
            SDL_ShowOpenFileDialog(picked,nullptr,window,filters,2,nullptr,false);
            return;
        }
        say("button\t"+b.id);
    };
    while(run && !closed) {
        for(;;) {
            std::string line;
            {std::lock_guard<std::mutex> g(lock);if(inbox.empty()) break;line=inbox.front();inbox.pop_front();}
            const auto f=fields(line);
            const std::string a=f.size()>1 ? f[1] : "";
            if(f[0]=="step") {step=a;note.clear();paged=false;}
            else if(f[0]=="note") note=a;
            else if(f[0]=="head" && f.size()>2) {head=a;under=f[2];}   // D24V: an update, not a setup
            else if(f[0]=="progress") progress=std::clamp(float(std::atof(a.c_str())),0.0f,1.0f);
            else if(f[0]=="page" && f.size()>2) {
                page={a,f[2],{}};paged=true;canceling=false;focus=0;
                for(size_t i=3;i<f.size();++i) {
                    const size_t e=f[i].find('=');
                    if(e!=std::string::npos) page.buttons.push_back({f[i].substr(0,e),f[i].substr(e+1),{}});
                }
            } else if(f[0]=="game") {game=std::strtoul(a.c_str(),nullptr,10);step="Starting the game";note.clear();paged=false;}
            else if(f[0]=="quit") run=false;
        }
        std::vector<Button*> buttons;
        if(paged) for(auto& b:page.buttons) buttons.push_back(&b);
        else if(!game) buttons.push_back(&cancel);
        if(game && ttk::focus_handover(game)) run=false;
        if(to_front) {
            const Uint64 now=SDL_GetTicks();
            if((SDL_GetWindowFlags(window)&SDL_WINDOW_INPUT_FOCUS) || now-opened>15000 || game) to_front=false;
            else if(!raised || now-raised>=100) {raised=now;SDL_RaiseWindow(window);}
        }
        SDL_Event e;
        auto move=[&](int d) {if(!buttons.empty()) focus=(focus+buttons.size()+d)%buttons.size();};
        auto back=[&] {   // Esc, B, closing the window
            if(game) return;
            if(!paged) press(cancel);
            else say("button\tquit");
        };
        while(SDL_PollEvent(&e)) {
            SDL_ConvertEventToRenderCoordinates(r,&e);
            switch(e.type) {
            case SDL_EVENT_QUIT: if(game) run=false;else back();break;
            case SDL_EVENT_KEY_DOWN:
                if(e.key.repeat) break;
                if(e.key.key==SDLK_ESCAPE) back();
                else if(e.key.key==SDLK_LEFT || e.key.key==SDLK_UP) move(-1);
                else if(e.key.key==SDLK_RIGHT || e.key.key==SDLK_DOWN || e.key.key==SDLK_TAB) move(1);
                else if((e.key.key==SDLK_RETURN || e.key.key==SDLK_KP_ENTER || e.key.key==SDLK_SPACE) && paged && focus<buttons.size()) press(*buttons[focus]);
                break;
            case SDL_EVENT_GAMEPAD_ADDED:
                if(SDL_Gamepad* p=SDL_OpenGamepad(e.gdevice.which)) pads.push_back({p,{}});
                break;
            case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
                if(e.gbutton.button==SDL_GAMEPAD_BUTTON_DPAD_LEFT || e.gbutton.button==SDL_GAMEPAD_BUTTON_DPAD_UP) move(-1);
                else if(e.gbutton.button==SDL_GAMEPAD_BUTTON_DPAD_RIGHT || e.gbutton.button==SDL_GAMEPAD_BUTTON_DPAD_DOWN) move(1);
                else if(e.gbutton.button==SDL_GAMEPAD_BUTTON_SOUTH && paged && focus<buttons.size()) press(*buttons[focus]);
                else if(e.gbutton.button==SDL_GAMEPAD_BUTTON_EAST) back();
                break;
            case SDL_EVENT_MOUSE_MOTION:
            case SDL_EVENT_MOUSE_BUTTON_DOWN: {
                const SDL_FPoint p=e.type==SDL_EVENT_MOUSE_MOTION ? SDL_FPoint{e.motion.x,e.motion.y} : SDL_FPoint{e.button.x,e.button.y};
                for(size_t i=0;i<buttons.size();++i) if(SDL_PointInRectFloat(&p,&buttons[i]->r)) {
                    focus=i;
                    if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button==SDL_BUTTON_LEFT) {press(*buttons[i]);break;}
                }
                break;
            }
            default: break;
            }
        }
        for(auto& p:pads) {   // D19AO: the left stick steps as the d-pad does, once a push
            p.stick.feed(double(SDL_GetTicks()),SDL_GetGamepadAxis(p.pad,SDL_GAMEPAD_AXIS_LEFTX)/32768.0,SDL_GetGamepadAxis(p.pad,SDL_GAMEPAD_AXIS_LEFTY)/32768.0);
            const auto d=p.stick.take();
            if(d!=p.was && d!=ttk::MenuStick::none) move(d==ttk::MenuStick::left || d==ttk::MenuStick::up ? -1 : 1);
            p.was=d;
        }
        focus=buttons.empty() ? 0 : std::min(focus,buttons.size()-1);
        shown=progress<shown ? progress : shown+(progress-shown)*0.15f;

        SDL_SetRenderDrawColor(r,ground.r,ground.g,ground.b,255);SDL_RenderClear(r);
        if(back_art) {   // the whole window, also beside a page of another shape
            int w=0,h=0;
            SDL_SetRenderLogicalPresentation(r,0,0,SDL_LOGICAL_PRESENTATION_DISABLED);
            SDL_GetCurrentRenderOutputSize(r,&w,&h);
            const float k=std::max(float(w)/W,float(h)/H);
            const SDL_FRect all{(float(w)-W*k)/2,(float(h)-H*k)/2,W*k,H*k};
            SDL_RenderTexture(r,back_art,nullptr,&all);
            SDL_SetRenderLogicalPresentation(r,int(W),int(H),SDL_LOGICAL_PRESENTATION_LETTERBOX);
        }
        const SDL_FRect at{48,44,204,204};
        if(icon) SDL_RenderTexture(r,icon,nullptr,&at);
        if(sheet) {title(r,0,283,44,steel);title(r,1,284,103,orange);}
        else {text(r,284,60,large,steel,"DUKE NUKEM: TIME TO KILL");text(r,284,110,large,orange,"RECOMPILED");}
        if(paged) {
            float y=196;
            for(const auto& row:wrap(medium,page.title,628)) {text(r,284,y,medium,sand,row);y+=30;}
            y+=4;
            for(const auto& row:wrap(small,page.body,628)) {
                if(y>434) break;   // the buttons
                text(r,284,y,small,dim,row);y+=row.empty() ? 14 : 26;
            }
        } else {
            text(r,284,196,medium,sand,head);
            text(r,284,226,small,dim,under);
            text(r,48,306,large,steel,canceling ? "Stopping" : step);
            // The block being filled breathes: a slow step still shows that something happens.
            constexpr int blocks=36;
            const int full=std::min(int(shown*blocks+0.001f),blocks);
            const float t=0.5f-0.5f*std::cos(float(SDL_GetTicks()%1600)/1600*6.2831853f);
            auto mix=[&](Uint8 a,Uint8 b) {return Uint8(float(a)+(float(b)-float(a))*t*0.8f);};
            for(int i=0;i<blocks;++i)
                fill(r,{48+float(i)*24,350,20,28},i<full ? orange : i>full ? empty :
                    SDL_Color{mix(empty.r,orange.r),mix(empty.g,orange.g),mix(empty.b,orange.b),255});
            char percent[16];std::snprintf(percent,sizeof percent,"%d%%",int(shown*100+0.5f));
            text(r,48,388,number,orange,percent);
            const auto rows=wrap(small,note,W-48-132);
            for(size_t i=0;i<rows.size() && i<2;++i) text(r,132,394+26*float(i),small,dim,rows[i]);
            notice(r,steel,sand);
        }
        float x=W-48;
        for(size_t i=buttons.size();i-->0;) {
            Button& b=*buttons[i];
            const float w=SDL_ceilf(width(medium,b.label))+48;
            x-=w;b.r={x,464,w,44};x-=14;
            const bool on=paged && i==focus;
            fill(r,b.r,on ? red : steel);
            if(!on) fill(r,{b.r.x+2,b.r.y+2,b.r.w-4,b.r.h-4},ground);
            text(r,b.r.x+24,b.r.y+6,medium,on ? white : steel,b.label);
        }
        if(shot) {   // the first frame of each state, and progress now and then
            const std::string now=paged ? page.title : step;
            if(now!=shot_of) {shot_of=now;shot_at=SDL_GetTicks()+400;}
            if(shot_at && SDL_GetTicks()>shot_at) {
                shot_at=0;
                if(SDL_Surface* s=SDL_RenderReadPixels(r,nullptr)) {
                    SDL_SaveBMP(s,(std::string(shot)+"-"+std::to_string(shots++)+".bmp").c_str());SDL_DestroySurface(s);
                }
            }
        }
        SDL_RenderPresent(r);
        SDL_Delay(paged ? 15 : 30);   // the processor is busy with the setup
    }
    for(auto& p:pads) SDL_CloseGamepad(p.pad);
    SDL_Quit();
    std::fflush(stdout);
    std::_Exit(0);   // the reader thread may still wait on stdin
}
#else
extern "C" int ttk_setup_ui_main(int,char**) {return 1;}
#endif
