#include <nds.h>
#include <stdio.h>
#include <fat.h>
#include "game.h"
/* 1 GX unit = 4 m keeps the world inside the hardware's range */
void plat_box(fx32 px,fx32 py,fx32 pz,int yaw,const fx32 o[3],const fx32 s[3],uint16_t c){
    glPushMatrix();
    glTranslatef32(px>>2,py>>2,pz>>2); glRotateYi(-(yaw>>1));
    glTranslatef32(o[0]>>2,o[1]>>2,o[2]>>2); glScalef32(s[0]>>2,s[1]>>2,s[2]>>2);
    glBegin(GL_QUADS);
    for(int f=0;f<5;f++){
        glColor(ow_shade(c,SHADE[f]));
        for(int v=0;v<4;v++) glVertex3v16(CUBE[f][v][0]*2048,CUBE[f][v][1]*2048,CUBE[f][v][2]*2048);
    }
    glEnd(); glPopMatrix(1);
}
static void save(Game *g){uint8_t b[SAVE_SIZE];game_save(g,b);FILE *f=fopen("superior.sav","wb");if(f){g->saved=fwrite(b,1,SAVE_SIZE,f)==SAVE_SIZE;fclose(f);}}
static void load(Game *g){uint8_t b[SAVE_SIZE];FILE *f=fopen("superior.sav","rb");if(f){if(fread(b,1,SAVE_SIZE,f)==SAVE_SIZE)game_load(g,b);fclose(f);}}
#define U(v) ((v)/16384.0f)
int main(void){
    videoSetMode(MODE_0_3D); consoleDemoInit();
    glInit(); glEnable(GL_ANTIALIAS);
    glClearColor(16,23,30,31); glClearPolyID(63); glClearDepth(0x7FFF); glViewport(0,0,255,191);
    static Game g; game_init(&g); if(fatInitDefault()) load(&g);
    int frame=0,lastx=-1;
    while(1){
        swiWaitForVBlank();
        if(++frame%3) continue;
        scanKeys(); int h=keysHeld()|keysDown(); unsigned k=0; int look=0;
        if(h&KEY_UP)k|=K_UP;
        if(h&KEY_DOWN)k|=K_DOWN;
        if(h&KEY_LEFT)k|=K_LEFT;
        if(h&KEY_RIGHT)k|=K_RIGHT;
        if(h&KEY_X)k|=K_X;
        if(h&KEY_R)k|=K_RUN;
        if(h&KEY_A)k|=K_JUMP;
        if(h&KEY_Y)k|=K_CAM;
        if(keysHeld()&KEY_TOUCH){ touchPosition t; touchRead(&t); if(lastx>=0) look=(t.px-lastx)*200; lastx=t.px; }
        else lastx=-1;
        game_tick(&g,k,look);
        if(keysDown()&KEY_START) save(&g);
        fx32 e[3],a[3]; game_camera(&g,e,a);
        glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluPerspective(65,256.0f/192.0f,0.1f,40.0f);
        glMatrixMode(GL_MODELVIEW); glLoadIdentity(); gluLookAt(U(e[0]),U(e[1]),U(e[2]),U(a[0]),U(a[1]),U(a[2]),0,1,0);
        glPolyFmt(POLY_ALPHA(31)|POLY_CULL_NONE);
        game_draw(&g);
        glFlush(0);
        printf("\x1b[2J%s\n\nD-pad move  stylus look\nA jump  R run/climb\nX use  Y camera  START save",game_status(&g));
    }
}
