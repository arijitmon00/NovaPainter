#include "../src/painting/brush_stroke.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
namespace { void expect(bool ok,const char* msg){if(!ok){std::cerr<<"FAILED: "<<msg<<'\n';std::exit(EXIT_FAILURE);}} }
int main(){
 using namespace nova::painting;
 BrushSettings b; b.diameter=20; b.spacing=0.25F; b.opacity=0.8F; b.flow=0.6F; b.hardness=0.7F;
 const auto s=generate_dabs({{0,0,1,0,0},{30,0,0.5F,0.2F,-0.1F}},b);
 expect(s.success,"valid stroke should generate");
 expect(s.dabs.size()==7,"30-unit line at 5-unit spacing should create seven dabs");
 expect(std::abs(s.dabs.front().radius-10)<1e-5F,"pressure scales radius");
 expect(std::abs(s.dabs.back().x-30)<1e-5F,"final endpoint is represented");
 expect(std::abs(s.dabs.back().opacity-0.4F)<1e-5F,"pressure scales opacity");
 expect(std::abs(s.dabs.back().tilt_x-0.2F)<1e-5F,"tilt interpolates");
 expect(!generate_dabs({},b).success,"empty stroke should fail");
 b.spacing=0; expect(!generate_dabs({{0,0,1,0,0}},b).success,"zero spacing should fail");
 b.spacing=0.25F; expect(!generate_dabs({{0,0,1,0,0},{100,0,1,0,0}},b,3).success,"dab limit should prevent unbounded strokes");
 std::cout<<"brush stroke tests passed\n"; return EXIT_SUCCESS;
}
