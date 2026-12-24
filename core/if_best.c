/* if_best.c - loading and saving the best run (see if_best.h) */
#include "if_best.h"
#include "ow_bytes.h"
#include "ow_replay.h"
#include <stdio.h>
#include <string.h>

#define HEAD  16
#define FRAME 7
#define PATH_CAP 300

int if_best_set(IfBest *b, const uint8_t *data, uint32_t len){
    uint32_t t = len<=sizeof b->data ? ow_ghost_time(data,len,0) : 0;
    if(!t) return 0;
    memmove(b->data,data,len); b->len=len; b->ticks=t; return 1;
}

int if_best_save(const IfBest *b, const char *path){
    static OwRecorder r; uint8_t h[HEAD], f[FRAME]; char tmp[PATH_CAP]; ow_ghost_reader rd; ow_input in; uint32_t crc=0, t;
    if(!b->ticks || strlen(path)+5>sizeof tmp) return 0;
    snprintf(tmp,sizeof tmp,"%s.tmp",path);
    ow_ghost_time(b->data,b->len,&crc);
    memcpy(h,"IFGH",4); ow_w32(h+4,1); ow_w32(h+8,0); ow_w32(h+12,b->ticks);
    if(!ow_rec_start(&r,tmp,FRAME,h,HEAD)) return 0;
    ow_ghost_read_begin(&rd,b->data,b->len);
    for(t=0; t<b->ticks && ow_ghost_read(&rd,&in); t++){
        f[0]=(uint8_t)in.mx; f[1]=(uint8_t)in.my; ow_w16(f+2,(uint16_t)in.dyaw); ow_w16(f+4,(uint16_t)in.dpitch); f[6]=in.buttons;
        ow_rec_frame(&r,f);
    }
    if(!ow_rec_finish(&r,crc)){ remove(tmp); return 0; }
    if(rename(tmp,path)!=0){                    /* Windows won't rename over a file that is there */
        remove(path);
        if(rename(tmp,path)!=0) return 0;
    }
    return 1;
}

static int load_orp(IfBest *b, const char *path){
    static OwPlayer p; static uint8_t data[OW_MAX_TICKS*8]; uint8_t h[HEAD]; ow_ghost gh; int n,i,ok;
    if(!ow_play_open(&p,path,FRAME,h,HEAD)) return 0;
    ok = !memcmp(h,"IFGH",4) && ow_r32(h+4)==1 && ow_r32(h+8)==0;
    ow_ghost_begin(&gh,data,sizeof data);
    while(ok && (n=ow_play_next(&p))>0) for(i=0;i<n;i++){
        const uint8_t *f=p.chunk+i*FRAME; ow_input in;
        in.mx=(int8_t)f[0]; in.my=(int8_t)f[1]; in.dyaw=(int16_t)ow_r16(f+2); in.dpitch=(int16_t)ow_r16(f+4); in.buttons=f[6];
        if(ow_ghost_push(&gh,&in)) ok=0;
    }
    ok = ok && p.complete;                      /* the whole file is there and its CRC matched */
    ow_play_close(&p);
    return ok && !ow_ghost_end(&gh) && if_best_set(b,data,gh.len);
}

int if_best_load(IfBest *b, const char *path, const char *old_path){
    char tmp[PATH_CAP]; FILE *f; size_t n; static uint8_t data[OW_MAX_TICKS*8];
    b->len=b->ticks=0;
    if(load_orp(b,path)) return 1;
    if((f=fopen(path,"rb"))!=0){ fclose(f); return 0; }        /* there, but damaged or from other rules: start over */
    if(strlen(path)+5<=sizeof tmp){                             /* cut between Windows' remove and rename */
        snprintf(tmp,sizeof tmp,"%s.tmp",path);
        if(load_orp(b,tmp)) return 1;
    }
    if(!old_path || !(f=fopen(old_path,"rb"))) return 0;
    n=fread(data,1,sizeof data,f); fclose(f);
    if(!if_best_set(b,data,(uint32_t)n)) return 0;
    if_best_save(b,path);
    return 1;
}
