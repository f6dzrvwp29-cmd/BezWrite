#include "ReadOnly.hpp"
#include "ObjModel.hpp"
#include "Overlay.hpp"
#include "menu.hpp"
#include "imgui.h"
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>

bezwrite::Frame recoveredChecks();
namespace {
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
struct FakeMemory final:bezwrite::MemoryReader {
    static constexpr bezwrite::Address base=0x10000000;
    std::vector<std::byte> bytes=std::vector<std::byte>(0x10000);
    bool partial=false,unstable=false;
    mutable int countReads=0;
    template<class T>void put(bezwrite::Address address,T value){std::memcpy(bytes.data()+address-base,&value,sizeof value);}
    bool read(bezwrite::Address address,std::span<std::byte> destination)const override {
        if(address<base||address-base>bytes.size()||destination.size()>bytes.size()-(address-base))return false;
        if(unstable&&address==base+0x1028&&destination.size()==4) {
            int count=++countReads>1?3:2;std::memcpy(destination.data(),&count,4);return true;
        }
        if(partial){std::memcpy(destination.data(),bytes.data()+address-base,destination.size()/2);return false;}
        std::memcpy(destination.data(),bytes.data()+address-base,destination.size());return true;
    }
};
bezwrite::Profile setup(FakeMemory& m){
    using namespace bezwrite;Profile p;
    p.moduleUuid=std::array<std::uint8_t,16>{1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
    m.put(FakeMemory::base,std::uint32_t(0xfeedfacf));m.put(FakeMemory::base+4,std::uint32_t(0x0100000c));
    m.put(FakeMemory::base+16,std::uint32_t(1));m.put(FakeMemory::base+20,std::uint32_t(24));
    m.put(FakeMemory::base+32,std::uint32_t(0x1b));m.put(FakeMemory::base+36,std::uint32_t(24));m.put(FakeMemory::base+40,*p.moduleUuid);
    p.world={0x100};p.camera={0x200};p.eye={0x10};p.localEntity={0x30};
    p.entities.pointer={0x20};p.entities.count={0x28};p.entities.dataOffset=0;p.entities.stride=8;
    p.feet={0};p.head={0x10};p.team={0x20};p.health={0x50,4};p.maxHealth={0x24};
    p.fieldWidths[0]=1;p.fieldWidths[1]=2;
    p.entityName.pointer={0x60};p.entityName.lengthOffset=0;p.entityName.dataOffset=4;
    m.put(FakeMemory::base+0x100,FakeMemory::base+0x1000);
    Matrix camera;camera.m[0]=camera.m[5]=camera.m[10]=camera.m[15]=1;
    m.put(FakeMemory::base+0x200,camera);m.put(FakeMemory::base+0x1010,Vec3{});
    m.put(FakeMemory::base+0x1020,FakeMemory::base+0x1800);m.put(FakeMemory::base+0x1028,std::int32_t(2));
    m.put(FakeMemory::base+0x1030,FakeMemory::base+0x2000);
    m.put(FakeMemory::base+0x1800,FakeMemory::base+0x2000);m.put(FakeMemory::base+0x1808,FakeMemory::base+0x2200);
    for(int i=0;i<2;++i){
        auto object=FakeMemory::base+0x2000+i*0x200;
        m.put(object,Vec3{float(i)*.4f,0,0});m.put(object+0x10,Vec3{float(i)*.4f,.5f,0});
        m.put(object+0x20,std::uint8_t(i+1));m.put(object+0x24,std::int32_t(100));
        m.put(object+0x50,FakeMemory::base+0x3000+i*0x100);m.put(FakeMemory::base+0x3004+i*0x100,std::uint16_t(80));
        m.put(object+0x60,FakeMemory::base+0x4000+i*0x100);m.put(FakeMemory::base+0x4000+i*0x100,std::int32_t(2));
        m.put(FakeMemory::base+0x4004+i*0x100,std::array<char16_t,2>{u'И',u'г'});
    }
    return p;
}
}
int main(){try{
    using namespace bezwrite;
    require(!checkedAdd(std::numeric_limits<Address>::max(),1),"address overflow");
    require(checkedAdd(0,0)==0,"zero is distinct from unknown");
    Matrix identity;identity.m[0]=identity.m[5]=identity.m[10]=identity.m[15]=1;
    auto center=project({},identity,800,600);require(center&&center->x==400&&center->y==300,"projection center");
    auto behind=identity;behind.m[15]=-1;require(!project({},behind,800,600),"behind camera rejected");
    auto nan=identity;nan.m[0]=std::numeric_limits<float>::quiet_NaN();require(!project({},nan,800,600),"NaN matrix rejected");
    require(!project({},identity,0,600),"empty viewport rejected");
    require(utf16ToUtf8(std::u16string(u"Игра"))=="Игра","UTF16 Cyrillic");
    require(utf16ToUtf8(std::array<char16_t,2>{0xd83d,0xde00})=="\xf0\x9f\x98\x80","UTF16 surrogate pair");
    require(utf16ToUtf8(std::array<char16_t,1>{0xd800})=="\xef\xbf\xbd","invalid surrogate replaced");
    auto recoveredFrame=recoveredChecks();
    FakeMemory memory;auto profile=setup(memory);SnapshotReader reader(memory);std::string reason;
    require(reader.inspectModule(FakeMemory::base,reason)==profile.moduleUuid,"runtime identity inspection without fabricated UUID");
    require(reader.verifyModule(FakeMemory::base,profile,reason),"matching UUID");
    auto wrong=profile;(*wrong.moduleUuid)[0]=99;require(!reader.verifyModule(FakeMemory::base,wrong,reason),"wrong UUID blocked");
    auto unknown=profile;unknown.moduleUuid.reset();require(!reader.capture(FakeMemory::base,unknown).frame.valid,"unknown build gated");
    auto result=reader.capture(FakeMemory::base,profile);
    require(result.frame.valid&&result.frame.entities.size()==2,"snapshot capture");
    require(result.frame.localTeam==1&&result.frame.entities[1].team==2,"team decode and local detection");
    require(result.frame.entities[1].health==80,"pointer-chain uint16 health");
    require(result.frame.entities[1].name=="Иг","bounded game string decoding");
    require(!result.frame.entities[1].visibilityKnown,"missing visibility remains unknown");
    auto visProfile=profile;visProfile.visible={0x80};
    memory.put(FakeMemory::base+0x2080,std::uint8_t(1));memory.put(FakeMemory::base+0x2280,std::uint8_t(0));
    auto visibleResult=reader.capture(FakeMemory::base,visProfile);
    require(visibleResult.frame.entities[0].visibilityKnown&&visibleResult.frame.entities[0].visible,"confirmed visibility decoded");
    require(visibleResult.frame.entities[1].visibilityKnown&&!visibleResult.frame.entities[1].visible,"confirmed occlusion decoded");
    memory.put(FakeMemory::base+0x2280,std::uint8_t(2));
    require(!reader.capture(FakeMemory::base,visProfile).frame.entities[1].visibilityKnown,"invalid visibility byte stays unknown");
    memory.put(FakeMemory::base+0x1028,std::int32_t(100000));require(!reader.capture(FakeMemory::base,profile).frame.valid,"oversized list rejected");
    memory.put(FakeMemory::base+0x1028,std::int32_t(2));memory.unstable=true;memory.countReads=0;
    require(!reader.capture(FakeMemory::base,profile).frame.valid,"changing list discarded");memory.unstable=false;
    memory.partial=true;require(!reader.capture(FakeMemory::base,profile).frame.valid,"partial read rejected");memory.partial=false;
    std::filesystem::create_directories(".build");
    const auto config=std::filesystem::path(".build/checks.profile");
    {std::ofstream f(config);f<<"\"test\"\nvelocity-ui-1 0 10\n"
        <<"player/0@0 1 0 0 .4 .8 .9 1 \"\"\nplayer/1@0 1 0 0 .4 .8 .9 1 \"\"\n"
        <<"world/0 1 0 0 .4 .8 .9 1 \"\"\nlimits/0 200 0 0 .4 .8 .9 1 \"\"\n"
        <<"player/1@0/0 2 0 0 .4 .8 .9 1 \"\"\nplayer/0@0/0 1 0 0 .4 .8 .9 1 \"\"\n"
        <<"detail/6@0 1 0 0 .4 .8 .9 1 \"\"\ndetail/6@0/0 1.5 0 0 .4 .8 .9 1 \"\"\n"
        <<"detail/7@0 0 0 0 .8 .7 .2 1 \"\"\nlimits/3 1.4 0 0 .4 .8 .9 1 \"\"\n";}
    ImGui::CreateContext();auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.LogFilename=nullptr;io.DisplaySize={1280,720};io.DeltaTime=1.f/60;
    int vertices=0;
    {
        velocity_ui::Menu menu(config);require(menu.selectProfile("test"),"saved profile selection");auto selected=menu.settings();
        require(selected.players[0].enabled&&selected.players[0].box&&selected.objects&&selected.maxDistance==200,"Velocity profile controls linked to typed settings");
        require(selected.players[0].boxStyle==2&&selected.players[0].onlyVisible&&selected.players[0].customModel&&selected.players[0].modelScale==1.5f&&selected.labelScale==1.4f&&selected.players[0].unknown[2]==.2f,"nested visual/model settings restored from persistent profile");
        Overlay overlay;VisualSettings settings;
        auto& features=settings.players[0];features.enabled=features.box=features.skeleton=features.lines=features.health=features.armor=features.ammo=true;
        features.name=features.weapon=features.distance=features.arrows=features.mesh=features.glow=features.trails=true;
        settings.crosshair=settings.circleGuide=settings.objects=settings.grenades=true;
        auto frame=recoveredFrame;frame.entities[1].bones={Vec3{.4f,0,0},Vec3{.4f,.5f,0}};
        frame.entities[1].mesh.vertices={{.3f,0,0},{.5f,0,0},{.4f,.5f,0}};frame.entities[1].mesh.indices={0,1,2};
        frame.entities[1].armor=50;frame.entities[1].ammo=15;frame.entities[1].maxAmmo=30;frame.entities[1].weapon="fixture";
        frame.objects={{{.2f,.2f,0},"fixture object",0},{{-.2f,.2f,0},"fixture grenade",1}};
        std::array<Edge,1> edges{{{0,1}}};
        auto model=parseObj("v -1 0 0\nv 1 0 0\nv 0 2 0\nf 1 2 3\n");
        auto custom=std::make_shared<const Mesh>(std::move(*model.mesh));overlay.setCustomModel(custom);menu.customModel=custom;
        VisualSettings modelOnly;modelOnly.players[0].enabled=modelOnly.players[0].customModel=true;
        frame.captured=std::chrono::steady_clock::now();
        ImGui::NewFrame();overlay.draw(frame,modelOnly,{});ImGui::Render();
        require(ImGui::GetDrawData()->TotalVtxCount>0,"imported OBJ renders at captured entity position");
        modelOnly.players[0].onlyVisible=true;
        ImGui::NewFrame();overlay.draw(frame,modelOnly,{});ImGui::Render();
        require(ImGui::GetDrawData()->TotalVtxCount==0,"visible-only filter excludes unknown visibility");
        frame.entities[1].visibilityKnown=frame.entities[1].visible=true;
        ImGui::NewFrame();overlay.draw(frame,modelOnly,{});ImGui::Render();
        require(ImGui::GetDrawData()->TotalVtxCount>0,"visible-only filter admits confirmed visible entity");
        frame.entities[1].health=0;
        ImGui::NewFrame();overlay.draw(frame,modelOnly,{});ImGui::Render();
        require(ImGui::GetDrawData()->TotalVtxCount==0,"known dead entity excluded");frame.entities[1].health=80;
        for(int page=0;page<5;++page) {
            // Exercise every transplanted page with normal ImGui input.
            float y=207.5f+39*page;io.AddMousePosEvent(319,y);io.AddMouseButtonEvent(0,true);
            ImGui::NewFrame();menu.draw();overlay.draw(frame,settings,edges);ImGui::Render();
            io.AddMouseButtonEvent(0,false);
            ImGui::NewFrame();menu.draw();overlay.draw(frame,settings,edges);ImGui::Render();
            vertices=ImGui::GetDrawData()->TotalVtxCount;require(vertices>0,"linked page emits geometry");
        }
        for(int style=0;style<3;style++) {
            settings.players[0].boxStyle=style;settings.players[0].filled=true;settings.players[0].lineOrigin=style;
            settings.labelScale=1.5f;settings.crosshairDot=true;
            frame.captured=std::chrono::steady_clock::now();
            ImGui::NewFrame();overlay.draw(frame,settings,edges);ImGui::Render();
            require(ImGui::GetDrawData()->TotalVtxCount>0,"box and line-origin variants emit geometry");
        }
        auto click=[&](float x,float y){
            io.AddMousePosEvent(x,y);io.AddMouseButtonEvent(0,true);
            ImGui::NewFrame();menu.draw();ImGui::Render();
            io.AddMouseButtonEvent(0,false);
            ImGui::NewFrame();menu.draw();ImGui::Render();
        };
        // Restore the menu's hit-test window after the overlay-only frames.
        ImGui::NewFrame();menu.draw();ImGui::Render();
        click(319,285.5f);click(789,160.5f);
        ImGui::NewFrame();menu.draw();ImGui::Render();int withModel=ImGui::GetDrawData()->TotalVtxCount;
        menu.customModel.reset();
        ImGui::NewFrame();menu.draw();ImGui::Render();
        require(withModel>ImGui::GetDrawData()->TotalVtxCount,"OBJ preview tab actually displays the loaded model after touch-style navigation");
        menu.customModel=custom;
        frame.captured=std::chrono::steady_clock::now()-std::chrono::seconds(1);
        ImGui::NewFrame();overlay.draw(frame,settings,edges);ImGui::Render();
        require(ImGui::GetDrawData()->TotalVtxCount==0,"stale frame never renders game data");
    }
    ImGui::DestroyContext();std::filesystem::remove(config);
    std::cout<<"PASS: recovered decoder; build identity, memory bounds, Unicode, changing snapshots; OBJ parser/placement, nested model profiles, imported-model geometry, visibility/dead filters, visual variants, model preview, stale-frame rejection; last frame vertices="<<vertices<<"\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
