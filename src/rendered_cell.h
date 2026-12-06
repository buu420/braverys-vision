#pragma once
#include <array>
namespace a11y {
// Corner order is the native picture stage order: TL, TR, BL, BR.
int DecodeGridCell(const std::array<float,8>& uv,unsigned columns,unsigned rows);
}
