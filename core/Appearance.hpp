#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <locale>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>

namespace bezwrite {
struct Appearance {
    int palette=1; // Ice, Violet, Mint, Amber, Graphite. Preserve existing menu indices.
    int mode=0; // Dark, light, system.
    float opacity=.95f;
    bool highContrast=false,reduceMotion=false;
};
inline Appearance sanitizeAppearance(Appearance value) {
    if(value.palette<0||value.palette>4)value.palette=1;
    if(value.mode<0||value.mode>2)value.mode=0;
    value.opacity=std::isfinite(value.opacity)?std::clamp(value.opacity,.7f,1.f):.95f;
    return value;
}
inline std::string serializeAppearance(Appearance value) {
    value=sanitizeAppearance(value);std::ostringstream out;out.imbue(std::locale::classic());
    out<<"bezwrite-appearance-1 "<<value.palette<<' '<<value.mode<<' '<<std::fixed<<std::setprecision(3)<<value.opacity<<' '<<value.highContrast<<' '<<value.reduceMotion<<'\n';
    return out.str();
}
inline std::optional<Appearance> parseAppearance(std::string_view text) {
    if(text.size()>1024)return std::nullopt;
    std::istringstream input{std::string(text)};input.imbue(std::locale::classic());
    std::string version,extra;Appearance value;int contrast=0,motion=0;
    if(!(input>>version>>value.palette>>value.mode>>value.opacity>>contrast>>motion)||version!="bezwrite-appearance-1"||input>>extra)return std::nullopt;
    if(value.palette<0||value.palette>4||value.mode<0||value.mode>2||!std::isfinite(value.opacity)||value.opacity<.7f||value.opacity>1.f||contrast<0||contrast>1||motion<0||motion>1)return std::nullopt;
    value.highContrast=contrast;value.reduceMotion=motion;return value;
}
struct AppearancePalette {
    std::uint32_t background,surface,elevated,accent,onAccent,text,secondary,border,error;
    bool light;
};
inline AppearancePalette appearancePalette(Appearance value,bool systemLight) {
    value=sanitizeAppearance(value);
    const bool light=value.mode==1||(value.mode==2&&systemLight);
    constexpr std::array<std::uint32_t,5> darkAccents{0xA6C8FF,0xC6ADFF,0x78E5BF,0xFFBD82,0xDCE2EF};
    constexpr std::array<std::uint32_t,5> lightAccents{0x2559AC,0x6941B7,0x106B50,0x925000,0x424B5D};
    if(light)return {0xF3F4F8,0xFFFFFF,0xE9ECF3,lightAccents[value.palette],0xFFFFFF,0x192031,value.highContrast?0x30394Bu:0x626D81u,value.highContrast?0x79849Au:0xD7DDE8u,0xAD263B,true};
    return {0x0B0E15,0x141A25,0x1C2433,darkAccents[value.palette],0x101521,0xF0F3FA,value.highContrast?0xD6DFEEu:0x98A6BEu,value.highContrast?0x687A96u:0x2C394Fu,0xFF9EA8,false};
}
}
