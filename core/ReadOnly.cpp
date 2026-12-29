#include "ReadOnly.hpp"
#include "RecoveredRemaster.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <type_traits>

namespace bezwrite {
std::optional<Address> checkedAdd(Address a,Address b) {
    if(b>std::numeric_limits<Address>::max()-a) return {};
    return a+b;
}
bool finite(Vec3 p) {
    return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z)
        &&std::abs(p.x)<1e7f&&std::abs(p.y)<1e7f&&std::abs(p.z)<1e7f;
}
float distance(Vec3 a,Vec3 b) { return std::hypot(std::hypot(a.x-b.x,a.y-b.y),a.z-b.z); }
std::optional<Vec2> project(Vec3 p,const Matrix& matrix,float width,float height) {
    if(!finite(p)||!std::isfinite(width)||!std::isfinite(height)||width<=0||height<=0) return {};
    const auto& m=matrix.m;
    for(float n:m) if(!std::isfinite(n)) return {};
    // Column-major matrix, homogeneous clip coordinates. Pixel origin is top-left.
    float w=p.x*m[3]+p.y*m[7]+p.z*m[11]+m[15];
    if(w<0.001f) return {};
    float x=(p.x*m[0]+p.y*m[4]+p.z*m[8]+m[12])/w;
    float y=(p.x*m[1]+p.y*m[5]+p.z*m[9]+m[13])/w;
    Vec2 out{(x+1)*width*.5f,(1-y)*height*.5f};
    if(!std::isfinite(out.x)||!std::isfinite(out.y)) return {};
    return out;
}
std::optional<Vec2> direction(Vec3 p,const Matrix& matrix) {
    if(!finite(p))return {};
    for(float n:matrix.m)if(!std::isfinite(n))return {};
    const auto& m=matrix.m;
    float x=p.x*m[0]+p.y*m[4]+p.z*m[8]+m[12];
    float y=-(p.x*m[1]+p.y*m[5]+p.z*m[9]+m[13]);
    // Keeping raw clip x/y gives a continuous arrow through the back half-space.
    float length=std::hypot(x,y);
    if(!std::isfinite(length)||length<.0001f)return {};
    return Vec2{x/length,y/length};
}
std::string utf16ToUtf8(std::span<const char16_t> input) {
    std::string result;
    for(std::size_t i=0;i<input.size();++i) {
        std::uint32_t c=input[i];
        if(c==0)break;
        if(c>=0xd800&&c<=0xdbff) {
            if(i+1<input.size()&&input[i+1]>=0xdc00&&input[i+1]<=0xdfff)
                c=0x10000+((c-0xd800)<<10)+(input[++i]-0xdc00);
            else c=0xfffd;
        } else if(c>=0xdc00&&c<=0xdfff)c=0xfffd;
        if(c<0x20||c==0x7f)c=' ';
        if(c<0x80)result.push_back(char(c));
        else if(c<0x800) {result.push_back(char(0xc0|(c>>6)));result.push_back(char(0x80|(c&63)));}
        else if(c<0x10000) {result.push_back(char(0xe0|(c>>12)));result.push_back(char(0x80|((c>>6)&63)));result.push_back(char(0x80|(c&63)));}
        else {result.push_back(char(0xf0|(c>>18)));result.push_back(char(0x80|((c>>12)&63)));result.push_back(char(0x80|((c>>6)&63)));result.push_back(char(0x80|(c&63)));}
    }
    return result;
}
namespace {
bool plausible(Address p) {return p>=0x10000&&p<0x0001000000000000ULL;}
struct Read {
    const MemoryReader& memory;
    Capture& capture;
    template<class T>std::optional<T> at(Address p) {
        static_assert(std::is_trivially_copyable_v<T>);
        T value{};
        if(!bytes(p,std::as_writable_bytes(std::span(&value,1))))return {};
        return value;
    }
    bool bytes(Address p,std::span<std::byte> data) {
        ++capture.readCalls;
        if(capture.readCalls>20000||capture.readBytes+data.size()>4*1024*1024||std::chrono::steady_clock::now()-capture.frame.captured>std::chrono::milliseconds(100)||!plausible(p)||data.empty()||data.size()>1024*1024||!checkedAdd(p,data.size())||!memory.read(p,data)) {
            ++capture.readFailures;return false;
        }
        capture.readBytes+=data.size();return true;
    }
    std::optional<Address> resolve(Address base,const Path& path) {
        if(path.empty()||path.size()>16||!plausible(base))return {};
        for(std::size_t i=0;i<path.size();++i) {
            auto address=checkedAdd(base,path[i]);if(!address)return {};
            if(i+1==path.size())return address;
            auto next=at<Address>(*address);if(!next||!plausible(*next))return {};
            base=*next;
        }
        return {};
    }
    template<class T>std::optional<T> field(Address base,const Path& path) {
        auto p=resolve(base,path);return p?at<T>(*p):std::nullopt;
    }
    std::string text(Address base,const TextLayout& layout) {
        if(!layout.lengthOffset||!layout.dataOffset)return {};
        auto object=field<Address>(base,layout.pointer);if(!object||!plausible(*object))return {};
        auto lengthAddress=checkedAdd(*object,*layout.lengthOffset),dataAddress=checkedAdd(*object,*layout.dataOffset);
        if(!lengthAddress||!dataAddress)return {};
        auto length=at<std::int32_t>(*lengthAddress);if(!length||*length<0||*length>128)return {};
        if(*length==0)return {};
        if(layout.utf16) {
            std::vector<char16_t> units(*length);
            return bytes(*dataAddress,std::as_writable_bytes(std::span(units)))?utf16ToUtf8(units):std::string{};
        }
        std::string out(*length,'\0');
        if(!bytes(*dataAddress,std::as_writable_bytes(std::span(out))))return {};
        for(char& c:out)if(static_cast<unsigned char>(c)<32||c==127)c=' ';
        return out;
    }
    struct Array {Address data{};std::int32_t count{};};
    std::optional<Array> array(Address base,const ArrayLayout& layout,std::size_t limit) {
        if(!layout.dataOffset||!layout.stride||*layout.stride==0||*layout.stride>4096)return {};
        auto object=field<Address>(base,layout.pointer);
        auto count=field<std::int32_t>(base,layout.count);
        if(!object||!count||*count<0||std::size_t(*count)>limit||!plausible(*object))return {};
        auto first=checkedAdd(*object,*layout.dataOffset);if(!first)return {};
        if(!checkedAdd(*first,Address(*count)* *layout.stride))return {};
        return Array{*first,*count};
    }
    std::optional<Address> element(const Array& array,const ArrayLayout& layout,int index) {
        auto p=checkedAdd(array.data,Address(index)* *layout.stride);if(!p)return {};
        if(!layout.indirect)return p;
        auto result=at<Address>(*p);if(!result||!plausible(*result))return {};
        return result;
    }
};
}
std::optional<std::array<std::uint8_t,16>> SnapshotReader::inspectModule(Address base,std::string& reason)const {
    Capture counters;counters.frame.captured=std::chrono::steady_clock::now();Read r{memory_,counters};
    auto cpuAddress=checkedAdd(base,4),nAddress=checkedAdd(base,16),sizeAddress=checkedAdd(base,20);
    if(!cpuAddress||!nAddress||!sizeAddress){reason="Переполнение адреса модуля";return {};}
    auto magic=r.at<std::uint32_t>(base),cpu=r.at<std::uint32_t>(*cpuAddress);
    auto count=r.at<std::uint32_t>(*nAddress),size=r.at<std::uint32_t>(*sizeAddress);
    if(magic.value_or(0)!=0xfeedfacf||cpu.value_or(0)!=0x0100000c||!count||!size) {
        reason="Не удалось прочитать модуль Mach-O для arm64";return {};
    }
    if(*count==0||*count>1024||*size>1024*1024||*count>*size/8){reason="Размер таблицы команд Mach-O недопустим";return {};}
    auto commandsAddress=checkedAdd(base,32);
    std::vector<std::byte> commands(*size);
    if(!commandsAddress||!r.bytes(*commandsAddress,commands)){reason="Не удалось прочитать полную таблицу команд Mach-O";return {};}
    std::size_t offset=0;
    std::optional<std::array<std::uint8_t,16>> observed;
    for(std::uint32_t i=0;i<*count;++i) {
        if(commands.size()-offset<8){reason="Обрезан заголовок команды Mach-O";return {};}
        struct Command {std::uint32_t cmd,size;} command{};
        std::memcpy(&command,commands.data()+offset,sizeof(command));
        if(command.size<8||command.size%8||command.size>commands.size()-offset){reason="Недопустимые границы команды Mach-O";return {};}
        if(command.cmd==0x1b) {
            if(command.size!=24||observed){reason="Повреждённая или повторная запись LC_UUID";return {};}
            std::array<std::uint8_t,16> uuid{};
            std::memcpy(uuid.data(),commands.data()+offset+8,uuid.size());observed=uuid;
        }
        offset+=command.size;
    }
    if(offset!=commands.size()){reason="Размер таблицы команд Mach-O не совпадает с её содержимым";return {};}
    if(!observed){reason="Не найдена доступная запись LC_UUID";return {};}
    reason="UUID прочитан из выбранного модуля; версия игры не проверена";return observed;
}
bool SnapshotReader::verifyModule(Address base,const Profile& profile,std::string& reason)const {
    if(!profile.moduleUuid){reason="UUID игры неизвестен. Сначала прочитайте UUID запущенного модуля и подтвердите его выбор";return false;}
    auto observed=inspectModule(base,reason);if(!observed)return false;
    if(*observed!=*profile.moduleUuid){reason="UUID игрового модуля не совпадает с профилем";return false;}
    reason="UUID модуля совпадает";return true;
}
Capture SnapshotReader::capture(Address moduleBase,const Profile& p,CaptureOptions options) const {
    Capture out;auto& frame=out.frame;
    frame.captured=std::chrono::steady_clock::now();
    if(!verifyModule(moduleBase,p,frame.status))return out;
    if(p.decoder==Decoder::RecoveredModemovsky){RecoveredRemaster(memory_,out).capture(moduleBase,p,options);return out;}
    if(p.world.empty()||p.camera.empty()||p.feet.empty()||p.head.empty()||p.maxEntities>512||p.maxObjects>1024||p.maxBones>256) {
        frame.status="Модуль подтверждён, но описание полей неполное или неверное";return out;
    }
    Read r{memory_,out};
    auto world=r.field<Address>(moduleBase,p.world);
    auto camera=r.field<Matrix>(moduleBase,p.camera);
    if(!world||!plausible(*world)||!camera){frame.status="Не удалось прочитать игровой мир или камеру";return out;}
    float magnitude=0;
    for(float n:camera->m) {if(!std::isfinite(n)){frame.status="Некорректная матрица камеры";return out;}magnitude+=std::abs(n);}
    if(magnitude<.001f){frame.status="Матрица камеры пустая";return out;}
    frame.camera=*camera;
    if(auto eye=r.field<Vec3>(*world,p.eye);eye&&finite(*eye))frame.eye=*eye;
    else {frame.status="Положение камеры недоступно";return out;}
    if(auto yaw=r.field<float>(*world,p.yaw);yaw&&std::isfinite(*yaw))frame.yaw=*yaw;
    auto local=r.field<Address>(*world,p.localEntity);
    auto list=r.array(*world,p.entities,p.maxEntities);
    if(!list){frame.status="Не удалось прочитать список игроков или его размер недопустим";return out;}
    for(int i=0;i<list->count;++i) {
        auto object=r.element(*list,p.entities,i);
        if(!object) {frame.entities.clear();frame.objects.clear();frame.status="Список игроков содержит недоступный объект";return out;}
        auto feet=r.field<Vec3>(*object,p.feet),head=r.field<Vec3>(*object,p.head);
        if(!feet||!head||!finite(*feet)||!finite(*head)) {
            frame.entities.clear();frame.objects.clear();frame.status="Неполное чтение позиции игрока";return out;
        }
        Entity e;e.id=*object;e.feet=*feet;e.head=*head;e.local=local&&*local==*object;
        auto integer=[&](const Path& path,int fallback,int maximum,std::uint8_t width){
            std::optional<int> value;
            if(width==1) {auto v=r.field<std::uint8_t>(*object,path);if(v)value=*v;}
            else if(width==2) {auto v=r.field<std::uint16_t>(*object,path);if(v)value=*v;}
            else if(width==4) {auto v=r.field<std::int32_t>(*object,path);if(v)value=*v;}
            return value&&*value>=0&&*value<=maximum?*value:fallback;
        };
        e.team=integer(p.team,-1,10000,p.fieldWidths[0]);e.health=integer(p.health,-1,10000,p.fieldWidths[1]);
        e.maxHealth=integer(p.maxHealth,-1,10000,p.fieldWidths[2]);e.armor=integer(p.armor,-1,10000,p.fieldWidths[3]);
        e.ammo=integer(p.ammo,-1,10000,p.fieldWidths[4]);e.maxAmmo=integer(p.maxAmmo,-1,10000,p.fieldWidths[5]);
        if(!p.visible.empty()) {auto v=r.field<std::uint8_t>(*object,p.visible);e.visibilityKnown=v&&*v<=1;e.visible=e.visibilityKnown&&*v==1;}
        if(options.readNames)e.name=r.text(*object,p.entityName);
        e.weapon=r.text(*object,p.weaponName);
        if(e.local&&e.team>=0)frame.localTeam=e.team;
        if(auto bones=r.array(*object,p.bones,p.maxBones)) {
            for(int j=0;j<bones->count;++j) {
                auto address=r.element(*bones,p.bones,j);auto bone=address?r.at<Vec3>(*address):std::nullopt;
                if(!bone||!finite(*bone)){e.bones.clear();break;}
                e.bones.push_back(*bone);
            }
        }
        frame.entities.push_back(std::move(e));
    }
    if(options.readWorldObjects)if(auto objects=r.array(*world,p.objects,p.maxObjects)) {
        for(int i=0;i<objects->count;++i) {
            auto object=r.element(*objects,p.objects,i);if(!object)continue;
            auto position=r.field<Vec3>(*object,p.objectPosition);if(!position||!finite(*position))continue;
            WorldObject item;item.position=*position;item.label=r.text(*object,p.objectName);
            if(auto kind=r.field<int>(*object,p.objectKind))item.kind=std::find(p.grenadeKinds.begin(),p.grenadeKinds.end(),*kind)!=p.grenadeKinds.end()?1:0;
            frame.objects.push_back(std::move(item));
        }
    }
    auto after=r.array(*world,p.entities,p.maxEntities);auto worldAfter=r.field<Address>(moduleBase,p.world);
    if(!after||after->data!=list->data||after->count!=list->count||!worldAfter||*worldAfter!=*world) {
        frame.entities.clear();frame.objects.clear();frame.status="Игровой мир или список игроков изменился во время чтения";return out;
    }
    for(int i=0;i<list->count;++i) {
        auto object=r.element(*after,p.entities,i);
        if(!object||*object!=frame.entities[std::size_t(i)].id) {
            frame.entities.clear();frame.objects.clear();frame.status="Состав игроков изменился во время чтения";return out;
        }
    }
    if(out.readCalls>20000||std::chrono::steady_clock::now()-frame.captured>std::chrono::milliseconds(100)) {
        frame.entities.clear();frame.objects.clear();frame.status="Превышен лимит времени или объёма чтения";return out;
    }
    frame.valid=true;frame.status="Данные игры прочитаны";return out;
}
}
