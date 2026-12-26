#pragma once
#include "imgui/imgui.h"

namespace ThemeV3 {
inline ImU32 C(float r,float g,float b,float a=1.0f){ return ImGui::ColorConvertFloat4ToU32(ImVec4(r,g,b,a)); }

inline void Apply() {
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowPadding = ImVec2(14,14);
    s.FramePadding = ImVec2(12,9);
    s.ItemSpacing = ImVec2(10,10);
    s.WindowRounding = 12.0f;
    s.ChildRounding = 12.0f;
    s.FrameRounding = 8.0f;
    s.PopupRounding = 10.0f;
    s.ScrollbarRounding = 12.0f;
    s.GrabRounding = 8.0f;
    s.WindowBorderSize = 1.0f;
    s.ChildBorderSize = 1.0f;
    ImVec4* c=s.Colors;
    c[ImGuiCol_Text]=ImVec4(.91f,.94f,1,1);
    c[ImGuiCol_TextDisabled]=ImVec4(.50f,.57f,.72f,1);
    c[ImGuiCol_WindowBg]=ImVec4(.018f,.025f,.055f,1);
    c[ImGuiCol_ChildBg]=ImVec4(.030f,.043f,.085f,.97f);
    c[ImGuiCol_Border]=ImVec4(.12f,.20f,.38f,.75f);
    c[ImGuiCol_FrameBg]=ImVec4(.045f,.060f,.115f,1);
    c[ImGuiCol_FrameBgHovered]=ImVec4(.075f,.095f,.18f,1);
    c[ImGuiCol_Button]=ImVec4(.30f,.10f,.72f,1);
    c[ImGuiCol_ButtonHovered]=ImVec4(.43f,.16f,.94f,1);
    c[ImGuiCol_ButtonActive]=ImVec4(.52f,.22f,1,1);
    c[ImGuiCol_Header]=ImVec4(.28f,.10f,.65f,.8f);
    c[ImGuiCol_HeaderHovered]=ImVec4(.40f,.16f,.88f,.9f);
}
}
