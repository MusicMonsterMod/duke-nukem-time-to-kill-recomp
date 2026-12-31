// D24V: versions, the signed update file and the player's choices (update_rules.h).
// With arguments, as test_update_check.py runs it: KEY FILE prints the verdict.
#include "update_rules.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace ttk::update;
static Version v(const char* s) {Version x;assert(parse_version(s,x));return x;}
static bool bad(const char* s) {Version x;return !parse_version(s,x);}
int main(int n,char** a) {
    if(n==3) {
        std::ifstream f(a[2],std::ios::binary);
        const std::string file((std::istreambuf_iterator<char>(f)),std::istreambuf_iterator<char>());
        const char* keys[]={"",a[1]};News news;
        const Verdict r=read_file(file,keys,2,news);
        std::printf("%s|%s|%s|%s|%zu\n",verdict_text(r),news.version.c_str(),news.date.c_str(),news.page.c_str(),news.lines.size());
        return 0;
    }
    const char* order[]={"0.1.0-alpha.1","0.1.0-alpha.2","0.1.0-alpha.10","0.1.0-beta.1","0.1.0-beta.2","0.1.0","0.1.1-alpha.1","0.1.1","0.2.0-beta.3","0.10.0","1.0.0"};
    for(size_t i=0;i<std::size(order);++i) for(size_t j=0;j<std::size(order);++j)
        assert(compare(v(order[i]),v(order[j]))==(i<j ? -1 : i>j ? 1 : 0));
    for(const char* s:{"","1","1.0","1.0.0.0","v1.0.0","1.0.0-","1.0.0-alpha","1.0.0-alpha.","1.0.0-gamma.1","1.0.0-alpha.1x","1.0.0 ","01.0.0","1.0.0-beta.01","1.0.1234567","-1.0.0","1..0"}) assert(bad(s));
    assert(offers(v("0.1.0-alpha.5"),v("0.1.0-beta.1")) && offers(v("0.1.0-beta.1"),v("0.1.0")) && offers(v("0.1.0"),v("0.1.1")));
    assert(!offers(v("0.1.0"),v("0.2.0-beta.1")));   // finished players stay with finished versions
    assert(!offers(v("0.1.0"),v("0.1.0")) && !offers(v("0.1.0-beta.1"),v("0.1.0-alpha.9")));
    assert(page_ok("https://example.org/a?b=1#c"));
    for(const char* s:{"","http://example.org/","https://","https:///x","https://a b.org/x","https://me@evil.org/x","file:///etc/passwd","https://x.org/\"x","https://x.org/`x`","https://-x.org/","https://x.org/$(x)"}) assert(!page_ok(s));
    assert(date_ok("2027-01-09") && !date_ok("2027-13-09") && !date_ok("2027-1-9") && !date_ok("9 January "));
    assert(day_over(0,100) && !day_over(1000000,1000000+86399) && day_over(1000000,1000000+86400) && day_over(2000000,1000000));
    Memory m;m.look=false;m.answered=true;m.looked=1798650000;m.later=5;m.skip="0.1.0-beta.1";
    const Memory b=read_memory(write_memory(m));
    assert(!b.look && b.answered && b.looked==m.looked && b.later==5 && b.skip==m.skip);
    assert(skipped(b,"0.1.0-beta.1") && skipped(b,"0.1.0-alpha.7") && !skipped(b,"0.1.0-beta.2") && !skipped(Memory{},"0.1.0"));
    const Memory junk=read_memory(std::string("look\nlooked -5\nlater 99999999999999999999\nskip me\n\0\xff",50));
    assert(junk.look && !junk.answered && junk.looked==0 && junk.later==0 && junk.skip.empty());
    std::printf("update rules pass\n");
}
