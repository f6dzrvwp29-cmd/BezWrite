#include "RecoveredRemaster.hpp"
#include <cstring>
#include <cmath>
#include <map>
#include <stdexcept>
namespace {
using namespace bezwrite;
void check(bool value,const char* text){if(!value)throw std::runtime_error(text);}
struct SparseMemory final:MemoryReader {
    std::map<Address,std::byte> data;
    bool partial=false;
    template<class T>void put(Address address,const T& value){
        auto bytes=std::as_bytes(std::span(&value,1));for(std::size_t i=0;i<bytes.size();++i)data[address+i]=bytes[i];
    }
    bool read(Address address,std::span<std::byte> output)const override {
        std::size_t n=partial?output.size()/2:output.size();
        for(std::size_t i=0;i<n;++i){auto item=data.find(address+i);if(item==data.end())return false;output[i]=item->second;}
        return !partial;
    }
};
struct Fixture {
    SparseMemory memory;Profile profile;
    static constexpr Address base=0x10000000,outer=base+0x1000,node=base+0x1200,container=base+0x1400,inner=base+0x1600;
    static constexpr Address typeA=base+0x1800,typeB=base+0x1a00,entryA=base+0x2000,entryB=base+0x2200;
    static constexpr Address bucketA=base+0x2400,bucketB=base+0x2600,arrayA=base+0x2800,arrayB=base+0x2a00;
    static constexpr Address manager=base+0x3000,world=base+0x3200,camera=base+0x3400;
    static constexpr Address playerA=base+0x4000,playerB=base+0x4200;
    static constexpr Address hierarchy=base+0x7000,trs=base+0x7200,parents=base+0x7400,feet=base+0x6000,head=base+0x6200;
    Fixture(){
        auto& m=memory;
        profile.decoder=Decoder::RecoveredModemovsky;
        profile.moduleUuid=std::array<std::uint8_t,16>{1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
        m.put(base,std::uint32_t(0xfeedfacf));m.put(base+4,std::uint32_t(0x0100000c));m.put(base+16,std::uint32_t(1));m.put(base+20,std::uint32_t(24));
        m.put(base+32,std::uint32_t(0x1b));m.put(base+36,std::uint32_t(24));m.put(base+40,*profile.moduleUuid);
        m.put(base+ModemovskyEvidence::loopTypeRva,base+0x800);
        m.put(base+0x800+0xb8,base+0xa00);m.put(base+0xa00,outer);
        m.put(base+ModemovskyEvidence::managerTypeRva,typeA);m.put(base+ModemovskyEvidence::cameraTypeRva,typeB);
        m.put(outer+0x18,std::int32_t(1));m.put(outer+0x20,node);m.put(node+0x10,container);m.put(container+0x18,inner);
        m.put(inner+0x18,std::int32_t(2));m.put(inner+0x20,entryA);m.put(inner+0x28,entryB);
        m.put(entryA,typeA);m.put(entryA+0x10,bucketA);m.put(entryB,typeB);m.put(entryB+0x10,bucketB);
        m.put(bucketA+0x10,arrayA);m.put(bucketA+0x18,std::int32_t(1));m.put(arrayA+0x20,manager);
        m.put(bucketB+0x10,arrayB);m.put(bucketB+0x18,std::int32_t(1));m.put(arrayB+0x20,camera);
        m.put(manager+0x10,world);m.put(camera,typeB);m.put(typeB+0x10,base+0x1c00);
        m.put(base+0x1c00,std::array<char,16>{'i','d','i','\0'});
        m.put(world+0x40,base+0x3600);m.put(base+0x3630,base+0x3800);m.put(base+0x3818,base+0x3a00);
        m.put(base+0x3a18,std::int32_t(2));m.put(base+0x3a10,base+0x3c00);m.put(base+0x3c20,playerA);m.put(base+0x3c28,playerB);
        m.put(world+0xc0,base+0x3e00);m.put(base+0x3e28,base+0x3f00);m.put(base+0x3f70,std::uint8_t(1));
        for(int i=0;i<2;++i){
            Address player=i?playerB:playerA;Address rig=base+0x5000+i*0x200,stats=base+0x5400+i*0x200;
            m.put(player+0x14,std::uint8_t(i+1));m.put(player+0x15,std::uint8_t(1));m.put(player+0x90,std::uint8_t(i+1));
            m.put(player+0x70,stats);m.put(stats+0x10,std::uint16_t(80));m.put(stats+0x16,std::uint16_t(50));
            m.put(player+0x68,rig);m.put(rig+0x28,feet);m.put(rig+0x30,head);
        }
        m.put(feet+0x10,base+0x6400);m.put(head+0x10,base+0x6600);
        m.put(base+0x6428,hierarchy);m.put(base+0x6430,std::int32_t(0));m.put(base+0x6628,hierarchy);m.put(base+0x6630,std::int32_t(1));
        m.put(hierarchy+0x18,trs);m.put(hierarchy+0x20,parents);
        std::array<float,12> root{.4f,0,0,0, 0,0,0,1, 1,1,1,0},child{.4f,.6f,0,0, 0,0,0,1, 1,1,1,0};
        m.put(trs,root);m.put(trs+48,child);m.put(parents,std::int32_t(-1));m.put(parents+4,std::int32_t(-1));
        m.put(camera+0x20,base+0x8000);m.put(base+0x8010,base+0x8200);
        Matrix matrix;matrix.m[0]=matrix.m[5]=matrix.m[10]=matrix.m[11]=matrix.m[15]=1;
        m.put(base+0x82f0,matrix);
        // A PNAME_Poll-style owner/name list, distinct from the player list.
        m.put(world+0x10,base+0x9000);m.put(base+0x9010,base+0x9200);
        m.put(base+0x9218,std::int32_t(2));m.put(base+0x9210,base+0x9400);m.put(base+0x9418,std::int32_t(2));
        for(int i=0;i<2;++i){
            Address entry=base+0x9600+i*0x200,string=base+0x9a00+i*0x200;
            m.put(base+0x9420+Address(i)*8,entry);m.put(entry+0x13,std::uint8_t(i+1));m.put(entry+0x18,string);
            m.put(string+0x10,std::int32_t(2));m.put(string+0x14,std::array<char16_t,2>{u'И',char16_t(u'а'+i)});
        }
    }
};
}
bezwrite::Frame recoveredChecks(){
    using namespace bezwrite;Fixture fixture;SnapshotReader reader(fixture.memory);
    auto capture=reader.capture(Fixture::base,fixture.profile,{true,false});
    check(capture.frame.valid&&capture.frame.entities.size()==2,"recovered full root/player/transform capture");
    check(capture.frame.entities[1].name=="Иб"&&capture.frame.entities[1].armor==50,"recovered names and confirmed armor linkage");
    check(capture.frame.localTeam==1&&capture.frame.entities[1].team==2&&capture.frame.entities[1].health==80,"recovered owner/team/HP linkage");
    check(std::abs(capture.frame.eye.z+1)<.0001f,"perspective camera center derived without invented head offset");
    check(std::abs(capture.frame.entities[1].head.y-.6f)<.0001f,"recovered head transform");
    Fixture incomplete;incomplete.memory.data.erase(Fixture::playerB+0x68);
    auto failed=SnapshotReader(incomplete.memory).capture(Fixture::base,incomplete.profile);
    check(!failed.frame.valid&&failed.frame.entities.empty()&&failed.frame.objects.empty(),"recovered missing active actor rig invalidates snapshot");
    Fixture unreadableSlot;unreadableSlot.memory.data.erase(Fixture::base+0x3c28);
    auto missingSlot=SnapshotReader(unreadableSlot.memory).capture(Fixture::base,unreadableSlot.profile);
    check(!missingSlot.frame.valid&&missingSlot.frame.entities.empty(),"recovered unreadable list element invalidates snapshot");
    Capture counters;counters.frame.captured=std::chrono::steady_clock::now();RecoveredRemaster access(fixture.memory,counters);
    check(access.armory(Fixture::playerB)==50,"recovered armory accessor");
    check(access.players(Fixture::world)->size()==2,"recovered active player filter");
    fixture.memory.put(Fixture::playerB+0x15,std::uint8_t(0));
    check(access.players(Fixture::world)->size()==1,"inactive player excluded");
    fixture.memory.put(Fixture::playerB+0x15,std::uint8_t(1));
    fixture.memory.put(Fixture::base+0x3a18,std::int32_t(100000));
    check(!access.players(Fixture::world),"recovered list bound rejected");fixture.memory.put(Fixture::base+0x3a18,std::int32_t(2));
    // Parent applies nonuniform scale, rotation, then translation to child position.
    std::array<float,12> parent{3,4,5,0, 0,0,.70710678f,.70710678f, 2,1,1,0},child{1,0,0,0, 0,0,0,1, 1,1,1,0};
    fixture.memory.put(Fixture::trs,parent);fixture.memory.put(Fixture::trs+48,child);fixture.memory.put(Fixture::parents+4,std::int32_t(0));
    auto position=access.position(Fixture::head);
    check(position&&std::abs(position->x-3)<.001f&&std::abs(position->y-6)<.001f&&std::abs(position->z-5)<.001f,"TRS hierarchy composition");
    fixture.memory.put(Fixture::parents,std::int32_t(1));check(!access.position(Fixture::head),"cyclic transform rejected");
    fixture.memory.partial=true;check(!access.position(Fixture::head),"recovered accessor rejects partial read");fixture.memory.partial=false;
    auto unknown=fixture.profile;unknown.moduleUuid.reset();check(!reader.capture(Fixture::base,unknown).frame.valid,"recovered decoder preserves UUID gate");
    Matrix orthographic;orthographic.m[0]=orthographic.m[5]=orthographic.m[10]=orthographic.m[15]=1;
    check(!cameraOrigin(orthographic),"orthographic matrix has no finite perspective center");
    return capture.frame;
}
