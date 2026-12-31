#pragma once
#include "ReadOnly.hpp"
#include "AimGuide.hpp"
#include <array>
#include <deque>
#include <map>
#include <memory>
namespace bezwrite {
struct PlayerOptions {
    bool enabled=false,box=false,skeleton=false,lines=false,health=false,armor=false,ammo=false;
    bool name=false,weapon=false,distance=false,arrows=false,glow=false,trails=false;
    bool filled=false,onlyVisible=false,hideDead=true;
    int boxStyle=0,lineOrigin=0,weaponStyle=0;
    float widthRatio=.45f,lineThickness=1.6f,lineOpacity=.85f,weaponScale=1.f;
    std::array<float,4> visible{.48f,.88f,.71f,1},hidden{.68f,.75f,1,1};
    std::array<float,4> unknown{.88f,.80f,.58f,1};
};
struct VisualSettings {
    AimOptions aim;
    std::array<PlayerOptions,2> players;
    bool objects=false,grenades=false,crosshair=false,circleGuide=false,watermark=false;
    bool grenadeLabel=true,grenadeCircle=true,grenadeLine=false;
    float grenadeRadius=7.f;
    bool fpsWidget=false,clockWidget=false,pingWidget=false,hideFromCapture=false;
    float maxDistance=1000,thickness=1.5f,trailSeconds=2,guideRadius=100;
    float labelScale=.85f,crosshairSize=5,crosshairGap=2;
    bool crosshairDot=false;
};
class Overlay {
public:
    void draw(const Frame&,const VisualSettings&,std::span<const Edge>);
    void reset(){trails_.clear();}
private:
    struct Point {Vec3 world;std::chrono::steady_clock::time_point time;};
    std::map<Address,std::deque<Point>> trails_;
};
}
