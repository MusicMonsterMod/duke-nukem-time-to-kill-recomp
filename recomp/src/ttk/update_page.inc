// D24V: the pages of the update check (Modernized, update_check.h).
//   UPDATES       once, before the first main menu: keep the check on, or not (D24V6)
//   NEW VERSION   opens once by itself on the main menu, or from its UPDATE GAME
//   UPDATES       in the title's OPTIONS: the switch, CHECK NOW, WHAT'S NEW
//   WHAT'S NEW    this version's own lines (update_news.h)
//   UPDATING      the download and what became of it (step 2, update_install.h)
// One Page; `top` tells which of them it is, so the menu layer and the pointer follow it as
// they follow a list's scroll. The news are host text in the 4:3 menu area,
// as CREDITS; rows, hints and prompts are the game's letters.
namespace {
enum UpdateView {update_offer,update_settings,update_whats_new,update_loading,update_question};
bool update_from_options=false;     // NEW VERSION came from CHECK NOW
bool update_wait=false;             // CHECK NOW: its answer opens NEW VERSION
int update_opened=0;                // UPDATE: 1 the browser has the page, -1 it could not be opened
uint64_t update_quiet_since=0;
void update_open(int view,int row) {page=Page::Update;top=view;cursor=row;screen=-1;thumb_hide();}
bool update_shown() {return update::available();}
int option_rows() {return (int)std::size(options_items)-(psx_mod_read_half(game_mode)==0 && update_shown() ? 0 : 1);}
bool update_row() {update::News n;return update::newer(n);}
bool update_dims() {return page==Page::Update && top!=update_settings;}
int update_rows() {return page!=Page::Update || top==update_whats_new ? 0 : top==update_question ? 2 : top==update_loading && update::installing()!=update::Install::Failed ? 1 : 3;}
void update_from_main() {update_from_options=false;update_opened=0;update_open(update_offer,0);}
void update_to_main() {open_list(Page::Main,update_row() ? Act::Update : Act::OnePlayer);title_enter=true;}
void update_ask_first() {if(page==Page::Main && update::question()) update_open(update_question,0);}
void update_answer(bool on) {update::answer(on);update_to_main();}
void update_to_options() {page=Page::Options;screen=-1;top=0;cursor=option_rows()-1;thumb_hide();}
void update_move(int dir) {if(const int n=update_rows()) {cursor=(cursor+dir+n)%n;update_opened=0;sound(1);}}
void update_change() {if(top==update_settings && cursor==0) {update::set_looking(!update::looking_on());sound(1);}}
void update_quit() {
    // The launcher installs it when the game has closed, then starts the new version.
    quitting=true;
    SDL_Event quit{};quit.type=SDL_QUIT;SDL_PushEvent(&quit);
}
void update_back() {
    sound(0);
    if(top==update_question) {update_answer(true);return;}   // Escape leaves it as it is: on
    if(top==update_loading) {   // CANCEL, or away from the reason it failed
        if(update::installing()==update::Install::Failed) {update::install_forget();update_open(update_offer,1);}
        else update::install_cancel();
        return;
    }
    if(top==update_whats_new) {update_open(update_settings,2);return;}
    if(top==update_settings) {update_wait=false;update_to_options();return;}
    if(!update_opened) update::later();   // Escape is LATER
    if(update_from_options) update_open(update_settings,1); else update_to_main();
}
void update_confirm() {
    if(top==update_question) {sound(0);update_answer(cursor==0);return;}
    if(top==update_settings) {
        if(cursor==0) update_change();
        else if(cursor==1) {if(update::look()!=update::Look::Looking) update::look_now();update_wait=true;sound(0);}
        else {update_open(update_whats_new,0);sound(0);}
        return;
    }
    if(top==update_loading) {
        if(update::installing()!=update::Install::Failed || cursor==2) {update_back();return;}
        if(cursor==0) {update::News n;if(update::newest_seen(n)) update::install(n);sound(0);return;}
        update::install_forget();update_opened=update::open_page() ? 1 : -1;update_open(update_offer,0);sound(0);return;
    }
    if(top!=update_offer) return;
    update::News n;
    if(cursor==0 && update::newest_seen(n) && update::can_install(n)) {update::install(n);update_open(update_loading,0);sound(0);return;}
    if(cursor==0) {update_opened=update::open_page() ? 1 : -1;sound(0);return;}
    if(cursor==2) update::skip();
    update_back();
}
// Each menu tick, on any page of the title.
void update_tick() {
    static uint64_t first=0;
    if(!first) first=SDL_GetTicks();
    else if(SDL_GetTicks()-first>=1000) update::prove();
    if(page==Page::Update && top==update_loading) {
        const update::Install s=update::installing();
        if(s==update::Install::Ready && !quitting && update::handed_over()) update_quit();
        if(s==update::Install::Canceled) {update::install_forget();update_open(update_offer,0);}
        cursor=std::min(cursor,std::max(0,update_rows()-1));
        return;
    }
    if(page==Page::Update && top==update_settings) {
        update::News n;
        if(update_wait && update::look()!=update::Look::Looking) {
            update_wait=false;
            if(update::look()==update::Look::Newer && update::newest_seen(n)) {update_from_options=true;update_opened=0;update::asked();update_open(update_offer,0);sound(0);}
        }
        return;
    }
    if(page!=Page::Main && page!=Page::Press) return;
    update::title();
    if(page==Page::Main && title_cmds.empty()) {update_ask_first();if(page!=Page::Main) return;}
    const uint64_t t=SDL_GetTicks();
    if(page!=Page::Main || title_activity || !title_cmds.empty()) {update_quiet_since=t;return;}
    // Never under a key on its way: the menu has been still for a moment.
    if(pending_state<0 && t-update_quiet_since>=700 && update::ask_due()) {update::asked();update_from_main();sound(0);}
}
std::string update_letters(std::string s) {for(char& c:s) c=c>='a' && c<='z' ? char(c-32) : c;return s;}
void update_heading(Guest& g,const Geometry& geo,const char* title,const std::string& under) {
    if(ttk_font_line_height(TTK_FONT_LEVEL_TITLE)>0) {
        credits_line(TTK_FONT_LEVEL_TITLE,title,canvas_w/2,36,1.875f,3.f,canvas_w-60,true);
        credits_line(TTK_FONT_STATS_VALUE,under,canvas_w/2,116,1.5f,2.25f,canvas_w-60,true);
    } else {g.say(title,0,heading_y(geo),font_menu|centre);g.say(under.c_str(),0,heading_y(geo)+22,font_small|centre);}
}
// Lines from y, `step` apart in the canvas.
void update_lines(Guest& g,const Geometry& geo,const std::vector<std::string>& lines,int y,int step) {
    for(const std::string& s:lines) {
        if(ttk_font_line_height(steel_set)>0) credits_line(steel_set,update_letters(s),canvas_w/2,y,4.f/3.f,2.f,canvas_w-60,true);
        else g.say(update_letters(s).c_str(),0,geo.y0+y*geo.h/canvas_h,font_small|centre);
        y+=step;
    }
}
void draw_update(Guest& g,const Geometry& geo) {
    const int py=prompt_y(geo);
    if(top==update_settings) {
        g.say("UPDATES",0,heading_y(geo),font_menu|centre);
        const std::string rows[]={std::string("CHECK FOR UPDATES: ")+(update::looking_on() ? "ON" : "OFF"),"CHECK NOW","WHAT'S NEW"};
        for(int i=0;i<3;++i) {
            const int y=-38+19*i;
            g.say(rows[i].c_str(),0,y,font_menu|centre|(i==cursor ? blue : 0));
            hot_label(g,i,rows[i].c_str(),0,y,font_menu,19);
        }
        const update::Look l=update::look();
        const char* hint=cursor==0 ? "LOOKS ONCE A DAY, ON THE TITLE SCREEN" : cursor==2 ? "WHAT THIS VERSION CHANGED" :
            l==update::Look::Looking ? "LOOKING..." : l==update::Look::Newest ? "YOU HAVE THE NEWEST VERSION" :
            l==update::Look::NoAnswer ? "NO ANSWER. TRY AGAIN LATER" : l==update::Look::Newer ? "THERE IS A NEW VERSION" : "LOOKS RIGHT NOW";
        g.say(hint,0,34,font_small|centre);
        if(cursor==0) g.say("OFF: THE GAME NEVER GOES ONLINE FOR THIS",0,48,font_small|centre);
        overlay_commit();
        g.prompt(icon_select,"SELECT",-geo.w/4,py);
        g.prompt(icon_cross,cursor==0 ? "CHANGE" : "CONFIRM",0,py);
        g.prompt(icon_triangle,"BACK",geo.w/4,py);
        return;
    }
    if(top==update_whats_new) {
        update_heading(g,geo,"WHAT'S NEW",update_letters(update::news_version));
        update_lines(g,geo,std::vector<std::string>(std::begin(update::news_lines),std::end(update::news_lines)),200,44);
        overlay_commit();
        g.prompt(icon_triangle,"BACK",0,py);
        return;
    }
    if(top==update_question) {
        if(ttk_font_line_height(TTK_FONT_LEVEL_TITLE)>0) credits_line(TTK_FONT_LEVEL_TITLE,"UPDATES",canvas_w/2,72,1.875f,3.f,canvas_w-60,true);
        else g.say("UPDATES",0,heading_y(geo),font_menu|centre);
        update_lines(g,geo,{"ONCE A DAY, THE GAME CAN LOOK FOR A NEW VERSION.","NOTHING IS DOWNLOADED UNLESS YOU SAY SO."},208,44);
        static const char* const rows[]={"KEEP IT ON","TURN IT OFF"};
        for(int i=0;i<2;++i) {g.say(rows[i],0,2+19*i,font_menu|centre|(i==cursor ? blue : 0));hot_label(g,i,rows[i],0,2+19*i,font_menu,19);}
        const char* later="YOU CAN CHANGE THIS LATER IN OPTIONS > UPDATES";
        if(ttk_font_line_height(TTK_FONT_STATS_VALUE)>0) credits_line(TTK_FONT_STATS_VALUE,later,canvas_w/2,500,4.f/3.f,2.f,canvas_w-60,true);
        else g.say(later,0,58,font_small|centre);
        overlay_commit();
        g.prompt(icon_select,"SELECT",-geo.w/4,py);
        g.prompt(icon_cross,"CONFIRM",geo.w/4,py);
        return;
    }
    update::News n;update::newest_seen(n);
    if(top==update_loading) {
        const update::Install s=update::installing();
        const bool failed=s==update::Install::Failed;
        update_heading(g,geo,failed ? "NOT UPDATED" : "UPDATING",update_letters(n.version));
        if(failed) {
            update_lines(g,geo,{update::install_problem(),"NOTHING WAS CHANGED"},230,44);
            static const char* const rows[]={"TRY AGAIN","OPEN DOWNLOAD PAGE","LATER"};
            for(int i=0;i<3;++i) {g.say(rows[i],0,9+19*i,font_menu|centre|(i==cursor ? blue : 0));hot_label(g,i,rows[i],0,9+19*i,font_menu,19);}
        } else {
            uint64_t have=0,all=0;update::install_progress(have,all);
            const std::string mb=std::to_string(have/1000000)+" OF "+std::to_string(all/1000000)+" MB";
            update_lines(g,geo,{s==update::Install::Loading ? "DOWNLOADING "+mb : s==update::Install::Ready ? std::string("THE GAME CLOSES AND STARTS AGAIN") : std::string("CHECKING THE FILE"),
                "YOUR SAVES AND SETTINGS STAY AS THEY ARE"},230,44);
            const int half=geo.w/4;
            g.slider(-half,half,-6,0,1000,all ? int(s==update::Install::Loading ? have*1000/all : 1000) : 0,false);
            g.say("CANCEL",0,28,font_menu|centre|blue);hot_label(g,0,"CANCEL",0,28,font_menu,19);
        }
        overlay_commit();
        if(failed) g.prompt(icon_select,"SELECT",-geo.w/4,py);
        g.prompt(icon_cross,"CONFIRM",0,py);
        g.prompt(icon_triangle,failed ? "LATER" : "CANCEL",geo.w/4,py);
        g.art_flush();   // the bar's art
        return;
    }
    static const char* const months[]={"JANUARY","FEBRUARY","MARCH","APRIL","MAY","JUNE","JULY","AUGUST","SEPTEMBER","OCTOBER","NOVEMBER","DECEMBER"};
    std::string under=update_letters(n.version);
    if(n.date.size()==10) under+=std::string(" - ")+months[(std::atoi(n.date.c_str()+5)-1)%12]+" "+std::to_string(std::atoi(n.date.c_str()+8))+", "+n.date.substr(0,4);
    update_heading(g,geo,"NEW VERSION",under);
    update_lines(g,geo,n.lines,168,n.lines.size()>6 ? 27 : 34);
    static const char* const rows[]={"UPDATE","LATER","SKIP THIS VERSION"};
    for(int i=0;i<3;++i) {
        const int y=9+19*i;
        g.say(rows[i],0,y,font_menu|centre|(i==cursor ? blue : 0));
        hot_label(g,i,rows[i],0,y,font_menu,19);
    }
    // The address too: a system can say yes and still show no browser.
    const std::string address=n.page.size()>8 ? update_letters(n.page.substr(8)) : std::string();
    std::string hint=update_opened>0 ? "OPENED IN YOUR BROWSER: "+address : update_opened<0 ? "NO BROWSER OPENED. THE PAGE IS "+address :
        cursor==0 && update::can_install(n) ? std::string(update::long_setup(n) ? "THIS ONE SETS THE GAME UP AGAIN, A FEW MINUTES. SAVES STAY" : "DOWNLOADS IT AND STARTS THE GAME AGAIN. YOUR SAVES STAY") :
        cursor==0 ? "OPENS THE DOWNLOAD PAGE. YOUR SAVES AND SETTINGS STAY" : cursor==1 ? "ASKS AGAIN TOMORROW. UPDATE GAME STAYS IN THE MENU" : "THIS VERSION IS NOT OFFERED AGAIN, THE NEXT ONE IS";
    if(ttk_font_line_height(TTK_FONT_STATS_VALUE)>0) credits_line(TTK_FONT_STATS_VALUE,hint,canvas_w/2,570,4.f/3.f,2.f,canvas_w-60,true);
    else g.say(hint.c_str(),0,69,font_small|centre);
    overlay_commit();
    g.prompt(icon_select,"SELECT",-geo.w/4,py);
    g.prompt(icon_cross,"CONFIRM",0,py);
    g.prompt(icon_triangle,"LATER",geo.w/4,py);
}
}  // namespace
