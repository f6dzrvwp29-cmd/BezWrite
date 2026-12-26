#include "ObjModel.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

void modelChecks();
int main(int argc,char** argv) {
    try {
        modelChecks();
        for(int i=1;i<argc;++i) {
            std::ifstream file(argv[i],std::ios::binary);
            if(!file)throw std::runtime_error(std::string("Cannot open ")+argv[i]);
            std::string source(bezwrite::modelFileLimit+1,'\0');
            file.read(source.data(),static_cast<std::streamsize>(source.size()));source.resize(static_cast<std::size_t>(file.gcount()));
            if(file.bad())throw std::runtime_error("File read failed");
            auto result=bezwrite::parseObj(source);
            if(!result.mesh)throw std::runtime_error(std::string(argv[i])+": "+result.error);
            std::cout<<argv[i]<<": "<<result.mesh->vertices.size()<<" vertices, "<<result.mesh->indices.size()/3<<" triangles\n";
        }
        std::cout<<"PASS: OBJ malformed inputs, limits, quads, relative indices and world placement\n";return 0;
    } catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
