#include <stdio.h>
#include <string.h>
#include "../core/ow_game.h"
static uint32_t rs=12345; static uint32_t rnd(void){ rs=rs*1664525u+1013904223u; return rs>>8; }
static ow_input gen(uint32_t t){
    ow_input in; memset(&in,0,sizeof in);
    in.my=(t%90<70)?100:0; in.mx=(int8_t)((int)(t/45%3)-1)*60;
    in.buttons=0; if((t%37)==5||(t%61)==9) in.buttons|=OW_B_JUMP; if(t%113>90) in.buttons|=OW_B_CROUCH; if(t%7==0) in.buttons|=OW_B_FIRE;
    in.dyaw=(int16_t)((rnd()%400)-200)+((t%200<10)?900:0); in.dpitch=(int16_t)((rnd()%60)-30);
    return in;
}
/* runs at the west wall 30 degrees off it at full speed and jumps with the pilot's edge gap m from the wall, then
   holds forward until the wall-run ends. Returns ticks spent on the wall; fills how the run went */
typedef struct { int ticks; fx32 vy_in, y_end, v_end, sink; } wr_run;
static int wallrun(wr_run *r, fx32 gap){
    ow_game g; ow_input in; int t; memset(r,0,sizeof *r);
    ow_init_gauntlet(&g); memset(&in,0,sizeof in); in.my=100;
    g.p.yaw=(uint16_t)(65536-65536/12); g.p.pos.x=FX(-31.6)+gap; g.p.pos.z=FX(-20);
    g.p.vel.x=fx_mul(fx_sin(g.p.yaw),FX(7)); g.p.vel.z=fx_mul(fx_cos(g.p.yaw),FX(7));
    in.buttons=OW_B_JUMP; ow_step(&g,&in); in.buttons=0;
    for(t=0;t<120;t++){
        fx32 vy=g.p.vel.y; ow_step(&g,&in);
        if(g.p.on_ground) break;
        if(!g.p.wall_nx){ if(r->ticks) break; continue; }
        if(!r->ticks) r->vy_in=vy;
        r->ticks++; r->y_end=g.p.pos.y; r->v_end=ow_speed(&g); r->sink=fx_max(r->sink,-g.p.vel.y);
    }
    return r->ticks;
}
static int test_wallrun(void){
    int i, fails=0, full=0, late=0; wr_run r;
    for(i=0;i<40;i++){                          /* 0.1 m to 4 m out: from catching it at once to catching it on the way down */
        wallrun(&r,FX(0.1)*(i+1)); if(!r.ticks) continue;
        if(r.sink>FX(0.6)){ printf("wall-run sinks at %.2f m/s, gap %.1f m\n",r.sink/4096.0,(i+1)/10.0); fails++; }
        if(r.vy_in>=0){                         /* caught by the top of the jump: all 60 ticks, still off the floor, up to speed */
            full++;
            if(r.ticks!=2*OW_TICK_HZ || r.y_end<=0 || r.v_end<FX(8.9)){
                printf("wall-run ended early: gap %.1f m, %d ticks, y=%.2f, %.2f m/s\n",(i+1)/10.0,r.ticks,r.y_end/4096.0,r.v_end/4096.0); fails++; }
        } else late++;
    }
    wallrun(&r,FX(1.0));
    printf("wall-run: %d ticks from a plain jump, y=%.2f at the end, %.2f m/s (%d caught it by the top of the jump, %d on the way down)\n",
           r.ticks,r.y_end/4096.0,r.v_end/4096.0,full,late);
    if(full<10||late<5) fails++;                /* the sweep has to cover both */
    return fails;
}
int main(void){
    static uint8_t buf[65536]; ow_game a,b; ow_ghost gh; ow_ghost_reader rd; ow_input in; uint32_t t,fails=0;
    int saw_wall=0,saw_slide=0,saw_air=0; fx32 maxsp=0;
    /* 1. determinism: record run A, replay into B, compare state CRC every tick */
    ow_init_gauntlet(&a); ow_ghost_begin(&gh,buf,sizeof buf);
    static uint32_t crcs[OW_MAX_TICKS];
    for(t=0;t<3000;t++){ in=gen(t); ow_ghost_push(&gh,&in); ow_step(&a,&in); crcs[t]=ow_state_crc(&a);
        if(a.p.wallrun_ticks&&(a.p.wall_nx||a.p.wall_nz)) saw_wall=1;
        if(a.p.sliding) saw_slide=1;
        if(!a.p.on_ground) saw_air=1;
        if(ow_speed(&a)>maxsp) maxsp=ow_speed(&a); }
    ow_ghost_end(&gh);
    ow_init_gauntlet(&b); ow_ghost_read_begin(&rd,buf,gh.len); t=0;
    while(ow_ghost_read(&rd,&in)){ ow_step(&b,&in); if(ow_state_crc(&b)!=crcs[t]){ printf("DIVERGE at tick %u\n",t); fails++; break; } t++; }
    printf("replay ticks=%u/%u ghost=%u bytes (raw %u) final crc=%08x\n",t,gh.ticks,gh.len,gh.ticks*7,ow_state_crc(&b));
    if(t!=gh.ticks) fails++;
    /* check number: the 3000-tick run must end in exactly this state on every machine.
       It changes only when the simulation is meant to change (then update it here and in CI). */
    printf("check number: %08x\n",ow_state_crc(&b));
    if(ow_state_crc(&b)!=0xb8176368u){ printf("check number changed (expected b8176368)\n"); fails++; }
    printf("wallrun=%d slide=%d airborne=%d maxspeed=%.2f m/s\n",saw_wall,saw_slide,saw_air,maxsp/4096.0);
    if(!saw_wall||!saw_slide||!saw_air) fails++;
    /* 2. carbine hit: spawn, look straight down +z, dummy at (0,1.2,-12) */
    ow_init_gauntlet(&a); memset(&in,0,sizeof in); in.buttons=OW_B_FIRE; ow_step(&a,&in);
    printf("carbine hit target0: %s\n",a.targets[0].alive?"NO":"yes"); if(a.targets[0].alive) fails++;
    /* 3. occlusion: fire at target3 behind low block? aim at (0,3.2,12) from spawn through block top (y<=2) */
    ow_init_gauntlet(&a); in.buttons=OW_B_FIRE; in.dpitch=2000; ow_step(&a,&in);   /* ~11deg up */
    printf("floor sanity: y=%.3f on_ground=%d\n",a.p.pos.y/4096.0,a.p.on_ground); if(a.p.pos.y!=0) fails++;
    /* 4. wall-run: a plain jump at the west wall has to give the full two seconds */
    fails+=test_wallrun();
    printf(fails?"FAILED (%u)\n":"ALL PASS\n",fails); return fails!=0;
}
