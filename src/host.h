#pragma once
#include "media.h"
extern "C" {
#include <client.h>
#include <errors.h>
}
#include <arpa/inet.h>
#include <openssl/rand.h>
#include <fstream>
#include <vector>
#include <thread>
#include <algorithm>
#include <cstdio>
#include <sys/stat.h>

inline std::atomic<bool> interrupt{false};
extern "C" int cancelled() { return interrupt.load(); }

struct Game { int id; std::string name; };
struct Host {
    SERVER_DATA server{};
    STREAM_CONFIGURATION config{};
    std::string address, error;
    std::vector<Game> games;
    char pin[5]{};

    bool fail(const char *reason) {error=reason; return false;}
    bool connect() {
        in_addr ip{};
        if(inet_pton(AF_INET,address.c_str(),&ip)!=1) return fail("Enter an IPv4 address");
        mkdir("data",0700);
        if(gs_init(&server,address.data(),47989,"data",0,true)!=GS_OK)
            return fail(gs_error && std::string(gs_error)=="Sunshine key changed" ? gs_error : "Check the address and Sunshine");
        std::ofstream("data/last-host")<<address;
        if(!server.paired) {
            unsigned short n;
            do { if(RAND_bytes((unsigned char*)&n,sizeof(n))!=1) return fail("PIN generation failed"); } while(n>=60000);
            snprintf(pin,sizeof(pin),"%04u",unsigned(n%10000));
        }
        return true;
    }
    bool list() {
        if(!server.paired && gs_pair(&server,pin)!=GS_OK) return fail("Pairing failed or timed out");
        PAPP_LIST list=nullptr;
        if(gs_applist(&server,&list)!=GS_OK) return fail("Could not read the app list");
        for(auto app=list;app;) {
            if(app->name && app->id>0) games.push_back({app->id,app->name});
            auto next=app->next;
            free(app->name); free(app); app=next;
        }
        std::reverse(games.begin(),games.end());
        if(server.currentGame) {
            std::string name="current session";
            for(auto &g:games) if(g.id==server.currentGame) name=g.name;
            games={{server.currentGame,"Resume "+name}};
        }
        return !games.empty() || fail("No apps configured in Sunshine");
    }
    bool launch(int index,Profile profile) {
        LiInitializeStreamConfiguration(&config);
        config.width=profile.w; config.height=profile.h;
        config.fps=30; config.bitrate=profile.kbps; config.packetSize=1024;
        config.streamingRemotely=STREAM_CFG_AUTO;
        config.audioConfiguration=AUDIO_CONFIGURATION_STEREO;
        config.supportedVideoFormats=VIDEO_FORMAT_H264;
        config.encryptionFlags=ENCFLG_ALL;
        config.colorSpace=COLORSPACE_REC_709;
        // Sunshine honors the requested mode on launch and resume when SOPS is set.
        if(gs_start_app(&server,&config,games.at(index).id,profile.matchDisplay,false,1)!=GS_OK)
            return fail("Sunshine could not start this app");
        if(interrupt) return false;
        if(media::start(server.serverInfo,config)!=0)
            return fail("Stream setup failed");
        return true;
    }
};
