#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


typedef bool (*environment_fn)(unsigned, void *);
static environment_fn env;
static void (*video)(const void *,unsigned,unsigned,size_t);
static size_t (*audio)(const int16_t *,size_t);
static void (*sample)(int16_t,int16_t);
static void (*poll)(void);
static int16_t (*input)(unsigned,unsigned,unsigned,unsigned);
struct system_info {const char *name,*version,*ext; bool path,block;};
struct game_info {const char *path; const void *data; size_t size; const char *meta;};
struct av_info {struct {unsigned w,h,mw,mh; float aspect;} geometry; struct {double fps,hz;} timing;};
static uint16_t screen[480][640];
#define RGB(r,g,b) (((r>>3)<<11)|((g>>2)<<5)|(b>>3))
enum {bg=RGB(17,19,17), panel=RGB(30,34,28),line=RGB(58,65,52),ink=RGB(243,245,232),muted=RGB(170,181,160),lime=RGB(220,250,139),orange=RGB(255,137,111)};
static void box(int x,int y,int w,int h,unsigned color){
    for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++) screen[j][i]=color;
}
/* Five columns per glyph, low bit at top. */
static const unsigned char glyph[][5]={
{126,17,17,17,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},{127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},{0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},{127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},{62,65,81,33,94},{127,9,25,41,70},{70,73,73,73,49},{1,1,127,1,1},{63,64,64,64,63},{31,32,64,32,31},{63,64,56,64,63},{99,20,8,20,99},{7,8,112,8,7},{97,81,73,69,67},
{62,81,73,69,62},{0,66,127,64,0},{66,97,81,73,70},{33,65,69,75,49},{24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},{54,73,73,73,54},{6,73,73,41,30}};
static void label(int x,int y,const char *s,int scale,unsigned color){
    for(;*s;s++,x+=6*scale){
        int k=*s>='A'&&*s<='Z'?*s-'A':*s>='0'&&*s<='9'?26+*s-'0':-1;
        if(k<0)continue;
        for(int i=0;i<5;i++)for(int j=0;j<7;j++)if(glyph[k][i]&(1<<j))box(x+i*scale,y+j*scale,scale,scale,color);
    }
}
static void number(int x,int y,int n,unsigned color){
    char digits[4]; int i=3; digits[i]=0;
    do {digits[--i]='0'+n%10;n/=10;} while(n);
    label(x,y,digits+i,2,color);
}
#define MAGIC 0x50535431u
enum { B,Y,SELECT,START,UP,DOWN,LEFT,RIGHT,A,X,L,R,L2,R2 };
static const char notes[][4]={"C","CS","D","DS","E","F","FS","G","GS","A","AS","B","C2"};
static const char patches[][9]={"TRIANGLE","PULSE","SAW"};
static const unsigned ratios[]={4096,4340,4598,4871,5161,5468,5793,6137,6502,6889,7298,7732,8192};
struct Event { uint8_t on, key, mode; };
static struct Song {
    uint32_t magic;
    uint16_t bpm;
    struct Event patterns[4][2][16];
    uint16_t legacy_padding;
    struct Event extra[4][2][16];
} song;
static struct Event *lane(unsigned pattern,unsigned instrument){
    return instrument<2?song.patterns[pattern][instrument]:song.extra[pattern][instrument-2];
}
static const char titles[][14]={"SAMPLER","LEAD SYNTH","SUB BASS","RHYTHM"};
static const char short_names[][5]={"SAMP","LEAD","BASS","DRUM"};
static const unsigned accents[]={lime,orange,0x867f,0xeb36};
static const char bass_names[][8]={"ROUND","BUZZ","HOLLOW"};
static const char drum_names[][8]={"KICK","SNARE","HAT","CLAVE"};
static unsigned bass_phase,bass_pitch,bass_left,bass_mode;
struct Drum {unsigned phase,left,duration;};
static struct Drum drums[4];
static uint32_t noise;
static uint8_t wave[96000*40*2];
static unsigned length, rate, track, bank, cursor, step, elapsed, frame, previous, quit_hold;
static int playing;
static struct Event brush[4];
static unsigned index_pcm, fraction, limit, increment, phase, pitch, remaining, timbre;
static void silence(void){
    remaining=limit=bass_left=0;
    for(int i=0;i<4;i++)drums[i].left=0;
}
static uint16_t le16(const uint8_t *p){return p[0]|((unsigned)p[1]<<8);}
static uint32_t le32(const uint8_t *p){return le16(p)|((uint32_t)le16(p+2)<<16);}
static bool load_wave(const uint8_t *p,size_t n){
    if(!p || n<12 || le32(p)!=0x46464952 || le32(p+8)!=0x45564157)return false;
    unsigned hz=0, size=0;
    const uint8_t *data=0;
    for(size_t i=12;n-i>=8;){
        unsigned tag=le32(p+i), bytes=le32(p+i+4);
        i+=8;
        if(bytes>n-i)return false;
        if(tag==0x20746d66){
            if(bytes<16 || le16(p+i)!=1 || le16(p+i+2)!=1 || le16(p+i+14)!=16)return false;
            hz=le32(p+i+4);
        }
        if(tag==0x61746164){data=p+i;size=bytes;}
        i+=bytes;
        if((bytes&1) && i<n)i++;
    }
    if(!data || size<16 || size%2 || hz<8000 || hz>96000 || size/2>hz*40)return false;
    __builtin_memcpy(wave,data,size);length=size/2;rate=hz;return true;
}
static void defaults(void){
    song=(struct Song){.magic=MAGIC,.bpm=110};
    for(int i=0;i<4;i++){
        song.patterns[0][0][4*i]=(struct Event){1,i%2,0};
        song.patterns[0][1][4*i+2]=(struct Event){1,(uint8_t)(i==3?7:i*2),0};
    }
}
static void hit(unsigned instrument,struct Event e){
    if(instrument==0){
        if(e.mode%2==0){
            unsigned slice=e.key%8;
            index_pcm=length*slice/8;limit=length*(slice+1)/8;
            increment=rate*4096/32000;
        }else{
            index_pcm=0;limit=length;increment=rate*ratios[e.key%13]/32000;
        }
        fraction=0;
    }else if(instrument==1){
        phase=0;pitch=8573u*ratios[e.key%13];remaining=9600;timbre=e.mode%3;
    }else if(instrument==2){
        bass_phase=0;bass_pitch=2143u*ratios[e.key%13];bass_left=12800;bass_mode=e.mode%3;
    }else{
        static const unsigned durations[]={7200,4800,1800,2800};
        unsigned k=e.key%4, duration=durations[k]*(1+e.mode%2);
        drums[k]=(struct Drum){0,duration,duration};
    }
}
static int mix(void){
    int value=0;
    if(index_pcm<limit){
        value=(int16_t)le16(wave+2*index_pcm)/2;
        fraction+=increment;index_pcm+=fraction>>12;fraction&=4095;
    }
    if(remaining){
        int ramp=(int)(phase>>16)-32768;
        int osc=timbre==2?ramp:timbre==1?(ramp<0?-21000:21000):32767-2*(ramp<0?-ramp:ramp);
        unsigned envelope=remaining;
        if(9600-remaining<64)envelope=(9600-remaining)*150;
        value+=osc*(int)envelope/38400;
        phase+=pitch;remaining--;
    }
    if(bass_left){
        int ramp=(int)(bass_phase>>16)-32768;
        int triangle=32767-2*(ramp<0?-ramp:ramp);
        int osc=bass_mode==0?triangle:bass_mode==1?(triangle+ramp)/2:(triangle+(ramp<0?-24000:24000))/2;
        unsigned attack=12800-bass_left;
        value+=osc*(int)(attack<64?attack*200:bass_left)/65536;
        bass_phase+=bass_pitch;bass_left--;
    }
    for(unsigned k=0;k<4;k++){
        struct Drum *d=&drums[k];
        if(!d->left)continue;
        int ramp=(int)(d->phase>>16)-32768;
        int tone=32767-2*(ramp<0?-ramp:ramp);
        noise=noise*1664525u+1013904223u;
        int hiss=(int)(noise>>16)-32768;
        int osc=k==2?hiss:k==1?(2*hiss+tone)/3:tone;
        unsigned age=d->duration-d->left;
        unsigned envelope=age<32?age*d->duration/32:d->left;
        value+=osc*(int)envelope/(int)(d->duration*6);
        static const unsigned tuning[]={6900000,26900000,0,168000000};
        d->phase+=tuning[k]+(k==0 && age<640?(640-age)*54000:0);
        d->left--;
    }
    return value>32767?32767:value< -32768?-32768:value;
}
static void trigger(void){
    for(int t=0;t<4;t++)if(lane(bank,t)[step].on)hit(t,lane(bank,t)[step]);
}
static void draw(void){
    unsigned accent=accents[track];
    box(0,0,640,480,bg);
    label(20,18,"POCKET STUDIO",4,ink);
    label(365,24,playing?"PLAY":"STOP",2,accent);
    number(440,24,song.bpm,ink);label(485,24,"BPM",2,muted);
    label(550,24,"PAT",2,muted);number(600,24,bank+1,ink);
    box(20,78,600,92,panel);box(20,78,6,92,accent);
    label(40,92,titles[track],4,accent);
    struct Event e=brush[track];
    label(40,140,track==3?(e.mode?"LONG":"SHORT"):track==2?bass_names[e.mode]:track==1?patches[e.mode]:e.mode?"PITCHED":"SLICE",2,ink);
    if(track==3)label(180,140,drum_names[e.key],2,ink);else if(track || e.mode)label(180,140,notes[e.key],2,ink);else number(180,140,e.key+1,ink);
    for(int t=0;t<4;t++){
        int y=183+t*38;
        label(20,y+7,short_names[t],2,t==track?ink:muted);
        for(unsigned c=0;c<16;c++){
            int x=90+33*c;
            if(t==track && c==cursor)box(x-2,y-2,32,34,ink);
            box(x,y,28,30,lane(bank,t)[c].on?accents[t]:c/4%2?line:panel);
            if(playing && c==step)box(x,y+32,28,3,ink);
        }
    }
    label(20,340,"LEFT RIGHT STEP    UP DOWN NOTE OR SLICE",2,ink);
    label(20,368,"A WRITE   B HEAR   X SOUND   Y ERASE",2,ink);
    label(20,406,"SELECT INSTRUMENT    START PLAY",2,muted);
    label(20,434,"L R TEMPO    R2 PATTERN    HOLD L2 EXIT",2,muted);
}
static void buttons(void){
    unsigned held=0;poll();
    for(unsigned k=0;k<14;k++)if(input(0,1,0,k))held|=1u<<k;
    unsigned press=held & ~previous;previous=held;
#define TAP(k) (press & (1u<<(k)))
    if(held&(1u<<L2)){if(++quit_hold==75)env(7,0);}else quit_hold=0;
    if(TAP(SELECT))track=(track+1)%4;
    if(TAP(R2))bank=(bank+1)%4;
    if(TAP(L) && song.bpm>40)song.bpm--;
    if(TAP(R) && song.bpm<240)song.bpm++;
    cursor=(cursor+16+!!TAP(RIGHT)-!!TAP(LEFT))%16;
    struct Event *e=&brush[track];
    if(TAP(X))e->mode=(e->mode+1)%(track==1 || track==2?3:2);
    int keys=track==3?4:track || e->mode?13:8;
    e->key=(e->key+keys+!!TAP(UP)-!!TAP(DOWN))%keys;
    if(TAP(A))lane(bank,track)[cursor]=*e;
    if(TAP(Y))lane(bank,track)[cursor].on=0;
    if(TAP(A)||TAP(B)||TAP(UP)||TAP(DOWN)||TAP(X))hit(track,*e);
    if(TAP(START)){playing=!playing;elapsed=step=0;if(playing)trigger();else silence();}
}
void retro_run(void){
    if(song.magic!=MAGIC || song.bpm<40 || song.bpm>240)defaults();
    buttons();
    int16_t out[1068];
    unsigned count=(++frame%3==0)?534:533;
    for(unsigned i=0;i<count;i++){
        out[2*i]=out[2*i+1]=mix();
        if(playing && (elapsed+=song.bpm)>=480000){elapsed-=480000;step=(step+1)%16;trigger();}
    }
    if(audio)audio(out,count);else if(sample)for(unsigned i=0;i<count;i++)sample(out[2*i],out[2*i+1]);
    draw();video(screen,640,480,1280);
}
void retro_reset(void){
    elapsed=frame=previous=quit_hold=playing=step=cursor=track=bank=remaining=limit=0;
    silence();
    for(int i=0;i<4;i++)brush[i]=(struct Event){1,0,0};
}
bool retro_load_game(const struct game_info *g){
    int fmt=2;
    if(!g || !load_wave(g->data,g->size) || !env(10,&fmt))return false;
    defaults();retro_reset();return true;
}
void retro_set_environment(environment_fn f){env=f;}
void retro_set_video_refresh(void(*f)(const void*,unsigned,unsigned,size_t)){video=f;}
void retro_set_audio_sample(void(*f)(int16_t,int16_t)){sample=f;}
void retro_set_audio_sample_batch(size_t(*f)(const int16_t*,size_t)){audio=f;}
void retro_set_input_poll(void(*f)(void)){poll=f;}
void retro_set_input_state(int16_t(*f)(unsigned,unsigned,unsigned,unsigned)){input=f;}
void retro_get_system_info(struct system_info *s){*s=(struct system_info){"Pocket Studio","0.2","wav",false,false};}
void retro_get_system_av_info(struct av_info *s){*s=(struct av_info){{640,480,640,480,4.f/3},{60,32000}};}
void *retro_get_memory_data(unsigned id){return id==0?&song:0;}
size_t retro_get_memory_size(unsigned id){return id==0?sizeof song:0;}
unsigned retro_api_version(void){return 1;}
void retro_init(void){}
void retro_deinit(void){}
void retro_unload_game(void){}
unsigned retro_get_region(void){return 0;}
size_t retro_serialize_size(void){return sizeof song;}
bool retro_serialize(void *p,size_t n){if(n<sizeof song)return false;__builtin_memcpy(p,&song,sizeof song);return true;}
bool retro_unserialize(const void *p,size_t n){if(n!=sizeof song && n!=offsetof(struct Song,extra))return false;struct Song tmp={0};__builtin_memcpy(&tmp,p,n);if(tmp.magic!=MAGIC || tmp.bpm<40 || tmp.bpm>240)return false;song=tmp;retro_reset();return true;}
void retro_set_controller_port_device(unsigned p,unsigned d){(void)p;(void)d;}
void retro_cheat_reset(void){}
void retro_cheat_set(unsigned i,bool e,const char *s){(void)i;(void)e;(void)s;}
bool retro_load_game_special(unsigned t,const struct game_info *g,size_t n){(void)t;(void)g;(void)n;return false;}
#ifdef STUDIO_FREESTANDING
void *memcpy(void *dest,const void *src,size_t n){
    unsigned char *d=dest;const unsigned char *s=src;
    while(n--)*d++=*s++;
    return dest;
}
#endif
#ifdef STUDIO_FREESTANDING
void *memset(void *dst,int value,size_t n){
    uint8_t *p=dst;
    while(n--)*p++=(uint8_t)value;
    return dst;
}
void *memmove(void *dst,const void *src,size_t n){
    uint8_t *d=dst;
    const uint8_t *s=src;
    if((uintptr_t)d<=(uintptr_t)s)return memcpy(dst,src,n);
    while(n){n--;d[n]=s[n];}
    return dst;
}
#endif
