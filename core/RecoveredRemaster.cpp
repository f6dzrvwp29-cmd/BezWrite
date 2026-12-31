#include "RecoveredRemaster.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <set>
#include <string_view>
namespace bezwrite {
namespace {
bool plausible(Address address){return address>=0x10000&&address<0x0001000000000000ULL;}
struct Trs {std::array<float,4> translation,rotation,scale;};
static_assert(sizeof(Trs)==48);
std::optional<Vec3> apply(const Trs& parent,Vec3 point) {
    for(auto group:{parent.translation,parent.rotation,parent.scale})for(float v:group)if(!std::isfinite(v))return {};
    float x=parent.rotation[0],y=parent.rotation[1],z=parent.rotation[2],w=parent.rotation[3];
    float norm=x*x+y*y+z*z+w*w;if(std::abs(norm-1.f)>.05f)return {};
    Vec3 v{point.x*parent.scale[0],point.y*parent.scale[1],point.z*parent.scale[2]};
    Vec3 t{2*(y*v.z-z*v.y),2*(z*v.x-x*v.z),2*(x*v.y-y*v.x)};
    Vec3 out{v.x+w*t.x+y*t.z-z*t.y+parent.translation[0],
             v.y+w*t.y+z*t.x-x*t.z+parent.translation[1],
             v.z+w*t.z+x*t.y-y*t.x+parent.translation[2]};
    return finite(out)?std::optional<Vec3>(out):std::nullopt;
}
}
bool RecoveredRemaster::expired()const {
    return capture_.readCalls>=20000||capture_.readBytes>=4*1024*1024
        ||std::chrono::steady_clock::now()-capture_.frame.captured>std::chrono::milliseconds(250);
}
bool RecoveredRemaster::bytes(Address address,std::span<std::byte> destination) {
    if(expired()||!plausible(address)||destination.empty()||destination.size()>4*1024*1024-capture_.readBytes||!checkedAdd(address,destination.size())) {
        ++capture_.readFailures;return false;
    }
    ++capture_.readCalls;
    if(!memory_.read(address,destination)){++capture_.readFailures;return false;}
    capture_.readBytes+=destination.size();return true;
}
std::optional<Address> RecoveredRemaster::pointer(Address base,Address offset) {
    auto p=field<Address>(base,offset);return p&&plausible(*p)?p:std::nullopt;
}
std::optional<Address> RecoveredRemaster::chain(Address base,std::initializer_list<Address> offsets) {
    for(auto offset:offsets){auto next=pointer(base,offset);if(!next)return {};base=*next;}return base;
}
bool RecoveredRemaster::classIs(Address klass,std::string_view expected) {
    if(expected.empty()||expected.size()>15)return false;
    auto address=pointer(klass,0x10);if(!address)return false;
    std::array<char,16> name{};
    if(!bytes(*address,std::as_writable_bytes(std::span(name))))return false;
    return std::equal(expected.begin(),expected.end(),name.begin())&&name[expected.size()]=='\0';
}
std::optional<RecoveredRemaster::List> RecoveredRemaster::playerStorage(Address world,bool emptyAllowed) {
    auto list=chain(world,{0x40,0x30,0x18});if(!list)return {};
    auto count=field<std::int32_t>(*list,ModemovskyEvidence::listLength);
    auto array=pointer(*list,ModemovskyEvidence::listArray);
    if(!count||*count<(emptyAllowed?0:1)||*count>200||!array)return {};
    auto data=checkedAdd(*array,ModemovskyEvidence::arrayData);if(!data)return {};
    return List{*list,*array,*data,*count};
}
bool RecoveredRemaster::visitLoopObjects(Address base,const std::function<bool(Address,Address)>& visitor,Address filterA,Address filterB) {
    auto outer=chain(base,{ModemovskyEvidence::loopTypeRva,ModemovskyEvidence::typeStaticFields,0});if(!outer)return false;
    auto count=field<std::int32_t>(*outer,ModemovskyEvidence::arrayLength);
    if(!count||*count<1||*count>64)return false;
    const bool hasFilter=filterA!=0||filterB!=0;
    for(int i=0;i<*count&&!expired();++i) {
        auto node=pointer(*outer,ModemovskyEvidence::arrayData+Address(i)*8);if(!node)continue;
        auto inner=chain(*node,{0x10,0x18});if(!inner)continue;
        auto innerCount=field<std::int32_t>(*inner,0x18);if(!innerCount||*innerCount<1||*innerCount>256)continue;
        for(int j=0;j<*innerCount&&!expired();++j) {
            auto entry=pointer(*inner,0x20+Address(j)*8);if(!entry)continue;
            auto klass=pointer(*entry);if(!klass)continue;
            if(hasFilter&&*klass!=filterA&&*klass!=filterB)continue;
            auto list=pointer(*entry,0x10);if(!list)continue;
            auto length=field<std::int32_t>(*list,0x18);if(!length||*length<1||*length>512)continue;
            auto array=pointer(*list,0x10);Address start=array?*array:*list;
            for(int k=0;k<*length&&!expired();++k) {
                auto object=pointer(start,0x20+Address(k)*8);if(!object)continue;
                if(visitor(*klass,*object))return true;
            }
        }
    }
    return !expired();
}
std::optional<RemasterRoots> RecoveredRemaster::roots(Address base) {
    lastRootsReason_.clear();
    auto managerType=pointer(base,ModemovskyEvidence::managerTypeRva),cameraType=pointer(base,ModemovskyEvidence::cameraTypeRva);
    if(!managerType||!cameraType) {
        lastRootsReason_="Не прочитаны TypeInfo Remaster (manager/camera RVA)";
        return {};
    }
    RemasterRoots result;
    const bool walked=visitLoopObjects(base,[&](Address containerClass,Address object){
        if(containerClass==*managerType&&!result.manager) {
            auto world=pointer(object,0x10);
            if(world&&playerStorage(*world,true)){result.manager=object;result.world=*world;}
        }
        if(containerClass==*cameraType&&!result.camera) {
            auto klass=pointer(object);
            if(klass&&classIs(*klass,"idi"))result.camera=object;
        }
        return result.manager&&result.camera;
    },*managerType,*cameraType);
    if(expired()){lastRootsReason_="Превышен лимит времени чтения корней Remaster";return {};}
    if(!walked&&!result.manager&&!result.camera){lastRootsReason_="Не прочитан PlayerLoop Remaster (loopType RVA)";return {};}
    if(!result.world||!result.manager){lastRootsReason_="Ожидание матча Remaster (нет world/manager)";return {};}
    if(!result.camera){lastRootsReason_="Ожидание камеры Remaster (нет camera idi)";return {};}
    return result;
}
std::optional<std::vector<Address>> RecoveredRemaster::players(Address world,std::size_t limit) {
    if(limit==0||limit>200)return {};
    auto storage=playerStorage(world,true);if(!storage)return {};
    std::vector<Address> result;
    for(int i=0;i<storage->count&&result.size()<limit&&!expired();++i) {
        auto player=pointer(storage->data,Address(i)*8);if(!player)return {};
        auto active=field<std::uint8_t>(*player,ModemovskyEvidence::playerActive);
        if(!active)return {};
        if(*active==1)result.push_back(*player);
    }
    auto after=playerStorage(world,true);
    if(expired()||!after||after->data!=storage->data||after->count!=storage->count)return {};
    return result;
}
std::optional<std::vector<Address>> RecoveredRemaster::netObjects(Address world,std::string_view filter,std::size_t limit) {
    if(limit==0||limit>200||filter.size()>15)return {};
    auto registry=pointer(world,0x40);if(!registry)return {};
    std::vector<Address> result;std::set<Address> seen;
    for(Address offset=0x10;offset<=0xf8&&result.size()<limit&&!expired();offset+=8) {
        auto entry=pointer(*registry,offset);if(!entry)continue;
        auto list=pointer(*entry,0x18);if(!list)continue;
        auto count=field<std::int32_t>(*list,0x18);auto array=pointer(*list,0x10);
        if(!count||*count<1||*count>200||!array)continue;
        for(int i=0;i<*count&&result.size()<limit&&!expired();++i) {
            auto object=pointer(*array,0x20+Address(i)*8);if(!object||!seen.insert(*object).second)continue;
            if(!filter.empty()){auto klass=pointer(*object);if(!klass||!classIs(*klass,filter))continue;}
            result.push_back(*object);
        }
    }
    return expired()?std::nullopt:std::optional<std::vector<Address>>(std::move(result));
}
std::optional<std::pair<Address,Address>> RecoveredRemaster::transforms(Address player) {
    auto rig=pointer(player,ModemovskyEvidence::playerRig);if(!rig)return {};
    auto feet=pointer(*rig,ModemovskyEvidence::rigFeet),head=pointer(*rig,ModemovskyEvidence::rigHead);
    if(!feet||!head)return {};
    return std::pair{*feet,*head};
}
std::optional<Vec3> RecoveredRemaster::position(Address transform) {
    auto native=pointer(transform,ModemovskyEvidence::transformNative);if(!native)return {};
    auto hierarchy=pointer(*native,ModemovskyEvidence::transformHierarchy);
    auto index=field<std::int32_t>(*native,ModemovskyEvidence::transformIndex);
    if(!hierarchy||!index||*index<0||*index>=65536)return {};
    auto nodes=pointer(*hierarchy,ModemovskyEvidence::hierarchyTrs),parents=pointer(*hierarchy,ModemovskyEvidence::hierarchyParents);
    if(!nodes||!parents)return {};
    auto point=field<Vec3>(*nodes,Address(*index)*ModemovskyEvidence::trsStride);if(!point||!finite(*point))return {};
    auto parent=field<std::int32_t>(*parents,Address(*index)*4);if(!parent)return {};
    std::set<std::int32_t> visited{*index};
    for(int depth=0;*parent>=0&&depth<50&&!expired();++depth) {
        if(*parent>=65536||!visited.insert(*parent).second)return {};
        auto trs=field<Trs>(*nodes,Address(*parent)*ModemovskyEvidence::trsStride);if(!trs)return {};
        point=apply(*trs,*point);if(!point)return {};
        parent=field<std::int32_t>(*parents,Address(*parent)*4);if(!parent)return {};
    }
    if(*parent>=0||expired())return {};
    auto indexAfter=field<std::int32_t>(*native,ModemovskyEvidence::transformIndex);
    auto hierarchyAfter=pointer(*native,ModemovskyEvidence::transformHierarchy);
    if(!indexAfter||*indexAfter!=*index||!hierarchyAfter||*hierarchyAfter!=*hierarchy)return {};
    return point;
}
std::optional<Matrix> RecoveredRemaster::cameraMatrix(Address camera) {
    auto native=chain(camera,{0x20,0x10});if(!native)return {};
    auto matrix=field<Matrix>(*native,0xf0);if(!matrix)return {};
    float total=0;for(float v:matrix->m){if(!std::isfinite(v))return {};total+=std::abs(v);}
    return total>.001f?matrix:std::nullopt;
}
std::optional<std::uint8_t> RecoveredRemaster::owner(Address player){return field<std::uint8_t>(player,ModemovskyEvidence::playerOwner);}
std::optional<std::uint8_t> RecoveredRemaster::team(Address player){return field<std::uint8_t>(player,ModemovskyEvidence::playerTeam);}
std::optional<std::uint8_t> RecoveredRemaster::localOwner(Address world){
    auto state=chain(world,{0xc0,0x28});return state?field<std::uint8_t>(*state,0x70):std::nullopt;
}
std::optional<std::uint16_t> RecoveredRemaster::health(Address player){
    auto state=pointer(player,ModemovskyEvidence::playerStats);auto value=state?field<std::uint16_t>(*state,ModemovskyEvidence::statsHealth):std::nullopt;
    return value&&*value<=10000?value:std::nullopt;
}
std::optional<std::uint16_t> RecoveredRemaster::armory(Address player){
    auto state=pointer(player,ModemovskyEvidence::playerStats);auto value=state?field<std::uint16_t>(*state,ModemovskyEvidence::statsArmory):std::nullopt;
    return value&&*value<=1000?value:std::nullopt;
}
std::map<std::uint8_t,std::string> RecoveredRemaster::names(Address world) {
    // PNAME_Poll probes a bounded set of world fields, then validates the name list shape.
    for(Address outer=0x10;outer<=0xc8&&!expired();outer+=8) {
        auto state=pointer(world,outer);if(!state)continue;
        for(Address offset=0x10;offset<=0x58&&!expired();offset+=8) {
            auto list=pointer(*state,offset);if(!list)continue;
            auto count=field<std::int32_t>(*list,0x18);auto array=pointer(*list,0x10);
            if(!count||*count<2||*count>64||!array)continue;
            auto capacity=field<std::int32_t>(*array,0x18);if(!capacity||*capacity<*count||*capacity>256)continue;
            std::map<std::uint8_t,std::string> result;
            for(int i=0;i<*count&&result.size()<24&&!expired();++i) {
                auto entry=pointer(*array,0x20+Address(i)*8);if(!entry)continue;
                auto id=field<std::uint8_t>(*entry,0x13);auto string=pointer(*entry,0x18);
                if(!id||*id<1||*id>64||!string)continue;
                auto length=field<std::int32_t>(*string,0x10);if(!length||*length<1||*length>64)continue;
                std::vector<char16_t> units(*length);auto data=checkedAdd(*string,0x14);
                if(!data||!bytes(*data,std::as_writable_bytes(std::span(units))))continue;
                auto name=utf16ToUtf8(units);if(!name.empty())result[*id]=std::move(name);
            }
            auto after=field<std::int32_t>(*list,0x18);auto arrayAfter=pointer(*list,0x10);
            if(!expired()&&result.size()>=2&&after&&*after==*count&&arrayAfter&&*arrayAfter==*array)return result;
        }
    }
    return {};
}
std::optional<Vec3> cameraOrigin(const Matrix& matrix) {
    // The perspective optical center is the intersection clip.x=clip.y=clip.w=0.
    const auto& m=matrix.m;for(float v:m)if(!std::isfinite(v))return {};
    double a[3][4]={{m[0],m[4],m[8],-m[12]},{m[1],m[5],m[9],-m[13]},{m[3],m[7],m[11],-m[15]}};
    for(int col=0;col<3;++col) {
        int pivot=col;for(int row=col+1;row<3;++row)if(std::abs(a[row][col])>std::abs(a[pivot][col]))pivot=row;
        if(std::abs(a[pivot][col])<1e-8)return {};
        for(int j=0;j<4;++j)std::swap(a[col][j],a[pivot][j]);
        double divisor=a[col][col];for(int j=col;j<4;++j)a[col][j]/=divisor;
        for(int row=0;row<3;++row)if(row!=col){double v=a[row][col];for(int j=col;j<4;++j)a[row][j]-=v*a[col][j];}
    }
    Vec3 result{float(a[0][3]),float(a[1][3]),float(a[2][3])};return finite(result)?std::optional<Vec3>(result):std::nullopt;
}
Capture& RecoveredRemaster::capture(Address moduleBase,const Profile& profile,CaptureOptions options) {
    auto& frame=capture_.frame;
    auto resolved=roots(moduleBase);if(!resolved){frame.status=lastRootsReason_.empty()?"Не удалось подтвердить корневые объекты Remaster":lastRootsReason_;return capture_;}
    auto matrix=cameraMatrix(resolved->camera);if(!matrix){frame.status="Не удалось прочитать камеру Remaster";return capture_;}
    auto eye=cameraOrigin(*matrix);if(!eye){frame.status="Не удалось определить центр проекции камеры";return capture_;}
    auto ownerId=localOwner(resolved->world);if(!ownerId){frame.status="Не удалось прочитать идентификатор своего игрока";return capture_;}
    auto objects=players(resolved->world);if(!objects){frame.status="Список игроков Remaster недоступен или изменился";return capture_;}
    frame.camera=*matrix;frame.eye=*eye;
    std::map<std::uint8_t,std::string> playerNames;if(options.readNames)playerNames=names(resolved->world);
    for(auto object:*objects) {
        if(expired())break;
        auto rig=transforms(object);
        if(!rig){frame.entities.clear();frame.objects.clear();frame.status="Не удалось прочитать Transform активного игрока";return capture_;}
        auto feet=position(rig->first),head=position(rig->second);
        if(!feet||!head){frame.entities.clear();frame.objects.clear();frame.status="Неполное чтение позиции активного игрока";return capture_;}
        auto teamId=team(object),id=owner(object);
        if(!teamId||!id){frame.entities.clear();frame.objects.clear();frame.status="Не удалось прочитать команду или локального игрока";return capture_;}
        Entity entity;entity.id=object;entity.team=*teamId;entity.local=*id==*ownerId;entity.feet=*feet;entity.head=*head;
        if(auto hp=health(object))entity.health=*hp;
        if(auto armor=armory(object))entity.armor=*armor;
        if(auto name=playerNames.find(*id);name!=playerNames.end())entity.name=name->second;
        if(entity.local)frame.localTeam=entity.team;
        // Missing optional decoders remain absent instead of producing guessed game data.
        frame.entities.push_back(std::move(entity));
    }
    if(options.readWorldObjects)if(auto objectsInWorld=netObjects(resolved->world)) {
        for(auto object:*objectsInWorld) {
            auto state=field<std::uint8_t>(object,ModemovskyEvidence::playerActive);
            if(!state||*state==1)continue;
            auto rig=transforms(object);if(!rig)continue;
            auto point=position(rig->first);if(!point)continue;
            WorldObject item;item.position=*point;
            item.kind=std::find(profile.grenadeKinds.begin(),profile.grenadeKinds.end(),int(*state))!=profile.grenadeKinds.end()?1:0;
            item.label="Сетевой объект (состояние "+std::to_string(*state)+")";
            frame.objects.push_back(std::move(item));
        }
    }
    auto again=roots(moduleBase);auto after=players(resolved->world);
    if(expired()||!again||again->world!=resolved->world||again->camera!=resolved->camera||!after||*after!=*objects) {
        frame.entities.clear();frame.objects.clear();frame.status="Данные Remaster изменились или превышен лимит чтения";return capture_;
    }
    frame.valid=true;frame.status="Прочитаны игроки Remaster, позиции, здоровье и команды";return capture_;
}
}
