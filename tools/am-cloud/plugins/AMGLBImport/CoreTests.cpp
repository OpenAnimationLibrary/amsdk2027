// Portable test driver; stdout is machine-readable summary, no A:M dependency.
#include "ImportCore.h"
#include "MaterialSurface.h"
#include "ModelWriter.h"
#include "SplineWalk.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <iomanip>
#include <set>
#include <algorithm>
namespace {
struct TestCP {
    uint32_t id;
    TestCP* next=nullptr;
    TestCP* prev=nullptr;
    bool tail=false;
    bool IsLoop() const {return tail;}
    TestCP* GetPrev() const {return prev;}
    TestCP* GetNext() const {
        if(tail)throw std::logic_error("Asked a closing CP for its successor.");
        return next;
    }
};
void CheckSplineTraversal(){
    TestCP a{1},b{2},c{3};a.next=&b;b.next=&c;
    const auto check=[&](bool closed,bool valid){
        std::vector<std::pair<uint32_t,uint32_t>> edges;
        size_t count=0;
        try{
            amglb::WalkSpline(&a,closed,[&](TestCP* cp){++count;return cp->id;},
                [&](uint32_t from,uint32_t to){edges.emplace_back(from,to);});
        }catch(const amglb::Error&){if(!valid)return;throw;}
        std::vector<std::pair<uint32_t,uint32_t>> expected={{1,2},{2,3}};
        if(closed)expected.emplace_back(3,1);
        if(!valid||count!=3||edges!=expected)throw amglb::Error("Invalid native spline traversal.");
    };
    check(false,true);check(true,false);
    c.tail=true;check(true,true);check(false,false);
    c.tail=false;c.next=&a;check(true,true);check(false,false);
    c.next=nullptr;a.prev=&c;check(true,true);
    c.next=&b;check(true,false);check(false,false);
}
}
int main(int argc,char** argv){
    try{
        if(argc==2&&std::string(argv[1])=="--walk"){CheckSplineTraversal();return 0;}
        if(argc<2||argc>7)throw amglb::Error("Expected GLB, optional target, omit/keep, part number, fit/plain and mdl/mirror.");
        amglb::ImportOptions options;
        if(argc>=3){size_t used=0;options.targetPatches=std::stoull(argv[2],&used);if(argv[2][used])throw amglb::Error("Invalid target.");}
        if(argc>=4){
            if(std::string(argv[3])=="omit")options.omitUnpaired=true;
            else if(std::string(argv[3])!="keep")throw amglb::Error("Invalid omission option.");
        }
        if(argc>=5)options.partNumber=std::stoull(argv[4]);
        if(argc>=6){
            options.fitSplines=std::string(argv[5])=="fit";
            if(!options.fitSplines&&std::string(argv[5])!="plain")throw amglb::Error("Invalid fitting option.");
        }
        std::ifstream input(argv[1],std::ios::binary);
        if(!input)throw amglb::Error("Cannot read fixture.");
        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(input)),{});
        const auto source=amglb::ReadGLB(bytes);auto plan=amglb::BuildImportPlan(source,options);
        const double scale=amglb::SuggestedScale(std::filesystem::path(argv[1]).stem().string());
        if(argc==7){
            const bool mirror=std::string(argv[6])=="mirror";
            if(!mirror&&std::string(argv[6])!="mdl")throw amglb::Error("Invalid model output option.");
            const auto bytesToSave=amglb::WriteModel(plan,scale,mirror,"Test <model>\nName=BOGUS");
            std::ofstream model;
            model.exceptions(std::ios::badbit|std::ios::failbit);
            model.open("fixture.mdl",std::ios::binary);
            model<<bytesToSave;model.close();
        }
        size_t sourceVertices=0;
        for(const auto& part:source.parts)sourceVertices+=part.vertices.size();
        size_t nativeContacts=0,controlPoints=0,smooth=0;
        size_t boundary=0,geometricBoundary=0,threeWay=0,highValence=0,splineCount=0,closed=0,materialGroups=0,seams=0,copies=0,components=0,largest=0;double area=0;
        std::map<uint32_t,size_t> materials;
        std::map<uint32_t,double> materialAreas;
        for(const auto& part:plan.parts){
            const auto positions=amglb::PreparePositions(part,scale,false);
            const auto mirrored=amglb::PreparePositions(part,scale,true);
            std::set<std::array<float,3>> seen;
            for(size_t i=0;i<positions.size();++i){
                auto flipped=positions[i];flipped[2]=-flipped[2];
                if(flipped!=mirrored.at(i))throw amglb::Error("Mirror Z changed another coordinate.");
                if(!part.seamSource.empty()&&part.seamSource[i]!=i)continue;
                if(!seen.insert(positions[i]).second)++nativeContacts;
            }
            std::map<std::pair<uint32_t,uint32_t>,int> edges;
            std::map<std::pair<uint32_t,uint32_t>,std::vector<size_t>> facesAt;
            std::map<std::pair<uint32_t,uint32_t>,std::set<std::pair<uint32_t,uint32_t>>> weldedEdges;
            std::vector<std::set<uint32_t>> neighbors(part.vertices.size());
            for(size_t face=0;face<part.faces.size();++face){const auto& f=part.faces[face];
                ++materials[f.material];
                if(f.count!=4)throw amglb::Error("Test found a non-quad.");
                for(size_t i=0;i<4;++i){auto a=f.vertex[i],b=f.vertex[(i+1)%4];if(a>b)std::swap(a,b);++edges[{a,b}];facesAt[{a,b}].push_back(face);neighbors[a].insert(b);neighbors[b].insert(a);}
                const auto a=part.vertices[f.vertex[0]],b=part.vertices[f.vertex[1]],c=part.vertices[f.vertex[2]],d=part.vertices[f.vertex[3]];
                const auto faceArea=(amglb::Length(amglb::Cross(b-a,c-a))+amglb::Length(amglb::Cross(c-a,d-a)))*.5;
                area+=faceArea;materialAreas[f.material]+=faceArea;
            }
            for(const auto& e:edges)if(e.second==1)++boundary;
            if(options.omitUnpaired){
                std::vector<std::vector<uint32_t>> outline(part.vertices.size());std::set<std::set<uint32_t>> intended;
                for(const auto& f:part.faces)intended.insert(std::set<uint32_t>(f.vertex.begin(),f.vertex.end()));
                for(const auto& e:edges)if(e.second==1){outline[e.first.first].push_back(e.first.second);outline[e.first.second].push_back(e.first.first);}
                std::set<uint32_t> checked;
                for(uint32_t v=0;v<outline.size();++v)if(!outline[v].empty()&&!checked.count(v)){
                    std::set<uint32_t> loop;std::vector<uint32_t> pending{v};
                    while(!pending.empty()){const auto n=pending.back();pending.pop_back();if(!loop.insert(n).second)continue;
                        if(outline[n].size()!=2)throw amglb::Error("Omission left a non-manifold boundary.");
                        for(auto next:outline[n])pending.push_back(next);
                    }
                    checked.insert(loop.begin(),loop.end());
                    if(loop.size()<=5&&!intended.count(loop))throw amglb::Error("Omission left a small loop that A:M could fill.");
                }
            }
            std::vector<std::vector<size_t>> adjacent(part.faces.size());
            for(const auto& e:facesAt)if(e.second.size()==2){adjacent[e.second[0]].push_back(e.second[1]);adjacent[e.second[1]].push_back(e.second[0]);}
            std::vector<bool> reached(part.faces.size(),false);
            for(size_t f=0;f<reached.size();++f)if(!reached[f]){
                ++components;size_t count=0;std::vector<size_t> pending{f};
                while(!pending.empty()){const auto next=pending.back();pending.pop_back();if(reached[next])continue;reached[next]=true;++count;for(auto n:adjacent[next])pending.push_back(n);}
                largest=std::max(largest,count);
            }
            for(const auto& e:edges){const auto [a,b]=e.first;
                auto original=e.first;if(!part.seamSource.empty())original=std::minmax(part.seamSource[a],part.seamSource[b]);
                weldedEdges[original].insert(e.first);
            }
            for(const auto& e:weldedEdges){
                size_t uses=0;for(const auto& edge:e.second)uses+=static_cast<size_t>(edges.at(edge));
                if(uses==1)++geometricBoundary;
                if(uses>2||e.second.size()>2)throw amglb::Error("Fallback duplicated a surface edge.");
                if(e.second.size()==2){++seams;for(const auto& edge:e.second)if(edges.at(edge)!=1)throw amglb::Error("Seam is not two matching boundaries.");}
            }
            for(size_t v=0;v<part.seamSource.size();++v)if(part.seamSource[v]!=v)++copies;
            const auto colorGroups=amglb::GroupMaterials(part);materialGroups+=colorGroups.size();
            std::vector<bool> colored(part.faces.size(),false);
            for(const auto& group:colorGroups){
                const std::set<uint32_t> selected(group.vertices.begin(),group.vertices.end());
                std::set<size_t> actualFaces;
                for(size_t i=0;i<part.faces.size();++i){const auto& face=part.faces[i];
                    if(std::all_of(face.vertex.begin(),face.vertex.end(),[&](uint32_t v){return selected.count(v)!=0;})){
                        if(face.material!=group.material)throw amglb::Error("Color group leaks onto another material.");
                        actualFaces.insert(i);colored[i]=true;
                    }
                }
                if(actualFaces.empty()||actualFaces!=std::set<size_t>(group.faces.begin(),group.faces.end()))throw amglb::Error("Color group coverage is incorrect.");
            }
            if(std::find(colored.begin(),colored.end(),false)!=colored.end())throw amglb::Error("A face is missing its color group.");
            const auto routing=amglb::RouteSplines(part);splineCount+=routing.paths.size();
            std::map<std::pair<uint32_t,uint32_t>,size_t> routed;
            std::map<std::pair<uint32_t,uint32_t>,size_t> edgeSpline;
            std::vector<size_t> occurrences(part.vertices.size());
            for(size_t pathIndex=0;pathIndex<routing.paths.size();++pathIndex){const auto& path=routing.paths[pathIndex];
                if(path.closed)++closed;
                controlPoints+=path.vertex.size();
                if(!path.smooth.empty()&&path.smooth.size()!=path.vertex.size())throw amglb::Error("Invalid turn mask.");
                smooth+=static_cast<size_t>(std::count(path.smooth.begin(),path.smooth.end(),true));
                std::set<uint32_t> seenOnPath;
                for(auto v:path.vertex){
                    if(!seenOnPath.insert(v).second)throw amglb::Error("Same-spline attachment in "+part.name);
                    ++occurrences.at(v);
                }
                for(size_t k=0;k+1<path.vertex.size();++k){const auto edge=std::minmax(path.vertex[k],path.vertex[k+1]);++routed[edge];edgeSpline[edge]=pathIndex;}
                if(path.closed){const auto edge=std::minmax(path.vertex.back(),path.vertex.front());++routed[edge];edgeSpline[edge]=pathIndex;}
            }
            if(routed.size()!=edges.size())throw amglb::Error("Routing added or omitted an edge.");
            for(const auto& e:edges)if(routed.at(e.first)!=1)throw amglb::Error("Routing duplicated an edge.");
            for(const auto& face:part.faces){std::set<size_t> boundarySplines;
                for(size_t k=0;k<4;++k)boundarySplines.insert(edgeSpline.at(std::minmax(face.vertex[k],face.vertex[(k+1)%4])));
                if(boundarySplines.size()<2)throw amglb::Error("A quad is bounded by only one spline: "+part.name);
            }
            for(size_t v=0;v<neighbors.size();++v){
                const auto degree=neighbors[v].size();
                if(occurrences[v]!=routing.occurrences.at(v))throw amglb::Error("Incorrect planned attachment size.");
                if(degree==3){++threeWay;if(occurrences[v]!=2)throw amglb::Error("Three-way center has more than two spline CPs.");}
                if(degree==4&&occurrences[v]!=2)throw amglb::Error("Four-way crossing has more than two spline CPs.");
                if(degree>4||occurrences[v]>2)throw amglb::Error("Test found a junction exceeding two splines.");
            }
        }
        if(seams!=plan.seamEdges||copies!=plan.seamCopies||boundary!=geometricBoundary+2*seams)
            throw amglb::Error("Fallback seam reporting does not match actual topology.");
        std::cout<<std::setprecision(12)<<"{\"triangles\":"<<plan.inputTriangles<<",\"quads\":"<<plan.outputQuads
            <<",\"source_vertices\":"<<sourceVertices
            <<",\"cm_per_unit\":"<<scale<<",\"native_contacts\":"<<nativeContacts<<",\"control_points\":"<<controlPoints
            <<",\"smooth\":"<<smooth<<",\"fitted_shells\":"<<plan.fittedShells<<",\"fitted_quads\":"<<plan.fittedQuads
            <<",\"curved_pairs\":"<<plan.curvedPairs<<",\"paired\":"<<plan.pairedQuads<<",\"subdivided\":"<<plan.subdividedComponents
            <<",\"target\":"<<plan.targetPatches<<",\"reduced_triangles\":"<<plan.reducedTriangles<<",\"omitted_triangles\":"<<plan.omittedTriangles<<",\"omitted_parts\":"<<plan.omittedParts<<",\"density_attempts\":"<<plan.densityAttempts
            <<",\"density_target_met\":"<<(!plan.targetPatches||plan.outputQuads<=plan.targetPatches?"true":"false")
            <<",\"parts\":"<<plan.parts.size()<<",\"vertices\":"<<plan.vertices<<",\"boundary\":"<<boundary
            <<",\"geometric_boundary\":"<<geometricBoundary<<",\"seamed_parts\":"<<plan.seamedParts<<",\"seam_edges\":"<<seams<<",\"seam_copies\":"<<copies
            <<",\"surface_components\":"<<components<<",\"largest_component\":"<<largest
            <<",\"material_groups\":"<<materialGroups<<",\"three_way\":"<<threeWay<<",\"high_valence\":"<<highValence<<",\"splines\":"<<splineCount<<",\"closed_splines\":"<<closed
            <<",\"area\":"<<area<<",\"min\":["<<plan.minimum.x<<","<<plan.minimum.y<<","<<plan.minimum.z
            <<"],\"max\":["<<plan.maximum.x<<","<<plan.maximum.y<<","<<plan.maximum.z<<"],\"materials\":[";
        bool first=true;
        for(const auto& item:materials){if(!first)std::cout<<',';first=false;const auto& m=plan.materials[item.first];
            std::cout<<"{\"faces\":"<<item.second<<",\"rgba\":["<<m.color[0]<<','<<m.color[1]<<','<<m.color[2]<<','<<m.color[3]<<"]}";
        }
        std::cout<<"],\"material_areas\":[";first=true;
        for(const auto& item:materialAreas){if(!first)std::cout<<',';first=false;std::cout<<item.second;}
        std::cout<<"],\"surface_fractions\":[";first=true;
        for(const auto& item:materials){if(!first)std::cout<<',';first=false;
            const auto surface=amglb::SurfaceForMaterial(plan.materials[item.first]);
            std::cout<<"{\"specular_size\":"<<surface.specularSize<<",\"specular_intensity\":"<<surface.specularIntensity
                <<",\"reflectivity\":"<<surface.reflectivity<<",\"transparency\":"<<surface.transparency<<'}';
        }
        std::cout<<"]}\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
