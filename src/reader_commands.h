#pragma once
namespace a11y {
// F11 is unassigned in the verified game. Shift alone belongs to NVDA.
inline int ReaderCommandForKeys(bool shift,bool control,bool alt) {
    if(alt)return shift?(control?0:5):control?4:-1;
    if(control)return shift?2:3;
    return shift?0:1;
}
}
