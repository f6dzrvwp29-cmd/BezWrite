#pragma once
#include "ReadOnly.hpp"
#include <string_view>

namespace bezwrite {
inline constexpr std::size_t modelFileLimit=1024*1024;
struct ModelImport {
    std::optional<Mesh> mesh;
    std::string error;
};
// Static OBJ geometry, Y up. Returned model is centered in X/Z, base Y=0, height=1.
ModelImport parseObj(std::string_view);
std::optional<Mesh> placeModel(const Mesh&,Vec3 feet,Vec3 head,float scale,float yawDegrees,float lift);
}
