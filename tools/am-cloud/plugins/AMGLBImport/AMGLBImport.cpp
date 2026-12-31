// AMGLBImport 0.1.12. Developed for Rodney Baker with OpenAI Codex assistance.
#include "StdAfx.h"
#include "ImportCore.h"
#include "MaterialSurface.h"
#include "ModelWriter.h"
#include "SplineWalk.h"
#include "resource.h"
#include "SDK/Entry.h"
#include "SDK/HModel.h"
#include "SDK/HProject.h"
#include "SDK/HPropert.h"
#include "RGBFloat.h"
#include "HashTime.h"
#include "SDK/HPatch.h"
#include "SDK/HCP.h"
#include "SDK/Misc.h"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <locale>
#include <map>
#include <set>
#include <sstream>

CPluginApp theApp;
namespace {
// One small, unbuffered application log per import. Never log the input
// path, mesh names, positions or host pointers. Do not run from DllMain.
class ImportTrace {
    HANDLE file=INVALID_HANDLE_VALUE;
public:
    ImportTrace() noexcept {
        wchar_t temp[MAX_PATH]={},path[MAX_PATH]={};
        const auto n=GetTempPathW(_countof(temp),temp);
        if(!n||n>=_countof(temp))return;
        if(_snwprintf_s(path,_countof(path),_TRUNCATE,L"%lsAMGLBImport-0.1.12-%lu-%llu.log",
            temp,GetCurrentProcessId(),GetTickCount64())<0)return;
        file=CreateFileW(path,GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    }
    ImportTrace(const ImportTrace&)=delete;
    ImportTrace& operator=(const ImportTrace&)=delete;
    ~ImportTrace(){if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);}
    void mark(const char* stage,size_t index=0,size_t count=0) const noexcept {
        if(file==INVALID_HANDLE_VALUE)return;
        char line[160];
        const int length=std::snprintf(line,sizeof(line),"%llu %s %zu %zu\r\n",GetTickCount64(),stage,index,count);
        DWORD written=0;
        if(length>0&&static_cast<size_t>(length)<sizeof(line))
            WriteFile(file,line,static_cast<DWORD>(length),&written,nullptr);
    }
};
constexpr ObjectType Contexts[]={HOT_OBJECTS,HOT_MODEL,HOT_GROUP};
bool ContextOK(HTreeObject* object,uint32_t index){
    if(!object||index>=_countof(Contexts)||object->GetObjectType()!=Contexts[index])return false;
    if(index==0)return true;
    auto* parent=object;
    for(size_t depth=0;parent&&depth<64;++depth,parent=parent->GetParent())
        if(parent->GetObjectType()==HOT_MODEL){auto* model=parent->GetAnimObject();return model&&model->IsCache();}
    return false;
}
class ImportDialog final:public CDialog {
    const amglb::Plan& source;
    const ImportTrace& trace;
    bool initialized=false,dirty=true;
public:
    amglb::Plan plan;
    double scale;
    bool mirror=false,openView=false,direct=false;
    size_t partNumber=0,controlPoints=0;
    ImportDialog(const amglb::Plan& p,double suggestedScale,const ImportTrace& log)
        :CDialog(IDD_IMPORT,CWnd::FromHandle(GetMainApplicationWnd())),source(p),trace(log),scale(suggestedScale){}
protected:
    BOOL OnInitDialog() override {
        CDialog::OnInitDialog();
        trace.mark("InitDialog");
        for(int id:{IDC_PART,IDC_TARGET,IDC_FIT_SPLINES,IDC_OMIT,IDC_SCALE,IDC_MIRROR,IDC_SUMMARY,
                    IDC_DIRECT,IDC_OPEN_VIEW,IDC_DIMENSIONS,IDOK,IDCANCEL})
            if(!::GetDlgItem(m_hWnd,id)){trace.mark("MissingControl",static_cast<size_t>(id));EndDialog(IDABORT);return FALSE;}
        CString initial;initial.Format("%.0f",scale);
        SetDlgItemText(IDC_SCALE,initial);
        const bool dense=source.inputTriangles>10000;
        SetDlgItemText(IDC_TARGET,dense?"7000":"0");
        CheckDlgButton(IDC_FIT_SPLINES,dense?BST_CHECKED:BST_UNCHECKED);
        if(scale==1)SetDlgItemText(IDC_UNIT_HINT,"The _cm filename suffix suggests 1 cm per unit. Adjust the scale if needed.");
        SendDlgItemMessage(IDC_SCALE,EM_SETLIMITTEXT,32);
        SendDlgItemMessage(IDC_TARGET,EM_SETLIMITTEXT,6);
        CheckDlgButton(IDC_OPEN_VIEW,BST_UNCHECKED);
        for(size_t i=0;i<=source.parts.size();++i){
            const char* label=i?source.parts[i-1].name.c_str():"All parts";
            if(SendDlgItemMessage(IDC_PART,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label))!=static_cast<LRESULT>(i)){
                EndDialog(IDABORT);return FALSE;
            }
        }
        SendDlgItemMessage(IDC_PART,CB_SETCURSEL,0);
        ::EnableWindow(::GetDlgItem(m_hWnd,IDC_PART),source.parts.size()>1);
        initialized=true;UpdatePreview();return TRUE;
    }
    BOOL OnCommand(WPARAM wParam,LPARAM lParam) override {
        const auto id=LOWORD(wParam),notification=HIWORD(wParam);
        if(initialized&&id==IDC_DIRECT&&notification==BN_CLICKED){Accept(true);return TRUE;}
        if(initialized&&id==IDC_PREVIEW&&notification==BN_CLICKED){UpdatePreview();return TRUE;}
        if(initialized&&id==IDC_PART&&notification==CBN_SELCHANGE){UpdatePreview();return TRUE;}
        if(initialized&&id==IDC_SCALE&&notification==EN_CHANGE){UpdateScale();return TRUE;}
        if(initialized&&id==IDC_FIT_SPLINES&&notification==BN_CLICKED){
            CString target;GetDlgItemText(IDC_TARGET,target);
            if(target=="0"&&IsDlgButtonChecked(IDC_FIT_SPLINES)==BST_CHECKED)SetDlgItemText(IDC_TARGET,"7000");
            UpdatePreview();return TRUE;
        }
        if(initialized&&((id==IDC_TARGET&&notification==EN_CHANGE)||(id==IDC_OMIT&&notification==BN_CLICKED))){
            dirty=true;UpdateScale();
            SetDlgItemText(IDC_SUMMARY,"Options changed. Click Update preview to calculate the new patch count and omitted regions.");
        }
        return CDialog::OnCommand(wParam,lParam);
    }
    // Scaling and mirroring leave topology unchanged. Reuse the last valid bounds.
    bool UpdateScale(){
        CString value;GetDlgItemText(IDC_SCALE,value);
        std::istringstream input(value.GetString());input.imbue(std::locale::classic());
        input>>scale;const bool parsed=bool(input);input>>std::ws;
        bool valid=parsed&&input.eof()&&std::isfinite(scale)&&scale>=.001&&scale<=100000;
        std::ostringstream dimensions;dimensions.imbue(std::locale::classic());
        if(!valid)dimensions<<"Enter 0.001 to 100000 cm per unit using a decimal point.";
        else if(!dirty&&plan.outputQuads){
            const auto lo=plan.minimum*scale,hi=plan.maximum*scale;
            if(std::max({-lo.x,-lo.y,-lo.z,hi.x,hi.y,hi.z})>1000000){
                dimensions<<"Scaled coordinates exceed 1,000,000 cm. Reduce the scale.";
                valid=false;
            }else{
                const auto size=hi-lo;
                dimensions<<"Dimensions (X, Y, Z)  "<<size.x<<" x "<<size.y<<" x "<<size.z<<" cm";
            }
        }
        SetDlgItemText(IDC_DIMENSIONS,dimensions.str().c_str());
        const bool ready=valid&&!dirty&&plan.outputQuads!=0;
        ::EnableWindow(::GetDlgItem(m_hWnd,IDOK),ready);
        ::EnableWindow(::GetDlgItem(m_hWnd,IDC_DIRECT),ready);
        return ready;
    }
    void UpdatePreview(){
        dirty=true;UpdateScale();
        CString value;GetDlgItemText(IDC_TARGET,value);
        std::istringstream input(value.GetString());input.imbue(std::locale::classic());amglb::ImportOptions options;
        input>>options.targetPatches;const bool parsed=bool(input);input>>std::ws;
        if(!parsed||!input.eof()||options.targetPatches>amglb::MaxOutputQuads){
            SetDlgItemText(IDC_SUMMARY,"Enter a target patch count from 0 to 100000. Zero preserves full density.");return;
        }
        options.omitUnpaired=IsDlgButtonChecked(IDC_OMIT)==BST_CHECKED;
        if(!options.targetPatches)CheckDlgButton(IDC_FIT_SPLINES,BST_UNCHECKED);
        options.fitSplines=IsDlgButtonChecked(IDC_FIT_SPLINES)==BST_CHECKED;
        const auto selection=SendDlgItemMessage(IDC_PART,CB_GETCURSEL);
        if(selection<0||static_cast<size_t>(selection)>source.parts.size()){
            SetDlgItemText(IDC_SUMMARY,"Choose a part to import.");return;
        }
        options.partNumber=partNumber=static_cast<size_t>(selection);
        size_t smooth=0;controlPoints=0;
        try{
            CWaitCursor busy;
            trace.mark("BuildPlan",partNumber,options.targetPatches);
            trace.mark("Options",options.fitSplines,options.omitUnpaired);
            plan={};
            plan=amglb::BuildImportPlan(source,options);
            trace.mark("RoutePreview",plan.parts.size(),plan.outputQuads);
            for(const auto& part:plan.parts){
                const auto routing=amglb::RouteSplines(part);
                for(const auto& path:routing.paths){
                    controlPoints+=path.vertex.size();
                    smooth+=static_cast<size_t>(std::count(path.smooth.begin(),path.smooth.end(),true));
                }
            }
        }
        catch(const std::exception& e){trace.mark("PreviewFailed");SetDlgItemText(IDC_SUMMARY,(std::string("Preview unavailable: ")+e.what()+"\r\n\r\nAdjust the options and update the preview.").c_str());return;}
        std::ostringstream s;s.imbue(std::locale::classic());
        if(partNumber)s<<"Only "<<source.parts[partNumber-1].name<<" at its original world position.\r\n";
        s<<plan.parts.size()<<" of "<<(partNumber?1:source.parts.size())<<" selected parts retained; "<<plan.inputTriangles<<" source triangles\r\n";
        s<<plan.outputQuads<<" patches, "<<controlPoints<<" spline CPs ("<<smooth<<" smooth), "<<plan.vertices<<" mesh vertices\r\n";
        if(options.targetPatches)s<<"Target: "<<options.targetPatches<<(plan.outputQuads>options.targetPatches?" exceeded. ":" met. ")<<plan.reducedTriangles<<" source triangles reduced.\r\n";
        if(options.fitSplines)s<<plan.fittedShells<<" ring surfaces fitted to "<<plan.fittedQuads<<" patches. Smooth curves approximate the source.\r\n";
        if(options.omitUnpaired)s<<"Omitted "<<plan.omittedTriangles<<" unpaired triangles and "<<plan.omittedParts<<" empty parts. Omitted surfaces remain holes.\r\n";
        if(plan.fittedQuads!=plan.outputQuads)s<<plan.pairedQuads<<" triangle pairs reconstructed ("<<plan.curvedPairs<<" curved); "<<plan.subdividedComponents<<" regions subdivided\r\n";
        s<<"Creates a new editable model with basic colors.\r\n";
        s<<"\r\nFour-sided patches only. Each CP attachment uses at most two splines. Part selection groups have no surface overrides.\r\n";
        if(plan.seamCopies)s<<"\r\nTopology fallback/cutouts: "<<plan.seamEdges<<" unwelded seam edges in "<<plan.seamedParts
            <<" parts ("<<plan.seamCopies<<" separate vertex copies). Surfaces meet in place, but seam sides move separately when edited. See each part's Seam points selection group.\r\n";
        for(const auto& note:plan.notes)s<<"\r\n"<<note;
        if(!plan.outputQuads)s<<"\r\nNo four-point patches remain. Disable omission or adjust density to retain geometry.";
        SetDlgItemText(IDC_SUMMARY,s.str().c_str());dirty=false;UpdateScale();
        trace.mark("PreviewReady",plan.outputQuads,controlPoints);
    }
    void OnOK() override {Accept(false);}
    void Accept(bool live){
        if(dirty||static_cast<size_t>(SendDlgItemMessage(IDC_PART,CB_GETCURSEL))!=partNumber){UpdatePreview();return;}
        if(!UpdateScale())return;
        if(live){
            CString warning;
            warning.Format("Direct import can close A:M and lose unsaved work. This will create %zu patches and %zu spline control points in the project.\n\nChoose No to return to Save MDL. Continue with direct import?",plan.outputQuads,controlPoints);
            if(AfxMessageBox(warning,MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)return;
        }
        direct=live;openView=live&&IsDlgButtonChecked(IDC_OPEN_VIEW)==BST_CHECKED;
        mirror=IsDlgButtonChecked(IDC_MIRROR)==BST_CHECKED;
        trace.mark(live?"DirectSelected":"SaveSelected",partNumber,plan.outputQuads);
        initialized=false;CDialog::OnOK();
    }
    void OnCancel() override {initialized=false;CDialog::OnCancel();}
};
using Point=std::array<float,3>;
using Quad=std::array<uint32_t,4>;
Point Position(const Vector& p){return {p.x,p.y,p.z};}
struct PreparedPart {
    std::vector<Vector> vertices;
    amglb::SplinePlan routing;
    std::vector<amglb::MaterialGroup> materials;
};
PreparedPart Prepare(const amglb::Part& part,double scale,bool mirror){
    PreparedPart out;out.vertices.reserve(part.vertices.size());
    try{
        for(const auto& p:amglb::PreparePositions(part,scale,mirror))out.vertices.emplace_back(p[0],p[1],p[2]);
    }catch(const amglb::Error& e){throw amglb::Error("Part '"+part.name+"': "+e.what());}
    out.routing=amglb::RouteSplines(part);out.materials=amglb::GroupMaterials(part);
    return out;
}
void SetFloat(HFloatProperty* property,double value){
    if(!property)throw amglb::Error("A:M returned a missing surface property.");
    property->SetNull(FALSE);property->StoreValue(Time(0),static_cast<float>(value),FALSE);
}
void SetPercentage(HFloatProperty* property,double fraction){
    if(!std::isfinite(fraction)||fraction<0||fraction>1)
        throw amglb::Error("Material percentage is outside the supported range.");
    SetFloat(property,fraction);
    const auto stored=property->GetValue(Time(0));
    if(!std::isfinite(stored)||std::abs(stored-fraction)>1e-5)
        throw amglb::Error("A:M did not retain a material percentage.");
}
void SetColor(HColorProperty* property,const RGBFloat& value){
    if(!property)throw amglb::Error("A:M returned a missing surface color.");
    property->SetNull(FALSE);property->StoreValue(Time(0),value,FALSE);
}
void ApplyMaterial(HGroup* group,const amglb::Material& m){
    // HPatch::GetAttr() is a nullable read of existing attributes, not a surface
    // allocator. A:M applies the persistent HGroup surface to its member patches.
    auto* attr=group->GetAttr();if(!attr)throw amglb::Error("A:M returned a missing material-group surface.");
    attr->SetNull(FALSE);
    SetColor(attr->GetDiffuseColor(),RGBFloat(static_cast<float>(m.color[0]),static_cast<float>(m.color[1]),static_cast<float>(m.color[2])));
    SetColor(attr->GetSpecularColor(),RGBFloat(1.F));
    SetFloat(attr->GetDiffuseFallOff(),1);SetFloat(attr->GetAmbiance(),0);
    SetFloat(attr->GetRoughness(),0);SetFloat(attr->GetRoughnessScale(),0);
    const auto surface=amglb::SurfaceForMaterial(m);
    SetPercentage(attr->GetSpecularSize(),surface.specularSize);SetPercentage(attr->GetSpecularIntensity(),surface.specularIntensity);
    SetPercentage(attr->GetReflectivity(),surface.reflectivity);SetPercentage(attr->GetTransparency(),surface.transparency);
    SetFloat(attr->GetRefraction(),1);
    group->OnModified();
}
struct ExpectedPatch { uint32_t material;amglb::Vec3 normal;std::string partName; };
struct NativeMaterialGroup {
    std::string partName;
    uint32_t material;
    std::vector<uint32_t> heads;
    std::vector<Quad> faces;
};
void AddGroupPoints(HGroup* group,const std::vector<HCP*>& points){
    for(auto* cp:points)if(!cp||(!group->AddCP(cp)&&!group->IsCPInGroup(cp)))
        throw amglb::Error("A:M could not populate a group.");
}
HCP* RequireHead(HCP* cp){
    auto* head=cp?cp->GetHead():nullptr;
    if(!head)throw amglb::Error("A:M returned a missing control point or attachment head.");
    return head;
}
struct NativePlan {
    std::map<Quad,ExpectedPatch> patches;
    std::map<uint32_t,std::pair<Point,size_t>> vertices;
    std::set<std::pair<uint32_t,uint32_t>> edges;
    std::vector<HGroup*> groups;
    std::vector<NativeMaterialGroup> materialGroups;
    std::set<HSpline*> closed;
};
void CreatePart(HModelCache* model,const amglb::Part& part,const PreparedPart& prepared,bool mirror,
                NativePlan& expected,const ImportTrace& trace,size_t number){
    std::vector<HCP*> heads(part.vertices.size(),nullptr);
    std::vector<std::pair<uint32_t,HCP*>> occurrences;
    trace.mark("CreateSplines",number,prepared.routing.paths.size());
    size_t pathNumber=0;
    for(const auto& path:prepared.routing.paths){
        ++pathNumber;
        const bool log=pathNumber==1||pathNumber%64==0||path.vertex.size()>256;
        if(log)trace.mark("StartSpline",pathNumber,path.vertex.size());
        Vector first=prepared.vertices[path.vertex[0]],second=prepared.vertices[path.vertex[1]];
        auto* spline=model->StartSpline(&first,&second);if(!spline)throw amglb::Error("A:M could not create a spline.");
        auto* one=spline->GetHeadCP();auto* two=one?one->GetNext():nullptr;
        if(!one||!two)throw amglb::Error("A:M returned an incomplete spline.");
        const auto offset=occurrences.size();
        occurrences.emplace_back(path.vertex[0],one);occurrences.emplace_back(path.vertex[1],two);
        for(size_t k=2;k<path.vertex.size();++k){auto* cp=spline->CreateCPAtTail(prepared.vertices[path.vertex[k]]);
            if(!cp)throw amglb::Error("A:M could not create a control point.");
            occurrences.emplace_back(path.vertex[k],cp);
        }
        if(path.closed){
            if(log)trace.mark("CloseSpline",number,pathNumber);
            spline->MakeLooped(TRUE);
            auto* tail=occurrences.back().second;
            if(!tail->IsLoop()&&one->GetPrev()!=tail)throw amglb::Error("A:M did not close a planned spline.");
            expected.closed.insert(spline);
        }
        // A smooth turn can require both neighbors. Finish the path first.
        if(log)trace.mark("SplineTurns",number,pathNumber);
        for(size_t k=0;k<path.vertex.size();++k){
            auto* cp=occurrences[offset+k].second;
            if(!path.smooth.empty()&&path.smooth.at(k))cp->SetSmooth();
            else cp->SetPeaked();
        }
    }
    trace.mark("AttachCPs",number,occurrences.size());
    size_t attachment=0;
    for(const auto& occurrence:occurrences){auto*& head=heads[occurrence.first];
        if(!head)head=occurrence.second;
        // AttachCPs TRUE means the second CP was deleted (SDK Grid contract),
        // not success. Closed paths are already looped, so no deletion is planned.
        else{
            if(attachment++%256==0)trace.mark("AttachPair",number,attachment);
            auto* spline=head->GetSpline();
            auto* other=occurrence.second->GetSpline();
            if(!spline||!other||spline==other)throw amglb::Error("Invalid or same-spline attachment.");
            if(model->AttachCPs(head,occurrence.second))throw amglb::Error("A:M unexpectedly merged spline control points.");
            head=RequireHead(head);
            if(head!=RequireHead(occurrence.second))throw amglb::Error("A:M did not attach the planned control points.");
        }
    }
    trace.mark("CheckHeads",number,heads.size());
    for(size_t v=0;v<heads.size();++v){
        if(!heads[v])throw amglb::Error("A:M omitted a planned vertex.");
        heads[v]=RequireHead(heads[v]);
        if(!expected.vertices.emplace(heads[v]->GetID(),std::make_pair(Position(prepared.vertices[v]),prepared.routing.occurrences[v])).second)
            throw amglb::Error("A:M unexpectedly welded separate vertices.");
    }
    for(const auto& f:part.faces){Quad key;std::array<amglb::Vec3,4> p;
        for(size_t k=0;k<4;++k){key[k]=heads[f.vertex[k]]->GetID();const auto& v=prepared.vertices[f.vertex[k]];p[k]={v.x,v.y,v.z};}
        for(size_t k=0;k<4;++k)expected.edges.insert(std::minmax(key[k],key[(k+1)%4]));
        auto normal=amglb::Unit(amglb::Cross(p[1]-p[0],p[2]-p[0])+amglb::Cross(p[2]-p[0],p[3]-p[0]));
        if(mirror)normal=normal*-1;
        std::sort(key.begin(),key.end());
        if(!expected.patches.emplace(key,ExpectedPatch{f.material,normal,part.name}).second)throw amglb::Error("Duplicate native patch identity.");
    }
    std::vector<std::vector<HCP*>> stacks(heads.size());std::vector<HCP*> allPoints;
    for(const auto& occurrence:occurrences){stacks[occurrence.first].push_back(occurrence.second);allPoints.push_back(occurrence.second);}
    for(const auto& source:prepared.materials){
        NativeMaterialGroup material;material.partName=part.name;material.material=source.material;
        // Reacquire the complete stack after patch discovery. A patch may
        // reference either spline's CP at a shared vertex.
        for(auto v:source.vertices)material.heads.push_back(heads.at(v)->GetID());
        for(auto i:source.faces){Quad corners;
            for(size_t k=0;k<4;++k)corners[k]=heads[part.faces[i].vertex[k]]->GetID();
            std::sort(corners.begin(),corners.end());material.faces.push_back(corners);
        }
        expected.materialGroups.push_back(std::move(material));
    }
    // Part selection groups have no surface override. Separate material groups
    // will cover only patches with the matching source material.
    trace.mark("PartGroup",number,allPoints.size());
    auto* group=model->CreateGroup(part.name.c_str());if(!group)throw amglb::Error("A:M could not create a named selection group.");
    AddGroupPoints(group,allPoints);
    if(auto* attr=group->GetAttr()){attr->SetNullable(TRUE);attr->SetNull(TRUE);}
    expected.groups.push_back(group);
    if(!part.seamSource.empty()){
        std::vector<size_t> copies(heads.size());for(auto source:part.seamSource)++copies[source];
        std::vector<HCP*> points;
        for(size_t v=0;v<stacks.size();++v)if(copies[part.seamSource[v]]>1)points.insert(points.end(),stacks[v].begin(),stacks[v].end());
        if(!points.empty()){
            trace.mark("SeamGroup",number,points.size());
            auto* seams=model->CreateGroup((part.name.substr(0,75)+" / Seam points").c_str());
            if(!seams)throw amglb::Error("A:M could not create a seam selection group.");
            AddGroupPoints(seams,points);
            if(auto* attr=seams->GetAttr()){attr->SetNullable(TRUE);attr->SetNull(TRUE);}
            expected.groups.push_back(seams);
        }
    }
}
Quad PatchKey(HPatch* patch){
    if(!patch)throw amglb::Error("A:M returned a missing patch.");
    if(patch->GetNumPoints()!=4)throw amglb::Error("A:M discovered a non-quad patch. Colors were not assigned to it.");
    HCP* corners[]={patch->GetCP1(),patch->GetCP2(),patch->GetCP3(),patch->GetCP4()};Quad key;
    for(size_t k=0;k<4;++k)key[k]=RequireHead(corners[k])->GetID();
    std::sort(key.begin(),key.end());return key;
}
using LiveStacks=std::map<uint32_t,std::vector<HCP*>>;
LiveStacks CheckMesh(HModelCache* model,const NativePlan& expected){
    std::set<HSpline*> splines;LiveStacks stacks;
    std::multiset<std::pair<uint32_t,uint32_t>> actualEdges;
    size_t total=0;
    for(auto* spline=model->GetHeadSpline();spline;spline=spline->GetNextSpline()){
        if(!splines.insert(spline).second||splines.size()>amglb::MaxOutputQuads*4)throw amglb::Error("Unexpected native spline structure.");
        amglb::WalkSpline(spline->GetHeadCP(),expected.closed.count(spline)!=0,[&](HCP* cp){
            if(++total>amglb::MaxOutputQuads*8)throw amglb::Error("Unexpected native control point count.");
            auto* head=RequireHead(cp);
            const auto* position=head->GetModelPosition();
            if(!position)throw amglb::Error("Missing native point.");
            const auto id=head->GetID();const auto found=expected.vertices.find(id);
            if(found==expected.vertices.end()||found->second.first!=Position(*position))throw amglb::Error("Native vertex differs from the spline plan.");
            auto& stack=stacks[id];stack.push_back(cp);
            if(stack.size()>2)throw amglb::Error("A:M attached more than two spline CPs at one junction.");
            return id;
        },[&](uint32_t a,uint32_t b){actualEdges.insert(std::minmax(a,b));});
    }
    for(const auto& v:expected.vertices)if(stacks[v.first].size()!=v.second.second)
        throw amglb::Error("A:M junction has an unexpected number of spline CPs.");
    if(actualEdges!=std::multiset<std::pair<uint32_t,uint32_t>>(expected.edges.begin(),expected.edges.end()))
        throw amglb::Error("A:M spline edges differ from the plan, or an edge is duplicated.");
    return stacks;
}
void VerifyAndColor(HModelCache* model,const NativePlan& expected,const amglb::Plan& plan,const ImportTrace& trace){
    trace.mark("CheckMesh",expected.vertices.size(),expected.edges.size());
    CheckMesh(model,expected);
    trace.mark("UpdateGeometry");
    model->Update();
    trace.mark("FindPatches");
    model->FindPatches();
    trace.mark("GetPatchCount");
    const int count=model->GetPatchCount();
    if(count<0||static_cast<size_t>(count)>amglb::MaxOutputQuads*2)throw amglb::Error("A:M returned an invalid patch count.");
    trace.mark("CheckPatches",static_cast<size_t>(count),expected.patches.size());
    auto remaining=expected.patches;size_t unexpected=0;
    for(int i=0;i<count;++i){auto* patch=model->GetPatch(i);const auto found=remaining.find(PatchKey(patch));
        if(found==remaining.end())++unexpected;
        else remaining.erase(found);
    }
    if(!remaining.empty()||unexpected||model->GetHeadPatch5()){
        std::ostringstream message;
        message<<"A:M found "<<count<<" patches; expected "<<expected.patches.size()<<".\n"
               <<"Missing: "<<remaining.size()<<"; unexpected or duplicate: "<<unexpected<<".";
        if(!remaining.empty())message<<"\nFirst missing patch belongs to '"<<remaining.begin()->second.partName<<"'.";
        if(model->GetHeadPatch5())message<<"\nA:M also created an unexpected five-point patch.";
        message<<"\n\nColors were not assigned because patch verification failed.";
        throw amglb::Error(message.str());
    }
    trace.mark("OrientNormals");
    for(int i=0;i<count;++i){auto* patch=model->GetPatch(i);const auto& wanted=expected.patches.at(PatchKey(patch));
        Vector normal;patch->GetPointNormalOnPatch(.5F,.5F,normal);
        if(amglb::Dot(wanted.normal,{normal.x,normal.y,normal.z})<0)patch->ReverseNormal();
    }
    trace.mark("ReacquireStacks");
    const auto stacks=CheckMesh(model,expected);
    std::vector<HGroup*> materialGroups;materialGroups.reserve(expected.materialGroups.size());
    for(const auto& source:expected.materialGroups){
        trace.mark("MaterialGroup",materialGroups.size()+1,source.heads.size());
        const auto& material=plan.materials[source.material];
        const auto name=source.partName.substr(0,35)+" / "+material.name.substr(0,35)+" ["+std::to_string(materialGroups.size()+1)+"]";
        auto* group=model->CreateGroup(name.c_str());if(!group)throw amglb::Error("A:M could not create a material group.");
        for(auto id:source.heads)AddGroupPoints(group,stacks.at(id));
        ApplyMaterial(group,material);materialGroups.push_back(group);
    }
    trace.mark("UpdateMaterials");
    model->OnModified();model->Update();
    // Reacquire patch handles after the host processes the group changes.
    trace.mark("RecheckPatches");
    std::map<Quad,HPatch*> coloredPatches;
    if(model->GetPatchCount()!=count||model->GetHeadPatch5())throw amglb::Error("A:M changed patch topology while assigning materials.");
    for(int i=0;i<count;++i){auto* patch=model->GetPatch(i);const auto key=PatchKey(patch);
        if(!expected.patches.count(key)||!coloredPatches.emplace(key,patch).second)throw amglb::Error("A:M changed patch identity while assigning materials.");
    }
    // Confirm the saved group handles still belong to this model before use.
    std::set<HHashObject*> liveGroups;
    auto* container=model->GetChildGroupContainer();
    for(HHashObject* g=container?container->GetChildGroup():nullptr;g;g=g->GetSiblingSame()){
        if(g->GetObjectType()!=HOT_GROUP||!liveGroups.insert(g).second)throw amglb::Error("Invalid native group list.");
    }
    for(auto* g:expected.groups)if(!liveGroups.count(g))throw amglb::Error("A:M lost a selection group.");
    for(auto* g:materialGroups)if(!liveGroups.count(g))throw amglb::Error("A:M lost a material group.");
    for(size_t i=0;i<materialGroups.size();++i){
        trace.mark("CheckMaterial",i+1,materialGroups.size());
        auto* group=materialGroups[i];const auto& source=expected.materialGroups[i];
        const int patches=group->GetPatchCount();
        if(patches<0||static_cast<size_t>(patches)!=source.faces.size())throw amglb::Error("A:M material-group patch coverage differs from the color plan.");
        for(const auto& key:source.faces)if(!group->IsPatchInGroup(coloredPatches.at(key)))throw amglb::Error("A:M omitted a patch from its material group.");
        auto* attr=group->GetAttr();auto* diffuse=attr?attr->GetDiffuseColor():nullptr;
        if(!diffuse||attr->IsNull()||diffuse->IsNull())throw amglb::Error("A:M did not retain a material-group surface.");
        const auto color=diffuse->GetNormalizedRGBFloat();const auto& wanted=plan.materials[source.material].color;
        if(std::abs(color.m_red-wanted[0])>1e-5||std::abs(color.m_green-wanted[1])>1e-5||std::abs(color.m_blue-wanted[2])>1e-5)
            throw amglb::Error("A:M material-group color differs from the imported color.");
    }
    for(auto* group:expected.groups)if(auto* attr=group->GetAttr();attr&&!attr->IsNull())throw amglb::Error("A named selection group has an unexpected surface override.");
}
// Keep the two paths separate. Saving never acquires a model handle and never
// enters FindPatches, OpenView or any other model-editing SDK operation.
struct Conversion {
    amglb::Plan plan;
    std::string name;
    double scale=1;
    bool mirror=false,direct=false,openView=false;
};
bool ChooseConversion(Conversion& conversion,const ImportTrace& trace){
    CString path,title;
    {
        trace.mark("ChooseGLB");
        CFileDialog file(TRUE,"glb",nullptr,OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR,
                         "Binary glTF (*.glb)|*.glb||",CWnd::FromHandle(GetMainApplicationWnd()));
        const auto result=file.DoModal();
        if(result==IDCANCEL)return false;
        if(result!=IDOK)throw amglb::Error("Cannot open the GLB file dialog.");
        path=file.GetPathName();title=file.GetFileTitle();
    }
    amglb::Plan source;
    {
        trace.mark("ReadGLB");
        CWaitCursor busy;
        CFile input(path,CFile::modeRead|CFile::shareDenyWrite|CFile::typeBinary);
        const auto size=input.GetLength();
        if(size<28||size>amglb::MaxFileBytes)throw amglb::Error("Select a complete GLB file, at most 32 MiB.");
        std::vector<uint8_t> bytes(static_cast<size_t>(size));
        if(input.Read(bytes.data(),static_cast<UINT>(size))!=size)throw amglb::Error("Cannot read the complete GLB.");
        trace.mark("DecodeGLB");
        source=amglb::ReadGLB(bytes);amglb::ValidateSource(source);
    }
    trace.mark("Preview",source.parts.size(),source.inputTriangles);
    ImportDialog dialog(source,amglb::SuggestedScale(title.GetString()),trace);
    const auto result=dialog.DoModal();
    if(result==IDCANCEL)return false;
    if(result!=IDOK||!dialog.plan.outputQuads||dialog.plan.parts.empty())
        throw amglb::Error("The import preview did not return a model.");
    trace.mark("Density",dialog.controlPoints,dialog.plan.fittedShells);
    conversion.name=dialog.partNumber?dialog.plan.parts.front().name:amglb::SafeName(title.GetString(),"GLB Model");
    conversion.scale=dialog.scale;conversion.mirror=dialog.mirror;
    conversion.direct=dialog.direct;conversion.openView=dialog.openView;
    conversion.plan=std::move(dialog.plan);
    return true;
}

bool SaveModel(const Conversion& conversion,const ImportTrace& trace){
    CString suggestion("GLB-Quad-Patches.mdl");
    for(;;){
        CString path;
        {
            trace.mark("ChooseMDL");
            CFileDialog file(FALSE,"mdl",suggestion,OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_NOREADONLYRETURN,
                             "Animation:Master model (*.mdl)|*.mdl||",CWnd::FromHandle(GetMainApplicationWnd()));
            file.m_ofn.lpstrTitle="Save a new A:M model";
            const auto result=file.DoModal();
            if(result==IDCANCEL)return false;
            if(result!=IDOK)throw amglb::Error("Cannot open the Save MDL dialog.");
            path=file.GetPathName();
        }
        if(path.Right(4).CompareNoCase(".mdl")!=0||path.Find(':',2)>=0){
            AfxMessageBox("Choose a new file with the .mdl extension.",MB_OK|MB_ICONINFORMATION);
            continue;
        }
        std::string data;
        {
            CWaitCursor busy;
            trace.mark("EncodeMDL",conversion.plan.parts.size(),conversion.plan.outputQuads);
            data=amglb::WriteModel(conversion.plan,conversion.scale,conversion.mirror,conversion.name);
        }
        // Encode completely before creating the file. CREATE_NEW protects
        // both the input and existing models, even across concurrent saves.
        trace.mark("WriteMDL",data.size());
        HANDLE output=CreateFileA(path,GENERIC_WRITE|DELETE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(output==INVALID_HANDLE_VALUE){
            const auto error=GetLastError();trace.mark("CreateFailed",error);
            if(error==ERROR_FILE_EXISTS||error==ERROR_ALREADY_EXISTS){
                AfxMessageBox("That file already exists. Choose a new name to keep the original.",MB_OK|MB_ICONINFORMATION);
                continue;
            }
            throw amglb::Error("Cannot create the model file. Choose a writable folder and a new filename.");
        }
        DWORD written=0;
        const bool ok=data.size()<=MAXDWORD&&WriteFile(output,data.data(),static_cast<DWORD>(data.size()),&written,nullptr)
                      &&written==data.size()&&FlushFileBuffers(output);
        if(!ok){
            FILE_DISPOSITION_INFO discard{TRUE};
            SetFileInformationByHandle(output,FileDispositionInfo,&discard,sizeof(discard));
        }
        const auto done=CloseHandle(output);
        if(!ok||!done)throw amglb::Error("Could not finish saving the model. Check free space and discard any incomplete file.");
        trace.mark("SavedMDL",written);
        CString message;
        message.Format("Saved %zu parts and %zu patches. The current project is unchanged.\n\nOpen the model separately in A:M.\n%s",
                       conversion.plan.parts.size(),conversion.plan.outputQuads,path.GetString());
        AfxMessageBox(message,MB_OK|MB_ICONINFORMATION);return true;
    }
}

void CreateLiveModel(const Conversion& conversion,const ImportTrace& trace,bool& started){
    const auto& plan=conversion.plan;
    {
        CWaitCursor busy;NativePlan expected;std::vector<PreparedPart> prepared;
        for(const auto& part:plan.parts){
            trace.mark("Prepare",prepared.size()+1,part.faces.size());
            prepared.push_back(Prepare(part,conversion.scale,conversion.mirror));
        }
        trace.mark("CheckProject");
        auto* project=GetHProject();
        if(!project||project->IsLoadingProject())throw amglb::Error("Direct import requires an open project that has finished loading.");
        trace.mark("NewModel",plan.parts.size(),plan.vertices);
        auto* created=HModelCache::New(("GLB INCOMPLETE - "+conversion.name).c_str());
        if(!created)throw amglb::Error("A:M could not create a new model.");
        started=true;
        for(size_t i=0;i<prepared.size();++i)
            CreatePart(created,plan.parts[i],prepared[i],conversion.mirror,expected,trace,i+1);
        VerifyAndColor(created,expected,plan,trace);
        trace.mark("FinishModel");
        created->SetName(conversion.name.c_str());created->SetChanged();created->Update();
        if(conversion.openView){trace.mark("OpenView");created->OpenView();}
        trace.mark("RefreshTrees");RefreshAllTrees();
    }
    trace.mark("ShowSummary");
    CString message;
    message.Format("Imported %zu named parts as %zu four-sided patches.\n\nCheck wireframe and shaded views before saving.",plan.parts.size(),plan.outputQuads);
    if(plan.seamEdges){CString note;note.Format("\n\n%zu unwelded seam edges in %zu parts. Seam sides move separately.",plan.seamEdges,plan.seamedParts);message+=note;}
    if(plan.omittedTriangles){CString note;note.Format("\n\n%zu unpaired triangles were omitted, leaving holes.",plan.omittedTriangles);message+=note;}
    AfxMessageBox(message,MB_OK|MB_ICONINFORMATION);
}

bool RunConversion(const ImportTrace& trace,bool& started){
    Conversion conversion;
    if(!ChooseConversion(conversion,trace))return false;
    // Input file, source, preview dialog and wait cursor have all unwound.
    trace.mark("Accepted",conversion.plan.parts.size(),conversion.plan.outputQuads);
    if(!conversion.direct)return SaveModel(conversion,trace);
    CreateLiveModel(conversion,trace,started);
    return true;
}

std::atomic_flag active=ATOMIC_FLAG_INIT;
struct CommandScope {
    ~CommandScope(){active.clear();}
};
// Use a fixed buffer here so a failed allocation can also be reported.
void ReportError(const char* reason,bool started) noexcept {
    char message[1536];
    _snprintf_s(message,_countof(message),_TRUNCATE,"GLB Import 0.1.12\n\n%.1024s%s",
        reason&&*reason?reason:"Import failed.",started?"\n\nAn incomplete model may remain. Discard the test project without saving.":"");
    ::MessageBoxA(nullptr,message,"GLB Import",MB_OK|MB_ICONERROR);
}
}
extern "C" __declspec(dllexport) BOOL HxtLoadCommandEntry(uint32_t index,ObjectType& type){
    if(index>=_countof(Contexts))return FALSE;type=Contexts[index];return TRUE;
}
extern "C" __declspec(dllexport) BOOL HxtOnAddCommandMenu(HTreeObject* object,uint32_t index,String& name,MenuCategory& category,BOOL& disabled){
    AFX_MANAGE_STATE(AfxGetStaticModuleState());
    try{if(!ContextOK(object,index))return FALSE;name="GLB as Quad Patches...";category=MC_IMPORT;disabled=FALSE;return TRUE;}
    catch(CException* e){e->Delete();}catch(...){}return FALSE;
}
extern "C" __declspec(dllexport) BOOL HxtOnCommand(HTreeObject* object,uint32_t index){
    AFX_MANAGE_STATE(AfxGetStaticModuleState());
    if(active.test_and_set())return FALSE;
    CommandScope scope;
    ImportTrace trace;
    trace.mark("Command",index);
    bool started=false;
    try{
        if(!ContextOK(object,index)){trace.mark("InvalidContext");return FALSE;}
        const bool complete=RunConversion(trace,started);
        trace.mark(complete?"Complete":"Cancelled");return TRUE;
    }catch(CException* e){
        trace.mark("MfcError",started);
        char message[512]{};
        if(e){e->GetErrorMessage(message,_countof(message));e->Delete();}
        ReportError(message,started);
    }catch(const std::exception& e){
        trace.mark("ConversionError",started);ReportError(e.what(),started);
    }catch(...){
        trace.mark("UnexpectedError",started);ReportError("Unexpected import error.",started);
    }
    return FALSE;
}
