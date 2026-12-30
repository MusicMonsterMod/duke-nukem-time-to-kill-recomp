// D19AQ: CREDITS, a page of our own opened from the title menu (Modernized):
// the names of credits_text.h over the title's live view, darkened while the
// page is up (screen_dim). Left and right turn the pages, as Duke Nukem 3D's
// credits. The page's number is `top`, so the menu layer and the pointer's layout follow it
// as they follow a list's scroll. All words are host text in the 4:3 menu
// area, one layout for every window shape.
namespace {
void open_credits() {page=Page::Credits;cursor=0;top=0;screen=-1;screen_dim(true);}
void credits_back() {
    screen_dim(false);thumb_hide();
    open_list(Page::Main,Act::Credits);title_enter=true;   // as LOAD GAME's way back
    sound(0);
}
void credits_turn(int dir) {top=(top+dir+credits::page_count)%credits::page_count;sound(1);}
// A line of a TTK set in the canvas, its capitals' top at y; x is its left end,
// or its middle when centered. Narrowed when longer than room.
void credits_line(int set,const std::string& text,int x,int y,float sx,float sy,int room,bool centered) {
    OverlayText t{text,x,y,set,sx,sy};t.smooth=true;
    const int w=overlay_line_w(t);
    if(w*t.sx>room) t.sx=float(room)/float(std::max(1,w));
    if(!centered) t.x+=int(w*t.sx+0.5f)/2;
    overlay_next.lines.push_back(t);
}
void draw_credits(Guest& g,const Geometry& geo) {
    using namespace credits;
    const credits::Page& p=pages[std::clamp(top,0,page_count-1)];
    constexpr float sx=4.f/3.f,sy=2.f;   // the small letters: a font pixel to the canvas
    constexpr int role=TTK_FONT_PANEL_SLOT,name=steel_set,sand=TTK_FONT_STATS_VALUE;
    const int py=prompt_y(geo);
    if(ttk_font_line_height(TTK_FONT_LEVEL_TITLE)>0) {
        credits_line(TTK_FONT_LEVEL_TITLE,p.title,canvas_w/2,p.under ? 30 : 42,1.875f,3.f,canvas_w-60,true);
        if(p.under) credits_line(TTK_FONT_PANEL_TITLE,p.under,canvas_w/2,94,1.5f,2.25f,canvas_w-60,true);
        // D76: the last page also names streamer mode's song, when there is one.
        std::string left=p.left;int step=license_step;
        if(&p==&pages[page_count-1]) if(const auto song=media::streamer_credit(); !song.empty()) {
            left+="\n*STREAMER MODE SONG\n";step-=4;   // three lines more on a full page
            for(const std::string& line:song) left+="*"+line+"\n";
        }
        for(int c=0;c<2;++c) {
            const char* s=c ? p.right : left.c_str();
            const bool columns=p.right!=nullptr;
            int y=p.under ? top_under : top_plain;
            bool after_role=true;
            while(s && *s) {
                const char* e=std::strchr(s,'\n');
                std::string line(s,e ? e : s+std::strlen(s));
                s=e ? e+1 : s+std::strlen(s);
                const char mark=line.empty() ? 0 : line[0];
                if(mark=='*' || mark=='-') line.erase(0,1);
                const int set=mark=='*' ? role : mark=='-' ? sand : name;
                if(!columns) {
                    if(!line.empty()) credits_line(set,line,canvas_w/2,y,sx,sy,canvas_w-60,true);
                    y+=line.empty() ? step/2 : step;
                    continue;
                }
                if(mark=='*' && !after_role) y+=group_gap;
                after_role=mark=='*';
                credits_line(set,line,c ? right_x : left_x,y,sx,sy,c ? right_end-right_x : right_x-left_x-16,false);
                y+=mark=='*' ? role_step : name_step;
            }
        }
        const std::string number=std::to_string(top+1)+" OF "+std::to_string(page_count);
        credits_line(sand,number,canvas_w/2,bottom-10,sx,sy,canvas_w,true);
    } else {   // no TTK fonts: where the names are
        g.say("CREDITS",0,heading_y(geo),font_menu|centre);
        g.say("SEE CREDITS.TXT BESIDE THE GAME",0,0,font_small|centre);
    }
    overlay_commit();
    const int side=geo.w*3/8;
    g.prompt(icon_change,"PAGE",-side,py);
    g.prompt(icon_triangle,"BACK",side,py);
}
}  // namespace
