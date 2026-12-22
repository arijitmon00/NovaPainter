#include "uv_mesh.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>
namespace nova::uv { namespace {
struct Edge { Vec2 a,b; };
bool near(float a,float b,float e){return std::abs(a-b)<=e;}
bool same_point(Vec2 a,Vec2 b,float e){return near(a.x,b.x,e)&&near(a.y,b.y,e);}
bool same_edge(Edge a,Edge b,float e){return (same_point(a.a,b.a,e)&&same_point(a.b,b.b,e))||(same_point(a.a,b.b,e)&&same_point(a.b,b.a,e));}
std::array<Edge,3> edges(const Triangle& t){return {{{t.a,t.b},{t.b,t.c},{t.c,t.a}}};}
Vec2 center(const Bounds& b){return {(b.min.x+b.max.x)*0.5F,(b.min.y+b.max.y)*0.5F};}
}
UvMesh::UvMesh(std::vector<Triangle> t):triangles_(std::move(t)){rebuild_islands();}
const std::vector<Triangle>& UvMesh::triangles()const noexcept{return triangles_;}
const std::vector<Island>& UvMesh::islands()const noexcept{return islands_;}
void UvMesh::recompute_bounds(Island& island){if(island.triangle_indices.empty()){island.bounds={};return;}const float inf=std::numeric_limits<float>::infinity();island.bounds={{inf,inf},{-inf,-inf}};for(auto i:island.triangle_indices){const auto& t=triangles_.at(i);for(auto p:{t.a,t.b,t.c}){island.bounds.min.x=std::min(island.bounds.min.x,p.x);island.bounds.min.y=std::min(island.bounds.min.y,p.y);island.bounds.max.x=std::max(island.bounds.max.x,p.x);island.bounds.max.y=std::max(island.bounds.max.y,p.y);}}}
void UvMesh::rebuild_islands(float e){if(!(e>=0)||!std::isfinite(e))throw std::invalid_argument("Invalid UV tolerance");islands_.clear();std::vector<std::size_t> p(triangles_.size());std::iota(p.begin(),p.end(),0);auto root=[&p](std::size_t x){while(p[x]!=x){p[x]=p[p[x]];x=p[x];}return x;};for(std::size_t i=0;i<triangles_.size();++i){auto a=edges(triangles_[i]);for(std::size_t j=i+1;j<triangles_.size();++j){auto b=edges(triangles_[j]);bool linked=false;for(const auto& x:a)for(const auto& y:b)linked=linked||same_edge(x,y,e);if(linked)p[root(j)]=root(i);}}std::vector<std::size_t> roots;for(std::size_t i=0;i<triangles_.size();++i){auto r=root(i);auto it=std::find(roots.begin(),roots.end(),r);if(it==roots.end()){roots.push_back(r);islands_.push_back({});it=std::prev(roots.end());}islands_[static_cast<std::size_t>(std::distance(roots.begin(),it))].triangle_indices.push_back(i);}for(auto& island:islands_)recompute_bounds(island);}
void UvMesh::apply_to_island(std::size_t i,const std::function<void(Vec2&)>& op){if(i>=islands_.size())throw std::out_of_range("UV island index");for(auto ti:islands_[i].triangle_indices){auto& t=triangles_[ti];op(t.a);op(t.b);op(t.c);}recompute_bounds(islands_[i]);}
void UvMesh::translate_island(std::size_t i,Vec2 d){apply_to_island(i,[d](Vec2& p){p.x+=d.x;p.y+=d.y;});}
void UvMesh::scale_island(std::size_t i,float f){if(!(f>0)||!std::isfinite(f))throw std::invalid_argument("Scale must be positive and finite");if(i>=islands_.size())throw std::out_of_range("UV island index");auto c=center(islands_[i].bounds);apply_to_island(i,[c,f](Vec2& p){p.x=c.x+(p.x-c.x)*f;p.y=c.y+(p.y-c.y)*f;});}
void UvMesh::rotate_island(std::size_t i,float r){if(i>=islands_.size())throw std::out_of_range("UV island index");auto c=center(islands_[i].bounds);float cs=std::cos(r),sn=std::sin(r);apply_to_island(i,[c,cs,sn](Vec2& p){float x=p.x-c.x,y=p.y-c.y;p.x=c.x+x*cs-y*sn;p.y=c.y+x*sn+y*cs;});}
bool UvMesh::pack(float pad){if(!(pad>=0)||pad>=0.5F||!std::isfinite(pad))return false;struct Item{std::size_t i;float w,h;};std::vector<Item> items;for(std::size_t i=0;i<islands_.size();++i){auto& b=islands_[i].bounds;items.push_back({i,b.max.x-b.min.x,b.max.y-b.min.y});}std::sort(items.begin(),items.end(),[](auto a,auto b){return a.h>b.h;});float x=pad,y=pad,row=0;for(auto item:items){float w=item.w+2*pad,h=item.h+2*pad;if(w>1||h>1)return false;if(x+w>1){x=pad;y+=row;row=0;}if(y+h>1)return false;auto old=islands_[item.i].bounds;translate_island(item.i,{x+pad-old.min.x,y+pad-old.min.y});x+=w;row=std::max(row,h);}return true;}
std::vector<OverlapPair> UvMesh::find_aabb_overlaps()const{std::vector<OverlapPair> out;for(std::size_t i=0;i<islands_.size();++i)for(std::size_t j=i+1;j<islands_.size();++j){auto& a=islands_[i].bounds;auto& b=islands_[j].bounds;if(a.min.x<b.max.x&&a.max.x>b.min.x&&a.min.y<b.max.y&&a.max.y>b.min.y)out.push_back({i,j});}return out;}
}
