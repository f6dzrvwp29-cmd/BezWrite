#include "ObjModel.hpp"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <limits>
#include <sstream>

namespace bezwrite {
namespace {
bool indexOf(std::string_view token,std::size_t count,std::uint16_t& index) {
    auto end=token.find('/');auto part=token.substr(0,end);
    int value=0;auto read=std::from_chars(part.data(),part.data()+part.size(),value);
    if(read.ec!=std::errc{}||read.ptr!=part.data()+part.size()||value==0)return false;
    long long resolved=value>0?static_cast<long long>(value)-1:static_cast<long long>(count)+value;
    if(resolved<0||resolved>=static_cast<long long>(count))return false;
    index=static_cast<std::uint16_t>(resolved);return true;
}
Vec3 sub(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
float dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
bool faceValid(const Mesh& mesh,std::span<const std::uint16_t> face) {
    Vec3 normal=cross(sub(mesh.vertices[face[1]],mesh.vertices[face[0]]),sub(mesh.vertices[face[2]],mesh.vertices[face[0]]));
    const float length=std::sqrt(dot(normal,normal));if(!std::isfinite(length)||length<1e-10f)return false;
    normal={normal.x/length,normal.y/length,normal.z/length};
    for(std::size_t i=0;i<face.size();++i) {
        const auto a=mesh.vertices[face[i]],b=mesh.vertices[face[(i+1)%face.size()]],c=mesh.vertices[face[(i+2)%face.size()]];
        if(std::abs(dot(sub(a,mesh.vertices[face[0]]),normal))>1e-4f*std::max(1.f,distance(a,b)))return false;
        if(dot(cross(sub(b,a),sub(c,b)),normal)<=1e-10f)return false;
    }
    return true;
}
}
ModelImport parseObj(std::string_view source) {
    if(source.empty()||source.size()>modelFileLimit)return {{},"Размер OBJ должен быть от 1 байта до 1 МиБ"};
    if(source.find('\0')!=std::string_view::npos)return {{},"Двоичные данные OBJ не поддерживаются"};
    Mesh result;std::istringstream input{std::string(source)};std::string line;std::size_t lineNumber=0;
    auto fail=[&](const char* reason)->ModelImport{return {{},"Строка OBJ "+std::to_string(lineNumber)+": "+reason};};
    while(std::getline(input,line)) {
        ++lineNumber;if(line.size()>4096)return fail("длина строки превышает 4096 байт");
        if(auto comment=line.find('#');comment!=std::string::npos)line.resize(comment);
        std::istringstream row(line);std::string kind;if(!(row>>kind))continue;
        if(kind=="v") {
            Vec3 p;std::string extra;
            if(!(row>>p.x>>p.y>>p.z)||!finite(p)||row>>extra)return fail("у вершины должны быть ровно три конечные координаты");
            if(result.vertices.size()>=4096)return fail("допускается не больше 4096 вершин");
            result.vertices.push_back(p);
        } else if(kind=="f") {
            std::vector<std::uint16_t> face;std::string token;
            while(row>>token) {
                std::uint16_t index;
                if(face.size()>=4)return fail("перед импортом разбейте многоугольники на треугольники");
                if(!indexOf(token,result.vertices.size(),index))return fail("неверный индекс или ссылка на ещё не объявленную вершину");
                face.push_back(index);
            }
            if(face.size()<3||!faceValid(result,face))return fail("ожидается невырожденный треугольник или плоский выпуклый четырёхугольник");
            if(result.indices.size()+(face.size()-2)*3>24576)return fail("допускается не больше 8192 треугольников");
            for(std::size_t i=1;i+1<face.size();++i)result.indices.insert(result.indices.end(),{face[0],face[i],face[i+1]});
        } else if(kind!="vt"&&kind!="vn"&&kind!="o"&&kind!="g"&&kind!="s"&&kind!="usemtl"&&kind!="mtllib") {
            return fail("неподдерживаемая запись; экспортируйте полигональную модель OBJ");
        }
    }
    if(result.vertices.empty()||result.indices.empty())return {{},"В OBJ нет граней для отрисовки"};
    Vec3 lo=result.vertices.front(),hi=lo;
    for(auto p:result.vertices){lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};}
    float height=hi.y-lo.y;
    if(height<1e-6f||(hi.x-lo.x)/height>8||(hi.z-lo.z)/height>8)return {{},"Высота OBJ должна идти по оси Y; ширина и глубина не должны превышать восемь высот"};
    for(auto& p:result.vertices)p={(p.x-(lo.x+hi.x)*.5f)/height,(p.y-lo.y)/height,(p.z-(lo.z+hi.z)*.5f)/height};
    return {std::move(result),{}};
}
std::optional<Mesh> placeModel(const Mesh& model,Vec3 feet,Vec3 head,float scale,float yawDegrees,float lift) {
    if(!finite(feet)||!finite(head)||!std::isfinite(scale)||!std::isfinite(yawDegrees)||!std::isfinite(lift)||scale<.25f||scale>3||std::abs(lift)>2||model.vertices.size()>4096||model.indices.size()>24576||model.indices.size()%3)return {};
    float height=distance(feet,head);if(height<.01f||height>20.f)return {};
    const float angle=std::remainder(yawDegrees,360.f)*.017453292519943295f,c=std::cos(angle),s=std::sin(angle);
    Mesh output;output.indices=model.indices;output.vertices.reserve(model.vertices.size());
    for(auto p:model.vertices) {
        if(!finite(p))return {};
        Vec3 world{feet.x+(p.x*c+p.z*s)*height*scale,feet.y+(p.y*scale+lift)*height,feet.z+(-p.x*s+p.z*c)*height*scale};
        if(!finite(world))return {};
        output.vertices.push_back(world);
    }
    for(auto index:output.indices)if(index>=output.vertices.size())return {};
    return output;
}
}
