#include "ObjModel.hpp"
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>

namespace {
void require(bool ok,const char* text){if(!ok)throw std::runtime_error(text);}
bool near(float a,float b){return std::abs(a-b)<.0001f;}
}
void modelChecks() {
    using namespace bezwrite;
    auto triangle=parseObj("v -1 0 0\nv 1 0 0\nv 0 2 0\nf 1 2 3\n");
    require(triangle.mesh.has_value(),"OBJ triangle imports");
    const auto& mesh=*triangle.mesh;
    require(mesh.indices.size()==3&&near(mesh.vertices[0].x,-.5f)&&near(mesh.vertices[2].y,1),"OBJ normalized base and height");
    auto negative=parseObj("v -1 0 0\nv 1 0 0\nv 0 2 0\nf -3/1/1 -2/2/1 -1/3/1\n");
    require(negative.mesh&&negative.mesh->indices==mesh.indices,"OBJ relative indices and attribute suffixes");
    require(parseObj("v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nf 1 2 3 4\n").mesh.has_value(),"convex quad triangulates");
    require(!parseObj("v 0 0 0\nv 1 1 0\nv 0 1 0\nv 1 0 0\nf 1 2 3 4\n").mesh,"self-intersecting quad rejected");
    require(!parseObj("v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 1\nf 1 2 3 4\n").mesh,"nonplanar quad rejected");
    for(const char* face:{"0 2 3","-4 2 3","1 2 4","1 2 2","1junk 2 3","1 2","2147483648 2 3"}) {
        require(!parseObj(std::string("v -1 0 0\nv 1 0 0\nv 0 2 0\nf ")+face+"\n").mesh,"malformed/out of range face rejected");
    }
    require(!parseObj("v nan 0 0\n").mesh,"NaN vertex rejected");
    require(!parseObj("v 1e30 0 0\n").mesh,"huge vertex rejected");
    require(!parseObj("v 0 0 0 1\n").mesh,"unsupported homogeneous vertex rejected");
    require(!parseObj(std::string(modelFileLimit+1,' ')).mesh,"oversized OBJ rejected");
    require(!parseObj(std::string("v 0 0 0\0",9)).mesh,"embedded NUL rejected");
    require(!parseObj("v 0 0 0\nv 1 0 0\nv 0 0 1\nf 1 2 3\n").mesh,"zero Y height rejected");
    auto placed=placeModel(mesh,{10,20,30},{10,22,30},1,90,.5f);
    require(placed&&near(placed->vertices[0].x,10)&&near(placed->vertices[0].y,21)&&near(placed->vertices[0].z,31),"model yaw translation height and lift");
    require(!placeModel(mesh,{},{},1,0,0),"zero actor height rejected");
    require(!placeModel(mesh,{},{0,1,0},std::numeric_limits<float>::quiet_NaN(),0,0),"nonfinite transform rejected");
    auto bad=mesh;bad.indices[0]=60000;
    require(!placeModel(bad,{},{0,1,0},1,0,0),"invalid model indices rejected at placement");
    std::string many;
    for(int i=0;i<4097;i++)many+="v 0 1 0\n";
    require(!parseObj(many).mesh,"vertex limit enforced");
    many="v 0 0 0\nv 1 0 0\nv 0 1 0\n";
    for(int i=0;i<8193;i++)many+="f 1 2 3\n";
    require(!parseObj(many).mesh,"triangle limit enforced");
}
