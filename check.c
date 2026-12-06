#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "core.c"
static unsigned held, samples, loud;
static bool environment(unsigned cmd,void *v){return cmd==10 && *(int*)v==2;}
static void noop(void){}
static int16_t key(unsigned p,unsigned d,unsigned i,unsigned k){return !!(held&(1u<<k));}
static size_t sound(const int16_t *p,size_t n){samples+=n;for(size_t i=0;i<2*n;i++)if(p[i])loud++;return n;}
static void display(const void *p,unsigned w,unsigned h,size_t pitch){assert(w==640 && h==480 && pitch==1280);}
static void tap(int k){held=1u<<k;retro_run();held=0;retro_run();}
int main(void){
    FILE *f=fopen("App/PocketStudio/Studio.wav","rb");assert(f);
    fseek(f,0,SEEK_END);size_t n=ftell(f);rewind(f);
    void *data=malloc(n);assert(data && fread(data,1,n,f)==n);fclose(f);
    retro_set_environment(environment);retro_set_input_state(key);retro_set_input_poll(noop);
    retro_set_video_refresh(display);retro_set_audio_sample_batch(sound);
    assert(!load_wave(data,n-1));
    struct game_info g={.data=data,.size=n};assert(retro_load_game(&g));free(data);
    tap(R2);tap(UP);tap(A);assert(loud && song.patterns[1][0][0].key==1);
    tap(X);tap(RIGHT);tap(A);assert(song.patterns[1][0][1].mode==1);
    tap(SELECT);tap(X);tap(UP);tap(A);assert(song.patterns[1][1][1].mode==1);
    tap(Y);assert(!song.patterns[1][1][1].on);tap(A);
    tap(START);samples=0;for(int i=0;i<60;i++)retro_run();assert(samples==32000 && step==7);
    struct Song snapshot;assert(retro_serialize(&snapshot,sizeof snapshot));defaults();
    assert(retro_unserialize(&snapshot,sizeof snapshot));assert(song.patterns[1][1][1].key==1);
    hit(1,song.patterns[1][1][1]);int audible=0;
    for(int i=0;i<1000;i++)if(mix())audible++;assert(audible);
}
