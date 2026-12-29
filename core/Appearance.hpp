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
    int palette=1;
    int mode=0; // 0 = OLED, 1 = light.
    int motion=2; // Retained for v3 compatibility; the loader always uses expressive motion.
    int language=0; // 0 = Russian, 1 = English.
    bool ambient=true;
};
inline Appearance sanitizeAppearance(Appearance value) {
    if(value.palette<0||value.palette>4)value.palette=1;
    if(value.mode<0||value.mode>1)value.mode=0;
    value.motion=2;
    if(value.language<0||value.language>1)value.language=0;
    return value;
}
inline std::string serializeAppearance(Appearance value) {
    value=sanitizeAppearance(value);
    return "bezwrite-appearance-4 "+std::to_string(value.palette)+" "+std::to_string(value.mode)+" "+std::to_string(value.motion)+" "+(value.ambient?"1":"0")+" "+std::to_string(value.language)+"\n";
}
inline std::optional<Appearance> parseAppearance(std::string_view text) {
    if(text.size()>1024)return std::nullopt;
    std::istringstream input{std::string(text)};input.imbue(std::locale::classic());
    std::string version,extra;Appearance value;
    if(!(input>>version>>value.palette>>value.mode)||value.palette<0||value.palette>4)return std::nullopt;
    if(version=="bezwrite-appearance-1") {
        float opacity=0;int contrast=0,motion=0;
        if(!(input>>opacity>>contrast>>motion)||!std::isfinite(opacity)||opacity<.7f||opacity>1.f||contrast<0||contrast>1||motion<0||motion>1||value.mode<0||value.mode>2)return std::nullopt;
        if(value.mode==2)value.mode=0;
    }else if(version=="bezwrite-appearance-2") {
        if(value.mode<0||value.mode>2)return std::nullopt;
    }else if(version=="bezwrite-appearance-3") {
        int ambient=0;
        if(!(input>>value.motion>>ambient)||value.mode<0||value.mode>2||value.motion<0||value.motion>2||ambient<0||ambient>1)return std::nullopt;
        value.ambient=ambient==1;
    }else if(version=="bezwrite-appearance-4") {
        int ambient=0;
        if(!(input>>value.motion>>ambient>>value.language)||value.mode<0||value.mode>2||value.motion<0||value.motion>2||ambient<0||ambient>1||value.language<0||value.language>1)return std::nullopt;
        value.ambient=ambient==1;
    }else return std::nullopt;
    if(input>>extra)return std::nullopt;
    if(value.mode==2)value.mode=0;
    value.motion=2;
    return value;
}
struct AppearancePalette {
    std::uint32_t background,surface,elevated,accent,onAccent,text,secondary,border,error;
    bool light;
};
inline bool appearanceMotionEnabled(Appearance value,bool systemReduceMotion) {
    return !systemReduceMotion&&sanitizeAppearance(value).motion>0;
}
inline bool appearanceAmbientEnabled(Appearance value,bool systemReduceMotion) {
    return value.ambient&&appearanceMotionEnabled(value,systemReduceMotion);
}
inline AppearancePalette appearancePalette(Appearance value,bool /*legacySystemLight*/) {
    value=sanitizeAppearance(value);
    const bool light=value.mode==1;
    constexpr std::array<std::uint32_t,5> darkAccents{0xA6C8FF,0xD0BCFF,0x78E5BF,0xFFBD82,0xDCE2EF};
    constexpr std::array<std::uint32_t,5> lightAccents{0x2559AC,0x6941B7,0x106B50,0x925000,0x424B5D};
    if(light)return {0xF3F4F8,0xFFFFFF,0xE9ECF3,lightAccents[value.palette],0xFFFFFF,0x192031,0x626D81u,0xD7DDE8u,0xAD263B,true};
    return {0x000000,0x000000,0x101010,darkAccents[value.palette],0x101521,0xF0F3FA,0xB9C0D0u,0x34343Au,0xFFB4AB,false};
}
}
