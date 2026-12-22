#include "../src/uv/uv_mesh.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace nova::uv;
int main(){UvMesh m({{{0,0},{0.4F,0},{0.4F,0.4F}},{{0,0},{0.4F,0.4F},{0,0.4F}},{{0.6F,0},{0.8F,0},{0.7F,0.2F}}});assert(m.islands().size()==2);auto old=m.triangles()[0].a;m.translate_island(0,{0.1F,0.2F});assert(std::abs(m.triangles()[0].a.x-old.x-0.1F)<1e-5F);m.scale_island(0,0.5F);m.rotate_island(0,0.2F);assert(m.pack(0.01F));std::cout<<"Nova Painter UV tests passed\\n";}
