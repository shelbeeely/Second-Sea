#include "collection.h"
#include <filesystem>
#include <iostream>
using namespace Wardrobe;
int main(int argc,char** argv){
    if(argc!=2)return 2;
    std::filesystem::path folder(argv[1]);
    std::filesystem::create_directories(folder);
    for(auto& group:Collection::outfits())for(auto name:group.second){
        Collection kit("outfit:"+name);
        auto& image=kit.artwork.level.front();
        auto base=folder/("outfit-"+name);
        std::ofstream out(base.string()+".ppm",std::ios::binary);
        out<<"P6\n1024 1024\n255\n";
        out.write((const char*)image.data(),image.size()*3);
        std::ofstream svg(base.string()+"-uv.svg");
        svg<<"<svg xmlns='http://www.w3.org/2000/svg' width='1024' height='1024' viewBox='0 0 1024 1024'><path stroke='#00becc' stroke-width='.45' fill='none' d='";
        const auto& piece=*kit.garment();
        for(auto f:piece.face){
            svg<<"M";
            for(auto i:f)svg<<piece.uv[i].x*1024<<","<<piece.uv[i].y*1024<<" ";
            svg<<"Z";
        }
        svg<<"'/></svg>";
        if(!out.flush()||!svg.flush())return 1;
        std::cout<<name<<std::endl;
    }
}
