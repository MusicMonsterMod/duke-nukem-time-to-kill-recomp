#pragma once
// D19AQ: the credits page's words, the one list of them (credits_page.inc draws
// it; tests/local/test_credits_page.py holds README.md, which the downloads'
// CREDITS.txt is made from, to the same names).
// A column is lines of text: '*' starts a role (gold), other lines are names.
// The 1998 names are read from the game's own CREDIT film on the disc, spelled
// as it spells them; its long thank-yous are left to the film.
namespace ttk::credits {
struct Page {const char* title;const char* under;const char* left;const char* right;};
constexpr Page pages[]={
    {"DUKE NUKEM: TIME TO KILL","RECOMPILED",
     "*MADE BY\n"
     "MUSIC MONSTER\n"
     "*TESTERS\n"
     "TRIIPPIING\n"
     "LORD_AETIUS\n"
     "LAWLESS LES\n"
     "@MAGNUSGAMING82\n"
     "CHEEBSONTOAST\n"
     "*GRABBAG, DUKE'S THEME\n"
     "LEE JACKSON\n"
     "*WALK AND RUN RESEARCH\n"
     "FUKUCHI, FUKUCHI, DUARTE\n",
     "*PSXRECOMP\n"
     "MATTHEW STANLEY\n"
     "RETROPORTINGTOOLKIT\n"
     "*PS1 RECOMPS\n"
     "ALEXBEAV\n"
     "*CONSOLE START PROGRAM\n"
     "OPENBIOS, PCSX-REDUX\n"
     "*DISC IMAGES, WINDOW AND SOUND\n"
     "LIBCHDR, SDL3\n"
     "*SOUND RECORDINGS\n"
     "IDOBERG\n"
     "CREATORSHOME\n"
     "MICHELLEGROBLER\n"},
    {"THE 1998 TEAM",nullptr,
     "*LEAD PROGRAMMER\n"
     "CHRIS CAMMACK\n"
     "*TEAM PROGRAMMERS\n"
     "SEAN PURCELL\n"
     "CHRIS OTTO\n"
     "KATHLEEN WILSON\n"
     "JOHN WOZNACK\n"
     "*BLACK ARTS\n"
     "JOHN M. MEYERS\n"
     "*GAME DESIGNER\n"
     "TED NEWMAN\n",
     "*ART DIRECTOR\n"
     "BRADLEY WECKMAN\n"
     "*TEAM ARTISTS\n"
     "ANDY PACIGA\n"
     "W. RANDY KING\n"
     "JAMIE GUNTER-BOULWARE\n"
     "MICHAEL KAPPERS\n"
     "DANIEL VASALLO\n"
     "*PRODUCER\n"
     "DAN O'LEARY\n"
     "*CINEMATIC ARTISTS\n"
     "CARL JULIAO\n"
     "SCOTT COOK\n"
     "JAK FEARON\n"},
    {"THE 1998 TEAM",nullptr,
     "*ADDITIONAL ART\n"
     "JASON EASTMAN\n"
     "BRAD ACREE\n"
     "ED GAVIN\n"
     "CHRIS STONE\n"
     "MEGAN CARABETTA\n"
     "*ADDITIONAL PROGRAMMING\n"
     "TOM MCCANN\n"
     "*SOUND DESIGN AND\n"
     "*AUDIO PROGRAMMING\n"
     "JOE ABBATI\n"
     "*CINEMATIC SCORING\n"
     "RUSSELL LIEBLICH\n"
     "ATOM ELLIS\n",
     "*ORIGINAL DUKE THEME\n"
     "LEE JACKSON\n"
     "*VOICE TALENT\n"
     "JON ST. JOHN\n"
     "LANI MINELLA\n"
     "PRO-MOTIONS PROD. CO.\n"
     "*ORIGINAL GAME SOUNDTRACK\n"
     "JEFF MAC\n"
     "*PRODUCTION CONSULTANT\n"
     "SCOTT BERFIELD\n"
     "*EXECUTIVE PRODUCER AND\n"
     "*ORIGINAL CONCEPT\n"
     "ERICK S. DYKE\n"},
    {"GT INTERACTIVE, 1998",nullptr,
     "*SENIOR PRODUCER\n"
     "DANTE ANDERSON\n"
     "*MARKETING DIRECTOR\n"
     "TONY KEE\n"
     "*PRODUCT MANAGER\n"
     "MARTIN CURRIE\n"
     "*ASSOCIATE PRODUCER\n"
     "DAVID NOTTINGHAM\n"
     "*ASSISTANT PRODUCER\n"
     "ATOM ELLIS\n"
     "*EXECUTIVE PRODUCER\n"
     "GREG WILLIAMS\n",
     "*MANUAL EDITOR\n"
     "PETER WITCHER\n"
     "*DIRECTOR OF CREATIVE SERVICES\n"
     "LESLIE MILLS\n"
     "*CREATIVE DIRECTOR\n"
     "VIC MERRITT\n"
     "*PRODUCTION COORDINATOR\n"
     "LIZ FIERRO\n"
     "*SENIOR DESIGNER\n"
     "MICHAEL MARRS\n"
     "*GRAPHIC DESIGNER\n"
     "JILL POMPER\n"
     "*DIRECTOR, PRODUCT DEVELOPMENT SERVICES\n"
     "MARY STEER\n"},
    {"GT INTERACTIVE, 1998",nullptr,
     "*CONCEPT ART\n"
     "MIKE WIKAN\n"
     "*OPENING SONG\n"
     "THE THING I HATE\n"
     "BY STABBING WESTWARD\n"
     "*THANKS TO\n"
     "GEORGE BROUSSARD\n"
     "SCOTT MILLER\n"
     "THE 3D REALMS CREW\n"
     "RON CHAIMOWITZ\n",
     "*SENIOR TEST LEAD\n"
     "THOMAS ZUCCOTTI\n"
     "*TEST LEAD\n"
     "TIM HESS\n"
     "*TESTERS\n"
     "SCOTT DONALDSON, KEITH MORAN\n"
     "JOSHUA GALLOWAY, JOHN DEARING\n"
     "AARON HARRIS, PATRICK STRUHS\n"
     "PATRICK MCNEIL, AARON PADILLA\n"
     "JENNIFER PRESS, JAMES DUNN\n"
     "RANDY JONES, MARA'D SMITH\n"
     "JEFF OVIATT, DOUG PRICE\n"},
    // One centered column: '*' gold, '-' sand, a line of nothing a gap.
    {"LICENSES",nullptr,
     "PSXRECOMP: POLYFORM NONCOMMERCIAL 1.0.0\n"
     "RECOMP-UI, OPENBIOS: MIT.  SDL3: ZLIB.  LIBCHDR: BSD-3-CLAUSE\n"
     "ANTON, BARLOW CONDENSED: SIL OPEN FONT LICENSE 1.1\n"
     "MICROFONT BY NIMAID: CC0 1.0\n"
     "\n"
     "*GRABBAG (DUKE NUKEM THEME) - COMPOSED BY LEE JACKSON\n"
     "*COPYRIGHT 1995 LEE JACKSON. ALL RIGHTS RESERVED.\n"
     "\n"
     "-AN UNOFFICIAL FAN PROJECT, NOT AFFILIATED WITH OR ENDORSED BY\n"
     "-GEARBOX, 3D REALMS, N-SPACE, GT INTERACTIVE OR SONY.\n"
     "-THE FULL TEXTS ARE IN THE LICENSES FOLDER.\n",nullptr},
};
constexpr int page_count=(int)(sizeof pages/sizeof pages[0]);
// The layout, in canvas pixels (the 4:3 menu area at 960 x 720): two columns of
// left-aligned lines, a role (of one or two lines), its names under it, a gap.
constexpr int left_x=40,right_x=460,right_end=940,role_step=26,name_step=25,group_gap=14;
constexpr int top_plain=125,top_under=168,bottom=596,license_step=35;
}
