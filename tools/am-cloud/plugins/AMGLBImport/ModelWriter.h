// A:M 19.5 text model serialization. No live project or SDK handles are used.
#pragma once
#include "ImportCore.h"
#include "MaterialSurface.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <map>
#include <set>
#include <sstream>
#include <utility>

namespace amglb {
namespace mdl {
inline std::string Label(const std::string& text,const char* fallback){
    // Name= is a line in a tagged file. Keep the MultiByte host independent
    // of the GLB's encoding and do not allow user text to start another tag.
    auto name=SafeName(text.c_str(),fallback);
    for(auto& ch:name)if(ch=='='||ch=='&'||ch=='"')ch='_';
    return name;
}

inline void Surface(std::ostream& out,const Material& material){
    const auto surface=SurfaceForMaterial(material);
    out<<"DiffuseColor="<<std::lround(255*material.color[0])<<" "
       <<std::lround(255*material.color[1])<<" "<<std::lround(255*material.color[2])
       <<"\r\nDiffuseFalloff=100\r\nSpecularColor=255 255 255\r\n"
       <<"SpecularSize="<<100*surface.specularSize<<"\r\n"
       <<"SpecularIntensity="<<100*surface.specularIntensity<<"\r\n"
       <<"Reflectivity="<<100*surface.reflectivity<<"\r\n";
    if(surface.transparency>0)out<<"Transparency="<<100*surface.transparency<<"\r\n";
}

struct Corner { size_t cp; bool forward; };
}

// Serialize an already converted plan. Write the returned bytes in binary
// mode, since FileInfoPos includes each CRLF in the preceding model data.
inline std::string WriteModel(const Plan& plan,double scale,bool mirror,
                              const std::string& modelName="GLB Model"){
    if(plan.parts.empty()||!plan.outputQuads)throw Error("No four-sided patches to save.");
    std::ostringstream model,patches,groups,surfaces;
    for(auto* stream:{&model,&patches,&groups,&surfaces}){
        stream->imbue(std::locale::classic());
        stream->exceptions(std::ios::badbit|std::ios::failbit);
    }
    model<<"<MODELFILE>\r\nProductVersion=19.5\r\nRelease=19.5 PC\r\n"
           "<POSTEFFECTS>\r\n</POSTEFFECTS>\r\n<IMAGES>\r\n</IMAGES>\r\n"
           "<SOUNDS>\r\n</SOUNDS>\r\n<MATERIALS>\r\n</MATERIALS>\r\n"
           "<OBJECTS>\r\n<MODEL>\r\nName="<<mdl::Label(modelName,"GLB Model")
         <<"\r\n<MESH>\r\n"<<std::setprecision(9);
    size_t next=1,patchCount=0,materialCount=0;
    std::set<std::string> names;
    const auto groupName=[&](const std::string& name){
        auto unique=name;
        for(size_t i=2;!names.insert(unique).second;++i)unique=name+" ["+std::to_string(i)+"]";
        return unique;
    };
    for(const auto& part:plan.parts){
        const auto positions=PreparePositions(part,scale,mirror);
        const auto routing=RouteSplines(part);
        const auto first=next;
        std::vector<std::vector<size_t>> stacks(positions.size());
        std::map<std::pair<uint32_t,uint32_t>,mdl::Corner> outgoing;
        // Assign one record to each spline occurrence. Both directions of
        // an edge identify the CP on the spline that actually owns that edge.
        for(const auto& path:routing.paths){
            const auto n=path.vertex.size();
            for(size_t k=0;k<n;++k){
                const auto v=path.vertex[k];
                stacks.at(v).push_back(next+k);
                if(k+1<n||path.closed){
                    const auto j=(k+1)%n;
                    const auto w=path.vertex[j];
                    if(!outgoing.emplace(std::make_pair(v,w),mdl::Corner{next+k,true}).second||
                       !outgoing.emplace(std::make_pair(w,v),mdl::Corner{next+j,false}).second)
                        throw Error("Repeated spline edge in saved model.");
                }
            }
            next+=n;
        }
        size_t id=first;
        for(const auto& path:routing.paths){
            model<<"<SPLINE>\r\n";
            for(size_t k=0;k<path.vertex.size();++k,++id){
                const auto v=path.vertex[k];
                const bool smooth=!path.smooth.empty()&&path.smooth.at(k);
                const bool loop=path.closed&&k+1==path.vertex.size();
                model<<(262144+(smooth?1:0)+(loop?4:0));
                // In 19.5, earlier attached records point at the final CP
                // containing XYZ. Each occurrence has independent tangent flags.
                const auto head=stacks[v].back();
                if(id!=head)model<<" 1 "<<id<<" "<<head;
                else{
                    const auto& p=positions[v];
                    model<<" 0 "<<id<<" "<<p[0]<<" "<<p[1]<<" "<<p[2];
                }
                model<<" . .\r\n";
            }
            model<<"</SPLINE>\r\n";
        }
        for(const auto& face:part.faces){
            auto vertices=face.vertex;
            if(mirror)std::swap(vertices[1],vertices[3]);
            unsigned flags=0;
            std::array<size_t,4> corners{};
            for(size_t k=0;k<4;++k){
                const auto corner=outgoing.at({vertices[k],vertices[(k+1)%4]});
                corners[k]=corner.cp;
                if(corner.forward)flags|=8u<<k;
            }
            patches<<flags;
            for(auto cp:corners)patches<<" "<<cp;
            patches<<"\r\n";++patchCount;
        }

        const auto partName=mdl::Label(part.name,"Part");
        groups<<"<GROUP>\r\nName="<<groupName(partName)<<"\r\n<CPS>\r\n";
        for(size_t cp=first;cp<next;++cp)groups<<cp<<"\r\n";
        groups<<"</CPS>\r\n</GROUP>\r\n";
        if(!part.seamSource.empty()){
            std::vector<size_t> copies(stacks.size());
            for(auto source:part.seamSource)++copies.at(source);
            std::vector<size_t> ids;
            for(size_t v=0;v<stacks.size();++v)if(copies.at(part.seamSource.at(v))>1)
                ids.insert(ids.end(),stacks[v].begin(),stacks[v].end());
            if(!ids.empty()){
                groups<<"<GROUP>\r\nName="<<groupName(partName.substr(0,75)+" / Seam points")<<"\r\n<CPS>\r\n";
                std::sort(ids.begin(),ids.end());
                for(auto cp:ids)groups<<cp<<"\r\n";
                groups<<"</CPS>\r\n</GROUP>\r\n";
            }
        }
        for(const auto& group:GroupMaterials(part)){
            const auto& material=plan.materials.at(group.material);
            const auto name=partName.substr(0,35)+" / "+mdl::Label(material.name,"Material").substr(0,35)
                           +" ["+std::to_string(++materialCount)+"]";
            surfaces<<"<GROUP>\r\nName="<<groupName(name)<<"\r\n<CPS>\r\n";
            std::vector<size_t> ids;
            for(auto v:group.vertices){
                const auto& stack=stacks.at(v);
                ids.insert(ids.end(),stack.begin(),stack.end());
            }
            std::sort(ids.begin(),ids.end());
            for(auto cp:ids)surfaces<<cp<<"\r\n";
            surfaces<<"</CPS>\r\n";
            mdl::Surface(surfaces,material);
            surfaces<<"</GROUP>\r\n";
        }
    }
    if(patchCount!=plan.outputQuads)throw Error("Unexpected saved patch count.");
    model<<"<PATCHES>\r\n"<<patches.view()<<"</PATCHES>\r\n</MESH>\r\n<GROUPS>\r\n"
         <<groups.view()<<surfaces.view()<<"</GROUPS>\r\n";
    const auto offset=model.view().size();
    model<<"<FileInfo>\r\n</FileInfo>\r\n</MODEL>\r\n</OBJECTS>\r\n"
           "<ACTIONS>\r\n</ACTIONS>\r\n<CHOREOGRAPHIES>\r\n</CHOREOGRAPHIES>\r\n"
           "FileInfoPos="<<offset<<"\r\n</MODELFILE>\r\n";
    return std::move(model).str();
}
}
