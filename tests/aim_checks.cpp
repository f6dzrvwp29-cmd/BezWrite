#include "AimGuide.hpp"
#include "Overlay.hpp"
#include "menu.hpp"
#include "BezGUI.hpp"
#include "bezgui_internal.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>

namespace {
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
bezwrite::Frame fixture() {
    using namespace bezwrite;
    Frame frame;frame.valid=true;frame.captured=std::chrono::steady_clock::now();frame.localTeam=1;
    frame.camera.m[0]=frame.camera.m[5]=frame.camera.m[10]=frame.camera.m[15]=1;
    Entity a;a.id=10;a.team=2;a.health=100;a.feet={.1f,-.4f,0};a.head={.1f,0,0};
    a.visibilityKnown=a.visible=true;
    auto b=a;b.id=20;b.feet={.05f,-.8f,0};b.head={.05f,0,0};
    frame.entities={a,b};return frame;
}
}
void aimChecks() {
    using namespace bezwrite;
    auto frame=fixture();const auto now=frame.captured;
    AimOptions options;
    auto pick=[&]{return selectAimTarget(frame,options,800,600,now);};
    require(!pick(),"aim disabled by default");
    options.enabled=true;
    auto target=pick();require(target&&target->id==20,"aim selects closest screen target");
    require(std::abs(target->screen.x-420)<.001f&&target->screen.y==300,"aim projected head position");
    options.priority=AimPriority::Distance;
    require(pick()&&pick()->id==10,"aim distance priority");
    options.priority=AimPriority::Crosshair;
    options.radius=19;require(!pick(),"aim FOV excludes outside candidates");
    options.radius=21;require(pick()&&pick()->id==20,"aim FOV includes inside candidate");
    options.radius=100;options.maxDistance=.5f;
    require(pick()&&pick()->id==10,"aim maximum world distance");
    options.maxDistance=300;
    for(int reason=0;reason<7;++reason) {
        frame=fixture();auto& candidate=frame.entities[1];
        if(reason==0)candidate.local=true;
        if(reason==1)candidate.team=1;
        if(reason==2)candidate.team=-1;
        if(reason==3)candidate.health=0;
        if(reason==4)candidate.head.x=std::numeric_limits<float>::quiet_NaN();
        if(reason==5){candidate.head.x=2;options.radius=1000;}
        if(reason==6)candidate.feet.z=std::numeric_limits<float>::infinity();
        // Keep all test captures at the explicit clock instant.
        frame.captured=now;
        require(pick()&&pick()->id==10,"aim filters local, friendly, dead and invalid targets");
    }
    options.radius=100;frame=fixture();frame.captured=now;
    options.onlyVisible=true;frame.entities[1].visible=false;
    require(pick()&&pick()->id==10,"aim rejects known hidden target");
    frame.entities[1].visible=true;frame.entities[1].visibilityKnown=false;
    require(pick()&&pick()->id==10,"aim rejects unknown visibility when filtering");
    options.onlyVisible=false;target=pick();
    require(target&&target->id==20&&!target->visibilityKnown,"aim preserves unknown visibility");
    frame.entities[1].health=-1;
    require(pick()&&pick()->id==20,"aim missing health is distinct from dead");
    frame.entities.resize(1);options.point=AimPoint::Torso;target=pick();
    require(target&&std::abs(target->world.y+.14f)<.0001f&&std::abs(target->screen.y-342)<.001f,
        "aim torso uses documented segment estimate");
    options.point=AimPoint::Head;
    auto savedTeam=frame.localTeam;frame.localTeam.reset();require(!pick(),"aim unknown local team gated");
    frame.localTeam=-1;require(!pick(),"aim invalid local team gated");frame.localTeam=savedTeam;
    frame.valid=false;require(!pick(),"aim invalid snapshot gated");frame.valid=true;
    frame.captured=now-std::chrono::milliseconds(251);require(!pick(),"aim stale snapshot rejected");
    frame.captured=now+std::chrono::milliseconds(1);require(!pick(),"aim future snapshot rejected");
    frame.captured=now-std::chrono::milliseconds(250);require(bool(pick()),"aim freshness boundary inclusive");
    frame.captured=now;
    auto camera=frame.camera;frame.camera.m[15]=-1;require(!pick(),"aim behind camera rejected");
    frame.camera=camera;frame.camera.m[0]=std::numeric_limits<float>::quiet_NaN();
    require(!pick(),"aim invalid camera rejected");frame.camera=camera;
    require(!selectAimTarget(frame,options,0,600,now),"aim empty viewport rejected");
    require(!selectAimTarget(frame,options,std::numeric_limits<float>::infinity(),600,now),"aim nonfinite viewport rejected");
    for(float invalid:{0.f,-1.f,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()}) {
        options.radius=invalid;require(!pick(),"aim invalid radius rejected");options.radius=100;
        options.maxDistance=invalid;require(!pick(),"aim invalid distance rejected");options.maxDistance=300;
    }
    options.point=static_cast<AimPoint>(99);require(!pick(),"aim invalid point rejected");options.point=AimPoint::Head;
    options.priority=static_cast<AimPriority>(99);require(!pick(),"aim invalid priority rejected");options.priority=AimPriority::Crosshair;
    frame.entities.push_back(frame.entities[0]);frame.entities[1].id=5;
    require(pick()&&pick()->id==5,"aim ties use stable identity");
    std::reverse(frame.entities.begin(),frame.entities.end());
    require(pick()&&pick()->id==5,"aim result independent of enumeration order");
    frame.entities.clear();require(!pick(),"aim does not retain disappeared targets");

    // Exercise the real typed menu settings, profile persistence, and overlay drawing.
    const auto config=std::filesystem::path(".build/aim-checks.profile");
    std::filesystem::create_directories(config.parent_path());
    for(const char* suffix:{"",".current",".current.bak",".bak"})std::filesystem::remove(config.string()+suffix);
    {
        std::ofstream out(config);
        out<<"\"aim\"\nvelocity-ui-1 0 11\n"
            <<"aim/0 1 0 0 .4 .8 .9 1 \"\"\n"
            <<"aim/1 1 0 0 .4 .8 .9 1 \"\"\n"
            <<"aim/2 150 0 0 .4 .8 .9 1 \"\"\n"
            <<"aim/3 250 0 0 .4 .8 .9 1 \"\"\n"
            <<"aim/4 1 0 0 .4 .8 .9 1 \"\"\n"
            <<"aim/5 1 0 0 .4 .8 .9 1 \"\"\n"
            <<"aimvisual/0 0 0 0 .4 .8 .9 1 \"\"\n"
            <<"aimvisual/1 0 0 0 .4 .8 .9 1 \"\"\n"
            <<"aimvisual/2 0 0 0 .4 .8 .9 1 \"\"\n"
            <<"guides/0 1 0 0 .4 .8 .9 1 \"\"\n"
            <<"limits/0 200 0 0 .4 .8 .9 1 \"\"\n";
    }
    BezGUI::CreateContext();
    auto& io=BezGUI::GetIO();io.IniFilename=nullptr;io.LogFilename=nullptr;io.DisplaySize={800,600};io.DeltaTime=1.f/60;
    {
        velocity_ui::Menu menu(config);
        require(!menu.settings().aim.enabled,"menu aim default is off");
        require(menu.selectProfile("aim"),"aim saved profile selection");
        const auto settings=menu.settings();const auto& aim=settings.aim;
        require(aim.enabled&&aim.onlyVisible&&aim.radius==150&&aim.maxDistance==250,"aim numeric and boolean settings restored");
        require(aim.point==AimPoint::Torso&&aim.priority==AimPriority::Distance&&
            !aim.showFov&&!aim.showLine&&!aim.showLabel,"aim choices and visualization settings restored");
        require(settings.crosshair&&settings.maxDistance==200,"aim preserves existing settings");
        require(menu.flushSettings(),"aim current configuration saved");
        // Navigate to View, then its second tab using the real input path.
        BezGUI::NewFrame();menu.draw();BezGUI::Render();
        for(int step=0;step<4;++step) {
            io.AddMousePosEvent(step<2?79.f:500.f,step<2?186.5f:100.f);
            io.AddMouseButtonEvent(0,step%2==0);
            BezGUI::NewFrame();menu.draw();BezGUI::Render();
            require(BezGUI::GetDrawData()->TotalVtxCount>0,"aim menu renders");
        }
        bool aimPanel=false;
        for(const auto* window:BezGUI::GetCurrentContext()->Windows)
            if(window->Active&&std::strstr(window->Name,"/aim_"))aimPanel=true;
        require(aimPanel,"aim tab reachable with real input");
        Overlay overlay;VisualSettings visual;visual.aim=options;visual.aim.enabled=true;
        visual.aim.showFov=visual.aim.showLine=visual.aim.showLabel=false;
        frame=fixture();
        auto draw=[&]{frame.captured=std::chrono::steady_clock::now();BezGUI::NewFrame();overlay.draw(frame,visual,{});
            BezGUI::Render();return BezGUI::GetDrawData()->TotalVtxCount;};
        const int markerVertices=draw();require(markerVertices>0,"aim marker emits geometry with ESP disabled");
        visual.aim.showLine=true;require(draw()>markerVertices,"aim target line emits geometry");
        visual.aim.showLine=false;visual.aim.showLabel=true;require(draw()>markerVertices,"aim label emits geometry");
        visual.aim.showLabel=false;frame.entities.clear();require(draw()==0,"aim missing target emits no marker");
        visual.aim.showFov=true;require(draw()>0,"aim FOV visible without target");
        visual.aim.enabled=false;require(draw()==0,"aim disabled emits no geometry");
        visual.aim.enabled=true;frame=fixture();frame.captured=std::chrono::steady_clock::now()-std::chrono::seconds(1);
        BezGUI::NewFrame();overlay.draw(frame,visual,{});BezGUI::Render();
        require(BezGUI::GetDrawData()->TotalVtxCount==0,"aim stale overlay rejected");
    }
    {
        velocity_ui::Menu restored(config);
        require(restored.settings().aim.enabled&&restored.settings().aim.radius==150,"aim autosave restored");
    }
    BezGUI::DestroyContext();
    for(const char* suffix:{"",".current",".current.bak",".bak"})std::filesystem::remove(config.string()+suffix);
}
