#pragma once
#include <cmath>
#include "imgui/imgui.h"
#include "ThemeV3.h"

namespace V3Visuals {
static const ImU32 CYAN   = IM_COL32(20,225,225,255);
static const ImU32 RED    = IM_COL32(255,70,105,255);
static const ImU32 PURPLE = IM_COL32(157,78,255,255);
static const ImU32 GREEN  = IM_COL32(30,235,145,255);
static const ImU32 WHITE  = IM_COL32(235,240,255,255);

inline void CarTop(ImDrawList* d, ImVec2 c, float s, ImU32 col) {
    ImVec2 a(c.x-12*s,c.y-22*s), b(c.x+12*s,c.y+22*s);
    d->AddRectFilled(a,b,col,6*s);
    d->AddRectFilled(ImVec2(c.x-9*s,c.y-10*s),ImVec2(c.x+9*s,c.y+8*s),IM_COL32(20,30,55,230),3*s);
    d->AddRectFilled(ImVec2(c.x-14*s,c.y-15*s),ImVec2(c.x-10*s,c.y-5*s),IM_COL32(15,20,35,255),2*s);
    d->AddRectFilled(ImVec2(c.x+10*s,c.y-15*s),ImVec2(c.x+14*s,c.y-5*s),IM_COL32(15,20,35,255),2*s);
    d->AddRectFilled(ImVec2(c.x-14*s,c.y+7*s),ImVec2(c.x-10*s,c.y+17*s),IM_COL32(15,20,35,255),2*s);
    d->AddRectFilled(ImVec2(c.x+10*s,c.y+7*s),ImVec2(c.x+14*s,c.y+17*s),IM_COL32(15,20,35,255),2*s);
    d->AddCircleFilled(ImVec2(c.x-6*s,c.y-19*s),2*s,IM_COL32(255,235,150,255));
    d->AddCircleFilled(ImVec2(c.x+6*s,c.y-19*s),2*s,IM_COL32(255,235,150,255));
}

inline void ParkingBay(ImDrawList* d, ImVec2 a, ImVec2 b, const char* label,
                       int state, bool selected, bool scanning, float pulse) {
    ImU32 border = state==1?RED:(state==2?PURPLE:CYAN);
    ImU32 fill = state==1?IM_COL32(58,20,42,235):(state==2?IM_COL32(38,25,75,235):IM_COL32(18,40,62,235));
    if(scanning) fill=IM_COL32(25,80,95,245);
    d->AddRectFilled(a,b,fill,8);
    d->AddRect(a,b,border,8,ImDrawFlags_None,2.0f);
    // parking bay stripes
    d->AddLine(ImVec2(a.x+10,a.y+8),ImVec2(a.x+10,b.y-8),IM_COL32(125,145,175,95),1);
    d->AddLine(ImVec2(b.x-10,a.y+8),ImVec2(b.x-10,b.y-8),IM_COL32(125,145,175,95),1);
    if(selected){
        float alpha=.45f+.35f*(.5f+.5f*std::sin(pulse*5.0f));
        ImU32 glow=ImGui::ColorConvertFloat4ToU32(ImVec4(.65f,.28f,1,alpha));
        d->AddRect(
    ImVec2(a.x - 5, a.y - 5),
    ImVec2(b.x + 5, b.y + 5),
    glow,
    11.0f,
    ImDrawFlags_None,
    5.0f
);
    }
    ImVec2 ts=ImGui::CalcTextSize(label);
    d->AddText(ImVec2((a.x+b.x-ts.x)/2,b.y-25),WHITE,label);
    if(state==1) CarTop(d,ImVec2((a.x+b.x)/2,(a.y+b.y)/2-8),.75f,RED);
    if(state==2) d->AddCircleFilled(ImVec2((a.x+b.x)/2,(a.y+b.y)/2-8),10,PURPLE);
}

inline void Road(ImDrawList* d, ImVec2 a, ImVec2 b) {
    d->AddRectFilled(a,b,IM_COL32(27,38,63,255),10);
    float y=(a.y+b.y)/2;
    for(float x=a.x+25;x<b.x-20;x+=70)
        d->AddLine(ImVec2(x,y),ImVec2(x+28,y),IM_COL32(145,160,190,150),3);
    d->AddText(ImVec2(a.x+10,a.y+10),CYAN,"ENTRANCE  >");
    ImVec2 ts=ImGui::CalcTextSize("EXIT  >");
    d->AddText(ImVec2(b.x-ts.x-10,a.y+10),CYAN,"EXIT  >");
}

inline ImVec2 Lerp(ImVec2 a, ImVec2 b, float t){ return ImVec2(a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t); }

inline void NeonRoute(ImDrawList* d, const ImVec2* pts, int count, float progress) {
    if(count<2 || progress<=0) return;
    float total=0; float seg[16]={0};
    for(int i=0;i<count-1;i++){ float dx=pts[i+1].x-pts[i].x,dy=pts[i+1].y-pts[i].y; seg[i]=std::sqrt(dx*dx+dy*dy); total+=seg[i];}
    float remain=total*progress;
    for(int i=0;i<count-1 && remain>0;i++){
        float take=remain<seg[i]?remain:seg[i], t=seg[i]?take/seg[i]:0;
        ImVec2 end=Lerp(pts[i],pts[i+1],t);
        d->AddLine(pts[i],end,IM_COL32(135,45,255,65),10);
        d->AddLine(pts[i],end,IM_COL32(185,70,255,130),6);
        d->AddLine(pts[i],end,IM_COL32(40,225,255,255),2.5f);
        remain-=take;
    }
}

inline ImVec2 PointOnRoute(const ImVec2* pts,int count,float progress){
    float total=0,seg[16]={0};
    for(int i=0;i<count-1;i++){float dx=pts[i+1].x-pts[i].x,dy=pts[i+1].y-pts[i].y;seg[i]=std::sqrt(dx*dx+dy*dy);total+=seg[i];}
    float remain=total*progress;
    for(int i=0;i<count-1;i++){ if(remain<=seg[i]) return Lerp(pts[i],pts[i+1],seg[i]?remain/seg[i]:0); remain-=seg[i];}
    return pts[count-1];
}
}
