/* ow_game.c - Ironfall Phase 1: pilot movement, carbine hitscan, Gauntlet room, ghosts */
#include "ow_game.h"
#include "ow_crc.h"

/* ---- tunables (m, m/s, m/s^2 as fx32) ---- */
#define RUN        FX(7)
#define GRAV       FX(24)
#define JUMP_V     FX(8)
#define DJUMP_V    FX(7)
#define GROUND_ACC FX(60)
#define AIR_ACC    FX(20)
#define OVERSPEED_DRAG FX(10)
#define STOP_DRAG  FX(40)
#define SLIDE_MIN  FX(6)
#define SLIDE_END  (FX(2)+FX_ONE/2)
#define SLIDE_DRAG FX(3)
#define WR_MIN     FX(3)
#define WR_SPEED   FX(9)
#define WR_ACC     FX(1)                  /* gained per tick up to WR_SPEED */
#define WR_RISE    FX(3)                  /* climb and sink limits on the wall, held every tick. A jump that */
#define WR_SINK    FX(0.6)                /* catches the wall by its top (1.2 m) stays up for all of WR_TICKS */
#define WR_TICKS   60
#define HALF_W     FX(0.4)
#define H_STAND    FX(1.8)
#define H_CROUCH   FX(1.0)
#define EYE_STAND  FX(1.6)
#define EYE_CROUCH FX(0.9)
#define PITCH_MAX  15000
#define CARBINE_CD 4
#define STEP(v)    ((v)/OW_TICK_HZ)

static fx32 v2len(fx32 x, fx32 z){ return (fx32)fx_isqrt64((uint64_t)((int64_t)x*x+(int64_t)z*z)); }

static ow_v3 V(fx32 x,fx32 y,fx32 z){ ow_v3 v={x,y,z}; return v; }
static void add_solid(ow_game *g, fx32 x0,fx32 y0,fx32 z0, fx32 x1,fx32 y1,fx32 z1, uint8_t fl){
    ow_solid *s=&g->solids[g->n_solids++]; s->min=V(x0,y0,z0); s->max=V(x1,y1,z1); s->flags=fl;
}
static void add_target(ow_game *g, fx32 x,fx32 y,fx32 z){
    ow_target *t=&g->targets[g->n_targets++]; t->pos=V(x,y,z); t->radius=FX(0.7); t->alive=1;
}

void ow_init_gauntlet(ow_game *g){
    uint8_t *p=(uint8_t*)g; uint32_t i; for(i=0;i<sizeof(*g);i++) p[i]=0;
    /* 64 m room: x,z in [-32,32]; local coords stay within 4.12 GX range after /8 scale */
    add_solid(g, FX(-33),FX(-1),FX(-33), FX(33),FX(0),FX(33), 0);            /* floor */
    add_solid(g, FX(-33),FX(20),FX(-33), FX(33),FX(21),FX(33), 0);           /* ceiling */
    add_solid(g, FX(-33),FX(0),FX(-33), FX(-32),FX(20),FX(33), OW_S_WALLRUN); /* west lane */
    add_solid(g, FX(32),FX(0),FX(-33),  FX(33),FX(20),FX(33),  OW_S_WALLRUN); /* east lane */
    add_solid(g, FX(-33),FX(0),FX(-33), FX(33),FX(20),FX(-32), 0);           /* south */
    add_solid(g, FX(-33),FX(0),FX(32),  FX(33),FX(20),FX(33),  0);           /* north */
    add_solid(g, FX(-6),FX(0),FX(10),  FX(6),FX(2),FX(14), 0);               /* low block */
    add_solid(g, FX(14),FX(0),FX(-6),  FX(16),FX(8),FX(-4), OW_S_WALLRUN);   /* chevron pillar */
    add_solid(g, FX(-20),FX(0),FX(-5), FX(-10),FX(5),FX(5), 0);              /* ledge */
    g->p.pos=V(0,0,FX(-28)); g->p.on_ground=1;
    add_target(g, FX(0),    FX(1.2), FX(-12));
    add_target(g, FX(-15),  FX(6.2), FX(0));
    add_target(g, FX(-30.5),FX(9),   FX(10));
    add_target(g, FX(0),    FX(3.2), FX(12));
    add_target(g, FX(30),   FX(1.2), FX(28));
    g->last_hit=-1;
}

/* ---- collision ---- */
static int overlap(const ow_pilot *p, fx32 h, const ow_solid *s){
    return p->pos.x+HALF_W>s->min.x && p->pos.x-HALF_W<s->max.x &&
           p->pos.y+h>s->min.y     && p->pos.y<s->max.y &&
           p->pos.z+HALF_W>s->min.z && p->pos.z-HALF_W<s->max.z;
}
/* axis 0=x 1=y 2=z; returns 1 if blocked */
static int move_axis(ow_game *g, int axis, fx32 d, fx32 h){
    ow_pilot *p=&g->p; fx32 *pc=axis==0?&p->pos.x:(axis==1?&p->pos.y:&p->pos.z);
    fx32 *vc=axis==0?&p->vel.x:(axis==1?&p->vel.y:&p->vel.z);
    int i, hit=0; *pc+=d;
    for(i=0;i<g->n_solids;i++){
        const ow_solid *s=&g->solids[i]; if(!overlap(p,h,s)) continue;
        if(axis==0){ *pc = d>0 ? s->min.x-HALF_W : s->max.x+HALF_W; }
        else if(axis==2){ *pc = d>0 ? s->min.z-HALF_W : s->max.z+HALF_W; }
        else { *pc = d>0 ? s->min.y-h : s->max.y; }
        *vc=0; hit=1;
    }
    return hit;
}
/* probe for a chevron wall within 0.15 m; fills normal (pointing away from wall) */
static int probe_wall(const ow_game *g, fx32 h, int8_t *nx, int8_t *nz){
    static const int8_t dir[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
    const fx32 m=FX(0.15); int d,i;
    for(d=0;d<4;d++){
        ow_pilot t=g->p; t.pos.x+=dir[d][0]*m; t.pos.z+=dir[d][1]*m;
        for(i=0;i<g->n_solids;i++){
            const ow_solid *s=&g->solids[i];
            if((s->flags&OW_S_WALLRUN) && overlap(&t,h,s)){ *nx=-dir[d][0]; *nz=-dir[d][1]; return 1; }
        }
    }
    return 0;
}

/* ---- hitscan: sphere targets, occluded by solids (slab test) ---- */
static int ray_solid_t(ow_v3 o, ow_v3 d, const ow_solid *s, fx32 *tout){
    int64_t tmin=0, tmax=((int64_t)FX(200));
    fx32 oc[3]={o.x,o.y,o.z}, dc[3]={d.x,d.y,d.z}, lo[3]={s->min.x,s->min.y,s->min.z}, hi[3]={s->max.x,s->max.y,s->max.z};
    int a;
    for(a=0;a<3;a++){
        if(dc[a]==0){ if(oc[a]<lo[a]||oc[a]>hi[a]) return 0; continue; }
        int64_t t1=fx_div(lo[a]-oc[a],dc[a]), t2=fx_div(hi[a]-oc[a],dc[a]);
        if(t1>t2){ int64_t t=t1; t1=t2; t2=t; }
        if(t1>tmin) tmin=t1;
        if(t2<tmax) tmax=t2;
        if(tmin>tmax) return 0;
    }
    *tout=(fx32)tmin; return 1;
}
static void fire_carbine(ow_game *g){
    ow_pilot *p=&g->p; fx32 eye=p->crouch?EYE_CROUCH:EYE_STAND;
    ow_v3 o=V(p->pos.x,p->pos.y+eye,p->pos.z), d;
    fx32 cp=fx_cos(p->pitch);
    d.x=fx_mul(fx_sin(p->yaw),cp); d.y=fx_sin(p->pitch); d.z=fx_mul(fx_cos(p->yaw),cp);
    fx32 wall_t=FX(200); int i;
    for(i=0;i<g->n_solids;i++){ fx32 t; if(ray_solid_t(o,d,&g->solids[i],&t) && t<wall_t) wall_t=t; }
    int best=-1; fx32 best_t=wall_t;
    for(i=0;i<g->n_targets;i++){
        ow_target *tg=&g->targets[i]; if(!tg->alive) continue;
        fx32 cx=tg->pos.x-o.x, cy=tg->pos.y-o.y, cz=tg->pos.z-o.z;
        fx32 t=fx_mul(cx,d.x)+fx_mul(cy,d.y)+fx_mul(cz,d.z);
        if(t<=0||t>=best_t) continue;
        int64_t c2=((int64_t)cx*cx+(int64_t)cy*cy+(int64_t)cz*cz)>>FX_SHIFT;
        int64_t d2=c2-(((int64_t)t*t)>>FX_SHIFT);
        int64_t r2=((int64_t)tg->radius*tg->radius)>>FX_SHIFT;
        if(d2<=r2){ best=i; best_t=t; }
    }
    if(best>=0){ g->targets[best].alive=0; g->last_hit=(int8_t)best; }
}

fx32 ow_speed(const ow_game *g){ return v2len(g->p.vel.x,g->p.vel.z); }

void ow_step(ow_game *g, const ow_input *in){
    ow_pilot *p=&g->p; g->last_hit=-1;
    if(in->buttons & OW_B_RESET){ ow_init_gauntlet(g); return; }
    if(g->done) return;

    /* look */
    p->yaw=(uint16_t)(p->yaw+in->dyaw);
    { int32_t pt=(int16_t)p->pitch+in->dpitch; if(pt>PITCH_MAX)pt=PITCH_MAX; if(pt<-PITCH_MAX)pt=-PITCH_MAX; p->pitch=(uint16_t)(int16_t)pt; }

    uint8_t jump_edge=(in->buttons&OW_B_JUMP)&&!(p->prev_buttons&OW_B_JUMP);
    uint8_t crouch_held=(in->buttons&OW_B_CROUCH)!=0;
    p->prev_buttons=in->buttons;

    /* wish direction (unit or shorter), fx */
    fx32 sy=fx_sin(p->yaw), cy=fx_cos(p->yaw);
    fx32 fwd=(fx32)in->my*FX_ONE/100, str=(fx32)in->mx*FX_ONE/100;
    fx32 wx=fx_mul(sy,fwd)+fx_mul(cy,str), wz=fx_mul(cy,fwd)-fx_mul(sy,str);
    fx32 wl=v2len(wx,wz); if(wl>FX_ONE){ wx=fx_div(wx,wl); wz=fx_div(wz,wl); wl=FX_ONE; }
    fx32 hs=v2len(p->vel.x,p->vel.z);

    /* slide / crouch state */
    if(p->on_ground){
        if(crouch_held && !p->sliding && hs>=SLIDE_MIN) p->sliding=1;
        if(!crouch_held || hs<SLIDE_END) p->sliding=0;
    } else if(!crouch_held) p->sliding=0;
    p->crouch=crouch_held;
    fx32 h=p->crouch?H_CROUCH:H_STAND;

    /* wall detection */
    int8_t nx=0,nz=0; int on_wall=0;
    if(!p->on_ground && p->wallrun_ticks<WR_TICKS && hs>=WR_MIN && in->my>0)
        on_wall=probe_wall(g,h,&nx,&nz);

    if(on_wall){
        if(p->wall_nx!=nx||p->wall_nz!=nz||p->wallrun_ticks==0) p->double_used=0;
        p->wall_nx=nx; p->wall_nz=nz; p->wallrun_ticks++;
        /* tangent along wall, aligned with view */
        fx32 tx=-nz*FX_ONE, tz=nx*FX_ONE;
        if(fx_mul(tx,sy)+fx_mul(tz,cy)<0){ tx=-tx; tz=-tz; }
        fx32 sp=fx_max(hs, fx_min(hs+WR_ACC,WR_SPEED));                        /* speed up to 9, never slow down */
        p->vel.x=fx_mul(tx,sp)-nx*FX_ONE; p->vel.z=fx_mul(tz,sp)-nz*FX_ONE;   /* hug the wall */
        p->vel.y=fx_clamp(p->vel.y-STEP(GRAV)/7, -WR_SINK, WR_RISE);           /* ~15% gravity, slow sink */
        if(jump_edge){                                                         /* wall kick */
            p->vel.x=fx_mul(tx,sp)+nx*5*FX_ONE; p->vel.z=fx_mul(tz,sp)+nz*5*FX_ONE; p->vel.y=JUMP_V;
            p->wall_nx=p->wall_nz=0; p->wallrun_ticks=WR_TICKS; /* no instant re-latch */
        }
        { fx32 tr=(fx_mul(tx,cy)-fx_mul(tz,sy))>0?700:-700; /* roll units, tilt away from wall side */
          if(p->roll<tr) p->roll+=100; else if(p->roll>tr) p->roll-=100; }
    } else {
        p->wall_nx=p->wall_nz=0;
        if(p->roll>0)p->roll-=100; else if(p->roll<0)p->roll+=100;
        if(p->on_ground){
            if(jump_edge){ p->vel.y=JUMP_V; p->on_ground=0; p->sliding=0; }
            else if(p->sliding){
                fx32 nh=hs-STEP(SLIDE_DRAG); if(nh<0)nh=0;
                if(hs>0){ p->vel.x=fx_mul(p->vel.x,fx_div(nh,hs)); p->vel.z=fx_mul(p->vel.z,fx_div(nh,hs)); }
            } else if(wl==0){
                fx32 nh=hs-STEP(STOP_DRAG); if(nh<0)nh=0;
                if(hs>0){ p->vel.x=fx_mul(p->vel.x,fx_div(nh,hs)); p->vel.z=fx_mul(p->vel.z,fx_div(nh,hs)); }
            } else if(hs>RUN){
                fx32 nh=hs-STEP(OVERSPEED_DRAG);
                p->vel.x=fx_mul(p->vel.x,fx_div(nh,hs)); p->vel.z=fx_mul(p->vel.z,fx_div(nh,hs));
            } else {
                fx32 dx=fx_mul(wx,RUN)-p->vel.x, dz=fx_mul(wz,RUN)-p->vel.z, dl=v2len(dx,dz), a=STEP(GROUND_ACC);
                if(dl<=a){ p->vel.x+=dx; p->vel.z+=dz; }
                else { p->vel.x+=fx_mul(dx,fx_div(a,dl)); p->vel.z+=fx_mul(dz,fx_div(a,dl)); }
            }
        } else {
            if(jump_edge && !p->double_used){ p->vel.y=DJUMP_V; p->double_used=1; }
            if(wl>0){
                fx32 proj=fx_mul(p->vel.x,fx_div(wx,wl))+fx_mul(p->vel.z,fx_div(wz,wl));
                fx32 add=RUN-proj, a=fx_mul(STEP(AIR_ACC),wl);
                if(add>0){ if(add>a)add=a; p->vel.x+=fx_mul(fx_div(wx,wl),add); p->vel.z+=fx_mul(fx_div(wz,wl),add); }
            }
        }
        p->vel.y-=STEP(GRAV);
    }

    /* integrate + collide */
    move_axis(g,0,STEP(p->vel.x),h);
    move_axis(g,2,STEP(p->vel.z),h);
    { fx32 vy=p->vel.y; int hit=move_axis(g,1,STEP(vy),h);
      if(hit && vy<0){ if(!p->on_ground){ p->double_used=0; p->wallrun_ticks=0; } p->on_ground=1; }
      else if(!hit || vy>0) p->on_ground=0; }
    if(p->on_ground && p->vel.y<0) p->vel.y=0;

    /* weapon */
    if(p->fire_cd) p->fire_cd--;
    if((in->buttons&OW_B_FIRE) && !p->fire_cd){ p->fire_cd=CARBINE_CD; fire_carbine(g); }

    g->tick++;
    { int i, left=0; for(i=0;i<g->n_targets;i++) left+=g->targets[i].alive; if(!left){ g->done=1; g->finish_tick=g->tick; } }
}

/* ---- state hash (CRC-32 from ow-core) ---- */
uint32_t ow_state_crc(const ow_game *g){
    int32_t v[16]; const ow_pilot *p=&g->p; int i; uint32_t c;
    v[0]=p->pos.x;v[1]=p->pos.y;v[2]=p->pos.z;v[3]=p->vel.x;v[4]=p->vel.y;v[5]=p->vel.z;
    v[6]=p->yaw;v[7]=p->pitch;v[8]=p->on_ground|(p->sliding<<1)|(p->double_used<<2)|(p->wallrun_ticks<<8);
    v[9]=(int32_t)g->tick; v[10]=0; for(i=0;i<g->n_targets;i++) v[10]|=g->targets[i].alive<<i;
    v[11]=p->roll; v[12]=p->fire_cd; v[13]=g->done; v[14]=0; v[15]=0;
    c=ow_crc32(0,v,sizeof v); return c;
}

/* ---- ghost RLE: [count:u8][mx][my][dyaw lo,hi][dpitch lo,hi][buttons] = 8 bytes per run ---- */
void ow_ghost_begin(ow_ghost *gh, uint8_t *buf, uint32_t cap){ gh->buf=buf; gh->cap=cap; gh->len=0; gh->ticks=0; gh->run=0; }
static int gh_flush(ow_ghost *gh){
    if(!gh->run) return 0;
    if(gh->len+8>gh->cap) return -1;
    uint8_t *b=gh->buf+gh->len;
    b[0]=gh->run; b[1]=(uint8_t)gh->last.mx; b[2]=(uint8_t)gh->last.my;
    b[3]=(uint8_t)(gh->last.dyaw&255); b[4]=(uint8_t)((gh->last.dyaw>>8)&255);
    b[5]=(uint8_t)(gh->last.dpitch&255); b[6]=(uint8_t)((gh->last.dpitch>>8)&255); b[7]=gh->last.buttons;
    gh->len+=8; gh->run=0; return 0;
}
static int in_eq(const ow_input *a,const ow_input *b){ return a->mx==b->mx&&a->my==b->my&&a->dyaw==b->dyaw&&a->dpitch==b->dpitch&&a->buttons==b->buttons; }
int ow_ghost_push(ow_ghost *gh, const ow_input *in){
    if(gh->run && gh->run<255 && in_eq(&gh->last,in)){ gh->run++; gh->ticks++; return 0; }
    if(gh_flush(gh)) return -1;
    gh->last=*in; gh->run=1; gh->ticks++; return 0;
}
int ow_ghost_end(ow_ghost *gh){ return gh_flush(gh); }
void ow_ghost_read_begin(ow_ghost_reader *r,const uint8_t *buf,uint32_t len){ r->buf=buf; r->len=len; r->pos=0; r->left=0; }
int ow_ghost_read(ow_ghost_reader *r, ow_input *out){
    if(!r->left){
        if(r->pos+8>r->len) return 0;
        const uint8_t *b=r->buf+r->pos; if(!b[0]) return 0; r->pos+=8; r->left=b[0];
        r->cur.mx=(int8_t)b[1]; r->cur.my=(int8_t)b[2];
        r->cur.dyaw=(int16_t)(b[3]|(b[4]<<8)); r->cur.dpitch=(int16_t)(b[5]|(b[6]<<8)); r->cur.buttons=b[7];
    }
    r->left--; *out=r->cur; return 1;
}
uint32_t ow_ghost_time(const uint8_t *buf, uint32_t len, uint32_t *crc){
    ow_game g; ow_ghost_reader r; ow_input in;
    ow_init_gauntlet(&g); ow_ghost_read_begin(&r,buf,len);
    while(!g.done && ow_ghost_read(&r,&in)){ if(in.buttons&OW_B_RESET) return 0; ow_step(&g,&in); }
    if(crc) *crc=ow_state_crc(&g);
    return g.done ? g.finish_tick : 0;
}
