#pragma once
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace bezwrite {
using Address=std::uint64_t;
using Path=std::vector<Address>;
struct Vec2 { float x{},y{}; };
struct Vec3 { float x{},y{},z{}; };
struct Matrix { std::array<float,16> m{}; };
struct Edge { std::uint16_t a{},b{}; };
struct Mesh { std::vector<Vec3> vertices; std::vector<std::uint16_t> indices; };
struct Entity {
    Address id{};
    int team{-1},health{-1},maxHealth{-1},armor{-1},ammo{-1},maxAmmo{-1};
    bool local{},visible{},visibilityKnown{};
    Vec3 feet{},head{};
    std::string name,weapon;
    std::vector<Vec3> bones;
    Mesh mesh;
};
struct WorldObject { Vec3 position{}; std::string label; int kind{}; };
struct Frame {
    std::chrono::steady_clock::time_point captured{};
    Matrix camera{};
    Vec3 eye{};
    float yaw{};
    std::optional<int> localTeam;
    std::vector<Entity> entities;
    std::vector<WorldObject> objects;
    bool valid{};
    std::string status="Нет подтверждённого профиля игры";
};
class MemoryReader {
public:
    virtual ~MemoryReader()=default;
    virtual bool read(Address address,std::span<std::byte> destination) const=0;
};
struct TextLayout {
    Path pointer;
    std::optional<Address> lengthOffset,dataOffset;
    bool utf16=true;
};
struct ArrayLayout {
    Path pointer,count;
    std::optional<Address> dataOffset,stride;
    bool indirect=true;
};
enum class Decoder {Generic,RecoveredModemovsky};
struct Profile {
    Decoder decoder=Decoder::Generic;
    std::string name,sourceBuild,provenance;
    std::string moduleName="UnityFramework";
    std::optional<std::array<std::uint8_t,16>> moduleUuid;
    Path world,camera,eye,yaw,localEntity;
    ArrayLayout entities,objects;
    Path feet,head,team,health,maxHealth,armor,ammo,maxAmmo,visible;
    TextLayout entityName,weaponName,objectName;
    Path objectPosition,objectKind;
    ArrayLayout bones,vertices,indices;
    std::vector<Edge> skeletonEdges;
    std::vector<int> grenadeKinds;
    std::array<std::uint8_t,6> fieldWidths{4,4,4,4,4,4};
    std::size_t maxEntities=256,maxObjects=256,maxBones=128;
};
struct CaptureOptions {bool readNames=false,readWorldObjects=false;};
struct Capture {
    Frame frame;
    std::size_t readCalls{},readBytes{},readFailures{};
};
class SnapshotReader {
public:
    explicit SnapshotReader(const MemoryReader& reader):memory_(reader) {}
    Capture capture(Address moduleBase,const Profile&,CaptureOptions options={}) const;
    bool verifyModule(Address moduleBase,const Profile&,std::string& reason) const;
    std::optional<std::array<std::uint8_t,16>> inspectModule(Address moduleBase,std::string& reason) const;
private:
    const MemoryReader& memory_;
};
std::optional<Address> checkedAdd(Address,Address);
bool finite(Vec3);
std::optional<Vec2> project(Vec3,const Matrix&,float width,float height);
std::optional<Vec2> direction(Vec3,const Matrix&);
float distance(Vec3,Vec3);
std::string utf16ToUtf8(std::span<const char16_t>);
}
