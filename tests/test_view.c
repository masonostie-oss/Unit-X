/* test_view.c - the DSi camera (nds/nds_view.h) against the simulation. The few GL calls it makes are stood in for
   here with OpenGL's own definitions; screen space is x right, y up, -z into the screen. */
#include <math.h>
#include <stdio.h>
#include <string.h>
static double M[4][4];                              /* column vectors: screen = M * world */
static void mul(double b[4][4]){ double r[4][4]; int i,j,k; for(i=0;i<4;i++) for(j=0;j<4;j++){ r[i][j]=0; for(k=0;k<4;k++) r[i][j]+=M[i][k]*b[k][j]; } memcpy(M,r,sizeof M); }
static void ident(double b[4][4]){ int i,j; for(i=0;i<4;i++) for(j=0;j<4;j++) b[i][j]=i==j; }
static void rot(double deg,int a,int c){ double b[4][4], t=deg*3.14159265358979/180; ident(b); b[a][a]=b[c][c]=cos(t); b[a][c]=-sin(t); b[c][a]=sin(t); mul(b); }
static void glRotateX(float d){ rot(d,1,2); }
static void glRotateY(float d){ rot(d,2,0); }
static void glRotateZ(float d){ rot(d,0,1); }
static void glScalef32(int x,int y,int z){ double b[4][4]; ident(b); b[0][0]=x/4096.0; b[1][1]=y/4096.0; b[2][2]=z/4096.0; mul(b); }
static void glTranslatef(float x,float y,float z){ double b[4][4]; ident(b); b[0][3]=x; b[1][3]=y; b[2][3]=z; mul(b); }
#include "../nds/nds_view.h"

/* a point w metres from the eye along (x,y,z), on screen */
static void see(const ow_pilot *p, double x, double y, double z, double s[3]){
    double w[4]; int i,j;
    ident(M); nds_view(p);
    w[0]=(p->pos.x/4096.0+x)/8; w[1]=(p->pos.y/4096.0+(p->crouch?0.9:1.6)+y)/8; w[2]=(p->pos.z/4096.0+z)/8; w[3]=1;
    for(i=0;i<3;i++) for(s[i]=0,j=0;j<4;j++) s[i]+=8*M[i][j]*w[j];
}
static int fails;
static void check(int ok, const char *what, int yaw, int pitch, const double s[3]){
    if(!ok){ if(fails<8) printf("view: %s at yaw %d, pitch %d: %.2f %.2f %.2f\n",what,yaw*360/65536,pitch*360/65536,s[0],s[1],s[2]); fails++; }
}
#define NEAR(v,x,y,z) (fabs(v[0]-(x))<0.03 && fabs(v[1]-(y))<0.03 && fabs(v[2]-(z))<0.03)

int main(void){
    int yaw,pitch,k; double s[3]; ow_game g; ow_input in;
    for(yaw=0;yaw<65536;yaw+=65536/24) for(pitch=-12000;pitch<=12000;pitch+=4000){
        ow_pilot p; memset(&p,0,sizeof p); p.pos.x=FX(3); p.pos.y=FX(2); p.pos.z=FX(-7); p.yaw=(uint16_t)yaw; p.pitch=(uint16_t)pitch; p.crouch=pitch<0;
        { double sy=fx_sin(p.yaw)/4096.0, cy=fx_cos(p.yaw)/4096.0, sp=fx_sin(p.pitch)/4096.0, cp=fx_cos(p.pitch)/4096.0;
          see(&p,sy*cp,sp,cy*cp,s);  check(NEAR(s,0,0,-1),"the shot is off the middle",yaw,pitch,s);
          see(&p,cy,0,-sy,s);        check(NEAR(s,1,0,0),"the sim's right isn't the screen's",yaw,pitch,s); }
        see(&p,0,1,0,s);             check(s[1]>0,"up isn't up",yaw,pitch,s);
    }
    /* the pad as the sim takes it: up, down, right, left each move you that way on screen */
    for(yaw=0;yaw<65536;yaw+=65536/24) for(k=0;k<4;k++){
        static const int mx[4]={0,0,100,-100}, my[4]={100,-100,0,0};
        double x,z; ow_init_gauntlet(&g); g.p.yaw=(uint16_t)yaw; g.p.pos.z=FX(-20); x=g.p.pos.x; z=g.p.pos.z;
        memset(&in,0,sizeof in); in.mx=(int8_t)mx[k]; in.my=(int8_t)my[k];
        { ow_pilot from=g.p; double d; int t; for(t=0;t<10;t++) ow_step(&g,&in);
          x=(g.p.pos.x-x)/4096; z=(g.p.pos.z-z)/4096; d=sqrt(x*x+z*z); if(d<0.5) d=1e-9;
          see(&from,x/d,0,z/d,s); check(NEAR(s,mx[k]/100.0,0,-my[k]/100.0),k<2?"up or down on the pad":"left or right on the pad",yaw,0,s); }
    }
    /* looking right moves what was ahead to the left; looking up moves it down */
    { ow_pilot p; memset(&p,0,sizeof p); p.yaw=2000; see(&p,0,0,1,s); check(s[0]<-0.1&&s[2]<0,"looking right",2000,0,s);
      p.yaw=0; p.pitch=2000; see(&p,0,0,1,s); check(s[1]<-0.1&&s[2]<0,"looking up",0,2000,s); }
    printf("DSi view: %s\n",fails?"FAILED":"up, right and the shot match the sim at every angle"); return fails!=0;
}
