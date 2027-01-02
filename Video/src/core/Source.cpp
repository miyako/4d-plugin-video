#include "Source.h"

#include <cctype>

namespace vid {

static bool isDrive(const std::string& s) {
    return s.size() >= 3 && std::isalpha((unsigned char)s[0]) && s[1] == ':' && (s[2] == '\\' || s[2] == '/');
}

int32_t parseSource(const std::string& in, PathStyle style, SourceDesc& out) {
    out = {};
    if (in.empty() || in.find('\0') != std::string::npos) return kInvalidParameter;
    out.original = out.path = in;
    // Paths first, so that a drive letter is never read as a URI scheme.
    if (style == PathStyle::Windows) {
        if (isDrive(in)) return kOK;
        if (in.size() > 2 && (in.compare(0, 2, "\\\\") == 0 || in.compare(0, 2, "//") == 0)) {  // \\server\share\file or \\?\C:\file
            size_t server = in.find_first_of("\\/", 2);
            return server != std::string::npos && server > 2 && server + 1 < in.size() ? kOK : kInvalidParameter;
        }
    } else if (in[0] == '/') {
        return kOK;
    }
    size_t colon = in.find("://");
    if (colon != std::string::npos && colon > 0) {
        std::string scheme;
        for (size_t i = 0; i < colon; ++i) {
            unsigned char c = (unsigned char)in[i];
            if (!std::isalnum(c) && c != '+' && c != '-' && c != '.') { scheme.clear(); break; }
            scheme += char(std::tolower(c));
        }
        if (!scheme.empty()) {
            if (scheme != "http" && scheme != "https") return kInvalidParameter;
            size_t start = colon + 3, end = in.find_first_of("/?#", start);
            std::string authority = in.substr(start, end == std::string::npos ? std::string::npos : end - start);
            if (authority.empty() || authority[0] == ':' || authority.find('@') != std::string::npos) return kInvalidParameter;
            for (unsigned char c : in) if (c < 0x20 || c == 0x7F) return kInvalidParameter;
            out.remote = true;
            return kOK;
        }
    }
    // 4D's own platform paths on macOS: "Macintosh HD:Users:name:movie.mp4". A leading colon is relative.
    if (style == PathStyle::Mac && in[0] != ':' && in.find(':') != std::string::npos && in.find('/') == std::string::npos && in.back() != ':') return kOK;
    return kInvalidParameter;
}

}  // namespace vid
