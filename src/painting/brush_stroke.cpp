#include "brush_stroke.h"
#include <algorithm>
#include <cmath>
namespace nova::painting {
namespace {
bool finite(float value) { return std::isfinite(value); }
BrushDab interpolate_dab(const StrokePoint& a, const StrokePoint& b, float t, const BrushSettings& s) {
 const auto mix=[t](float x,float y){return x+(y-x)*t;};
 const float pressure=std::clamp(mix(a.pressure,b.pressure),0.0F,1.0F);
 return {mix(a.x,b.x),mix(a.y,b.y),s.diameter*0.5F*pressure,s.opacity*pressure,s.flow,s.hardness,mix(a.tilt_x,b.tilt_x),mix(a.tilt_y,b.tilt_y)};
}
}
StrokeResult generate_dabs(const std::vector<StrokePoint>& points,const BrushSettings& s,std::size_t max_dabs) {
 StrokeResult r;
 if(points.empty()){r.error="A stroke needs at least one input point.";return r;}
 if(!finite(s.diameter)||s.diameter<=0||!finite(s.spacing)||s.spacing<=0||!finite(s.opacity)||s.opacity<0||s.opacity>1||!finite(s.flow)||s.flow<0||s.flow>1||!finite(s.hardness)||s.hardness<0||s.hardness>1){r.error="Brush diameter and spacing must be positive; opacity, flow and hardness must be in [0, 1].";return r;}
 for(const auto& p:points) if(!finite(p.x)||!finite(p.y)||!finite(p.pressure)||!finite(p.tilt_x)||!finite(p.tilt_y)||p.pressure<0||p.pressure>1){r.error="Stroke points must be finite and pressure must be in [0, 1].";return r;}
 if(max_dabs==0){r.error="The maximum dab count must be greater than zero.";return r;}
 const float step=std::max(s.diameter*s.spacing,0.001F);
 r.dabs.push_back(interpolate_dab(points.front(),points.front(),0,s));
 float distance_to_next=step;
 for(std::size_t i=1;i<points.size();++i){
  const auto& a=points[i-1]; const auto& b=points[i];
  const float dx=b.x-a.x,dy=b.y-a.y,length=std::sqrt(dx*dx+dy*dy);
  if(!finite(length)){r.error="Stroke segment length is not finite.";r.dabs.clear();return r;}
  if(length<=1.0e-6F) continue;
  float travelled=distance_to_next;
  while(travelled<=length){
   if(r.dabs.size()>=max_dabs){r.error="Stroke exceeds the configured dab limit.";r.dabs.clear();return r;}
   r.dabs.push_back(interpolate_dab(a,b,travelled/length,s)); travelled+=step;
  }
  distance_to_next=travelled-length;
 }
 r.success=true; return r;
}
} // namespace nova::painting
