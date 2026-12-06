#include "skill_icons.h"
#include <iostream>
#include <stdexcept>
using namespace a11y;
static void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
int main(){try {
    DisplayedSkillIcons icons;
    icons.Set(100,200,300,400,1004,"icon_exskill_fot100_00");
    require(icons.Get(100,200,300,400,"icon_exskill_fot100_00")==1004,"An own HUD icon must retain its actual display receipt");
    // The slot's equipped/cached ID remains Aetherial Pulse while its icon
    // changes to Foul. The rendered icon setter determines the spoken name.
    icons.Set(100,200,300,401,1053,"icon_exskill_fot100_01");
    require(icons.Get(100,200,300,401,"icon_exskill_fot100_01")==1053,"A chained icon must use the displayed follow-up ID");
    for(int frame=0;frame<1800;++frame)
        require(icons.Get(100,200,300,401,"icon_exskill_fot100_01")==1053,"Unchanged ready icons cannot lose their names between setter calls");
    require(icons.Get(100,200,300,402,"icon_exskill_fot100_01")==-1,"A replacement texture handle must invalidate the old receipt");
    require(icons.Get(100,200,300,401,"icon_exskill_fot100_00")==-1,"A different rendered texture must invalidate the old receipt");
    require(icons.Get(101,200,300,401,"icon_exskill_fot100_01")==-1&&icons.Get(100,201,300,401,"icon_exskill_fot100_01")==-1,"Another panel or owner cannot borrow an icon receipt");
    icons.Set(110,210,310,410,1,"icon_cmnskill_02");
    icons.Reset(100,200);
    require(icons.Get(100,200,300,401,"icon_exskill_fot100_01")==-1,"Reinitializing a reused panel must clear old skill identities");
    require(icons.Get(110,210,310,410,"icon_cmnskill_02")==1,"Another panel's initialization cannot erase the current own panel");
    icons.Set(100,200,300,400,1004,"icon_exskill_fot100_00");
    require(icons.Get(100,200,300,400,"icon_exskill_fot100_00")==1004,"Returning to a base icon must replace its follow-up receipt");
    icons.Forget(300);
    require(icons.Get(100,200,300,400,"icon_exskill_fot100_00")==-1,"An unobserved replacement must clear even an identical texture handle's old identity");
    std::cout<<"Displayed skill icon lifecycle checks passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
