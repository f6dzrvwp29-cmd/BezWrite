#pragma once
#include "ReadOnly.hpp"
#include <functional>
#include <initializer_list>
#include <map>
#include <string_view>
#include <utility>
namespace bezwrite {
// Values recovered from the supplied Modemovsky executable, not verified against a game image.
struct ModemovskyEvidence {
    static constexpr const char* executableSha256="70eb658e504968c6ddff67e922c3b514c41282ce346d0facf6f1c9e8fb609316";
    static constexpr Address loopTypeRva=0x0b975190;
    static constexpr Address managerTypeRva=0x0b978410;
    static constexpr Address cameraTypeRva=0x0b972ce8;
    static constexpr Address typeStaticFields=0xb8,arrayLength=0x18,arrayData=0x20;
    static constexpr Address listArray=0x10,listLength=0x18;
    static constexpr Address transformNative=0x10,transformHierarchy=0x28,transformIndex=0x30;
    static constexpr Address hierarchyTrs=0x18,hierarchyParents=0x20,trsStride=0x30;
    static constexpr Address playerRig=0x68,rigFeet=0x28,rigHead=0x30;
    static constexpr Address playerStats=0x70,statsHealth=0x10,statsArmory=0x16;
    static constexpr Address playerTeam=0x90,playerOwner=0x14,playerActive=0x15;
};
struct RemasterRoots {Address world{},manager{},camera{};};
class RecoveredRemaster {
public:
    RecoveredRemaster(const MemoryReader& memory,Capture& capture):memory_(memory),capture_(capture){}
    std::optional<RemasterRoots> roots(Address moduleBase);
    std::optional<std::vector<Address>> players(Address world,std::size_t limit=128);
    std::optional<std::vector<Address>> netObjects(Address world,std::string_view className={},std::size_t limit=64);
    std::optional<Vec3> position(Address transform);
    std::optional<Matrix> cameraMatrix(Address camera);
    std::optional<std::pair<Address,Address>> transforms(Address player);
    std::optional<std::uint8_t> owner(Address player);
    std::optional<std::uint8_t> team(Address player);
    std::optional<std::uint8_t> localOwner(Address world);
    std::optional<std::uint16_t> health(Address player);
    std::optional<std::uint16_t> armory(Address player);
    std::map<std::uint8_t,std::string> names(Address world);
    Capture& capture(Address moduleBase,const Profile&,CaptureOptions);
private:
    const MemoryReader& memory_;
    Capture& capture_;
    bool expired()const;
    bool bytes(Address,std::span<std::byte>);
    template<class T>std::optional<T> read(Address address) {
        T value{};if(!bytes(address,std::as_writable_bytes(std::span(&value,1))))return {};return value;
    }
    template<class T>std::optional<T> field(Address base,Address offset) {
        auto address=checkedAdd(base,offset);return address?read<T>(*address):std::nullopt;
    }
    std::optional<Address> pointer(Address base,Address offset=0);
    std::optional<Address> chain(Address base,std::initializer_list<Address> offsets);
    bool classIs(Address klass,std::string_view name);
    struct List {Address list{},array{},data{};std::int32_t count{};};
    std::optional<List> playerStorage(Address world,bool emptyAllowed);
    bool visitLoopObjects(Address moduleBase,const std::function<bool(Address,Address)>&,Address filterA=0,Address filterB=0);
    std::string lastRootsReason_;
};
std::optional<Vec3> cameraOrigin(const Matrix&);
}
