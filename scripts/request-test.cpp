// Exercise the actual launch/resume query builder without a PC, keys or a network.
#include "../src/host.h"
extern "C" {
#include <http.h>
}

static std::string expectedMode;
static bool resume,match,checked;
extern "C" int __wrap_http_request(char *url,PHTTP_DATA) {
    const std::string query(url);
    checked=query.find(resume?"/resume?":"/launch?")!=std::string::npos &&
        query.find("&mode="+expectedMode+"&")!=std::string::npos &&
        query.find(match?"&sops=1&":"&sops=0&")!=std::string::npos;
    return GS_FAILED; // Stop before any streaming or pairing.
}
int media::start(SERVER_INFORMATION&,STREAM_CONFIGURATION&) { std::abort(); }

int main() {
    Host h;
    h.games={{1,"Desktop"}};
    h.server.unsupported=true;
    h.address="127.0.0.1";
    h.server.serverInfo.address=h.address.data();
    for(int width:{640,1024}) for(bool continuing:{false,true}) {
        resume=continuing;
        h.server.currentGame=resume?1:0;
        int i=0;
        for(auto p:streamProfiles(width,width*3/4)) {
            const char *modes[]={width==640?"640x480x30":"1024x768x30",
                                "640x360x30","854x480x30","1024x576x30"};
            match=i==0; expectedMode=modes[i++]; checked=false;
            if(h.launch(0,p) || !checked)return 1;
        }
    }
    puts("Launch and resume passed for both native panels and all fallback modes.");
}
