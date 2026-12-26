#include "Overlay.hpp"
#include "ObjModel.hpp"
#include "imgui.h"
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
    dl->PushClipRect({0,0},{w,h},true);
    auto screen=[&](Vec3 p){return project(p,frame.camera,w,h);};
    const float thick=std::clamp(settings.thickness,.5f,4.f),lifetime=std::clamp(settings.trailSeconds,.1f,5.f);
    const float labelScale=std::clamp(settings.labelScale,.7f,1.6f),labelStep=16*labelScale;
    auto label=[&](Vec2 p,const std::string& text,ImU32 color){centered(dl,p,text,color,labelScale);};
    std::size_t trianglesLeft=12000;
    auto drawMesh=[&](const Mesh& mesh,const PlayerOptions& opt,const std::array<float,4>& color) {
        struct Face {ImVec2 a,b,c;float depth,light;};std::vector<Face> faces;
        if(mesh.vertices.size()>4096||mesh.indices.size()>24576)return;
        for(std::size_t i=0;i+2<mesh.indices.size()&&trianglesLeft;i+=3) {
            --trianglesLeft;auto a=mesh.indices[i],b=mesh.indices[i+1],c=mesh.indices[i+2];
            if(a>=mesh.vertices.size()||b>=mesh.vertices.size()||c>=mesh.vertices.size())continue;
            auto p=screen(mesh.vertices[a]),q=screen(mesh.vertices[b]),r=screen(mesh.vertices[c]);
            if(!p||!q||!r)continue;
            auto bounded=[&](Vec2 point){return point.x>-w*2&&point.x<w*3&&point.y>-h*2&&point.y<h*3;};
            if(!bounded(*p)||!bounded(*q)||!bounded(*r))continue;
            float area=(q->x-p->x)*(r->y-p->y)-(q->y-p->y)*(r->x-p->x);
            if(std::abs(area)<.01f)continue;
            auto u=mesh.vertices[a],v=mesh.vertices[b],t=mesh.vertices[c];
            Vec3 n{(v.y-u.y)*(t.z-u.z)-(v.z-u.z)*(t.y-u.y),(v.z-u.z)*(t.x-u.x)-(v.x-u.x)*(t.z-u.z),(v.x-u.x)*(t.y-u.y)-(v.y-u.y)*(t.x-u.x)};
            float length=std::hypot(n.x,n.y,n.z),light=length>.00001f?.45f+.55f*std::abs((n.x*.3f+n.y*.8f+n.z*.5f)/length):1;
            float depth=(distance(u,frame.eye)+distance(v,frame.eye)+distance(t,frame.eye))/3;
            faces.push_back({im(*p),im(*q),im(*r),depth,std::clamp(light,.4f,1.f)});
        }
        std::stable_sort(faces.begin(),faces.end(),[](auto a,auto b){return a.depth>b.depth;});
        for(const auto& f:faces) {
            auto shaded=color;for(int i=0;i<3;i++)shaded[i]*=f.light;
            if(opt.modelFill)dl->AddTriangleFilled(f.a,f.b,f.c,tint(shaded,std::clamp(opt.modelOpacity,0.f,1.f)));
            if(opt.modelWire)dl->AddTriangle(f.a,f.b,f.c,tint(color,.8f),thick*.65f);
        }
    };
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
            dl->AddTriangleFilled(im(tip),{back.x-dir->y*6,back.y+dir->x*6},{back.x+dir->y*6,back.y-dir->x*6},color);
        }
        if(opt.mesh)drawMesh(e.mesh,opt,baseColor);
        if(opt.customModel&&model_&&trianglesLeft)if(auto placed=placeModel(*model_,e.feet,e.head,opt.modelScale,opt.modelYaw,opt.modelLift))drawMesh(*placed,opt,baseColor);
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
            if(opt.filled)dl->AddRectFilled({left,top},{right,bottom},tint(baseColor,.10f),opt.boxStyle==2?7:0);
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
        if(opt.weapon&&!e.weapon.empty()){label({cx,labelY},e.weapon,color);labelY+=labelStep;}
        if(opt.distance){char text[48];std::snprintf(text,sizeof text,"%.1f ед.",range);label({cx,labelY},text,color);labelY+=labelStep;}
        if(opt.health&&e.health>=0) {
            if(e.maxHealth>0) {
                float ratio=std::clamp(float(e.health)/e.maxHealth,0.f,1.f);
                dl->AddRectFilled({left-7,top-1},{left-3,bottom+1},IM_COL32(0,0,0,220));
                dl->AddRectFilled({left-6,bottom-height*ratio},{left-4,bottom},IM_COL32(100,230,150,255));
            }
            label({left-18,top},std::to_string(e.health),color);
        }
        if(opt.armor&&e.armor>=0){label({cx,labelY},"Броня: "+std::to_string(e.armor),color);labelY+=labelStep;}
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
    dl->PopClipRect();
}
}
