// D24V: one small file from one address: the platform layer of the update
// check. Windows: its own WinHTTP, linked openly: every Windows has it, and
// what the program uses can be read in its import table. Elsewhere: the system's
// libcurl, opened while the game runs (SDL_LoadObject), so nothing has to be
// installed. Both bring the system's own certificates; without them the
// answer is NoLibrary and the check stays quiet.
#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
namespace ttk::update {
enum class Fetch {Good,NoLibrary,NoAnswer,Refused,TooBig,Stopped,NotKept};   // NotKept: the sink said no
using Sink=std::function<bool(const char* data,size_t size)>;
// Blocks: call it from a thread of its own. The whole fetch ends within
// `seconds`, or soon after `stop`. Only https, also after a redirect; a plain
// http address is asked only when `plain` allows it (the test server).
// `authority`: a certificate file to trust instead of the system's (tests, libcurl only).
Fetch fetch(const std::string& address,size_t limit,int seconds,const std::atomic<bool>& stop,bool plain,std::string& out,std::string& why,const char* authority=nullptr);
// The same for a file of any size, piece by piece into `sink`. `seconds`: the whole
// time, 0 for none; it also ends when nothing comes for `quiet` seconds.
Fetch transfer(const std::string& address,uint64_t limit,int seconds,int quiet,const std::atomic<bool>& stop,bool plain,const Sink& sink,std::string& why,const char* authority=nullptr);
}
