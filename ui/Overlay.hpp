#pragma once
#include "ReadOnly.hpp"
#include <array>
#include <deque>
#include <map>
#include <memory>
namespace bezwrite {
struct PlayerOptions {
    bool enabled=false,box=false,skeleton=false,lines=false,health=false,armor=false,ammo=false;
    bool name=false,weapon=false,distance=false,arrows=false,mesh=false,glow=false,trails=false;
    bool filled=false,onlyVisible=false,hideDead=true,customModel=false,modelWire=true,modelFill=true;
    int boxStyle=0,lineOrigin=0;
    float widthRatio=.45f,modelScale=1,modelYaw=0,modelLift=0,modelOpacity=.30f;
    std::array<float,4> visible{.48f,.88f,.71f,1},hidden{.68f,.75f,1,1};
    std::array<float,4> unknown{.88f,.80f,.58f,1};
};
struct VisualSettings {
    std::array<PlayerOptions,2> players;
    bool objects=false,grenades=false,crosshair=false,circleGuide=false,watermark=true;
    float maxDistance=300,thickness=1.5f,trailSeconds=2,guideRadius=100;
    float labelScale=1,crosshairSize=5,crosshairGap=2;
    bool crosshairDot=false;
};
class Overlay {
public:
    void draw(const Frame&,const VisualSettings&,std::span<const Edge>);
    void setCustomModel(std::shared_ptr<const Mesh> mesh){model_=std::move(mesh);}
    void reset(){trails_.clear();}
private:
    struct Point {Vec3 world;std::chrono::steady_clock::time_point time;};
    std::map<Address,std::deque<Point>> trails_;
    std::shared_ptr<const Mesh> model_;
};
}
