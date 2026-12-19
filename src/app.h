#pragma once
#include "view.h"
#include "host.h"
#include <future>
#include <chrono>

struct Pad {
    int flags=0;
    short axis[6]{};
    void send() {
        auto inv=[](int n){return std::clamp(-n,-32767,32767);};
        auto trig=[](int n){return std::clamp(n/128,0,255);};
        LiSendMultiControllerEvent(0,1,flags,trig(axis[4]),trig(axis[5]),axis[0],inv(axis[1]),axis[2],inv(axis[3]));
    }
    void button(int index,bool down) {
        static constexpr int bits[]={A_FLAG,B_FLAG,X_FLAG,Y_FLAG,BACK_FLAG,SPECIAL_FLAG,
            PLAY_FLAG,LS_CLK_FLAG,RS_CLK_FLAG,LB_FLAG,RB_FLAG,UP_FLAG,DOWN_FLAG,LEFT_FLAG,RIGHT_FLAG};
        if(index<0||index>=int(std::size(bits)))return;
        if(down) flags|=bits[index];else flags&=~bits[index];
        send();
    }
};

struct App {
    enum Page {Address,Connecting,Loading,Pairing,Library,ConfirmQuit,Quitting,Starting,Playing,Failed};
    enum Action {Dot=10,Erase,Clear,Connect,Back,Previous,Next,Quality,End,Left,Right,Esc,ScrollUp,ScrollDown,Touchpad,AskQuit,QuitGame,Choose=100};
    View &v;
    const std::array<Profile,4> profiles;
    Host host;
    Page page=Address;
    Pad pad;
    int focus=0,profile=0,result=-1,fps=0,shown=0;
    bool dirty=true,confirm=false,live=false;
    Uint32 clock=0,downAt=0;
    int mx=0,my=0,travel=0;
    SDL_FingerID finger=-1;
    std::future<bool> task;
    string notice;
    explicit App(View &view):v(view),profiles(streamProfiles(view.w,view.out->h/2)) {
        std::ifstream in("data/last-host");
        string value; in>>value;
        in_addr ip{};
        if(inet_pton(AF_INET,value.c_str(),&ip)==1) host.address=value;
    }
    void render() {
        if(page!=Playing) v.header();
        v.lower();
        if(page==Address) {
            v.text(v.small,320,353,"SUNSHINE  /  HOST IP",sky);
            v.text(v.body,320,397,host.address.empty()?"0.0.0.0":host.address,host.address.empty()?muted:ink);
            v.text(v.small,320,446,notice.empty()?"H.264    /    30 FPS":notice,notice.empty()?muted:rose);
            for(int i=0;i<12;i++) {
                int k=i<9?i+1:i==9?Dot:i==10?0:Erase;
                v.button(23+151*(i%3),504+108*(i/3),140,96,k==Dot?".":k==Erase?"Delete":std::to_string(k),k,k>9?blue:navy);
            }
            v.button(476,504,141,96,"Exit",Back);
            v.button(476,612,141,96,"Clear",Clear,blue);
            v.button(476,720,141,204,"Connect",Connect,sky);
        } else if(page==Library) {
            int n=host.games.size();
            v.text(v.label,320,367,host.address,sky);
            v.text(v.small,320,414,"PAIRED   /   "+std::to_string(n)+(n==1?" APP":" APPS"),mint);
            v.button(24,500,166,60,"Hosts",Back);
            v.text(v.label,320,530,"Select app");
            const Profile &p=profiles[profile];
            v.button(450,500,166,60,p.matchDisplay?std::to_string(p.w)+" x "+std::to_string(p.h)
                :std::to_string(p.h)+"p  /  30",Quality,blue);
            int first=focus/4*4;
            for(int i=first;i<std::min(first+4,n);i++)
                v.button(24,577+72*(i-first),592,62,host.games[i].name,Choose+i,i==focus?sky:navy);
            if(first) v.button(24,875,158,60,"Previous",Previous);
            if(host.server.currentGame) v.button(146,803,348,66,"Quit app on PC",AskQuit,blue);
            else v.text(v.small,320,905,std::to_string(1+first/4)+" / "+std::to_string((n+3)/4),muted);
            if(first+4<n) v.button(458,875,158,60,"Next",Next);
        } else if(page==ConfirmQuit || page==Quitting) {
            v.text(v.label,320,371,host.address,sky);
            v.text(v.body,320,622,"Quit the running app on the PC?");
            v.text(v.label,320,680,"Unsaved progress may be lost.",rose);
            if(page==ConfirmQuit) {
                v.button(24,760,290,88,"Cancel",Back);
                v.button(326,760,290,88,"Quit app on PC",QuitGame,rose);
            } else v.text(v.label,320,802,"Closing...",muted);
        } else if(page==Playing) {
            if(confirm) {
                v.text(v.body,320,635,"Disconnect the stream?");
                v.text(v.label,320,685,"The app stays open on the PC.",muted);
                v.button(24,760,288,90,"Cancel",Back);
                v.button(328,760,288,90,"Disconnect",End,rose);
            } else {
                v.text(v.small,155,523,"LIVE    /    "+std::to_string(fps)+" FPS    /    "+std::to_string(profiles[profile].h)+"p",mint);
                v.text(v.small,353,523,media::sound?"STEREO":"MUTED",muted);
                v.button(462,494,154,58,"Disconnect",Back,blue);
                v.button(24,568,464,254,"",Touchpad);
                v.text(v.label,256,682,"Trackpad",sky);
                v.text(v.small,256,717,"Tap to click",muted);
                v.button(500,568,116,121,"Pg Up",ScrollUp);
                v.button(500,701,116,121,"Pg Dn",ScrollDown);
                v.button(24,835,226,90,"Left click",Left,blue);
                v.button(262,835,226,90,"Right click",Right,blue);
                v.button(500,835,116,90,"Esc",Esc);
            }
        } else {
            v.text(v.label,320,365,host.address,sky);
            v.text(v.label,320,410,page==Failed?notice:page==Pairing?"Pair with Sunshine":page==Loading?"Loading apps...":page==Connecting?"Connecting...":"Starting stream...",page==Failed?rose:muted);
            if(page==Pairing) {
                v.text(v.small,320,584,"ENTER THIS PIN IN SUNSHINE",sky);
                v.text(v.code,320,670,host.pin);
                v.text(v.label,320,764,"Open the PIN tab on your PC.",muted);
            } else if(page==Starting && media::stage) v.text(v.label,320,677,LiGetStageName(media::stage),sky);
            v.button(132,836,376,88,page==Failed?"Back to hosts":"Cancel",Back,blue);
        }
        dirty=false;
    }
    void click(int button) {
        LiSendMouseButtonEvent(BUTTON_ACTION_PRESS,button);
        LiSendMouseButtonEvent(BUTTON_ACTION_RELEASE,button);
    }
    void action(int key) {
        if(key<0)return;
        dirty=true;
        if(page==Playing) {
            if(key==Back) {
                confirm=!confirm;
                finger=-1;
                if(confirm && live) {pad=Pad{};pad.send();}
            }
            else if(key==End && confirm) result=42;
            else if(key==Left || key==Right) click(key==Left?BUTTON_LEFT:BUTTON_RIGHT);
            else if(key==ScrollUp || key==ScrollDown) LiSendScrollEvent(key==ScrollUp?3:-3);
            else if(key==Esc) {LiSendKeyboardEvent(27,KEY_ACTION_DOWN,0);LiSendKeyboardEvent(27,KEY_ACTION_UP,0);}
            return;
        }
        if(page==Quitting)return;
        if(page==ConfirmQuit) {
            if(key==Back) page=Library;
            if(key==QuitGame) {
                page=Quitting;
                task=std::async(std::launch::async,[this]{
                    return gs_quit_app(&host.server)==GS_OK || host.fail("Sunshine could not close the app");
                });
            }
            return;
        }
        if(key==Back) {result=page==Address?0:42;return;}
        if(page==Address) {
            auto &ip=host.address;
            notice.clear();
            if(key<=Dot && ip.size()<15) ip+=key==Dot?'.':char('0'+key);
            if(key==Erase && !ip.empty()) ip.pop_back();
            if(key==Clear) ip.clear();
            if(key==Connect) {
                in_addr addr{};
                if(inet_pton(AF_INET,ip.c_str(),&addr)!=1) {notice="Enter a valid IPv4 address";return;}
                page=Connecting;
                task=std::async(std::launch::async,[this]{return host.connect();});
            }
        } else if(page==Library) {
            if(key==AskQuit && host.server.currentGame) page=ConfirmQuit;
            if(key==Quality) profile=(profile+1)%profiles.size();
            if(key==Previous && focus>=4) focus=focus/4*4-4;
            if(key==Next && focus/4*4+4<int(host.games.size())) focus=focus/4*4+4;
            if(key>=Choose && key-Choose<int(host.games.size())) {
                focus=key-Choose;
                page=Starting;
                media::configure(v.w,v.out->h/2);
                task=std::async(std::launch::async,[this]{return host.launch(focus,profiles[profile]);});
            }
        }
    }
    void update() {
        if(task.valid() && task.wait_for(std::chrono::milliseconds(0))==std::future_status::ready) {
            dirty=true;
            if(!task.get()){notice=host.error; page=Failed;return;}
            if(page==Quitting) {result=42;return;}
            if(page==Connecting) {
                page=host.server.paired?Loading:Pairing;
                task=std::async(std::launch::async,[this]{return host.list();});
            } else if(page==Pairing || page==Loading) page=Library;
            else if(page==Starting) {
                live=true;page=Playing;clock=SDL_GetTicks();
                v.box(0,0,640,480,0);pad.send();
            }
        }
        if(live && media::ended) {
            media::stop();live=false;page=Failed;notice="Stream ended";dirty=true;
        }
        Uint32 now=SDL_GetTicks();
        if(live && now-clock>=1000) {
            fps=shown*1000/(now-clock);clock=now;shown=0;dirty=true;
        }
    }
    void touch(int type,int x,int y,SDL_FingerID id) {
        if(type==SDL_FINGERDOWN) {
            int key=v.hit(x,y);
            if(page==Playing && key==Touchpad) {finger=id;mx=x;my=y;travel=0;downAt=SDL_GetTicks();}
            else action(key);
        } else if(page==Playing && id==finger && !confirm) {
            if(type==SDL_FINGERMOTION) {
                travel+=abs(x-mx)+abs(y-my);
                LiSendMouseMoveEvent((x-mx)*2,(y-my)*2);
                mx=x;my=y;
            } else {
                if(travel<8 && SDL_GetTicks()-downAt<300) click(BUTTON_LEFT);
                finger=-1;
            }
        }
    }
    void controller(const SDL_Event& e) {
        if(e.type==SDL_CONTROLLERAXISMOTION) {
            if(live && !confirm && e.caxis.axis<6) { pad.axis[e.caxis.axis]=e.caxis.value;pad.send(); }
            return;
        }
        int b=e.cbutton.button;
        bool down=e.type==SDL_CONTROLLERBUTTONDOWN;
        if(live && !confirm) {pad.button(b,down);return;}
        if(!down)return;
        if(b==SDL_CONTROLLER_BUTTON_A) action(Back);
        if(b==SDL_CONTROLLER_BUTTON_B || b==SDL_CONTROLLER_BUTTON_START) {
            if(page==Address) action(Connect);
            else if(page==Library) action(Choose+focus);
            else if(confirm) action(End);
        }
        if(page==Library) {
            if(b==SDL_CONTROLLER_BUTTON_DPAD_UP && focus>0) --focus;
            if(b==SDL_CONTROLLER_BUTTON_DPAD_DOWN && focus+1<int(host.games.size())) ++focus;
            if(b==SDL_CONTROLLER_BUTTON_Y) action(Quality);
            dirty=true;
        }
    }
    void close() {
        interrupt=true;
        if(task.valid()) {
            if(page==Starting && media::stage) LiInterruptConnection();
            bool ok=task.get();
            if(page==Starting && ok) live=true;
        }
        if(live) media::stop();
    }
};
