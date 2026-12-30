// Low-density import of ordered, triangulated quad strips. Topology and
// vertex identity, not file names, coordinates or the exporter, identify bands.
#pragma once
#include "ImportCore.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <queue>
#include <set>

namespace amglb::fit {
using Ring=std::vector<uint32_t>;
using Quad=std::array<uint32_t,4>;
struct Band {
    std::vector<Ring> rows;
    uint32_t material=0;
    bool reverse=false,loop=false,capped=false;
};

// Reconstruct the perimeter in source winding. Accept either diagonal.
inline bool PairAt(const Part& p,size_t offset,uint32_t material,Quad& q){
    if(offset+1>=p.faces.size())return false;
    const auto& a=p.faces[offset];const auto& b=p.faces[offset+1];
    if(a.material!=material||b.material!=material)return false;
    // Do not turn a hard bend along the proposed diagonal into a smooth face.
    const auto normal=[&](const Face& f){
        return Cross(p.vertices[f.vertex[1]]-p.vertices[f.vertex[0]],
                     p.vertices[f.vertex[2]]-p.vertices[f.vertex[0]]);
    };
    const auto u=normal(a),v=normal(b);
    if(Dot(u,v)<.70710678*Length(u)*Length(v))return false;
    for(size_t i=0;i<3;++i)for(size_t j=0;j<3;++j)
        if(a.vertex[i]==b.vertex[(j+1)%3]&&a.vertex[(i+1)%3]==b.vertex[j]){
            size_t n=0;
            for(size_t k=0;k<3;++k){
                q[n++]=a.vertex[k];
                if(k==i)q[n++]=b.vertex[(j+2)%3];
            }
            return true;
        }
    return false;
}
inline bool ReadBand(const Part& p,size_t& offset,Band& band,std::vector<bool>& seen){
    band.material=p.faces[offset].material;
    Quad q,next;
    if(!PairAt(p,offset,band.material,q)||!PairAt(p,offset+2,band.material,next))return false;
    const auto shared=[&](uint32_t v){return std::find(next.begin(),next.end(),v)!=next.end();};
    if(!shared(q[2])||shared(q[0])||shared(q[1])==shared(q[3]))return false;
    band.reverse=shared(q[3]);
    if(band.reverse)std::swap(q[1],q[3]);
    Ring first,second;
    const auto begin=q;
    do{
        first.push_back(q[0]);second.push_back(q[3]);offset+=2;
        if(q[1]==begin[0]){
            if(q[2]!=begin[3])return false;
            break;
        }
        if(!PairAt(p,offset,band.material,next))return false;
        if(band.reverse)std::swap(next[1],next[3]);
        if(next[0]!=q[1]||next[3]!=q[2])return false;
        q=next;
    }while(true);
    const auto width=first.size();
    if(width<4)return false;
    const auto append=[&](const Ring& ring){
        for(auto v:ring){if(seen[v])return false;seen[v]=true;}
        band.rows.push_back(ring);return true;
    };
    if(!append(first)||!append(second))return false;
    // A complete row has exactly one side quad per incoming edge.
    while(PairAt(p,offset,band.material,q)&&q[0]==band.rows.back()[0]){
        const auto& row=band.rows.back();Ring out;
        for(size_t j=0;j<width;++j){
            if(!PairAt(p,offset,band.material,q))return false;
            if(band.reverse)std::swap(q[1],q[3]);
            if(q[0]!=row[j]||q[1]!=row[(j+1)%width]||(j&&q[3]!=next[2]))return false;
            out.push_back(q[3]);next=q;offset+=2;
        }
        if(q[2]!=out[0])return false;
        if(out==first){band.loop=true;return band.rows.size()>=4;}
        if(!append(out))return false;
    }
    // Only replace end caps that are complete, opposing quad strips.
    // An open pipe stays open. Unexpected connectivity falls back as a unit.
    if(offset==p.faces.size()||!seen[p.faces[offset].vertex[0]])return true;
    if(width<6||width%2)return false;
    const auto& last=band.rows.back();
    for(size_t j=0;j+1<width/2;++j){
        const size_t k=width-1-j;
        Quad ends[]={{first[j],first[k],first[k-1],first[j+1]},
                     {last[k],last[j],last[j+1],last[k-1]}};
        for(auto expected:ends){
            if(band.reverse)std::swap(expected[1],expected[3]);
            if(!PairAt(p,offset,band.material,q)||q!=expected)return false;
            offset+=2;
        }
    }
    band.capped=true;return true;
}

struct Interval {
    double error;
    size_t first,last,at;
    bool operator<(const Interval& other)const{
        if(error!=other.error)return error<other.error;
        return first>other.first;
    }
};
// Split at the largest distance from a chord across ALL parallel curves.
// This retains changes in pipe radius and orientation even on straight runs.
template<class Point>
std::vector<size_t> Samples(size_t n,size_t parallel,Point point,bool loop,bool even,
        size_t minimum,std::set<size_t> keep,double tolerance,size_t& work){
    keep.insert(0);if(!loop)keep.insert(n-1);
    std::priority_queue<Interval> queue;
    const auto add=[&](size_t a,size_t b){
        if(a+1>=b)return;
        Interval span{-1,a,b,(a+b)/2};
        const auto cost=(b-a-1)*parallel;
        if(cost>work)throw Error("Spline fitting reached its work limit.");
        work-=cost;
        for(size_t j=0;j<parallel;++j){
            const auto start=point(a,j),d=point(b%n,j)-start;
            const double d2=Dot(d,d);
            for(size_t i=a+1;i<b;++i){
                const auto v=point(i,j)-start;
                const auto delta=v-d*(d2>0?std::clamp(Dot(v,d)/d2,0.,1.):0.);
                const double err=Dot(delta,delta);
                if(err>span.error){span.error=err;span.at=i;}
            }
        }
        queue.push(span);
    };
    size_t previous=0;
    for(auto i:keep){add(previous,i);previous=i;}
    if(loop)add(previous,n);
    while(!queue.empty()){
        const auto span=queue.top();queue.pop();
        if(span.error<=tolerance*tolerance&&keep.size()>=minimum&&(!even||keep.size()%2==0))break;
        keep.insert(span.at);add(span.first,span.at);add(span.at,span.last);
    }
    return {keep.begin(),keep.end()};
}

inline bool Gentle(Vec3 a,Vec3 b,Vec3 c,double cosine){
    const auto in=b-a,out=c-b;
    const auto first=Length(in),second=Length(out);
    return first>0&&second>0&&Dot(in,out)>cosine*first*second;
}
// A regular round opening can be represented by a single four-CP smooth
// spline. Verify the actual samples in every section, including their phase.
// A cap instead needs multiple splines to bound each of its patches.
inline bool QuarterCircles(const Part& p,const Band& band,const std::set<size_t>& extrema){
    const size_t n=band.rows[0].size();
    if(band.capped||band.loop||n<8||n%4)return false;
    for(auto j:extrema)if(j%(n/4))return false;
    for(const auto& row:band.rows){
        const auto center=(p.vertices[row[0]]+p.vertices[row[n/2]])*.5;
        const auto a=p.vertices[row[0]]-center,b=p.vertices[row[n/4]]-center;
        const double radius=Length(a);
        if(!(radius>0)||std::abs(Length(b)-radius)>radius*.0001||
           std::abs(Dot(a,b))>radius*radius*.0001)return false;
        for(size_t j=0;j<n;++j){
            const double angle=6.283185307179586*static_cast<double>(j)/static_cast<double>(n);
            if(Length(p.vertices[row[j]]-center-a*std::cos(angle)-b*std::sin(angle))>radius*.0002)return false;
        }
    }
    return true;
}
inline void Rebuild(const Part& p,const Band& band,double tolerance,Part& out,size_t& work,bool omit){
    const auto h=band.rows.size(),w=band.rows[0].size();
    const auto point=[&](size_t i,size_t j){return p.vertices[band.rows[i][j]];};
    std::set<size_t> rows,cols;
    // Retain both ends of each bounding axis, including rotated parts.
    std::array<double,6> best{};std::array<std::pair<size_t,size_t>,6> where{};
    double diameter=0,travel=0;
    for(size_t i=0;i<h;++i)for(size_t j=0;j<w;++j){
        const auto v=point(i,j);
        const double values[]={v.x,-v.x,v.y,-v.y,v.z,-v.z};
        for(size_t k=0;k<6;++k)if((i==0&&j==0)||values[k]>best[k]){
            where[k]={i,j};best[k]=values[k];
        }
        diameter=std::max(diameter,Length(v-point(i,0)));
        travel=std::max(travel,Length(v-point(0,j)));
        // Keep genuine creases. Uniform coarse cross sections are retained.
        if(w>8&&!Gentle(point(i,(j+w-1)%w),v,point(i,(j+1)%w),.70710678))cols.insert(j);
        if((band.loop||(i&&i+1<h))&&!Gentle(point((i+h-1)%h,j),v,point((i+1)%h,j),.70710678))rows.insert(i);
    }
    for(const auto& at:where){rows.insert(at.first);cols.insert(at.second);}
    const double along=band.loop?travel:.25*std::min(travel,diameter*8);
    const auto r=Samples(h,w,point,band.loop,false,band.loop?6:2,rows,tolerance*along,work);
    const bool round=!omit&&QuarterCircles(p,band,cols);
    const auto c=round?std::vector<size_t>{0,w/4,w/2,3*w/4}:
        Samples(w,h,[&](size_t j,size_t i){return point(i,j);},true,band.capped,6,cols,tolerance*diameter,work);
    const auto base=static_cast<uint32_t>(out.vertices.size());
    const auto id=[&](size_t i,size_t j){return base+static_cast<uint32_t>((i%r.size())*c.size()+j%c.size());};
    const auto face=[&](uint32_t a,uint32_t b,uint32_t u,uint32_t v){
        Face f;f.count=4;f.material=band.material;f.vertex={a,b,u,v};
        if(band.reverse)std::swap(f.vertex[1],f.vertex[3]);
        out.faces.push_back(f);
    };
    for(size_t i=0;i<r.size();++i)for(size_t j=0;j<c.size();++j){
        const size_t y=r[i],x=c[j],left=(j+c.size()-1)%c.size(),before=(i+r.size()-1)%r.size();
        const auto v=point(y,x);
        out.vertices.push_back(v);
        if(band.loop||i+1<r.size())face(id(i,j),id(i,j+1),id(i+1,j+1),id(i+1,j));
        // Test both the authored turn and its reduced neighbors. Never round a
        // sharp corner, a rail entering a cap or the end of an open path.
        if(round||(c.size()>=6&&Gentle(point(y,(x+w-1)%w),v,point(y,(x+1)%w),.4)&&
           Gentle(point(y,c[left]),v,point(y,c[(j+1)%c.size()]),.1)))
            out.smoothTurns.push_back({id(i,left),id(i,j),id(i,j+1)});
        if((band.loop||(i&&i+1<r.size()))&&Gentle(point((y+h-1)%h,x),v,point((y+1)%h,x),.8)&&
           Gentle(point(r[before],x),v,point(r[(i+1)%r.size()],x),.1))
            out.smoothTurns.push_back({id(before,j),id(i,j),id(i+1,j)});
    }
    if(band.capped)for(size_t j=0;j+1<c.size()/2;++j){
        const auto k=c.size()-1-j,t=r.size()-1;
        face(id(0,j),id(0,k),id(0,k-1),id(0,j+1));
        face(id(t,k),id(t,j),id(t,j+1),id(t,k-1));
    }
}
// Exporters can reorder the triangles of a pipe. Start from an oriented
// boundary and follow adjacent sections. Proximity only proposes a rail.
// Both triangles of every side quad must exist with the original winding.
inline bool OpenPipe(const Part& p,Band& band){
    using Edge=std::pair<uint32_t,uint32_t>;
    std::map<Edge,uint32_t> opposite;
    std::vector<Ring> neighbors(p.vertices.size());
    band.material=p.faces.front().material;
    for(const auto& f:p.faces){
        if(f.material!=band.material)return false;
        for(size_t k=0;k<3;++k){
            const auto a=f.vertex[k],b=f.vertex[(k+1)%3];
            opposite[{a,b}]=f.vertex[(k+2)%3];
            neighbors[a].push_back(b);neighbors[b].push_back(a);
        }
    }
    std::map<uint32_t,uint32_t> boundary;
    for(const auto& item:opposite){
        const auto [a,b]=item.first;
        if(!opposite.count({b,a})&&!boundary.emplace(a,b).second)return false;
    }
    if(boundary.size()<12)return false;
    std::vector<bool> used(p.vertices.size());
    const auto start=boundary.begin()->first;
    Ring ring;
    for(auto v=start;!used[v];){
        ring.push_back(v);used[v]=true;
        if(!boundary.count(v))return false;
        v=boundary.at(v);
    }
    const size_t n=ring.size();
    if(n*2!=boundary.size()||p.faces.size()%(2*n))return false;
    band.rows.push_back(ring);
    const auto paired=[&](uint32_t a,uint32_t b,uint32_t c,uint32_t d){
        const auto first=opposite.find({a,b}),second=opposite.find({a,c});
        if(first==opposite.end()||first->second!=c||second==opposite.end()||second->second!=d)return false;
        const auto ab=p.vertices[b]-p.vertices[a],ac=p.vertices[c]-p.vertices[a],ad=p.vertices[d]-p.vertices[a];
        const auto u=Cross(ab,ac),v=Cross(ac,ad);
        return Dot(u,v)>=.70710678*Length(u)*Length(v);
    };
    for(size_t i=0;i<p.faces.size()/(2*n);++i){
        Ring next;
        for(auto v:ring){
            auto best=UINT32_MAX;double distance=0;
            for(auto u:neighbors[v])if(!used[u]){
                const auto d=p.vertices[v]-p.vertices[u];
                if(best==UINT32_MAX||Dot(d,d)<distance){best=u;distance=Dot(d,d);}
            }
            if(best==UINT32_MAX)return false;
            next.push_back(best);
        }
        for(size_t j=0;j<n;++j){
            const auto a=ring[j],b=ring[(j+1)%n],c=next[(j+1)%n],d=next[j];
            if(used[d]||!(paired(a,b,c,d)||paired(b,c,d,a)))return false;
            used[d]=true;
        }
        ring=std::move(next);band.rows.push_back(ring);
    }
    return true;
}
inline size_t FitPart(const Part& p,Part& out,double tolerance,size_t& work,bool omit){
    out.name=p.name;
    std::vector<bool> seen(p.vertices.size());
    size_t count=0,offset=0;
    while(offset<p.faces.size()){
        Band band;
        if(!ReadBand(p,offset,band,seen)){
            if(count||p.faces.empty())return 0;
            band=Band{};
            if(!OpenPipe(p,band))return 0;
            offset=p.faces.size();
        }
        if(!band.loop&&!band.capped&&band.rows.front().size()<6)return 0;
        Rebuild(p,band,tolerance,out,work,omit);++count;
    }
    return count;
}
}
