#pragma once
#include "ReadOnly.hpp"

namespace bezwrite {
enum class AimPoint {Head, Torso};
enum class AimPriority {Crosshair, Distance};
struct AimOptions {
    bool enabled=false,onlyVisible=false,showFov=true,showLine=true,showLabel=true;
    float radius=100,maxDistance=300;
    AimPoint point=AimPoint::Head;
    AimPriority priority=AimPriority::Crosshair;
};
struct AimTarget {
    Address id{};
    Vec3 world{};
    Vec2 screen{};
    float screenDistance{},worldDistance{};
    bool visible{},visibilityKnown{};
};
// Pure snapshot analysis: no process access or input output.
// Radius and screen coordinates use the same logical units as the viewport.
std::optional<AimTarget> selectAimTarget(const Frame&,const AimOptions&,float width,float height,
    std::chrono::steady_clock::time_point now=std::chrono::steady_clock::now());
}
