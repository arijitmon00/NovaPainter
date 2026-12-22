#include "../src/painting/paint_canvas.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
namespace {void expect(bool ok,const char* msg){if(!ok){std::cerr<<"FAILED: "<<msg<<'\n';std::exit(EXIT_FAILURE);}}}
int main(){
 using namespace nova::painting;
 PaintCanvas canvas{16,16,std::vector<float>(16*16*4,0.0F)};
 BrushDab dab{8,8,4,1,1,1,0,0};
 const auto painted=apply_dab(canvas,dab,{1,0,0,1});
 expect(painted.success&&painted.pixels_touched>0,"dab should paint pixels");
 const std::size_t center=(8U*16U+8U)*4U;
 expect(std::abs(canvas.rgba[center]-1.0F)<1e-6F&&std::abs(canvas.rgba[center+3]-1.0F)<1e-6F,"center should become opaque red");
 expect(canvas.rgba[0]==0.0F,"pixels outside dab should remain unchanged");
 BrushDab soft{8,8,4,0.5F,1,0,0,0};
 const auto second=apply_dab(canvas,soft,{0,0,1,1});
 expect(second.success,"soft dab should apply");
 expect(canvas.rgba[center+2]>0.0F&&canvas.rgba[center+3]>=1.0F,"soft dab should alpha composite at center");
 expect(!apply_dab(canvas,{8,8,-1,1,1,1,0,0},{1,1,1,1}).success,"negative radius should fail");
 PaintCanvas invalid{0,0,{}};
 expect(!apply_dab(invalid,dab,{1,1,1,1}).success,"invalid canvas should fail");
 std::cout<<"paint canvas tests passed\n";return EXIT_SUCCESS;
}
