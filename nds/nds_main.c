/* nds_main.c - DS/DSi frontend (BlocksDS + libnds: make -f Makefile.ds). Untested on hardware/emulator yet.
   D-pad move, R jump, B crouch/slide, L fire, X reset, touch-drag on bottom screen = look (aim).
   30 Hz sim locked to vblank (60/2). World coords are 64 m; GX v16 is 4.12 (+-8), so draw at 1/8 scale. */
#include <nds.h>
#include <stdio.h>
#include "plat/ow_nds.h"
#include "ow_game.h"
static ow_game g;
#define S(v) ((v16)((v)>>3))
static void quad(ow_v3 a,ow_v3 b,int ax,uint8_t flag){
    (void)ax; if(flag) glColor3b(255,150,0); else glColor3b(120,130,140);
    glBegin(GL_QUADS);
    glVertex3v16(S(a.x),S(a.y),S(a.z));glVertex3v16(S(b.x),S(a.y),S(a.z));glVertex3v16(S(b.x),S(b.y),S(a.z));glVertex3v16(S(a.x),S(b.y),S(a.z));
    glVertex3v16(S(a.x),S(a.y),S(b.z));glVertex3v16(S(a.x),S(b.y),S(b.z));glVertex3v16(S(b.x),S(b.y),S(b.z));glVertex3v16(S(b.x),S(a.y),S(b.z));
    glVertex3v16(S(a.x),S(a.y),S(a.z));glVertex3v16(S(a.x),S(b.y),S(a.z));glVertex3v16(S(a.x),S(b.y),S(b.z));glVertex3v16(S(a.x),S(a.y),S(b.z));
    glVertex3v16(S(b.x),S(a.y),S(a.z));glVertex3v16(S(b.x),S(a.y),S(b.z));glVertex3v16(S(b.x),S(b.y),S(b.z));glVertex3v16(S(b.x),S(b.y),S(a.z));
    glEnd();
}
int main(void){
    ow_nds_boot();                 /* shared with Voxel X: error screen, full DSi speed, vblank clock */
    videoSetMode(MODE_0_3D); glInit(); glEnable(GL_ANTIALIAS); glClearColor(3,4,6,31); glClearPolyID(63); glClearDepth(0x7FFF);
    glViewport(0,0,255,191); consoleDemoInit();
    ow_init_gauntlet(&g); touchPosition t0,t1; int touching=0;
    while(1){
        scanKeys(); uint32_t k=keysHeld(); ow_input in={0};
        in.my=(k&KEY_UP?100:0)-(k&KEY_DOWN?100:0); in.mx=(k&KEY_RIGHT?100:0)-(k&KEY_LEFT?100:0);
        in.buttons=(k&KEY_R?OW_B_JUMP:0)|(k&KEY_B?OW_B_CROUCH:0)|(k&KEY_L?OW_B_FIRE:0)|(k&KEY_X?OW_B_RESET:0);
        if(k&KEY_TOUCH){ touchRead(&t1); if(touching){ in.dyaw=(int16_t)((t1.px-t0.px)*160); in.dpitch=(int16_t)(-(t1.py-t0.py)*160); } t0=t1; touching=1; } else touching=0;
        static uint8_t half; if(!(half++&1)) ow_step(&g,&in);
        glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluPerspective(80,256.0/192.0,0.05,40);
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        glRotateZ(g.p.roll*360/65536.0f);
        glRotateX(-((int16_t)g.p.pitch)*360/65536.0f); glRotateY(g.p.yaw*360/65536.0f);
        glTranslatef(-(g.p.pos.x/32768.0f),-((g.p.pos.y+(g.p.crouch?3686:6554))/32768.0f),-(g.p.pos.z/32768.0f));
        glPolyFmt(POLY_ALPHA(31)|POLY_CULL_NONE|POLY_ID(1));
        for(int i=0;i<g.n_solids;i++) quad(g.solids[i].min,g.solids[i].max,0,g.solids[i].flags);
        glColor3b(0,230,255);
        for(int i=0;i<g.n_targets;i++) if(g.targets[i].alive){ ow_v3 c=g.targets[i].pos; ow_v3 a={c.x-2867,c.y-2867,c.z-2867}, b={c.x+2867,c.y+2867,c.z+2867}; quad(a,b,0,0); }
        glFlush(0); swiWaitForVBlank();
        printf("\x1b[0;0H%2u.%02us  %2d m/s ",(unsigned)(g.tick/30),(unsigned)((g.tick%30)*100/30),(int)(ow_speed(&g)>>12));
    }
}
