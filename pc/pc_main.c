/* pc_main.c - PC frontend (SDL2). Fixed 30 Hz sim, render interpolation not needed for Phase 1.
   WASD move, mouse look, SPACE jump, LCTRL/LSHIFT crouch+slide, LMB carbine, R reset, ESC quit.
   Finishing a run saves best ghost to best.owg; the best ghost replays as an orange marker. */
#include <SDL.h>
#include <stdio.h>
#include <math.h>
#include "../core/ow_game.h"

static float W=1280,H=720;
typedef struct { float x,y,z; } f3;
static f3 cam; static float cyaw,cpitch,croll;
static int proj(f3 p,float *sx,float *sy){
    float dx=p.x-cam.x,dy=p.y-cam.y,dz=p.z-cam.z;
    float x=dx*cosf(cyaw)-dz*sinf(cyaw), z=dx*sinf(cyaw)+dz*cosf(cyaw);
    float y=dy*cosf(cpitch)-z*sinf(cpitch); z=dy*sinf(cpitch)+z*cosf(cpitch);
    if(z<0.1f) return 0; float f=H*0.9f/z, rx=x*f, ry=-y*f;
    *sx=W/2+rx*cosf(croll)-ry*sinf(croll); *sy=H/2+rx*sinf(croll)+ry*cosf(croll); return 1;
}
static f3 F(ow_v3 v){ f3 r={v.x/4096.f,v.y/4096.f,v.z/4096.f}; return r; }
static void line3(SDL_Renderer *r,f3 a,f3 b){ float x0,y0,x1,y1; if(proj(a,&x0,&y0)&&proj(b,&x1,&y1)) SDL_RenderDrawLineF(r,x0,y0,x1,y1); }
static void box(SDL_Renderer *r,const ow_solid *s){
    f3 a=F(s->min),b=F(s->max); int i;
    f3 c[8]; for(i=0;i<8;i++){ c[i].x=(i&1)?b.x:a.x; c[i].y=(i&2)?b.y:a.y; c[i].z=(i&4)?b.z:a.z; }
    static const int e[12][2]={{0,1},{2,3},{4,5},{6,7},{0,2},{1,3},{4,6},{5,7},{0,4},{1,5},{2,6},{3,7}};
    if(s->flags&OW_S_WALLRUN) SDL_SetRenderDrawColor(r,255,170,0,255); else SDL_SetRenderDrawColor(r,110,120,130,255);
    for(i=0;i<12;i++) line3(r,c[e[i][0]],c[e[i][1]]);
}
static void ring(SDL_Renderer *r,f3 p,float rad){
    int i; for(i=0;i<16;i++){ float a=i*0.3927f,b=(i+1)*0.3927f; f3 u={p.x+cosf(a)*rad,p.y+sinf(a)*rad,p.z},v={p.x+cosf(b)*rad,p.y+sinf(b)*rad,p.z}; line3(r,u,v); }
}
int main(int argc,char **argv){
    (void)argc;(void)argv;
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window *win=SDL_CreateWindow("Ironfall - Gauntlet",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,(int)W,(int)H,0);
    SDL_Renderer *rn=SDL_CreateRenderer(win,-1,SDL_RENDERER_PRESENTVSYNC);
    SDL_SetRelativeMouseMode(SDL_TRUE);
    static ow_game g,ghost_g; static uint8_t rec[OW_MAX_TICKS*8], best[OW_MAX_TICKS*8]; uint32_t best_len=0, best_ticks=0;
    ow_ghost gh; ow_ghost_reader rd; int have_best=0;
    { FILE *f=fopen("best.owg","rb"); if(f){ best_len=(uint32_t)fread(best,1,sizeof best,f); fclose(f); have_best=best_len>=8; } }
    ow_init_gauntlet(&g); ow_init_gauntlet(&ghost_g); ow_ghost_begin(&gh,rec,sizeof rec); ow_ghost_read_begin(&rd,best,best_len);
    uint32_t last=SDL_GetTicks(), acc=0; int run=1, mdx=0, mdy=0, saved=0;
    while(run){
        SDL_Event e; while(SDL_PollEvent(&e)){ if(e.type==SDL_QUIT||(e.type==SDL_KEYDOWN&&e.key.keysym.sym==SDLK_ESCAPE)) run=0;
            if(e.type==SDL_MOUSEMOTION){ mdx+=e.motion.xrel; mdy+=e.motion.yrel; } }
        uint32_t now=SDL_GetTicks(); acc+=now-last; last=now;
        while(acc>=1000/OW_TICK_HZ){
            acc-=1000/OW_TICK_HZ;
            const Uint8 *k=SDL_GetKeyboardState(NULL); uint32_t mb=SDL_GetMouseState(NULL,NULL);
            ow_input in; in.mx=(k[SDL_SCANCODE_D]-k[SDL_SCANCODE_A])*100; in.my=(k[SDL_SCANCODE_W]-k[SDL_SCANCODE_S])*100;
            in.dyaw=(int16_t)(mdx*20); in.dpitch=(int16_t)(-mdy*20); mdx=mdy=0;
            in.buttons=(k[SDL_SCANCODE_SPACE]?OW_B_JUMP:0)|((k[SDL_SCANCODE_LCTRL]||k[SDL_SCANCODE_LSHIFT])?OW_B_CROUCH:0)|((mb&SDL_BUTTON(1))?OW_B_FIRE:0)|(k[SDL_SCANCODE_R]?OW_B_RESET:0);
            if(in.buttons&OW_B_RESET){ ow_init_gauntlet(&g); ow_init_gauntlet(&ghost_g); ow_ghost_begin(&gh,rec,sizeof rec); ow_ghost_read_begin(&rd,best,best_len); saved=0; continue; }
            if(!g.done){ ow_ghost_push(&gh,&in); ow_step(&g,&in); }
            else if(!saved){ ow_ghost_end(&gh);
                if(!have_best||g.finish_tick<best_ticks){ FILE *f=fopen("best.owg","wb"); if(f){ fwrite(rec,1,gh.len,f); fclose(f); } memcpy(best,rec,gh.len); best_len=gh.len; best_ticks=g.finish_tick; have_best=1; }
                saved=1; }
            ow_input gi; if(have_best&&!ghost_g.done&&ow_ghost_read(&rd,&gi)) ow_step(&ghost_g,&gi);
        }
        cam=F(g.p.pos); cam.y+=(g.p.crouch?0.9f:1.6f); cyaw=g.p.yaw*6.2831853f/65536.f; cpitch=(int16_t)g.p.pitch*6.2831853f/65536.f; croll=g.p.roll*6.2831853f/65536.f;
        SDL_SetRenderDrawColor(rn,18,22,30,255); SDL_RenderClear(rn);
        int i; for(i=0;i<g.n_solids;i++) box(rn,&g.solids[i]);
        SDL_SetRenderDrawColor(rn,0,230,255,255);
        for(i=0;i<g.n_targets;i++) if(g.targets[i].alive){ f3 c=F(g.targets[i].pos); ring(rn,c,0.7f); }
        if(have_best){ SDL_SetRenderDrawColor(rn,255,140,0,255); f3 gp=F(ghost_g.p.pos); gp.y+=1.0f; ring(rn,gp,0.3f); }
        SDL_SetRenderDrawColor(rn,255,255,255,255); SDL_RenderDrawLineF(rn,W/2-8,H/2,W/2+8,H/2); SDL_RenderDrawLineF(rn,W/2,H/2-8,W/2,H/2+8);
        /* speedometer bar (HUD) */
        { float sp=ow_speed(&g)/4096.f; SDL_FRect b={20,H-30,sp*12,12}; SDL_SetRenderDrawColor(rn,sp>7?255:0,sp>7?170:230,sp>7?0:255,255); SDL_RenderFillRectF(rn,&b); }
        char t[96]; snprintf(t,sizeof t,"Ironfall Gauntlet  %.2fs  %.1f m/s  %s",(g.done?g.finish_tick:g.tick)/(float)OW_TICK_HZ,ow_speed(&g)/4096.f,g.done?"CLEAR (R to retry)":"");
        SDL_SetWindowTitle(win,t); SDL_RenderPresent(rn);
    }
    SDL_Quit(); return 0;
}
