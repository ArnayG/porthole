#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace port {
// Display text only. Never written to flash or passed to a URL or logger.
// The LCD font is ASCII, with accented Latin letters drawn over base glyphs.
struct Track {
    char title[129]{},artist[97]{};
    bool present()const{return title[0]!=0;}
    bool operator==(const Track &b)const{
        return !std::strcmp(title,b.title)&&!std::strcmp(artist,b.artist);
    }
    bool operator!=(const Track &b)const{return !(*this==b);}
};
namespace titles {
// The caller supplies NUL-terminated fields or a metadata block of at most
// 255*16 bytes. A missing key leaves the previous title alone. An explicit
// empty title clears it. Song and artist are never inferred from the audio.
bool parseBlock(const char *src,size_t length,Track &result);
void fields(const char *title,const char *artist,Track &result);
constexpr char bases[]="AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnoooooxouuuuyty";
static_assert(sizeof(bases)==65);
inline char base(unsigned char ch){return ch>=192?bases[ch-192]:char(ch);}
}
}
