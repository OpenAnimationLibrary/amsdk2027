// Animation:Master 19.5, Windows x64. No changes to the project or files.
#ifndef PROJECT_PROBE_TEST
#include "StdAfx.h"
#endif

CPluginApp theApp;

namespace {
bool matches(HTreeObject *object, std::uint32_t index) {
    return index == 0 && object && object->GetObjectType() == HOT_PROJECT;
}
bool available(HProject *project) {
    return project && !IsInNetRender() && !project->IsLoadingProject();
}
}

extern "C" __declspec(dllexport)
BOOL HxtLoadCommandEntry(std::uint32_t index, ObjectType &type) {
    if (index != 0) return FALSE;
    type = HOT_PROJECT;
    return TRUE;
}

extern "C" __declspec(dllexport)
BOOL HxtOnAddCommandMenu(HTreeObject *object, std::uint32_t index,
                         String &name, MenuCategory &category, BOOL &disabled) {
    AFX_MANAGE_STATE(AfxGetStaticModuleState());
    try {
        if (!matches(object, index)) return FALSE;
        name = "Project Probe...";
        category = MC_WIZARD;
        disabled = available(GetHProject()) ? FALSE : TRUE;
        return TRUE;
    } catch (CException *e) {
        if (e) e->Delete();
    } catch (...) {}
    return FALSE;
}

extern "C" __declspec(dllexport)
BOOL HxtOnCommand(HTreeObject *object, std::uint32_t index) {
    AFX_MANAGE_STATE(AfxGetStaticModuleState());
    try {
        if (!matches(object, index)) return FALSE;
        HProject *project = GetHProject();
        if (!available(project)) return FALSE;
        char message[160]{};
        const int n = std::snprintf(message, sizeof(message),
            "Project frame rate: %.6g fps\nOne second: %d SDK ticks",
            static_cast<double>(project->GetFPS()), static_cast<int>(Time::TICKSPERSECOND));
        if (n <= 0 || static_cast<std::size_t>(n) >= sizeof(message)) return FALSE;
        return MessageBoxA(GetMainApplicationWnd(), message, "Project Probe",
                           MB_OK | MB_ICONINFORMATION) != 0;
    } catch (CException *e) {
        if (e) e->Delete();
    } catch (...) {}
    return FALSE;
}
