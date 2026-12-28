// Test only. Exclude from the MSBuild project. Run with a C++20 compiler.
// Substitute just the boundary used by ProjectProbe.cpp. No A:M ABI is tested.
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <string>
#define __declspec(x)
#define AFX_MANAGE_STATE(x) ((void)0)
#define TRUE 1
#define FALSE 0
#define MB_OK 0
#define MB_ICONINFORMATION 64
using BOOL = int;
using String = std::string;
enum MenuCategory { MC_GENERAL, MC_WIZARD };
enum ObjectType { HOT_PROJECT, HOT_MODEL };
struct CPluginApp {};
struct CException { void Delete() {} };
struct Time { enum {TICKSPERSECOND = 135000}; };
struct HTreeObject {
    ObjectType type;
    ObjectType GetObjectType() {return type;}
};
struct HProject {
    bool loading = false;
    bool IsLoadingProject(){return loading;}
    float GetFPS(){return 30.0f;}
};
HProject fake;
HProject *current = &fake;
bool network;
std::string screen;
bool IsInNetRender(){return network;}
HProject *GetHProject(){return current;}
int GetMainApplicationWnd(){return 0;}
int MessageBoxA(int,const char* text,const char*,int){screen=text;return 1;}
#define PROJECT_PROBE_TEST
#include "ProjectProbe.cpp"
int main(){
    ObjectType type = HOT_MODEL;
    assert(HxtLoadCommandEntry(0,type) && type==HOT_PROJECT);
    assert(!HxtLoadCommandEntry(1,type));
    HTreeObject p{HOT_PROJECT},m{HOT_MODEL};
    MenuCategory cat=MC_GENERAL;
    String title;
    BOOL disabled=TRUE;
    assert(!HxtOnAddCommandMenu(&m,0,title,cat,disabled));
    assert(HxtOnAddCommandMenu(&p,0,title,cat,disabled) && !disabled);
    assert(title=="Project Probe..." && cat==MC_WIZARD);
    assert(!HxtOnCommand(nullptr,0) && !HxtOnCommand(&p,1));
    current=nullptr;
    assert(!HxtOnCommand(&p,0));
    current=&fake;
    network=true;
    assert(HxtOnAddCommandMenu(&p,0,title,cat,disabled) && disabled);
    assert(!HxtOnCommand(&p,0));
    network=false;
    fake.loading=true;
    assert(!HxtOnCommand(&p,0) && screen.empty());
    fake.loading=false;
    assert(HxtOnCommand(&p,0));
    assert(screen.find("30 fps")!=String::npos && screen.find("135000")!=String::npos);
    std::puts("Callback logic passed with stand-ins.");
}
