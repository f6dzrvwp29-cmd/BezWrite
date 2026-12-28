#include "Overlay.hpp"
#include "imgui.h"
#include "EquipmentIcons.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
namespace bezwrite {
namespace {
ImVec2 im(Vec2 p){return {p.x,p.y};}
ImU32 tint(const std::array<float,4>& c,float alpha=1){return ImGui::ColorConvertFloat4ToU32({c[0],c[1],c[2],c[3]*alpha});}
void centered(ImDrawList* dl,Vec2 p,const std::string& text,ImU32 color,float scale){
    auto* font=ImGui::GetFont();float size=ImGui::GetFontSize()*scale;
    const auto extent=font->CalcTextSizeA(size,10000,0,text.c_str());
    dl->AddRectFilled({p.x-extent.x*.5f-4,p.y-2},{p.x+extent.x*.5f+4,p.y+extent.y+2},IM_COL32(8,12,20,165),3);
    dl->AddText(font,size,{p.x-extent.x*.5f+1,p.y+1},IM_COL32(0,0,0,230),text.c_str());
    dl->AddText(font,size,{p.x-extent.x*.5f,p.y},color,text.c_str());
}
}
void Overlay::draw(const Frame& frame,const VisualSettings& settings,std::span<const Edge> edges) {
    const auto now=std::chrono::steady_clock::now();
    if(!frame.valid||now<frame.captured||now-frame.captured>std::chrono::milliseconds(250)){reset();return;}
    auto& io=ImGui::GetIO();const float w=io.DisplaySize.x,h=io.DisplaySize.y;
    if(w<=0||h<=0)return;
    auto* dl=ImGui::GetBackgroundDrawList();
    auto* equipment=artwork::equipmentFontInContext();
    dl->PushClipRect({0,0},{w,h},true);
    auto screen=[&](Vec3 p){return project(p,frame.camera,w,h);};
    const float thick=std::clamp(settings.thickness,.5f,4.f),lifetime=std::clamp(settings.trailSeconds,.1f,5.f);
    const float labelScale=std::clamp(settings.labelScale,.7f,1.6f),labelStep=16*labelScale;
    auto label=[&](Vec2 p,const std::string& text,ImU32 color){centered(dl,p,text,color,labelScale);};
    std::set<Address> present;
    for(const auto& e:frame.entities) {
        if(e.local||!finite(e.feet)||!finite(e.head))continue;
        // Without a measured local team, team-specific visual controls stay gated.
        if(!frame.localTeam||e.team<0)continue;
        const int group=e.team==*frame.localTeam?1:0;const auto& opt=settings.players[group];
        if(!opt.enabled)continue;
        if((opt.hideDead&&e.health==0)||(opt.onlyVisible&&(!e.visibilityKnown||!e.visible)))continue;
        const float range=distance(e.feet,frame.eye);
        if(!std::isfinite(range)||range>settings.maxDistance)continue;
        present.insert(e.id);
        const auto& baseColor=!e.visibilityKnown?opt.unknown:e.visible?opt.visible:opt.hidden;
        const auto color=tint(baseColor);
        if(opt.trails) {
            auto& points=trails_[e.id];
            if(points.empty()||distance(points.back().world,e.feet)>.025f)points.push_back({e.feet,now});
            while(!points.empty()&&(std::chrono::duration<float>(now-points.front().time).count()>lifetime||points.size()>120))points.pop_front();
            for(std::size_t i=1;i<points.size();++i) {
                auto a=screen(points[i-1].world),b=screen(points[i].world);
                if(a&&b)dl->AddLine(im(*a),im(*b),color,thick);
            }
        }
        auto feet=screen(e.feet),head=screen(e.head);
        const bool inside=feet&&head&&feet->x>=0&&feet->x<=w&&feet->y>=0&&feet->y<=h&&head->x>=0&&head->x<=w&&head->y>=0&&head->y<=h;
        if(!inside&&opt.arrows)if(auto dir=direction(e.feet,frame.camera)) {
            const float radius=std::min(w,h)*.40f;
            Vec2 tip{w*.5f+dir->x*radius,h*.5f+dir->y*radius};
            Vec2 back{tip.x-dir->x*14,tip.y-dir->y*14};
            dl->AddCircleFilled({tip.x-dir->x*5,tip.y-dir->y*5},13,IM_COL32(6,10,18,170));
            dl->AddTriangleFilled(im(tip),{back.x-dir->y*6,back.y+dir->x*6},{back.x+dir->y*6,back.y-dir->x*6},color);
        }
        if(opt.skeleton)for(auto edge:edges) {
            if(edge.a>=e.bones.size()||edge.b>=e.bones.size())continue;
            auto a=screen(e.bones[edge.a]),b=screen(e.bones[edge.b]);
            if(a&&b)dl->AddLine(im(*a),im(*b),color,thick);
        }
        if(!feet||!head)continue;
        float height=std::abs(feet->y-head->y);if(height<2||height>h*4)continue;
        float cx=(feet->x+head->x)*.5f,halfWidth=height*std::clamp(opt.widthRatio,.20f,.9f)*.5f;
        float left=cx-halfWidth,right=cx+halfWidth,top=std::min(feet->y,head->y),bottom=std::max(feet->y,head->y);
        if(opt.box) {
            if(opt.filled){if(opt.boxStyle==2)dl->AddRectFilled({left,top},{right,bottom},tint(baseColor,.10f),7);else dl->AddRectFilledMultiColor({left,top},{right,bottom},tint(baseColor,.03f),tint(baseColor,.03f),tint(baseColor,.16f),tint(baseColor,.16f));}
            if(opt.glow)dl->AddRect({left,top},{right,bottom},tint(baseColor,.18f),3,0,thick+6);
            if(opt.boxStyle==1) {
                float len=std::min(halfWidth*.65f,height*.2f);
                for(int x:{-1,1})for(int y:{-1,1}) {
                    ImVec2 corner{cx+x*halfWidth,y<0?top:bottom};
                    ImVec2 endX{corner.x-x*len,corner.y},endY{corner.x,corner.y-y*len};
                    dl->AddLine(corner,endX,IM_COL32(0,0,0,200),thick+2);dl->AddLine(corner,endY,IM_COL32(0,0,0,200),thick+2);
                    dl->AddLine(corner,endX,color,thick);dl->AddLine(corner,endY,color,thick);
                }
            } else {
                float rounding=opt.boxStyle==2?7:0;
                dl->AddRect({left-1,top-1},{right+1,bottom+1},IM_COL32(0,0,0,210),rounding,0,thick+2);
                dl->AddRect({left,top},{right,bottom},color,rounding,0,thick);
            }
        }
        if(opt.lines)dl->AddLine({w*.5f,opt.lineOrigin==1?h*.5f:opt.lineOrigin==2?0:h},im(*feet),color,thick);
        if(opt.name&&!e.name.empty())label({cx,top-labelStep-2},e.name,color);
        float labelY=bottom+3;
        if(opt.weapon&&!e.weapon.empty()) {
            if(const char* glyph=artwork::weaponGlyph(e.weapon);glyph&&equipment){artwork::equipmentGlyph(dl,equipment,glyph,{cx,labelY+labelStep*.55f},26*labelScale,color,76*labelScale);labelY+=labelStep+6;}
            else {label({cx,labelY},e.weapon,color);labelY+=labelStep;}
        }
        if(opt.distance){char text[48];std::snprintf(text,sizeof text,"%.1f ед.",range);label({cx,labelY},text,color);labelY+=labelStep;}
        if(opt.health&&e.health>=0) {
            if(e.maxHealth>0) {
                float ratio=std::clamp(float(e.health)/e.maxHealth,0.f,1.f);
                dl->AddRectFilled({left-8,top-1},{left-3,bottom+1},IM_COL32(6,10,18,230),2);
                const ImU32 health=IM_COL32(int(245*(1-ratio)+85*ratio),int(88*(1-ratio)+225*ratio),int(98*(1-ratio)+165*ratio),255);
                dl->AddRectFilled({left-7,bottom-height*ratio},{left-4,bottom},health,1);
            }
            label({left-18,top},std::to_string(e.health),color);
        }
        if(opt.armor&&e.armor>=0){label({cx,labelY},"Броня: "+std::to_string(e.armor),IM_COL32(166,200,255,255));labelY+=labelStep;}
        if(opt.ammo&&e.ammo>=0){
            std::string text="Патроны: "+std::to_string(e.ammo);
            if(e.maxAmmo>0)text+="/"+std::to_string(e.maxAmmo);
            label({cx,labelY},text,color);
        }
    }
    for(auto it=trails_.begin();it!=trails_.end();)if(!present.contains(it->first))it=trails_.erase(it);else ++it;
    for(const auto& item:frame.objects) {
        // Profile schema: kind 1 = grenade, all other kinds = other world objects.
        if((item.kind==1?!settings.grenades:!settings.objects)||distance(item.position,frame.eye)>settings.maxDistance)continue;
        if(auto p=screen(item.position)) {
            dl->AddCircle(im(*p),4,IM_COL32(255,195,120,255));
            if(!item.label.empty())label({p->x,p->y+7},item.label,IM_COL32(255,195,120,255));
        }
    }
    if(settings.crosshair) {
        float size=std::clamp(settings.crosshairSize,1.f,25.f),gap=std::clamp(settings.crosshairGap,0.f,20.f);
        for(int sign:{-1,1}) {
            dl->AddLine({w*.5f+sign*gap,h*.5f},{w*.5f+sign*(gap+size),h*.5f},IM_COL32_WHITE,thick);
            dl->AddLine({w*.5f,h*.5f+sign*gap},{w*.5f,h*.5f+sign*(gap+size)},IM_COL32_WHITE,thick);
        }
        if(settings.crosshairDot)dl->AddCircleFilled({w*.5f,h*.5f},1.5f,IM_COL32_WHITE);
    }
    if(settings.circleGuide)dl->AddCircle({w*.5f,h*.5f},std::clamp(settings.guideRadius,10.f,400.f),IM_COL32(180,190,255,170),96,1);
    if(settings.aim.enabled) {
        const ImVec2 center{w*.5f,h*.5f};
        if(settings.aim.showFov&&std::isfinite(settings.aim.radius)&&settings.aim.radius>0)
            dl->AddCircle(center,settings.aim.radius,IM_COL32(180,190,255,170),96,thick);
        if(auto target=selectAimTarget(frame,settings.aim,w,h,now)) {
            const auto color=!target->visibilityKnown?IM_COL32(225,204,148,255):
                target->visible?IM_COL32(122,224,181,255):IM_COL32(173,192,255,255);
            if(settings.aim.showLine)dl->AddLine(center,im(target->screen),color,thick);
            dl->AddCircleFilled(im(target->screen),7,IM_COL32(0,0,0,190));
            dl->AddCircle(im(target->screen),6,color,24,thick);
            dl->AddCircleFilled(im(target->screen),2,color);
            if(settings.aim.showLabel) {
                char text[128];
                std::snprintf(text,sizeof text,"AIM | %.1f ед. | %.0f пкс%s",target->worldDistance,
                    target->screenDistance,target->visibilityKnown?"":" | видимость ?");
                label({target->screen.x,target->screen.y+12},text,color);
            }
        }
    }
    dl->PopClipRect();
}
}

