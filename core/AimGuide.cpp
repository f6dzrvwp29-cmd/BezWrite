#include "AimGuide.hpp"
#include <cmath>
#include <tuple>

namespace bezwrite {
std::optional<AimTarget> selectAimTarget(const Frame& frame,const AimOptions& options,float width,float height,
                                       std::chrono::steady_clock::time_point now) {
    if(!options.enabled||!frame.valid||now<frame.captured||now-frame.captured>std::chrono::milliseconds(250)||
       !frame.localTeam||*frame.localTeam<0||!finite(frame.eye)||
       !std::isfinite(width)||!std::isfinite(height)||width<=0||height<=0||
       !std::isfinite(options.radius)||options.radius<=0||
       !std::isfinite(options.maxDistance)||options.maxDistance<=0)return {};
    if(options.point!=AimPoint::Head&&options.point!=AimPoint::Torso)return {};
    if(options.priority!=AimPriority::Crosshair&&options.priority!=AimPriority::Distance)return {};
    std::optional<AimTarget> best;
    auto rank=[&](const AimTarget& target){
        return options.priority==AimPriority::Distance?
            std::tuple{target.worldDistance,target.screenDistance,target.id}:
            std::tuple{target.screenDistance,target.worldDistance,target.id};
    };
    for(const auto& entity:frame.entities) {
        if(entity.local||entity.team<0||entity.team==*frame.localTeam||entity.health==0||
           !finite(entity.feet)||!finite(entity.head))continue;
        if(options.onlyVisible&&(!entity.visibilityKnown||!entity.visible))continue;
        const float range=distance(entity.feet,frame.eye);
        if(!std::isfinite(range)||range>options.maxDistance)continue;
        // The torso is estimated at 65% of the feet-to-head segment, not a decoded bone.
        Vec3 point=entity.head;
        if(options.point==AimPoint::Torso)point={
            entity.feet.x+(entity.head.x-entity.feet.x)*.65f,
            entity.feet.y+(entity.head.y-entity.feet.y)*.65f,
            entity.feet.z+(entity.head.z-entity.feet.z)*.65f};
        auto screen=project(point,frame.camera,width,height);
        if(!screen||screen->x<0||screen->x>width||screen->y<0||screen->y>height)continue;
        const float offset=std::hypot(screen->x-width*.5f,screen->y-height*.5f);
        if(!std::isfinite(offset)||offset>options.radius)continue;
        AimTarget target{entity.id,point,*screen,offset,range,entity.visible,entity.visibilityKnown};
        if(!best||rank(target)<rank(*best))best=target;
    }
    return best;
}
}
