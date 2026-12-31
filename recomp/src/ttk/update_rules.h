// D24V: the update file and the rules around it, without the game, the network
// or a clock (tests/local/update_rules_native.cpp).
//
// The file, plain text with \n line ends:
//
//   DNTTK-UPDATE 1
//   version 0.1.0-beta.2
//   date 2027-01-09
//   page https://...            where UPDATE leads
//   new A LINE OF WHAT IS NEW    (up to 8)
//   file KIND SIZE UNPACKED SHA256 CODE ADDRESS   one a download (step 2): KIND is
//                               appimage, tar or windows, the sizes in bytes, CODE
//                               names the game code it needs (another: a new setup)
//   signature <128 hex digits>  Ed25519 over every byte before this line
//   signature <128 hex digits>  (optional) the same with the second key
//
// A line with an unknown first word is signed like the rest and skipped, so a
// later version can add more without losing older games.
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include "monocypher-ed25519.h"
namespace ttk::update {
constexpr size_t file_limit=16384, line_limit=200, news_limit=8, news_letters=56;
constexpr int64_t day_seconds=86400;

// N.N.N, N.N.N-alpha.N or N.N.N-beta.N: alphas before betas before the
// finished version of the same number.
struct Version {
    int part[3]={0,0,0};int stage=0,step=0;   // stage: 0 alpha, 1 beta, 2 finished
    bool finished() const {return stage==2;}
};
inline bool parse_version(const std::string& s,Version& out) {
    size_t i=0;
    auto number=[&](int& v) {
        const size_t from=i;v=0;
        while(i<s.size() && s[i]>='0' && s[i]<='9') {if(i-from>=6) return false;v=v*10+(s[i++]-'0');}
        return i>from && !(s[from]=='0' && i-from>1);
    };
    Version v;
    for(int k=0;k<3;++k) {
        if(k && (i>=s.size() || s[i++]!='.')) return false;
        if(!number(v.part[k])) return false;
    }
    if(i==s.size()) v.stage=2;
    else {
        if(!s.compare(i,7,"-alpha.")) {v.stage=0;i+=7;}
        else if(!s.compare(i,6,"-beta.")) {v.stage=1;i+=6;}
        else return false;
        if(!number(v.step) || i!=s.size()) return false;
    }
    out=v;return true;
}
inline int compare(const Version& a,const Version& b) {
    for(int k=0;k<3;++k) if(a.part[k]!=b.part[k]) return a.part[k]<b.part[k] ? -1 : 1;
    if(a.stage!=b.stage) return a.stage<b.stage ? -1 : 1;
    return a.step==b.step ? 0 : a.step<b.step ? -1 : 1;
}
// Players of a finished version are offered finished ones only.
inline bool offers(const Version& mine,const Version& theirs) {
    return compare(mine,theirs)<0 && (theirs.finished() || !mine.finished());
}

struct Download {std::string kind,sha256,code,address;uint64_t size=0,unpacked=0;};
struct News {
    std::string version,date,page;std::vector<std::string> lines;std::vector<Download> files;
    const Download* file(const std::string& kind) const {for(const Download& d:files) if(d.kind==kind) return &d;return nullptr;}
};
constexpr uint64_t download_limit=uint64_t(1)<<30;
enum class Verdict {Good,TooBig,Malformed,Unsigned,WrongSignature};
inline const char* verdict_text(Verdict v) {
    switch(v) {
    case Verdict::Good: return "good";
    case Verdict::TooBig: return "too big";
    case Verdict::Malformed: return "not an update file, or damaged";
    case Verdict::Unsigned: return "not signed";
    default: return "the signature is not ours";
    }
}
inline bool from_hex(const char* s,size_t n,uint8_t* out) {
    auto digit=[](char c) {return c>='0'&&c<='9' ? c-'0' : c>='a'&&c<='f' ? c-'a'+10 : -1;};
    for(size_t i=0;i<n;++i) {
        const int a=digit(s[2*i]),b=a<0 ? -1 : digit(s[2*i+1]);
        if(b<0) return false;
        out[i]=(uint8_t)(a*16+b);
    }
    return true;
}
inline bool key_ok(const char* key) {uint8_t k[32];return key && std::strlen(key)==64 && from_hex(key,32,k);}
// A web address of ours: https, a host, no user names, nothing that a shell or
// a browser could read as more than an address.
inline bool page_ok(const std::string& s) {
    if(s.compare(0,8,"https://") || s.size()<12 || s.size()>line_limit) return false;
    if(!((s[8]>='a' && s[8]<='z') || (s[8]>='0' && s[8]<='9'))) return false;
    for(char c:s) if(!((c>='a'&&c<='z') || (c>='A'&&c<='Z') || (c>='0'&&c<='9') || std::strchr("-._~/:?#=&%+",c))) return false;
    return true;
}
// A file line, whole and sane, or it counts as not there: then UPDATE opens the page.
inline bool parse_download(const std::string& s,Download& out) {
    std::string part[6];size_t at=0;
    for(int k=0;k<6;++k) {
        const size_t end=k<5 ? s.find(' ',at) : s.size();
        if(end==std::string::npos || end==at) return false;
        part[k]=s.substr(at,end-at);at=end+1;
    }
    auto number=[](const std::string& t,uint64_t& v) {
        v=0;
        if(t.size()>10) return false;
        for(char c:t) {if(c<'0' || c>'9') return false;v=v*10+uint64_t(c-'0');}
        return v>0 && v<=download_limit;
    };
    Download d;uint8_t sha[32];
    d.kind=part[0];d.sha256=part[3];d.code=part[4];d.address=part[5];
    if(d.sha256.size()!=64 || !from_hex(d.sha256.c_str(),32,sha) || !number(part[1],d.size) || !number(part[2],d.unpacked)) return false;
    const bool here=!d.address.compare(0,17,"http://127.0.0.1:");   // only a test build asks it (update_install.cpp)
    if(!page_ok(here ? "https"+d.address.substr(4) : d.address)) return false;
    out=d;return true;
}
inline bool date_ok(const std::string& s) {
    if(s.size()!=10) return false;
    for(size_t i=0;i<10;++i) if(i==4 || i==7 ? s[i]!='-' : s[i]<'0' || s[i]>'9') return false;
    const int m=(s[5]-'0')*10+s[6]-'0',d=(s[8]-'0')*10+s[9]-'0';
    return m>=1 && m<=12 && d>=1 && d<=31;
}
// The signature first: nothing of an unsigned file is read.
inline Verdict read_file(const std::string& file,const char* const* keys,size_t key_count,News& out) {
    if(file.size()>file_limit) return Verdict::TooBig;
    if(file.compare(0,15,"DNTTK-UPDATE 1\n") || file.back()!='\n') return Verdict::Malformed;
    for(char c:file) if(c!='\n' && (c<32 || c>126)) return Verdict::Malformed;
    const size_t mark=file.find("\nsignature ");
    if(mark==std::string::npos) return Verdict::Unsigned;
    const size_t body=mark+1;
    bool good=false;
    for(size_t at=body;at<file.size();) {
        const size_t end=file.find('\n',at);
        uint8_t sig[64];
        if(end-at!=10+128 || file.compare(at,10,"signature ") || !from_hex(file.c_str()+at+10,64,sig)) return Verdict::Malformed;
        for(size_t k=0;k<key_count && !good;++k) {
            uint8_t key[32];
            if(key_ok(keys[k]) && from_hex(keys[k],32,key))
                good=crypto_ed25519_check(sig,key,(const uint8_t*)file.data(),body)==0;
        }
        at=end+1;
    }
    if(!good) return Verdict::WrongSignature;
    News n;Version v;
    for(size_t at=15;at<body;) {
        const size_t end=file.find('\n',at);
        const std::string line=file.substr(at,end-at);
        at=end+1;
        const size_t space=line.find(' ');
        const std::string word=line.substr(0,space),rest=space==std::string::npos ? std::string() : line.substr(space+1);
        std::string* once=word=="version" ? &n.version : word=="date" ? &n.date : word=="page" ? &n.page : nullptr;
        if(once) {if(!once->empty() || rest.empty()) return Verdict::Malformed;*once=rest;}
        else if(word=="file") {Download d;if(n.files.size()<8 && parse_download(rest,d) && !n.file(d.kind)) n.files.push_back(d);}
        else if(word=="new") {
            if(rest.empty() || rest.size()>news_letters || n.lines.size()>=news_limit) return Verdict::Malformed;
            n.lines.push_back(rest);
        }
    }
    if(!parse_version(n.version,v) || !date_ok(n.date) || !page_ok(n.page)) return Verdict::Malformed;
    out=n;return Verdict::Good;
}

// What the player chose and when we last looked (updates.txt: "word value" lines).
struct Memory {
    bool look=true,answered=false;  // CHECK FOR UPDATES; the first start's question was answered
    int64_t looked=0,later=0;       // seconds since 1970
    std::string skip;               // SKIP THIS VERSION
};
inline std::string write_memory(const Memory& m) {
    std::string s=std::string("look ")+(m.look ? "on" : "off")+"\nanswered "+(m.answered ? "yes" : "no")+"\nlooked "+std::to_string(m.looked)+"\nlater "+std::to_string(m.later)+"\n";
    if(!m.skip.empty()) s+="skip "+m.skip+"\n";
    return s;
}
inline Memory read_memory(const std::string& s) {
    Memory m;
    auto seconds=[](const std::string& t) {
        int64_t v=0;
        if(t.empty() || t.size()>12) return int64_t(0);
        for(char c:t) {if(c<'0' || c>'9') return int64_t(0);v=v*10+(c-'0');}
        return v;
    };
    for(size_t at=0;at<s.size();) {
        size_t end=s.find('\n',at);if(end==std::string::npos) end=s.size();
        const std::string line=s.substr(at,end-at);at=end+1;
        const size_t space=line.find(' ');
        if(space==std::string::npos) continue;
        const std::string word=line.substr(0,space),rest=line.substr(space+1);
        Version v;
        if(word=="look") m.look=rest!="off";
        else if(word=="answered") m.answered=rest=="yes";
        else if(word=="looked") m.looked=seconds(rest);
        else if(word=="later") m.later=seconds(rest);
        else if(word=="skip" && parse_version(rest,v)) m.skip=rest;
    }
    return m;
}
// A day since then. A clock set back counts as a day gone, or it could wait for years.
inline bool day_over(int64_t since,int64_t now) {return since<=0 || now<since || now-since>=day_seconds;}
inline bool skipped(const Memory& m,const std::string& version) {
    Version a,b;
    return parse_version(m.skip,a) && parse_version(version,b) && compare(b,a)<=0;
}
}
