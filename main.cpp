#include <windows.h>
#include <GL/gl.h>
#include "imgui/imgui.h"
#include "imgui/backends/imgui_impl_win32.h"
#include "imgui/backends/imgui_impl_opengl2.h"
#include "ParkWiseGUI.h"

static HGLRC g_gl=NULL; static HDC g_dc=NULL; static HWND g_hwnd=NULL;
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND,UINT,WPARAM,LPARAM);
LRESULT WINAPI WndProc(HWND h,UINT m,WPARAM w,LPARAM l){if(ImGui_ImplWin32_WndProcHandler(h,m,w,l))return true;switch(m){case WM_SYSCOMMAND:if((w&0xfff0)==SC_KEYMENU)return 0;break;case WM_DESTROY:PostQuitMessage(0);return 0;}return DefWindowProcA(h,m,w,l);}
bool CreateGL(HWND h){g_dc=GetDC(h);PIXELFORMATDESCRIPTOR p={};p.nSize=sizeof(p);p.nVersion=1;p.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;p.iPixelType=PFD_TYPE_RGBA;p.cColorBits=32;p.cDepthBits=24;int f=ChoosePixelFormat(g_dc,&p);if(!f||!SetPixelFormat(g_dc,f,&p))return false;g_gl=wglCreateContext(g_dc);return g_gl&&wglMakeCurrent(g_dc,g_gl);}
void Style(){ImGuiStyle&s=ImGui::GetStyle();s.WindowRounding=12;s.ChildRounding=11;s.FrameRounding=8;s.ScrollbarRounding=8;s.WindowPadding=ImVec2(14,14);s.FramePadding=ImVec2(11,8);s.ItemSpacing=ImVec2(9,9);ImVec4*c=s.Colors;c[ImGuiCol_Text]=ImVec4(.94f,.96f,1,1);c[ImGuiCol_TextDisabled]=ImVec4(.52f,.60f,.76f,1);c[ImGuiCol_WindowBg]=ImVec4(.018f,.026f,.06f,1);c[ImGuiCol_ChildBg]=ImVec4(.035f,.05f,.105f,.96f);c[ImGuiCol_Border]=ImVec4(.20f,.28f,.55f,.45f);c[ImGuiCol_FrameBg]=ImVec4(.055f,.075f,.15f,1);c[ImGuiCol_FrameBgHovered]=ImVec4(.09f,.11f,.22f,1);c[ImGuiCol_Header]=ImVec4(.32f,.12f,.68f,1);c[ImGuiCol_Button]=ImVec4(.08f,.10f,.19f,1);}
int WINAPI WinMain(HINSTANCE hi,HINSTANCE,LPSTR,int){WNDCLASSA wc={};wc.style=CS_OWNDC;wc.lpfnWndProc=WndProc;wc.hInstance=hi;wc.lpszClassName="ParkWiseWindow";wc.hCursor=LoadCursor(NULL,IDC_ARROW);RegisterClassA(&wc);g_hwnd=CreateWindowExA(0,wc.lpszClassName,"ParkWise - Smart Parking Allocation & Reservation",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1500,900,NULL,NULL,hi,NULL);if(!g_hwnd||!CreateGL(g_hwnd))return 1;ShowWindow(g_hwnd,SW_SHOWMAXIMIZED);UpdateWindow(g_hwnd);IMGUI_CHECKVERSION();ImGui::CreateContext();
    ImGuiIO& io=ImGui::GetIO();
    if(GetFileAttributesA("C:\\Windows\\Fonts\\segoeui.ttf")!=INVALID_FILE_ATTRIBUTES){
        ImFont* f=io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf",17.0f);
        if(f) io.FontDefault=f;
    }
    Style();ImGui_ImplWin32_Init(g_hwnd);ImGui_ImplOpenGL2_Init();ParkWiseGUI app;app.initialize();bool run=true;while(run){MSG msg;while(PeekMessage(&msg,NULL,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessage(&msg);if(msg.message==WM_QUIT)run=false;}if(!run)break;ImGui_ImplOpenGL2_NewFrame();ImGui_ImplWin32_NewFrame();ImGui::NewFrame();app.draw();ImGui::Render();RECT r;GetClientRect(g_hwnd,&r);glViewport(0,0,r.right-r.left,r.bottom-r.top);glClearColor(.01f,.015f,.04f,1);glClear(GL_COLOR_BUFFER_BIT);ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());SwapBuffers(g_dc);}ImGui_ImplOpenGL2_Shutdown();ImGui_ImplWin32_Shutdown();ImGui::DestroyContext();wglMakeCurrent(NULL,NULL);wglDeleteContext(g_gl);ReleaseDC(g_hwnd,g_dc);DestroyWindow(g_hwnd);UnregisterClassA(wc.lpszClassName,hi);return 0;}
