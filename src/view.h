#pragma once
#include <SDL.h>
#include <SDL_ttf.h>
#include <cmath>
#include <string>
#include <vector>
#include <algorithm>

using std::string;
using Color=Uint32;
constexpr Color black=0x02050c,navy=0x101b30,blue=0x193051,ink=0xf1f6ff,
    sky=0x86d6ff,muted=0x96adc7,mint=0x6cecca,rose=0xff8d98;
struct View {
    SDL_Surface *out,*night;
    TTF_Font *small,*label,*body,*title,*code;
    int w;
    int px(int n) const {return (w*n+320)/640;}
    View(SDL_Surface *s,const char *font):out(s),w(s->w) {
        small=TTF_OpenFont(font,px(15)); label=TTF_OpenFont(font,px(19));
        body=TTF_OpenFont(font,px(26)); title=TTF_OpenFont(font,px(48)); code=TTF_OpenFont(font,px(60));
        night=SDL_CreateRGBSurfaceWithFormat(0,320,128,32,SDL_PIXELFORMAT_RGB888);
        if(night) landscape();
    }
    ~View() {
        for(auto f:{small,label,body,title,code}) if(f) TTF_CloseFont(f);
        SDL_FreeSurface(night);
    }
    // A crescent above the lake. Draw at half resolution once, then scale as pixel art.
    void landscape() {
        auto box=[&](int x,int y,int a,int b,Color c) {
            SDL_Rect r{x,y,a,b}; SDL_FillRect(night,&r,c);
        };
        unsigned seed=890;
        auto pick=[&](int n){ seed=seed*1664525+1013904223;return int((seed>>8)%n); };
        for(int y=0;y<128;y++) {
            int i=std::max(0,y<90 ? y/8 : (127-y)/4);
            box(0,y,320,1,black+0x010407*i);
        }
        for(int i=0;i<125;i++) {
            int x=pick(320),y=pick(79);
            if(std::hypot(x-160,y-47)<32) continue;
            box(x,y,1,1,i%4?0x395884:0x9bdcff);
            if(i%13==0){box(x-1,y,3,1,sky);box(x,y-2,1,5,sky);}
        }
        for(int y=-25;y<=25;y++) for(int x=-25;x<=25;x++)
            if(x*x+y*y<625 && (x-11)*(x-11)+(y+9)*(y+9)>526)
                box(160+x,47+y,1,1,y<13?0xe0f8ff:0x8dd9ff);
        for(int i=0;i<105;i++) {
            int y=pick(36),x=pick(320),n=pick(17)+1;
            bool shine=std::abs(x-157)<22 && pick(2);
            box(x,91+y,n,1,shine ? (y<14?sky:0x326d9c):0x123053);
        }
        for(int x=0;x<320;x++) {
            double d=std::abs(x-160)/160.;
            int y=int(90-30*d+6*sin(x*.077)+3*cos(x*.18))+pick(3);
            if(y<91) box(x,y,1,91-y,0x142841);
            int edge=103-int(23*d)+int(5*sin(.05*x));
            if(edge<98) box(x,edge,1,98-edge,0x081425);
            if(d>.47 && pick(3)==0) {
                int h=4+int((d-.47)*pick(52));
                for(int j=0;j<h;j++) {
                    int k=(j+j%4)/6;
                    box(x-k,edge-h+j,1+2*k,1,0x081425);
                }
            }
            int base=146-int(42*d)+pick(3);
            if(base<128) box(x,base,1,128-base,black);
        }
    }
    void box(int x,int y,int a,int b,Color c) {
        SDL_Rect r{px(x),px(y),px(x+a)-px(x),px(y+b)-px(y)};
        SDL_FillRect(out,&r,SDL_MapRGB(out->format,c>>16,c>>8,c));
    }
    void text(TTF_Font *f,int x,int y,const string& str,Color c=ink,int maxWidth=600) {
        if(str.empty()) return;
        auto *s=TTF_RenderUTF8_Blended(f,str.c_str(),{Uint8(c>>16),Uint8(c>>8),Uint8(c),255});
        if(!s) return;
        int width=std::min(px(maxWidth),s->w);
        SDL_Rect src{0,0,width,s->h},dest{px(x)-width/2,px(y)-s->h/2,0,0};
        SDL_BlitSurface(s,&src,out,&dest);
        SDL_FreeSurface(s);
    }
    void header() {
        box(0,0,640,480,black);
        SDL_Rect dst{0,0,w,px(256)};
        SDL_BlitScaled(night,nullptr,out,&dst);
        text(title,320,291,"Moonlight");
    }
    struct Hit {int x,y,w,h,action;};
    std::vector<Hit> hits;
    void lower() {
        hits.clear();
        box(0,480,640,480,black);
        box(24,480,592,1,blue);
    }
    void button(int x,int y,int a,int b,const string &str,int action,Color c=navy) {
        hits.push_back({x,y,a,b,action});
        for(int i=0;i<6;i++) box(x+5-i,y+i,a-10+i*2,b-2*i,c);
        text(str.size()<4?body:label,x+a/2,y+b/2,str,c==sky||c==mint||c==rose?black:ink,a-16);
    }
    int hit(int x,int y) const {
        for(auto &b:hits) if(x>=b.x&&y>=b.y&&x<b.x+b.w&&y<b.y+b.h)return b.action;
        return -1;
    }
};
