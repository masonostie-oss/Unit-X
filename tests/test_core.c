#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../core/if_best.h"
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
/* a run that clears the room: waits `wait` ticks, then shoots the targets from the spawn point in order */
static uint32_t clear_run(uint8_t *buf, uint32_t cap, int wait){
    ow_game g; ow_ghost gh; ow_input in; int t, i;
    ow_init_gauntlet(&g); ow_ghost_begin(&gh,buf,cap); memset(&in,0,sizeof in);
    for(t=0;t<wait;t++){ ow_ghost_push(&gh,&in); ow_step(&g,&in); }
    for(i=0;i<g.n_targets;i++){
        double x=g.targets[i].pos.x-g.p.pos.x, y=g.targets[i].pos.y-g.p.pos.y-FX(1.6), z=g.targets[i].pos.z-g.p.pos.z, k=65536/6.283185307;
        int yaw=(int)(atan2(x,z)*k), pitch=(int)(atan2(y,sqrt(x*x+z*z))*k), n;
        for(n=0;n<49;n++){                      /* the far ones need a nudge: long shots are a little off (STATUS 5) */
            ow_game try=g; memset(&in,0,sizeof in); in.buttons=OW_B_FIRE;
            in.dyaw=(int16_t)(yaw+(n%7-3)*48-(int16_t)g.p.yaw); in.dpitch=(int16_t)(pitch+(n/7-3)*48-(int16_t)g.p.pitch);
            ow_step(&try,&in); if(!try.targets[i].alive) break;
        }
        ow_ghost_push(&gh,&in); ow_step(&g,&in);
        memset(&in,0,sizeof in);
        for(t=0;t<4&&!g.done;t++){ ow_ghost_push(&gh,&in); ow_step(&g,&in); }
    }
    ow_ghost_end(&gh); return g.done?gh.len:0;
}
static long slurp(const char *path, uint8_t *b, long cap){ FILE *f=fopen(path,"rb"); long n; if(!f) return -1; n=(long)fread(b,1,(size_t)cap,f); fclose(f); return n; }
static void spit(const char *path, const uint8_t *b, long n){ FILE *f=fopen(path,"wb"); if(f){ fwrite(b,1,(size_t)n,f); fclose(f); } }
#define OK(c) do{ if(!(c)){ printf("best run: line %d: %s\n",__LINE__,#c); fails++; } }while(0)
static int test_best(void){
    static const char *N="build/test-best.orp", *T="build/test-best.orp.tmp", *O="build/test-best.owg";
    static uint8_t run[4096], bad[4096], file[OW_MAX_TICKS*8], again[OW_MAX_TICKS*8]; static IfBest a,b;
    uint32_t len=clear_run(run,sizeof run,300), ticks=ow_ghost_time(run,len,0), i; long n; int fails=0;
    remove(N); remove(T); remove(O);
    if(!ticks){ printf("best run: the scripted run no longer clears the room\n"); return 1; }
    OK(!if_best_load(&b,N,O) && !b.ticks);                          /* no files */
    /* an old best.owg that still clears the room is carried over once, and left as it was */
    spit(O,run,(long)len);
    OK(if_best_load(&b,N,O) && b.ticks==ticks && b.len==len && !memcmp(b.data,run,len));
    OK(slurp(O,file,sizeof file)==(long)len && !memcmp(file,run,len));
    remove(O); OK(if_best_load(&b,N,O) && b.ticks==ticks);          /* now from best.orp alone */
    n=slurp(N,file,sizeof file); OK(n>40 && slurp(T,again,sizeof again)<0);
    /* a faster run replaces it on disk, a cut or lost one is refused */
    { uint32_t l2=clear_run(bad,sizeof bad,30); OK(if_best_set(&a,bad,l2) && a.ticks<ticks && if_best_save(&a,N)); }
    OK(if_best_load(&b,N,O) && b.ticks==a.ticks);
    OK(!if_best_set(&b,run,len-16) && b.ticks==a.ticks);
    /* damaged or cut short: no ghost, never a broken one */
    for(i=0;i<(uint32_t)n;i+=7){ memcpy(again,file,(size_t)n); again[i]^=0x10; spit(N,again,n); OK(!if_best_load(&b,N,O) && !b.ticks); }
    spit(N,file,n/2); OK(!if_best_load(&b,N,O));
    /* power cut between Windows' remove and rename: the .tmp is whole and is used */
    remove(N); spit(T,file,n); OK(if_best_load(&b,N,O) && b.ticks==ticks); remove(T);
    /* an old best.owg that no longer clears the room is left out, and nothing is written */
    memcpy(bad,run,len); bad[len-16+3]^=0x40; bad[len-16+4]^=0x20; spit(O,bad,(long)len);     /* last shot goes wide */
    OK(!if_best_load(&b,N,O) && !b.ticks && slurp(N,again,sizeof again)<0);
    spit(O,(const uint8_t*)"\0\0\0\0\0\0\0\0",8); OK(!if_best_load(&b,N,O));
    remove(N); remove(O);
    printf("best run: %u ticks, best.orp %ld bytes, old best.owg carried over %s\n",ticks,n,fails?"FAILED":"ok");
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
    /* 5. the best run on disk */
    fails+=test_best();
    printf(fails?"FAILED (%u)\n":"ALL PASS\n",fails); return fails!=0;
}
