#pragma once
#include "EquipmentFontData.hpp"
#include "BezGUI.hpp"
#include <algorithm>
#include <cctype>
#include <cstring>
#include <string>
#include <string_view>
namespace bezwrite::artwork {
inline BezGUI::Font* equipmentFontInContext() {
    for(auto* font:BezGUI::GetIO().Fonts->Fonts)if(std::strcmp(font->GetDebugName(),"CS equipment")==0)return font;
    return nullptr;
}
inline BezGUI::Font* installEquipmentFont() {
    if(auto* font=equipmentFontInContext())return font;
    BezGUI::FontConfig config;config.FontDataOwnedByAtlas=false;config.OversampleH=2;config.OversampleV=2;
    std::strncpy(config.Name,"CS equipment",sizeof(config.Name)-1);
    static const ImWchar range[]={33,121,0};
    return BezGUI::GetIO().Fonts->AddFontFromMemoryTTF((void*)equipmentFont,sizeof(equipmentFont),32,&config,range);
}
inline void equipmentGlyph(BezGUI::DrawList* draw,BezGUI::Font* font,const char* glyph,BezGUI::Vec2 center,float size,BezGUI::U32 color,float maxWidth=100) {
    if(!font||!glyph||!font->FindGlyphNoFallback(static_cast<unsigned char>(*glyph)))return;
    auto extent=font->CalcTextSizeA(size,10000,0,glyph);
    if(extent.x>maxWidth){size*=maxWidth/extent.x;extent=font->CalcTextSizeA(size,10000,0,glyph);}
    draw->AddText(font,size,{center.x-extent.x*.5f,center.y-extent.y*.5f},color,glyph);
}
inline const char* weaponGlyph(std::string_view name) {
    std::string key;for(unsigned char c:name)if(std::isalnum(c))key+=char(std::tolower(c));
    if(key=="ak47"||key=="akr")return "W";
    if(key=="awp"||key=="awm")return "Z";
    if(key=="deserteagle"||key=="deagle")return "A";
    if(key=="m4"||key=="m4a4"||key=="m4a1")return "S";
    if(key=="hegrenade"||key=="grenade")return "j";
    if(key=="knife")return "0";
    return nullptr;
}
}
