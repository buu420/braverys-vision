#include "pane.h"
#include <iostream>
#include <stdexcept>
using namespace a11y;
void Require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
NativePane Pane(std::uintptr_t pointer,const char* path,const char* texture){
    NativePane p;p.pointer=pointer;p.owner=100;p.root=101;p.context=9000;
    p.path=path;p.texture=texture;p.alpha=255;p.opaqueAncestors=true;p.lastSeen=100;return p;
}
int main(){try{
    auto hp=Pane(10,"Null_ALL/my_base_02/Null_num_hp/num_hp_4","num_hp_b");
    auto own=Pane(20,"MAP_ALL/Null_myposition/icon_myposition","minimap_parts_01");
    own.battleRadar=80;own.radarOwnMarker=20;own.battleRadarReady=true;
    own.wallRun=WallRunState{30,40,50,0,103563,0,0,1375,0,0,0,0,100};
    std::vector<NativePane> p{hp,own};
    Require(BuildScreen(p).wallRun.has_value(),"local climb opportunity must work without an enemy target marker");
    Require(!BuildScreen(p).beacon,"climb mapping must not manufacture target beacon geometry");
    for(int mode=0;mode<5;++mode){auto bad=p;
        if(mode==0)bad.back().alpha=100;if(mode==1)bad.back().opaqueAncestors=false;
        if(mode==2)bad.back().context=9001;if(mode==3)bad.back().radarOwnMarker=999;
        if(mode==4)bad.push_back(own);
        Require(!BuildScreen(bad).wallRun,"faded foreign ambiguous or unbound own markers must withhold the cue");
    }
    p.push_back(Pane(90,"Null_continue/Null_title/txt_title","txt_title_pause"));
    Require(!BuildScreen(p).wallRun,"Pause must suppress a still drawn local wall receipt");
    p.pop_back();p.back().path="MAP_ALL/Null_icon/icon_lockon";p.back().texture="minimap_parts_02";
    Require(!BuildScreen(p).wallRun,"target marker cannot supply local climb availability");
    Require(!BuildScreen({}).wallRun,"menus without battle UI must withhold climb information");
    std::cout<<"PASS own-player receipt mapping, no-target independence and Pause/visibility gates\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
