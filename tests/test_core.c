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
    if(ow_state_crc(&b)!=0xc98e505eu){ printf("check number changed (expected c98e505e)\n"); fails++; }
    printf("wallrun=%d slide=%d airborne=%d maxspeed=%.2f m/s\n",saw_wall,saw_slide,saw_air,maxsp/4096.0);
    if(!saw_wall||!saw_slide||!saw_air) fails++;
    /* 2. carbine hit: spawn, look straight down +z, dummy at (0,1.2,-12) */
    ow_init_gauntlet(&a); memset(&in,0,sizeof in); in.buttons=OW_B_FIRE; ow_step(&a,&in);
    printf("carbine hit target0: %s\n",a.targets[0].alive?"NO":"yes"); if(a.targets[0].alive) fails++;
    /* 3. occlusion: fire at target3 behind low block? aim at (0,3.2,12) from spawn through block top (y<=2) */
    ow_init_gauntlet(&a); in.buttons=OW_B_FIRE; in.dpitch=2000; ow_step(&a,&in);   /* ~11deg up */
    printf("floor sanity: y=%.3f on_ground=%d\n",a.p.pos.y/4096.0,a.p.on_ground); if(a.p.pos.y!=0) fails++;
    /* 4. wall-run scenario: run into west wall at angle, hold forward */
    ow_init_gauntlet(&a); a.p.pos.x=FX(-30); a.p.pos.z=FX(0); a.p.yaw=(uint16_t)(65536*3/4+3000);  /* facing -x-ish, +z drift */
    a.p.vel.x=-FX(5); a.p.vel.z=FX(3); memset(&in,0,sizeof in); in.my=100; in.buttons=OW_B_JUMP; ow_step(&a,&in); in.buttons=0;
    for(t=0;t<40;t++) ow_step(&a,&in);
    printf("wallrun test: wallrun_ticks=%u y=%.2f speed=%.2f\n",a.p.wallrun_ticks,a.p.pos.y/4096.0,ow_speed(&a)/4096.0);
    if(!a.p.wallrun_ticks) fails++;
    printf(fails?"FAILED (%u)\n":"ALL PASS\n",fails); return fails!=0;
}
