#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <stdio.h>
#include "../core/game.h"
#define M(v) ((v)/4096.0f)
void plat_box(fx32 px,fx32 py,fx32 pz,int yaw,const fx32 o[3],const fx32 s[3],uint16_t c){
    glPushMatrix();
    glTranslatef(M(px),M(py),M(pz)); glRotatef(-yaw*360.0f/65536,0,1,0);
    glTranslatef(M(o[0]),M(o[1]),M(o[2])); glScalef(M(s[0]),M(s[1]),M(s[2]));
    glBegin(GL_QUADS);
    for(int f=0;f<5;f++){
        uint16_t k=ow_shade(c,SHADE[f]);
        glColor3ub((k&31)*8,((k>>5)&31)*8,((k>>10)&31)*8);
        for(int v=0;v<4;v++) glVertex3f(CUBE[f][v][0]*.5f,CUBE[f][v][1]*.5f,CUBE[f][v][2]*.5f);
    }
    glEnd(); glPopMatrix();
}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_DESTROY){PostQuitMessage(0);return 0;}
    return DefWindowProcA(h,m,w,l);
}
static unsigned key(int vk,unsigned b){return GetAsyncKeyState(vk)&0x8000?b:0;}
static void save(Game *g){uint8_t b[SAVE_SIZE];game_save(g,b);FILE *f=fopen("superior.sav","wb");if(f){g->saved=fwrite(b,1,SAVE_SIZE,f)==SAVE_SIZE;fclose(f);}}
static void load(Game *g){uint8_t b[SAVE_SIZE];FILE *f=fopen("superior.sav","rb");if(f){if(fread(b,1,SAVE_SIZE,f)==SAVE_SIZE)game_load(g,b);fclose(f);}}
int WINAPI WinMain(HINSTANCE in,HINSTANCE prev,LPSTR cmd,int show){
    WNDCLASSA wc={0}; wc.style=CS_OWNDC; wc.lpfnWndProc=proc; wc.hInstance=in; wc.lpszClassName="sup";
    wc.hCursor=LoadCursor(0,IDC_ARROW); RegisterClassA(&wc);
    RECT r={0,0,1024,768}; DWORD st=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU; AdjustWindowRect(&r,st,0);
    HWND h=CreateWindowA("sup","Superior",st|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,0,0,in,0);
    HDC dc=GetDC(h);
    PIXELFORMATDESCRIPTOR pf={sizeof pf,1,PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER,PFD_TYPE_RGBA,32};
    pf.cDepthBits=24; SetPixelFormat(dc,ChoosePixelFormat(dc,&pf),&pf); wglMakeCurrent(dc,wglCreateContext(dc));
    SelectObject(dc,GetStockObject(SYSTEM_FONT)); GLuint font=glGenLists(96); wglUseFontBitmapsA(dc,32,96,font);
    Game g; game_init(&g); load(&g);
    ULONGLONG next=GetTickCount64(); MSG m; int mx=0;
    for(;;){
        while(PeekMessageA(&m,0,0,0,PM_REMOVE)){ if(m.message==WM_QUIT)return 0; DispatchMessageA(&m); }
        if(GetTickCount64()<next){Sleep(1);continue;}
        next+=50; if(GetTickCount64()>next+500) next=GetTickCount64();
        unsigned k=0; int look=0; POINT p; GetCursorPos(&p);
        if(GetForegroundWindow()==h){
            k=key('W',K_UP)|key('S',K_DOWN)|key('A',K_LEFT)|key('D',K_RIGHT)|key('E',K_X)|key(VK_SHIFT,K_RUN)|key(VK_SPACE,K_JUMP)|key('V',K_CAM);
            if(key(VK_LEFT,1)) look-=1800;
            if(key(VK_RIGHT,1)) look+=1800;
            if(key(VK_LBUTTON,1)) look+=(p.x-mx)*60;
            if(key(VK_F5,1)) save(&g);
        }
        mx=p.x;
        game_tick(&g,k,look);
        fx32 e[3],a[3]; game_camera(&g,e,a);
        glViewport(0,0,1024,768); glEnable(GL_DEPTH_TEST);
        glClearColor(.5f,.72f,.95f,1); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluPerspective(65,4.0/3,0.3,200);
        glMatrixMode(GL_MODELVIEW); glLoadIdentity(); gluLookAt(M(e[0]),M(e[1]),M(e[2]),M(a[0]),M(a[1]),M(a[2]),0,1,0);
        game_draw(&g);
        glDisable(GL_DEPTH_TEST); glMatrixMode(GL_PROJECTION); glLoadIdentity(); glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        glColor3ub(0,0,0);
        const char *line[2]={game_status(&g),"WASD move  drag/arrows look  Space jump  Shift run/climb  E use  V camera  F5 save"};
        for(int i=0;i<2;i++){ glRasterPos2f(-.97f,i?-.95f:.92f); glListBase(font-32); glCallLists(lstrlenA(line[i]),GL_UNSIGNED_BYTE,line[i]); }
        SwapBuffers(dc);
    }
}
