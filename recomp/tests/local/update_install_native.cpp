// D24V step 2: the download and its checks without the game (test_update_check.py).
// ADDRESS SIZE UNPACKED SHA256 [CANCEL_MS]; the folders come from the environment.
#include "update_install.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>
using namespace ttk::update;
int main(int n,char** a) {
    if(n<5) return 2;
    News news;news.version="0.1.0-beta.2";
    Download d;
    if(!parse_download(std::string("appimage ")+a[2]+" "+a[3]+" "+a[4]+" code "+a[1],d)) {std::puts("no line");return 0;}
    news.files.push_back(d);
    if(!can_install(news)) {std::puts("page only");return 0;}
    install(news);
    const auto t=std::chrono::steady_clock::now();
    static const char* const names[]={"idle","loading","checking","ready","canceled","failed"};
    while(installing()<Install::Ready) {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        if(n>5 && std::chrono::steady_clock::now()-t>std::chrono::milliseconds(std::atoi(a[5]))) install_cancel();
    }
    std::printf("%s|%s\n",names[(int)installing()],install_problem().c_str());
}
