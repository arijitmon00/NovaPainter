#include "paint_canvas.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <climits>

namespace nova::painting {
namespace {
bool finite(float v){return std::isfinite(v);}
bool valid_color(PaintColor c){return finite(c.r)&&finite(c.g)&&finite(c.b)&&finite(c.a)&&c.r>=0&&c.r<=1&&c.g>=0&&c.g<=1&&c.b>=0&&c.b<=1&&c.a>=0&&c.a<=1;}
bool valid_dab(const BrushDab& d){return finite(d.x)&&finite(d.y)&&finite(d.radius)&&d.radius>0&&finite(d.opacity)&&d.opacity>=0&&d.opacity<=1&&finite(d.flow)&&d.flow>=0&&d.flow<=1&&finite(d.hardness)&&d.hardness>=0&&d.hardness<=1;}
PaintResult rasterize(PaintCanvas& canvas,const BrushDab& dab,PaintColor color){
 PaintResult result;
 const float r=dab.radius,inner=r*dab.hardness;
 const int min_x=std::max(0,static_cast<int>(std::floor(dab.x-r)));
 const int min_y=std::max(0,static_cast<int>(std::floor(dab.y-r)));
 const int max_x=std::min(static_cast<int>(canvas.width)-1,static_cast<int>(std::ceil(dab.x+r)));
 const int max_y=std::min(static_cast<int>(canvas.height)-1,static_cast<int>(std::ceil(dab.y+r)));
 if(min_x>max_x||min_y>max_y){result.success=true;return result;}
 for(int y=min_y;y<=max_y;++y)for(int x=min_x;x<=max_x;++x){
  const float dx=(static_cast<float>(x)+0.5F)-dab.x,dy=(static_cast<float>(y)+0.5F)-dab.y;
  const float distance=std::sqrt(dx*dx+dy*dy);if(distance>=r)continue;
  float falloff=1.0F;if(distance>inner&&r>inner){const float t=(distance-inner)/(r-inner);falloff=1.0F-t*t*(3.0F-2.0F*t);}
  const float sa=std::clamp(dab.opacity*dab.flow*color.a*falloff,0.0F,1.0F);if(sa<=0)continue;
  const std::size_t i=(static_cast<std::size_t>(y)*canvas.width+static_cast<std::size_t>(x))*4U;
  const float da=canvas.rgba[i+3],out_a=sa+da*(1-sa);
  if(out_a>0){canvas.rgba[i]=(color.r*sa+canvas.rgba[i]*da*(1-sa))/out_a;canvas.rgba[i+1]=(color.g*sa+canvas.rgba[i+1]*da*(1-sa))/out_a;canvas.rgba[i+2]=(color.b*sa+canvas.rgba[i+2]*da*(1-sa))/out_a;}
  canvas.rgba[i+3]=out_a;++result.pixels_touched;
 }
 result.success=true;return result;
}
}
bool PaintCanvas::valid() const noexcept {
 if(width==0||height==0||width>static_cast<std::uint32_t>(INT_MAX)||height>static_cast<std::uint32_t>(INT_MAX)||static_cast<std::uint64_t>(width)*height>std::numeric_limits<std::size_t>::max()/4U)return false;
 return rgba.size()==static_cast<std::size_t>(width)*height*4U&&std::all_of(rgba.begin(),rgba.end(),[](float v){return finite(v)&&v>=0&&v<=1;});
}
PaintResult apply_dab(PaintCanvas& canvas,const BrushDab& dab,PaintColor color){
 PaintResult result;if(!canvas.valid()){result.error="Canvas must be a valid RGBA float image.";return result;}
 if(!valid_color(color)||!valid_dab(dab)){result.error="Dab and color values are invalid.";return result;}
 return rasterize(canvas,dab,color);
}
PaintResult apply_stroke(PaintCanvas& canvas,const std::vector<BrushDab>& dabs,PaintColor color){
 PaintResult total;if(!canvas.valid()){total.error="Canvas must be a valid RGBA float image.";return total;}
 if(!valid_color(color)){total.error="Paint color values are invalid.";return total;}
 // Validate the complete stroke before changing pixels, then validate the canvas only once.
 for(const auto& dab:dabs)if(!valid_dab(dab)){total.error="Stroke contains an invalid dab.";return total;}
 for(const auto& dab:dabs){const auto part=rasterize(canvas,dab,color);total.pixels_touched+=part.pixels_touched;}
 total.success=true;return total;
}
} // namespace nova::painting
