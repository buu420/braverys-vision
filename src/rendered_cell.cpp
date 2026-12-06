#include "rendered_cell.h"
#include <cmath>
namespace a11y {
int DecodeGridCell(const std::array<float,8>& uv,unsigned columns,unsigned rows) {
    if(!columns||!rows||columns>256||rows>256)return -1;
    for(auto value:uv)if(!std::isfinite(value))return -1;
    const auto col=std::round(uv[0]*columns),row=std::round(uv[1]*rows);
    if(col<0||row<0||col>=columns||row>=rows)return -1;
    const float left=col/columns,right=(col+1)/columns,top=row/rows,bottom=(row+1)/rows;
    const std::array<float,8> cell={left,top,right,top,left,bottom,right,bottom};
    for(size_t i=0;i<uv.size();++i)if(std::abs(uv[i]-cell[i])>.0001f)return -1;
    return static_cast<int>(row*columns+col);
}
}
