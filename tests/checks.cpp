#include "ReadOnly.hpp"
#include "Overlay.hpp"
#include "menu.hpp"
#include "BezGUI.hpp"
#include "EquipmentIcons.hpp"
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>

bezwrite::Frame recoveredChecks();
void aimChecks();
void startupChecks();
void workerChecks(const bezwrite::MemoryReader&,bezwrite::Address,const bezwrite::Profile&);
namespace {
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
struct FakeMemory final:bezwrite::MemoryReader {
    static constexpr bezwrite::Address base=0x10000000;
    std::vector<std::byte> bytes=std::vector<std::byte>(0x10000);
    bool partial=false,unstable=false,inPlaceSwap=false;
    mutable int slotReads=0;
    std::optional<bezwrite::Address> failAddress;
    mutable int countReads=0;
    template<class T>void put(bezwrite::Address address,T value){std::memcpy(bytes.data()+address-base,&value,sizeof value);}
    bool read(bezwrite::Address address,std::span<std::byte> destination)const override {
        if(address<base||address-base>bytes.size()||destination.size()>bytes.size()-(address-base))return false;
        if(failAddress&&address<=*failAddress&&*failAddress-address<destination.size())return false;
        if(inPlaceSwap&&address==base+0x1800&&destination.size()==8) {
            bezwrite::Address item=++slotReads>1?base+0x2200:base+0x2000;
            std::memcpy(destination.data(),&item,sizeof item);return true;
        }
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
    auto overflowMatrix=identity;overflowMatrix.m[0]=std::numeric_limits<float>::max();
    require(!direction({2,0,0},overflowMatrix),"overflowed arrow direction never reaches renderer");
    require(utf16ToUtf8(std::u16string(u"Игра"))=="Игра","UTF16 Cyrillic");
    require(utf16ToUtf8(std::array<char16_t,2>{0xd83d,0xde00})=="\xf0\x9f\x98\x80","UTF16 surrogate pair");
    require(utf16ToUtf8(std::array<char16_t,1>{0xd800})=="\xef\xbf\xbd","invalid surrogate replaced");
    auto recoveredFrame=recoveredChecks();
    aimChecks();
    startupChecks();
    FakeMemory memory;auto profile=setup(memory);SnapshotReader reader(memory);std::string reason;
    workerChecks(memory,FakeMemory::base,profile);
    require(reader.inspectModule(FakeMemory::base,reason)==profile.moduleUuid,"runtime identity inspection without fabricated UUID");
    require(reader.verifyModule(FakeMemory::base,profile,reason),"matching UUID");
    {
        // A matching UUID cannot authenticate a malformed load-command table.
        FakeMemory malformed;auto identity=setup(malformed);SnapshotReader checked(malformed);
        malformed.put(FakeMemory::base+16,std::uint32_t(2));
        malformed.put(FakeMemory::base+20,std::uint32_t(32));
        require(!checked.verifyModule(FakeMemory::base,identity,reason),"malformed command after UUID must invalidate module");
        malformed.put(FakeMemory::base+56,std::uint32_t(0x1b));
        malformed.put(FakeMemory::base+60,std::uint32_t(24));
        malformed.put(FakeMemory::base+64,*identity.moduleUuid);
        malformed.put(FakeMemory::base+20,std::uint32_t(48));
        require(!checked.verifyModule(FakeMemory::base,identity,reason),"duplicate LC_UUID must invalidate module");
        malformed=FakeMemory{};identity=setup(malformed);
        malformed.put(FakeMemory::base+20,std::uint32_t(25));
        malformed.put(FakeMemory::base+36,std::uint32_t(25));
        require(!checked.verifyModule(FakeMemory::base,identity,reason),"unaligned load command must invalidate module");
        malformed=FakeMemory{};identity=setup(malformed);
        malformed.put(FakeMemory::base+20,std::uint32_t(32));
        require(!checked.verifyModule(FakeMemory::base,identity,reason),"unaccounted command bytes must invalidate module");
        malformed.put(FakeMemory::base+16,std::uint32_t(2));
        malformed.put(FakeMemory::base+56,std::uint32_t(0x2));
        malformed.put(FakeMemory::base+60,std::uint32_t(8));
        require(checked.verifyModule(FakeMemory::base,identity,reason),"valid unknown commands after UUID remain supported");
        malformed.failAddress=FakeMemory::base+56;
        require(!checked.verifyModule(FakeMemory::base,identity,reason),"unreadable command after UUID must invalidate module");
    }
    auto wrong=profile;(*wrong.moduleUuid)[0]=99;require(!reader.verifyModule(FakeMemory::base,wrong,reason),"wrong UUID blocked");
    auto unknown=profile;unknown.moduleUuid.reset();require(!reader.capture(FakeMemory::base,unknown).frame.valid,"unknown build gated");
    auto result=reader.capture(FakeMemory::base,profile,{true,false});
    require(result.frame.valid&&result.frame.entities.size()==2,"snapshot capture");
    require(result.frame.localTeam==1&&result.frame.entities[1].team==2,"team decode and local detection");
    require(result.frame.entities[1].health==80,"pointer-chain uint16 health");
    require(result.frame.entities[1].name=="Иг","bounded game string decoding");
    auto withoutNames=reader.capture(FakeMemory::base,profile,{false,false});
    require(withoutNames.frame.valid&&withoutNames.frame.entities[1].name.empty(),"disabled name acquisition skips player strings");
    auto objectsProfile=profile;
    objectsProfile.objects.pointer={0x40};objectsProfile.objects.count={0x48};
    objectsProfile.objects.dataOffset=0;objectsProfile.objects.stride=8;objectsProfile.objectPosition={0};
    memory.put(FakeMemory::base+0x1040,FakeMemory::base+0x1900);memory.put(FakeMemory::base+0x1048,std::int32_t(1));
    memory.put(FakeMemory::base+0x1900,FakeMemory::base+0x2400);memory.put(FakeMemory::base+0x2400,Vec3{1,2,3});
    auto noObjects=reader.capture(FakeMemory::base,objectsProfile,{false,false});
    require(noObjects.frame.valid&&noObjects.frame.objects.empty(),"disabled world acquisition skips object list");
    auto withObjects=reader.capture(FakeMemory::base,objectsProfile,{false,true});
    require(withObjects.frame.valid&&withObjects.frame.objects.size()==1&&withObjects.frame.objects[0].position.y==2,"enabled world acquisition reads configured object list");
    require(!result.frame.entities[1].visibilityKnown,"missing visibility remains unknown");
    memory.failAddress=FakeMemory::base+0x2210;
    auto incomplete=reader.capture(FakeMemory::base,profile);
    require(!incomplete.frame.valid&&incomplete.frame.entities.empty()&&incomplete.frame.objects.empty(),"one unreadable actor invalidates the entire snapshot");
    memory.failAddress.reset();
    memory.inPlaceSwap=true;memory.slotReads=0;
    auto replacedActor=reader.capture(FakeMemory::base,profile);
    require(!replacedActor.frame.valid&&replacedActor.frame.entities.empty(),"in-place actor replacement invalidates snapshot despite unchanged count");
    memory.inPlaceSwap=false;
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
        <<"player/0@0 1 0 0 .4 .8 .9 1 \"\"\nplayer/2@0 1 0 0 .4 .8 .9 1 \"\"\n"
        <<"player/10@0 1 0 0 .4 .8 .9 1 \"\"\nlimits/0 200 0 0 .4 .8 .9 1 \"\"\n"
        <<"player/3@0/0 2 0 0 .4 .8 .9 1 \"\"\nplayer/0@0/0 1 0 0 .4 .8 .9 1 \"\"\n"
        <<"detail/6@0 1 0 0 .4 .8 .9 1 \"\"\ndetail/6@0/0 1.5 0 0 .4 .8 .9 1 \"\"\n"
        <<"detail/7@0 0 0 0 .8 .7 .2 1 \"\"\nlimits/3 1.4 0 0 .4 .8 .9 1 \"\"\n";}
    BezGUI::CreateContext();auto& io=BezGUI::GetIO();io.IniFilename=nullptr;io.LogFilename=nullptr;io.DisplaySize={1280,720};io.DeltaTime=1.f/60;
    int vertices=0;
    {
        velocity_ui::Menu menu(config);menu.accentPalette=3;require(menu.selectProfile("test"),"saved profile selection");auto selected=menu.settings();
        auto* equipment=artwork::equipmentFontInContext();
        require(equipment&&equipment->FindGlyphNoFallback('W')&&equipment->FindGlyphNoFallback('Z')&&equipment->FindGlyphNoFallback('A'),"Counter-Strike equipment glyphs are present in the actual font atlas");
        require(artwork::weaponGlyph("AK-47")&&std::string(artwork::weaponGlyph("AWM"))=="Z"&&!artwork::weaponGlyph("unknown weapon"),"known cosmetic weapon aliases resolve and unknown names retain text");
        require(selected.players[0].enabled&&selected.players[0].skeleton&&selected.grenades&&!selected.players[0].box&&!selected.players[0].armor&&!selected.players[1].enabled&&!selected.objects&&selected.maxDistance==200,"Velocity profile controls linked to typed settings");
        require(menu.accentPalette==3,"GUI accent is supplied by loader-owned appearance state");
        require(selected.players[0].lineOrigin==2&&selected.players[0].onlyVisible&&selected.labelScale==1.4f&&selected.players[0].unknown[2]==.2f,"nested settings restored from persistent profile");
        Overlay overlay;VisualSettings settings;
        auto& features=settings.players[0];features.enabled=features.box=features.skeleton=features.lines=features.health=features.armor=features.ammo=true;
        features.name=features.weapon=features.distance=features.arrows=features.glow=features.trails=true;
        settings.crosshair=settings.circleGuide=settings.objects=settings.grenades=true;
        auto frame=recoveredFrame;frame.entities[1].bones={Vec3{.4f,0,0},Vec3{.4f,.5f,0}};
        frame.entities[1].armor=50;frame.entities[1].ammo=15;frame.entities[1].maxAmmo=30;frame.entities[1].weapon="fixture";
        frame.objects={{{.2f,.2f,0},"fixture object",0},{{-.2f,.2f,0},"fixture grenade",1}};
        std::array<Edge,1> edges{{{0,1}}};
        for(int page=0;page<4;++page) {
            // Exercise every transplanted page with normal BezGui input.
            float y=267.5f+39*page;io.AddMousePosEvent(398,y);io.AddMouseButtonEvent(0,true);
            BezGUI::NewFrame();menu.draw();overlay.draw(frame,settings,edges);BezGUI::Render();
            io.AddMouseButtonEvent(0,false);
            BezGUI::NewFrame();menu.draw();overlay.draw(frame,settings,edges);BezGUI::Render();
            vertices=BezGUI::GetDrawData()->TotalVtxCount;require(vertices>0,"linked page emits geometry");
        }
        for(int style=0;style<3;style++) {
            settings.players[0].boxStyle=style;settings.players[0].filled=true;settings.players[0].lineOrigin=style;
            settings.labelScale=1.5f;settings.crosshairDot=true;
            frame.captured=std::chrono::steady_clock::now();
            BezGUI::NewFrame();overlay.draw(frame,settings,edges);BezGUI::Render();
            require(BezGUI::GetDrawData()->TotalVtxCount>0,"box and line-origin variants emit geometry");
        }
        frame.captured=std::chrono::steady_clock::now()-std::chrono::seconds(1);
        BezGUI::NewFrame();overlay.draw(frame,settings,edges);BezGUI::Render();
        require(BezGUI::GetDrawData()->TotalVtxCount==0,"stale frame never renders game data");
    }
    BezGUI::DestroyContext();std::filesystem::remove(config);
    std::cout<<"PASS: background worker capture without rendering, failure replacement, stop/restart/destruction and UUID rejection; startup validation, duplicate-start protection, failure and retry; read-only aim selection, filtering, profiles and overlay; recovered decoder; build identity, memory bounds, Unicode, changing snapshots; nested profiles, visual variants, stale-frame rejection; last frame vertices="<<vertices<<"\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}

