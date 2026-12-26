#include "ParkWiseGUI.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "ThemeV3.h"
#include "V3Visuals.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

static ImVec4 C_BG(0.018f,0.026f,0.060f,1.0f);
static ImVec4 C_PANEL2(0.050f,0.065f,0.135f,0.98f);
static ImVec4 C_PURPLE(0.55f,0.22f,1.00f,1.0f);
static ImVec4 C_CYAN(0.05f,0.92f,0.88f,1.0f);
static ImVec4 C_GREEN(0.18f,0.95f,0.48f,1.0f);
static ImVec4 C_RED(1.00f,0.27f,0.42f,1.0f);
static ImVec4 C_GOLD(1.00f,0.68f,0.22f,1.0f);
static ImVec4 C_MUTED(0.55f,0.62f,0.78f,1.0f);

static void Title(const char* t,const char* s){ImGui::SetWindowFontScale(1.45f);ImGui::TextUnformatted(t);ImGui::SetWindowFontScale(1.0f);ImGui::TextColored(C_MUTED,"%s",s);}
static bool NeonButton(const char* label,const ImVec2& size,bool active=false){ImGui::PushStyleColor(ImGuiCol_Button,active?ImVec4(.40f,.14f,.78f,1):ImVec4(.06f,.08f,.16f,1));ImGui::PushStyleColor(ImGuiCol_ButtonHovered,ImVec4(.42f,.18f,.82f,1));ImGui::PushStyleColor(ImGuiCol_ButtonActive,C_PURPLE);bool r=ImGui::Button(label,size);ImGui::PopStyleColor(3);return r;}
static void StatCard(const char* label,const std::string& value,const ImVec4& accent){ImGui::PushStyleColor(ImGuiCol_ChildBg,C_PANEL2);ImGui::BeginChild(label,ImVec2(155,88),true);ImGui::TextColored(accent,"%s",label);ImGui::SetWindowFontScale(1.65f);ImGui::Text("%s",value.c_str());ImGui::SetWindowFontScale(1);ImGui::EndChild();ImGui::PopStyleColor();}

static void DrawVehicleByType(ImDrawList* d, ImVec2 c, int type, float scale, ImU32 col){
    if(type==2){ // Bike
        d->AddCircle(ImVec2(c.x,c.y-11*scale),5*scale,col,0,2.2f);
        d->AddCircle(ImVec2(c.x,c.y+12*scale),5*scale,col,0,2.2f);
        d->AddLine(ImVec2(c.x,c.y-6*scale),ImVec2(c.x,c.y+7*scale),col,4.0f*scale);
        d->AddLine(ImVec2(c.x-6*scale,c.y-3*scale),ImVec2(c.x+6*scale,c.y-3*scale),col,2.0f*scale);
        d->AddCircleFilled(ImVec2(c.x,c.y+1*scale),4*scale,col);
    } else if(type==1){ // SUV
        ImVec2 a(c.x-15*scale,c.y-25*scale), b(c.x+15*scale,c.y+25*scale);
        d->AddRectFilled(a,b,col,6*scale);
        d->AddRectFilled(ImVec2(c.x-11*scale,c.y-12*scale),ImVec2(c.x+11*scale,c.y+10*scale),IM_COL32(20,30,55,230),3*scale);
        d->AddRect(a,b,IM_COL32(240,245,255,150),6*scale,ImDrawFlags_None,1.5f);
    } else if(type==3){ // EV
        V3Visuals::CarTop(d,c,scale,col);
        d->AddCircleFilled(ImVec2(c.x,c.y),7*scale,IM_COL32(20,35,55,230));
        d->AddText(ImVec2(c.x-5*scale,c.y-6*scale),IM_COL32(80,255,210,255),"E");
    } else { // Car
        V3Visuals::CarTop(d,c,scale,col);
    }
}

ParkWiseGUI::ParkWiseGUI():page(DASHBOARD),files("data"),selectedSlot(-1),routeCost(0),animation(0),allocationAnimating(false),scanSlot(-1),pendingSlot(-1),scanTimer(0),pendingEntryHour(0),pendingVehicleType(0),pendingPriority(1),exitAnimating(false),exitSlot(-1),exitAnimation(0),pendingExitHour(0),pendingExitFee(0),dijkstraViz(0),noticeSuccess(true),reserveSlotNo(1),entryHour(10),exitHour(11),priorityLevel(1),vehicleType(0),algoTab(0),resetPopupRequested(false){vehicleInput[0]=0;reserveVehicle[0]=0;}

void ParkWiseGUI::initialize(){
    slots={{1,false,false,"",0,5,0,1},{2,false,false,"",0,8,0,1},{3,false,false,"",0,12,0,2},{4,false,false,"",0,15,0,2},{5,false,false,"",0,18,0,3},{6,false,false,"",0,22,0,3},{7,false,false,"",0,25,0,4},{8,false,false,"",0,30,0,4},{9,false,false,"",0,35,0,5},{10,false,false,"",0,40,0,5},{11,false,false,"",0,45,0,6},{12,false,false,"",0,50,0,6}};
    files.initialize();files.loadSlots(slots);reservations=files.loadReservations();save();
    auto h=files.getHistory();int begin=(int)h.size()>4?(int)h.size()-4:0;for(int i=begin;i<(int)h.size();++i)addActivity(h[i].vehicleNumber+" exited P"+std::to_string(h[i].slotNumber)+" | Rs. "+std::to_string(h[i].fee));
}
void ParkWiseGUI::save(){files.saveSlots(slots);files.saveReservations(reservations);}
void ParkWiseGUI::addActivity(const std::string& text){activity.insert(activity.begin(),text);if(activity.size()>8)activity.resize(8);}
const char* ParkWiseGUI::vehicleTypeName(int t) const {static const char* n[]={"Car","SUV","Bike","EV"};return n[(t>=0&&t<4)?t:0];}
const char* ParkWiseGUI::priorityName(int p) const {return p==3?"Emergency":(p==2?"VIP":"Normal");}
int ParkWiseGUI::findParked(const std::string& v) const{for(int i=0;i<(int)slots.size();++i)if(slots[i].occupied&&slots[i].vehicleNumber==v)return i;return -1;}
int ParkWiseGUI::reservationFor(const std::string& v) const{for(auto&r:reservations)if(r.vehicleNumber==v)return r.slotNumber;return -1;}
std::string ParkWiseGUI::reservedFor(int n) const{for(auto&r:reservations)if(r.slotNumber==n)return r.vehicleNumber;return "";}
void ParkWiseGUI::selectRouteFor(int idx){selectedSlot=idx;route=dijkstraPath(0,slots[idx].graphNode,routeCost);animation=0.0f;dijkstraViz=0.0f;}

void ParkWiseGUI::allocateVehicle(const std::string& v,int hour,bool fromPriority){beginAllocation(v,hour,vehicleType,fromPriority?priorityLevel:priorityLevel);}
void ParkWiseGUI::beginAllocation(const std::string& v,int hour,int type,int priority){
    if(allocationAnimating||exitAnimating){notice="Wait for the current animation to finish.";noticeSuccess=false;return;}
    if(v.empty()){notice="Enter a vehicle number first.";noticeSuccess=false;return;}if(hour<0||hour>23){notice="Entry hour must be 0-23.";noticeSuccess=false;return;}if(findParked(v)!=-1){notice="Vehicle is already parked.";noticeSuccess=false;return;}
    int rs=reservationFor(v);int idx=-1;if(rs!=-1)idx=binarySearchSlot(slots,rs);else idx=greedyNearestSlot(slots);
    if(idx<0||slots[idx].occupied){notice="Parking is full or reserved slot unavailable.";noticeSuccess=false;return;}
    pendingVehicle=v;pendingEntryHour=hour;pendingVehicleType=type;pendingPriority=priority;pendingSlot=idx;scanSlot=-1;scanTimer=0;allocationAnimating=true;selectedSlot=-1;route.clear();animation=0;
    addActivity(v+" entered allocation queue | "+priorityName(priority));notice="Greedy scan started for "+v+"...";noticeSuccess=true;
}
void ParkWiseGUI::updateAllocationAnimation(){
    if(!allocationAnimating)return;scanTimer+=ImGui::GetIO().DeltaTime;
    if(scanTimer<0.16f)return;scanTimer=0;scanSlot++;
    while(scanSlot<(int)slots.size()&&(slots[scanSlot].occupied||slots[scanSlot].reserved))scanSlot++;
    if(scanSlot>=pendingSlot){scanSlot=pendingSlot;commitAllocation();}
}
void ParkWiseGUI::commitAllocation(){
    if(pendingSlot<0||pendingSlot>=(int)slots.size())return;
    int rs=reservationFor(pendingVehicle);if(rs!=-1){slots[pendingSlot].reserved=false;reservations.erase(std::remove_if(reservations.begin(),reservations.end(),[rs](const ReservationRecord&r){return r.slotNumber==rs;}),reservations.end());}
    slots[pendingSlot].occupied=true;slots[pendingSlot].vehicleNumber=pendingVehicle;slots[pendingSlot].vehicleType=pendingVehicleType;slots[pendingSlot].entryTime=pendingEntryHour;save();selectRouteFor(pendingSlot);
    addActivity(std::string(vehicleTypeName(pendingVehicleType))+" | Greedy selected P"+std::to_string(slots[pendingSlot].slotNumber)+" ("+std::to_string(slots[pendingSlot].distanceFromEntrance)+"m)");
    addActivity("Dijkstra route ready | cost "+std::to_string(routeCost));
    notice="Allocated P"+std::to_string(slots[pendingSlot].slotNumber)+" | "+vehicleTypeName(pendingVehicleType)+" | "+priorityName(pendingPriority);noticeSuccess=true;
    allocationAnimating=false;scanSlot=-1;pendingSlot=-1;pendingVehicle="";
}

void ParkWiseGUI::exitVehicle(const std::string& v,int hour){
    if(exitAnimating||allocationAnimating){notice="Wait for the current animation to finish.";noticeSuccess=false;return;}int idx=findParked(v);if(idx<0){notice="Vehicle not found in parking.";noticeSuccess=false;return;}if(hour<0||hour>23){notice="Exit hour must be 0-23.";noticeSuccess=false;return;}
    int hrs=hour-slots[idx].entryTime;if(hrs<0)hrs+=24;if(hrs==0)hrs=1;exitAnimating=true;exitSlot=idx;exitAnimation=0;pendingExitHour=hour;pendingExitFee=hrs*20;pendingExitVehicle=v;selectedSlot=-1;route.clear();animation=0;notice="Exit route active for "+v+"...";noticeSuccess=true;addActivity(v+" leaving P"+std::to_string(slots[idx].slotNumber));
}
void ParkWiseGUI::finishExitAnimation(){
    if(!exitAnimating||exitSlot<0)return;ParkingSlot&s=slots[exitSlot];files.addHistory({pendingExitVehicle,s.slotNumber,s.entryTime,pendingExitHour,pendingExitFee,vehicleTypeName(s.vehicleType)});int sn=s.slotNumber;s.occupied=false;s.vehicleNumber="";s.vehicleType=0;s.entryTime=0;save();addActivity(pendingExitVehicle+" exited P"+std::to_string(sn)+" | Rs. "+std::to_string(pendingExitFee));notice="Vehicle exited successfully. Fee: Rs. "+std::to_string(pendingExitFee);noticeSuccess=true;exitAnimating=false;exitSlot=-1;exitAnimation=0;pendingExitVehicle="";
}
void ParkWiseGUI::reserveVehicleSlot(const std::string& v,int n){if(v.empty()){notice="Enter vehicle number.";noticeSuccess=false;return;}if(findParked(v)!=-1||reservationFor(v)!=-1){notice="Vehicle already parked or reserved.";noticeSuccess=false;return;}int idx=binarySearchSlot(slots,n);if(idx<0||slots[idx].occupied||slots[idx].reserved){notice="Selected slot is unavailable.";noticeSuccess=false;return;}reservations.push_back({v,n});slots[idx].reserved=true;save();notice="P"+std::to_string(n)+" reserved for "+v;noticeSuccess=true;addActivity(v+" reserved P"+std::to_string(n));}
void ParkWiseGUI::cancelReservation(int n){int idx=binarySearchSlot(slots,n);if(idx<0||!slots[idx].reserved){notice="No reservation on this slot.";noticeSuccess=false;return;}reservations.erase(std::remove_if(reservations.begin(),reservations.end(),[n](const ReservationRecord&r){return r.slotNumber==n;}),reservations.end());slots[idx].reserved=false;save();notice="Reservation cancelled for P"+std::to_string(n);noticeSuccess=true;addActivity("Reservation cancelled for P"+std::to_string(n));}

void ParkWiseGUI::drawSidebar(){ImGui::BeginChild("sidebar",ImVec2(215,0),true);ImGui::Dummy(ImVec2(0,8));ImGui::SetWindowFontScale(1.65f);ImGui::TextColored(C_PURPLE,"PARKWISE");ImGui::SetWindowFontScale(1);ImGui::TextColored(C_MUTED,"Smart Parking System");ImGui::Dummy(ImVec2(0,28));struct N{const char*n;Page p;};N nav[]={{"Dashboard",DASHBOARD},{"Parking",PARKING},{"Reserve",RESERVE},{"Algorithms",ALGORITHMS},{"History",HISTORY}};for(auto&x:nav){if(NeonButton(x.n,ImVec2(-1,46),page==x.p))page=x.p;ImGui::Dummy(ImVec2(0,5));}ImGui::Dummy(ImVec2(0,25));ImGui::Separator();ImGui::TextColored(C_MUTED,"DAA ENGINE");ImGui::BulletText("Greedy allocation");ImGui::BulletText("Dijkstra routing");ImGui::BulletText("Merge Sort");ImGui::BulletText("Binary Search");ImGui::BulletText("Priority Queue");
ImGui::Dummy(ImVec2(0,18));ImGui::Separator();ImGui::Dummy(ImVec2(0,8));
ImGui::PushStyleColor(ImGuiCol_Button,ImVec4(.34f,.055f,.085f,1));
ImGui::PushStyleColor(ImGuiCol_ButtonHovered,ImVec4(.58f,.08f,.12f,1));
ImGui::PushStyleColor(ImGuiCol_ButtonActive,ImVec4(.78f,.10f,.16f,1));
if(ImGui::Button("RESET DEMO DATA",ImVec2(-1,42)))resetPopupRequested=true;
ImGui::PopStyleColor(3);ImGui::EndChild();}
void ParkWiseGUI::drawTopBar(){ImGui::BeginChild("top",ImVec2(0,58),true);ImGui::SetCursorPosY(16);ImGui::TextColored(C_MUTED,"Parking Command Center");ImGui::SameLine(ImGui::GetWindowWidth()-180);ImGui::TextColored(C_GREEN,"SYSTEM ONLINE");ImGui::EndChild();}
void ParkWiseGUI::drawNotice(){if(notice.empty())return;ImGui::PushStyleColor(ImGuiCol_ChildBg,noticeSuccess?ImVec4(.03f,.16f,.11f,1):ImVec4(.20f,.05f,.08f,1));ImGui::BeginChild("notice",ImVec2(0,42),true);ImGui::SetCursorPosY(11);ImGui::TextColored(noticeSuccess?C_GREEN:C_RED,"%s",notice.c_str());ImGui::EndChild();ImGui::PopStyleColor();}
void ParkWiseGUI::drawStats(){int occ=0,res=0;for(auto&s:slots){occ+=s.occupied;res+=s.reserved;}int avail=(int)slots.size()-occ-res;StatCard("AVAILABLE",std::to_string(avail),C_CYAN);ImGui::SameLine();StatCard("OCCUPIED",std::to_string(occ),C_RED);ImGui::SameLine();StatCard("RESERVED",std::to_string(res),C_PURPLE);ImGui::SameLine();StatCard("REVENUE","Rs. "+std::to_string(files.getTotalRevenue()),C_GOLD);}
void ParkWiseGUI::drawActivityTimeline(){ImGui::BeginChild("activity",ImVec2(0,170),true);ImGui::TextColored(C_CYAN,"RECENT ACTIVITY");ImGui::Separator();if(activity.empty())ImGui::TextColored(C_MUTED,"No activity yet.");for(size_t i=0;i<activity.size();++i){ImGui::TextColored(i==0?C_GREEN:C_MUTED,"%s  %s",i==0?">":"-",activity[i].c_str());}ImGui::EndChild();}

void ParkWiseGUI::drawParkingMap(float width,float height,bool compact){
    updateAllocationAnimation();ImGui::BeginChild(compact?"mapCompact":"map",ImVec2(width,height),true);ImGui::TextColored(C_CYAN,"LIVE PARKING FLOOR");ImGui::SameLine();ImGui::TextColored(C_MUTED," | SMART ALLOCATION + ROUTING");ImGui::Separator();ImVec2 p=ImGui::GetCursorScreenPos();float w=ImGui::GetContentRegionAvail().x,h=ImGui::GetContentRegionAvail().y;ImDrawList*d=ImGui::GetWindowDrawList();d->AddRectFilled(p,ImVec2(p.x+w,p.y+h),IM_COL32(9,17,36,255),12);float margin=24,gap=12,slotW=(w-2*margin-5*gap)/6.0f,slotH=std::min(92.0f,h*.27f),topY=p.y+26,botY=p.y+h-slotH-26;ImVec2 roadA(p.x+margin,p.y+h*.42f),roadB(p.x+w-margin,p.y+h*.61f);V3Visuals::Road(d,roadA,roadB);std::vector<ImVec2> centers(12);float pulse=(float)ImGui::GetTime();
    for(int i=0;i<12;i++){int row=i/6,col=i%6;float x=p.x+margin+col*(slotW+gap),y=row?botY:topY;ImVec2 a(x,y),b(x+slotW,y+slotH);centers[i]=ImVec2((a.x+b.x)/2,(a.y+b.y)/2);char nm[8];std::snprintf(nm,sizeof(nm),"P%d",i+1);int state=slots[i].occupied?1:(slots[i].reserved?2:0);
int visualState=slots[i].occupied?0:state; // avoid generic car; draw typed vehicle below
V3Visuals::ParkingBay(d,a,b,nm,visualState,i==selectedSlot,allocationAnimating&&i==scanSlot,pulse);
if(slots[i].occupied)
    DrawVehicleByType(d, centers[i], slots[i].vehicleType, .72f, IM_COL32(255, 70, 105, 255));}

    if(exitAnimating&&exitSlot>=0){exitAnimation=std::min(1.0f,exitAnimation+ImGui::GetIO().DeltaTime*.48f);ImVec2 start=centers[exitSlot];float roadY=(roadA.y+roadB.y)/2;ImVec2 pts[4]={start,ImVec2(start.x,roadY),ImVec2(roadB.x-28,roadY),ImVec2(roadB.x+38,roadY)};float seg[3]={0},total=0;for(int i=0;i<3;i++){float dx=pts[i+1].x-pts[i].x,dy=pts[i+1].y-pts[i].y;seg[i]=std::sqrt(dx*dx+dy*dy);total+=seg[i];}float remain=total*exitAnimation;ImVec2 car=start;for(int i=0;i<3&&remain>0;i++){float take=std::min(remain,seg[i]),t=seg[i]?take/seg[i]:0;ImVec2 q(pts[i].x+(pts[i+1].x-pts[i].x)*t,pts[i].y+(pts[i+1].y-pts[i].y)*t);d->AddLine(pts[i],q,IM_COL32(255,70,120,60),9);d->AddLine(pts[i],q,IM_COL32(255,190,75,255),2.2f);car=q;remain-=take;}DrawVehicleByType(d,car,slots[exitSlot].vehicleType,.58f,IM_COL32(255,92,125,255));d->AddText(ImVec2(roadB.x-160,roadA.y+10),IM_COL32(255,190,80,255),"EXITING VEHICLE >");if(exitAnimation>=1)finishExitAnimation();}
    if(selectedSlot>=0&&!exitAnimating){animation=std::min(1.0f,animation+ImGui::GetIO().DeltaTime*.55f);ImVec2 start(roadA.x+55,(roadA.y+roadB.y)/2),end=centers[selectedSlot],mid1(start.x+(end.x-start.x)*.48f,start.y),mid2(mid1.x,end.y);ImVec2 pts[4]={start,mid1,mid2,end};V3Visuals::NeonRoute(d,pts,4,animation);ImVec2 car=V3Visuals::PointOnRoute(pts,4,animation);d->AddCircleFilled(car,18,IM_COL32(20,220,255,25));DrawVehicleByType(d,car,slots[selectedSlot].vehicleType,.58f,V3Visuals::CYAN);}
    ImGui::Dummy(ImVec2(w,h));ImGui::EndChild();
}

void ParkWiseGUI::drawDashboard(){Title("Dashboard","Real-time parking status, allocation & system insights");ImGui::Dummy(ImVec2(0,10));drawStats();ImGui::Dummy(ImVec2(0,10));float avail=ImGui::GetContentRegionAvail().x;drawParkingMap(avail-325,430);ImGui::SameLine();ImGui::BeginChild("quick",ImVec2(310,430),true);ImGui::TextColored(C_PURPLE,"LIVE ALLOCATION");ImGui::Separator();ImGui::InputTextWithHint("##veh","Vehicle number",vehicleInput,sizeof(vehicleInput));const char* types[]={"Car","SUV","Bike","EV"};ImGui::Combo("Vehicle type",&vehicleType,types,4);const char* pr[]={"Normal","VIP","Emergency"};int pidx=priorityLevel-1;if(ImGui::Combo("Priority",&pidx,pr,3))priorityLevel=pidx+1;ImGui::SliderInt("Entry hour",&entryHour,0,23);if(NeonButton("FIND & ALLOCATE",ImVec2(-1,44),true))allocateVehicle(vehicleInput,entryHour);ImGui::SliderInt("Exit hour",&exitHour,0,23);if(NeonButton("VEHICLE EXIT",ImVec2(-1,40)))exitVehicle(vehicleInput,exitHour);ImGui::Separator();ImGui::TextColored(C_CYAN,"WHY THIS SLOT?");if(selectedSlot>=0){auto&s=slots[selectedSlot];ImGui::TextColored(C_PURPLE,"P%d | %dm",s.slotNumber,s.distanceFromEntrance);ImGui::Text("Greedy O(n)");ImGui::Text("Dijkstra cost: %d",routeCost);}else if(allocationAnimating)ImGui::TextColored(C_GOLD,"Greedy scanning P%d...",scanSlot+1);else ImGui::TextColored(C_MUTED,"Allocate a vehicle to see reasoning.");ImGui::EndChild();ImGui::Dummy(ImVec2(0,8));drawActivityTimeline();}
void ParkWiseGUI::drawParking(){Title("Parking","Allocate, exit and inspect the live parking floor");ImGui::Dummy(ImVec2(0,10));drawParkingMap(ImGui::GetContentRegionAvail().x,420);ImGui::Dummy(ImVec2(0,8));ImGui::BeginChild("parkcontrols",ImVec2(0,155),true);ImGui::InputTextWithHint("##pv","Vehicle number",vehicleInput,sizeof(vehicleInput));ImGui::SameLine();ImGui::SetNextItemWidth(160);ImGui::SliderInt("Entry",&entryHour,0,23);ImGui::SameLine();if(NeonButton("ALLOCATE",ImVec2(150,35),true))allocateVehicle(vehicleInput,entryHour);ImGui::InputTextWithHint("##exitv","Vehicle number for exit",vehicleInput,sizeof(vehicleInput));ImGui::SameLine();ImGui::SetNextItemWidth(160);ImGui::SliderInt("Exit",&exitHour,0,23);ImGui::SameLine();if(NeonButton("PROCESS EXIT",ImVec2(150,35)))exitVehicle(vehicleInput,exitHour);ImGui::EndChild();}
void ParkWiseGUI::drawReserve(){Title("Reservations","Reserve a specific parking slot for a vehicle");ImGui::Dummy(ImVec2(0,15));ImGui::BeginChild("reserveform",ImVec2(360,250),true);ImGui::TextColored(C_PURPLE,"NEW RESERVATION");ImGui::InputTextWithHint("##rv","Vehicle number",reserveVehicle,sizeof(reserveVehicle));ImGui::SliderInt("Slot",&reserveSlotNo,1,12);if(NeonButton("RESERVE SLOT",ImVec2(-1,44),true))reserveVehicleSlot(reserveVehicle,reserveSlotNo);if(NeonButton("CANCEL RESERVATION",ImVec2(-1,40)))cancelReservation(reserveSlotNo);ImGui::EndChild();ImGui::SameLine();ImGui::BeginChild("reslist",ImVec2(0,420),true);ImGui::TextColored(C_CYAN,"ACTIVE RESERVATIONS");if(reservations.empty())ImGui::TextColored(C_MUTED,"No active reservations.");for(auto&r:reservations){ImGui::Separator();ImGui::Text("P%d",r.slotNumber);ImGui::SameLine(90);ImGui::Text("%s",r.vehicleNumber.c_str());}ImGui::EndChild();}

void ParkWiseGUI::drawDijkstraGraph(){dijkstraViz=std::min(1.0f,dijkstraViz+ImGui::GetIO().DeltaTime*.25f);ImVec2 p=ImGui::GetCursorScreenPos();float w=ImGui::GetContentRegionAvail().x,h=300;ImDrawList*d=ImGui::GetWindowDrawList();ImVec2 n[7]={ImVec2(p.x+70,p.y+150),ImVec2(p.x+230,p.y+70),ImVec2(p.x+230,p.y+230),ImVec2(p.x+430,p.y+70),ImVec2(p.x+430,p.y+230),ImVec2(p.x+630,p.y+100),ImVec2(p.x+630,p.y+210)};int edges[][2]={{0,1},{0,2},{1,3},{2,4},{3,5},{4,6},{3,4}};for(auto&e:edges)d->AddLine(n[e[0]],n[e[1]],IM_COL32(70,90,135,180),3);for(int i=0;i<7;i++){bool active=false;if(!route.empty()){int reveal=(int)std::ceil(dijkstraViz*route.size());for(int k=0;k<reveal&&k<(int)route.size();++k)if(route[k]==i)active=true;}d->AddCircleFilled(n[i],22,active?V3Visuals::PURPLE:IM_COL32(30,45,80,255));d->AddCircle(n[i],22,active?V3Visuals::CYAN:IM_COL32(90,110,160,255),0,2);char b[16];std::snprintf(b,sizeof(b),i==0?"ENT":"J%d",i);ImVec2 ts=ImGui::CalcTextSize(b);d->AddText(ImVec2(n[i].x-ts.x/2,n[i].y-ts.y/2),IM_COL32_WHITE,b);}ImGui::Dummy(ImVec2(w,h));}
void ParkWiseGUI::drawAlgorithms(){Title("Algorithms","Visual DAA components powering ParkWise");ImGui::Dummy(ImVec2(0,12));const char*tabs[]={"Greedy","Dijkstra","Merge Sort","Binary Search","Priority Queue"};for(int i=0;i<5;i++){if(i)ImGui::SameLine();if(NeonButton(tabs[i],ImVec2(125,38),algoTab==i)){algoTab=i;if(i==1)dijkstraViz=0;}}ImGui::Dummy(ImVec2(0,12));ImGui::BeginChild("algobody",ImVec2(0,500),true);if(algoTab==0){ImGui::TextColored(C_CYAN,"GREEDY - LIVE SCAN");ImGui::Text("Time O(n) | Extra space O(1)");for(int i=0;i<12;i++){if(i)ImGui::SameLine();ImVec4 c=(allocationAnimating&&i==scanSlot)?C_GOLD:(slots[i].occupied?C_RED:(slots[i].reserved?C_PURPLE:C_CYAN));ImGui::PushStyleColor(ImGuiCol_Button,c);char b[8];std::snprintf(b,8,"P%d",i+1);ImGui::Button(b,ImVec2(58,55));ImGui::PopStyleColor();}ImGui::TextColored(C_MUTED,"Start allocation on Dashboard to watch the scan.");}else if(algoTab==1){ImGui::TextColored(C_PURPLE,"DIJKSTRA - SHORTEST ROUTE GRAPH");ImGui::Text("Matrix implementation O(V^2) | Route cost: %d",routeCost);drawDijkstraGraph();}else if(algoTab==2){ImGui::TextColored(C_CYAN,"MERGE SORT - DISTANCE ORDERING");std::vector<ParkingSlot>c=slots;mergeSortSlots(c,0,(int)c.size()-1);for(auto&s:c)ImGui::Text("P%-2d  %d m",s.slotNumber,s.distanceFromEntrance);}else if(algoTab==3){ImGui::TextColored(C_CYAN,"BINARY SEARCH - SLOT LOOKUP");ImGui::Text("Search P7 -> index %d | O(log n)",binarySearchSlot(slots,7));}else{ImGui::TextColored(C_GOLD,"PRIORITY QUEUE / HEAP");static char qv[32]="";ImGui::InputTextWithHint("##qv","Vehicle number",qv,sizeof(qv));ImGui::SliderInt("Priority",&priorityLevel,1,3);if(NeonButton("ADD REQUEST",ImVec2(170,40),true)&&std::strlen(qv)){priorityQueue.push({qv,priorityLevel});addActivity(std::string(qv)+" added to priority queue | "+priorityName(priorityLevel));qv[0]=0;}ImGui::SameLine();if(NeonButton("PROCESS TOP",ImVec2(170,40))&&!priorityQueue.empty()){auto q=priorityQueue.top();priorityQueue.pop();priorityLevel=q.priority;beginAllocation(q.vehicle,entryHour,vehicleType,q.priority);}ImGui::Text("Queued requests: %d",(int)priorityQueue.size());ImGui::TextColored(C_MUTED,"Emergency > VIP > Normal");}ImGui::EndChild();}
void ParkWiseGUI::drawHistory(){Title("Parking History & Statistics","Persistent completed parking records");ImGui::Dummy(ImVec2(0,10));auto h=files.getHistory();int total=files.getTotalRevenue();double avg=0;for(auto&r:h){int d=r.exitTime-r.entryTime;if(d<0)d+=24;if(d==0)d=1;avg+=d;}if(!h.empty())avg/=h.size();StatCard("COMPLETED",std::to_string(h.size()),C_CYAN);ImGui::SameLine();StatCard("REVENUE","Rs. "+std::to_string(total),C_GOLD);ImGui::SameLine();char av[32];std::snprintf(av,32,"%.1f h",avg);StatCard("AVG DURATION",av,C_PURPLE);ImGui::Dummy(ImVec2(0,12));ImGui::BeginChild("histtable",ImVec2(0,420),true);if(ImGui::BeginTable("history",6,ImGuiTableFlags_Borders|ImGuiTableFlags_RowBg|ImGuiTableFlags_Resizable)){const char*heads[]={"Vehicle","Slot","Entry","Exit","Fee","Type"};for(auto*x:heads)ImGui::TableSetupColumn(x);ImGui::TableHeadersRow();for(auto&r:h){ImGui::TableNextRow();ImGui::TableNextColumn();ImGui::Text("%s",r.vehicleNumber.c_str());ImGui::TableNextColumn();ImGui::Text("P%d",r.slotNumber);ImGui::TableNextColumn();ImGui::Text("%02d:00",r.entryTime);ImGui::TableNextColumn();ImGui::Text("%02d:00",r.exitTime);ImGui::TableNextColumn();ImGui::Text("Rs. %d",r.fee);ImGui::TableNextColumn();ImGui::Text("%s",r.type.c_str());}ImGui::EndTable();}ImGui::EndChild();}

void ParkWiseGUI::resetSystem(){
    allocationAnimating=false;scanSlot=-1;pendingSlot=-1;scanTimer=0;pendingVehicle="";
    selectedSlot=-1;route.clear();routeCost=0;animation=0;dijkstraViz=0;
    exitAnimating=false;exitSlot=-1;exitAnimation=0;pendingExitVehicle="";
    while(!priorityQueue.empty())priorityQueue.pop();

    for(auto& s:slots){
        s.occupied=false;s.reserved=false;s.vehicleNumber="";s.vehicleType=0;s.entryTime=0;
    }
    reservations.clear();activity.clear();
    files.resetData();
    save();

    vehicleInput[0]=0;reserveVehicle[0]=0;reserveSlotNo=1;
    entryHour=10;exitHour=11;priorityLevel=1;vehicleType=0;

    notice="ParkWise reset complete. 12 slots available | Revenue Rs. 0";
    noticeSuccess=true;
}

void ParkWiseGUI::drawResetPopup(){
    if(resetPopupRequested){ImGui::OpenPopup("Reset ParkWise?");resetPopupRequested=false;}
    if(ImGui::BeginPopupModal("Reset ParkWise?",nullptr,ImGuiWindowFlags_AlwaysAutoResize)){
        ImGui::TextColored(C_RED,"RESET DEMO DATA");
        ImGui::Separator();
        ImGui::TextWrapped("Clear all parked vehicles, reservations, history, revenue, priority requests, activity and animations?");
        ImGui::Dummy(ImVec2(0,12));
        if(NeonButton("CANCEL",ImVec2(170,42)))ImGui::CloseCurrentPopup();
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Button,ImVec4(.55f,.06f,.10f,1));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered,ImVec4(.78f,.08f,.13f,1));
        if(ImGui::Button("RESET EVERYTHING",ImVec2(190,42))){resetSystem();ImGui::CloseCurrentPopup();}
        ImGui::PopStyleColor(2);
        ImGui::EndPopup();
    }
}

void ParkWiseGUI::draw(){ThemeV3::Apply();ImGuiIO&io=ImGui::GetIO();ImGui::SetNextWindowPos(ImVec2(0,0));ImGui::SetNextWindowSize(io.DisplaySize);ImGui::PushStyleColor(ImGuiCol_WindowBg,C_BG);ImGui::Begin("ParkWiseRoot",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoCollapse);drawSidebar();ImGui::SameLine();ImGui::BeginGroup();drawTopBar();ImGui::Dummy(ImVec2(0,8));drawNotice();ImGui::BeginChild("content",ImVec2(0,0),false);if(page==DASHBOARD)drawDashboard();else if(page==PARKING)drawParking();else if(page==RESERVE)drawReserve();else if(page==ALGORITHMS)drawAlgorithms();else drawHistory();ImGui::EndChild();ImGui::EndGroup();drawResetPopup();ImGui::End();ImGui::PopStyleColor();}
