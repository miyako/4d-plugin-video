#pragma once
#include "Types.h"

namespace vid {
enum class PathStyle { Mac, Windows };
// Syntax only: accepts an absolute native path or an absolute HTTP(S) URL without credentials.
int32_t parseSource(const std::string& input, PathStyle style, SourceDesc& out);
}  // namespace vid
