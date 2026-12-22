/* HIT SPEED. Original PSX low-poly timed racer. */
typedef unsigned short u16;
typedef unsigned int u32;
#define MM8(a) (*(volatile unsigned char *)(a))
#define MM16(a) (*(volatile u16 *)(a))
#define MM32(a) (*(volatile u32 *)(a))
#define GP0 MM32(0x1f801810)
#define GP1 MM32(0x1f801814)
#define IRQ MM32(0x1f801070)
#define QA ((volatile u32 *)0x801f0000)
#define RGB(r,g,b) ((u32)(r)|((u32)(g)<<8)|((u32)(b)<<16))
#define W RGB(245,233,203)
#define INK RGB(11,14,32)
#define TEAL RGB(85,242,224)
#define GOLD RGB(255,201,87)
#define RED RGB(255,102,131)
#ifdef __mips__
#define FN(n) __attribute__((section(n)))
#else
#define FN(n)
#endif
extern void music_init(void),music_play(unsigned),music_stop(void),music_tick(void);
extern void music_pause(int),music_set_level(unsigned),sfx_set_level(unsigned);
extern void music_begin_outro(void),music_outro_gain(unsigned);
extern void splash_driveby_start(void),splash_driveby_stop(void);
#include "twilight_duration.h"
#include "beach_duration.h"
#include "game_version.h"
#include "race_audio_timing.h"
extern const unsigned music_duration_ms[6];
extern void start_signal(int,int);
extern void vehicle_audio(int,int,int,int,int,int,int,int);

static int ab(int x){return x<0?-x:x;}
static int max(int a,int b){return a>b?a:b;}
static int min(int a,int b){return a<b?a:b;}
static int clip(int x,int a,int b){return max(a,min(b,x));}
static int wrap(int x,int n){x%=n;return x<0?x+n:x;}
static int frame,frame_count,sel,course,state,music_level,last_music_level,sfx_level,camx,camy,vanish;
static int unlocked_course; /* 0 is the only opening course. Progress is included in emulator save states. */
static int cheat_mode,cheat_pending,cheat_taps,cheat_start;
enum { MUD=0, CITY, SNOW, COAST, HELL, COURSE_COUNT, DEPART=6, CELEBRATE=7 };
static int course_limit(void){return cheat_mode?HELL:unlocked_course;}
static const char *course_names[COURSE_COUNT]={"01 MUDDY HORIZON","02 RAIN IN THE NEON CITY","03 WHITE LINE","04 BAREFOOT INFERNO","05 DIVINE INTERVENTION"};
static int course_ticks(int c){static const int timed[]={CHASE1_MS,CHASE2_MS,CHASE3_MS,CHASE4_MS};return c<HELL?(timed[c]*60+500)/1000:5400;}
enum { DEPART_SILENCE=74 };
static int difficulty(void){return course>SNOW?course-1:course;}
static int prestart,go_flash,monoscene,empty_vehicle;
static int paused,pause_item,credits;
static int depart_tick,winner,finish_count,finish_rank[9],standings[9],celebrate_tick;
static void nop(void){__asm__ volatile ("nop");}
static void delay(int n){for(;n>0;n--)nop();}
static void gpu(u32 v){while(!(GP1&(1u<<26))){}GP0=v;}
static void vblank(void){IRQ=0xfffe;while(!(IRQ&1)){}}
static int sio_byte(int b){MM8(0x1f801040)=b;for(int t=0;t<5000;t++)if(MM32(0x1f801044)&2){int v=MM8(0x1f801040);delay(120);return v;}return 255;}
enum {SELECT=1,START=8, UP=16, RIGHT=32, DOWN=64, LEFT=128, L1=1024,R1=2048, TRI=4096,CIRC=8192,CROSS=16384,SQ=32768};
static unsigned pad_probe_wait,pad_report_mode;
static int drive_steer; /* signed Q8 lateral control; +/-256 equals digital full lock. */
static int pad_command(int cmd,int first,int second,int config){
 MM16(0x1f80104a)=3;delay(70);sio_byte(1);
 int mode=sio_byte(cmd);
 if(mode==0x41||mode==0x73||mode==0x79||mode==0xf3){
  sio_byte(0);sio_byte(first);sio_byte(second);
  if(config||mode!=0x41)for(int i=0;i<4;i++)sio_byte(0);
 }
 MM16(0x1f80104a)=0;return mode;
}
static u32 pad(void){
 MM16(0x1f80104a)=3;delay(70);sio_byte(1);int mode=sio_byte(0x42);sio_byte(0);
 int l=sio_byte(0),h=sio_byte(0);u32 keys=(u32)(l|(h<<8))^65535;
 int digital=keys&(LEFT|RIGHT);drive_steer=((digital&RIGHT)!=0)*256-((digital&LEFT)!=0)*256;
 if(mode==0x73||mode==0x79||mode==0x53){
  sio_byte(0);sio_byte(0);int x=sio_byte(0),y=sio_byte(0);
  /* Prefer the physical d-pad when both inputs address one axis. */
  if(!digital){
   /* Keep left/right menu edges, but racing uses the scaled analog result. */
   keys|=x<104?LEFT:x>152?RIGHT:0;
   if(x<104)drive_steer=-(104-x)*256/104;
   else if(x>152)drive_steer=(x-152)*256/103;
  }
  if(!(keys&(UP|DOWN)))keys|=y<104?UP:y>152?DOWN:0;
  pad_probe_wait=0;
 }
 MM16(0x1f80104a)=0;pad_report_mode=mode;
 if(mode==0x41){
  if(pad_probe_wait)pad_probe_wait--;
  else{
   pad_probe_wait=240;
   /* Ask a DualShock in digital mode to expose its axes. A digital-only pad
      does not acknowledge the configuration command. Do not lock its mode. */
   int m=pad_command(0x43,1,0,0);
   if(m==0x41||m==0x73||m==0x79||m==0xf3){pad_command(0x44,1,0,1);pad_command(0x43,0,0,1);}
  }
 }
 return keys;
}

static u32 xy(int x,int y){return ((u32)(y&65535)<<16)|(x&65535);}
static u32 mono(u32 c){if(!monoscene)return c;u32 v=((c&255)*2+((c>>8)&255)*5+((c>>16)&255))/8;return RGB(v,v,v);}
static void rect(int x,int y,int w,int h,u32 c){if(w<1||h<1||x>=320||y>=240||x+w<=0||y+h<=0)return;gpu(0x60000000|mono(c));GP0=xy(x,y);GP0=xy(w,h);}
static void clear(int y){gpu(0x02000000|INK);GP0=xy(0,y);GP0=xy(320,240);}
static void prep(int y){gpu(0xe3000000|((u32)y<<10));gpu(0xe4000000|((u32)(239+y)<<10)|319);gpu(0xe5000000|((u32)y<<11));clear(y);}
typedef struct {int x,y,z;} Pt;
typedef struct {int x,y;} Scr;
static Scr proj(Pt a){int z=max(a.z,125);Scr o={160+(a.x-camx)*182/z,vanish+(camy-a.y)*182/z};return o;}
static void quad(Pt a,Pt b,Pt c,Pt d,u32 rgb){
 if(a.z<125||b.z<125||c.z<125||d.z<125)return;
 Scr A=proj(a),B=proj(b),C=proj(c),D=proj(d);
 if(max(max(A.x,B.x),max(C.x,D.x))<0||min(min(A.x,B.x),min(C.x,D.x))>=320||max(max(A.y,B.y),max(C.y,D.y))<0||min(min(A.y,B.y),min(C.y,D.y))>=240)return;
 gpu(0x28000000|mono(rgb));
 GP0=(xy(clip(A.x,-700,700),clip(A.y,-480,480)));GP0=(xy(clip(B.x,-700,700),clip(B.y,-480,480)));
 GP0=(xy(clip(C.x,-700,700),clip(C.y,-480,480)));GP0=(xy(clip(D.x,-700,700),clip(D.y,-480,480)));
}
static Pt v3(int x,int y,int z){Pt p={x,y,z};return p;}
static u32 shade(u32 v,int s){return RGB(((v&255)*s)>>8,(((v>>8)&255)*s)>>8,(((v>>16)&255)*s)>>8);}
static const unsigned char font[73][7]={
{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{15,16,16,16,16,16,15},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
{15,16,16,23,17,17,15},{17,17,17,31,17,17,17},{31,4,4,4,4,4,31},{7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,27,17},{17,17,10,4,10,17,17},
{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},
{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,2,12},
{0,4,4,0,4,4,0},{0,0,0,31,0,0,0},{4,4,4,4,4,0,4},{1,1,2,4,8,16,16},{0,0,0,0,0,6,6},{16,8,4,2,4,8,16},{1,2,4,8,4,2,1},{14,17,1,2,4,0,4},
{0,0,14,1,15,17,15},{16,16,30,17,17,17,30},{0,0,14,16,16,17,14},{1,1,15,17,17,17,15},{0,0,14,17,31,16,14},{6,9,8,28,8,8,8},
{0,0,15,17,15,1,14},{16,16,30,17,17,17,17},{4,0,12,4,4,4,14},{2,0,6,2,2,18,12},{16,16,18,20,24,20,18},{12,4,4,4,4,4,14},
{0,0,26,21,21,21,21},{0,0,30,17,17,17,17},{0,0,14,17,17,17,14},{0,0,30,17,30,16,16},{0,0,15,17,15,1,1},{0,0,22,25,16,16,16},
{0,0,15,16,14,1,30},{8,8,28,8,8,9,6},{0,0,17,17,17,17,15},{0,0,17,17,17,10,4},{0,0,17,17,21,21,10},{0,0,17,10,4,10,17},
{0,0,17,17,15,1,14},{0,0,31,2,4,8,31},{14,17,23,21,23,16,14},{2,4,8,8,8,4,2},{8,4,2,2,2,4,8}};
static int len(const char *s){int n=0;while(s[n])n++;return n;}
static int glyph(char c){return c>='A'&&c<='Z'?c-'A':c>='0'&&c<='9'?c-'0'+26:c==':'?36:c=='-'?37:c=='!'?38:c=='/'?39:c=='.'?40:c=='>'?41:c=='<'?42:c=='?'?43:c>='a'&&c<='z'?c-'a'+44:c=='@'?70:c=='('?71:c==')'?72:-1;}
static void label(int x,int y,const char *s,int scale,u32 c){
 for(;*s;s++,x+=scale*6){int k=glyph(*s);if(k<0)continue;
 for(int row=0;row<7;row++){int m=font[k][row];for(int j=0;j<5;j++)if(m&(16>>j)){
 int run=1;while(j+run<5&&(m&(16>>(j+run))))run++;rect(x+j*scale,y+row*scale,run*scale,scale,c);j+=run-1;
 }}}
}
static void center(int y,const char*s,int scale,u32 c){label((320-len(s)*6*scale+scale)/2,y,s,scale,c);}
static void panel(int x,int y,int w,int h,u32 accent){rect(x,y,w,h,INK);rect(x,y,w,1,accent);rect(x,y+h-1,w,1,shade(accent,132));rect(x,y,1,h,shade(accent,180));rect(x+w-1,y,1,h,shade(accent,110));}
extern const u16 splash_pixels[];
static void splash_render(void){
 prep(0);
 // Upload the exact approved 320x240 raster; no crop or synthetic title/mark.
 gpu(0xa0000000);GP0=xy(0,0);GP0=xy(320,240);
 for(int i=0;i<320*240;i+=2){
  u32 v=splash_pixels[i]|((u32)splash_pixels[i+1]<<16);
  while(!(GP1&(1u<<28))){} GP0=v;
 }
}
static void digits(char *out,int n,int count){out[count]=0;for(int i=count-1;i>=0;i--){out[i]='0'+n%10;n/=10;}}
static void clockstr(char *out,int frames){int t=max(0,frames)/6;digits(out,t/600,2);out[2]=':';digits(out+3,(t/10)%60,2);out[5]='.';digits(out+6,t%10,1);}

enum { GRID=9 };
enum { DRIVER_COUNT=4 };
static const unsigned char models[GRID]={0,1,2,3,1,2,0,1,3};
static const char *names[GRID]={"ARPEGGIGATOR","SAMPLETERM","EMUPLER","MAGARETTO","SAMPLECHECK","FRAME PERFECT","AUTOKRATOR","DDOS","CLEAN SWEEP"};
static const unsigned char grade[GRID]={3,1,2,2,0,3,1,3,0};
static const char *rides[]={"BOMBARDINO GT","ROOT CLI","HEADCOMPAT","SUCKER-2"};
static const char *traits[]={"ROTATOR ENGINE","HEAVY PAYLOAD","EMU LAUNCH","DUST FREE TURBO"};
static const u32 paints[GRID]={RGB(105,231,96),RGB(93,177,247),RGB(250,106,84),RGB(246,108,190),RGB(120,226,217),RGB(185,126,244),RGB(250,186,63),RGB(235,233,206),RGB(190,136,225)};
static const char *good[4][5]={{"MELODY!","T-REX!","BOMBARDINO!","ARP MODE ON!","ACCORDATOR!"},{"ROOT BABY!","SHOW ME YOUR TOP","FSCK ME!","EXIT CODE ZERO!","NICE -N 20!"},{"NO LAGS!","FULL FPS!","OSCILLUNE!","FRAME PERFECT!","B3 TO GLORY!"},{"CLEAN SWEEP!","SUCKER-2!","MY KITCHEN!","NO DUST!","SPOTLESS VICTORY!"}};
static const char *bad[4][5]={{"AUTOKRATOR!","MUTATOR!","NEED ROTATOR!","NEED ORBITATOR!","SYNC ME!"},{"NO SPACE LEFT ON DEVICE!","KERNEL PANIC!","OVERWRITTEN!","SEGMENTATION FAULT!","I NEED MORE SWAP!"},{"CHEATER!","PIRATE!","AUDIT!","WRONG SAVE SLOT!","WHO DROPPED A FRAME!"},{"I HAVE RIGHTS!","GO CLEAN!","MY VACUUM!","MORE POWER!","I WILL DUST YOU!"}};
static const char *letter="OSCILLUNE";
static const int wave[64]={0,25,50,74,98,121,142,162,181,198,213,225,237,245,251,255,256,255,251,245,237,225,213,198,181,162,142,121,98,74,50,25,0,-25,-50,-74,-98,-121,-142,-162,-181,-198,-213,-225,-237,-245,-251,-255,-256,-255,-251,-245,-237,-225,-213,-198,-181,-162,-142,-121,-98,-74,-50,-25};
static int sn(int n){return wave[n&63];}
typedef struct {int x,y,z,s,c;} Pose;
static Pt meshp(Pose p,int x,int y,int z){return v3(p.x+(x*p.c+z*p.s)/256,p.y+y,p.z+(z*p.c-x*p.s)/256);}
static void block(Pose p,int x,int y,int z,int hw,int hl,int h,int topw,int topl,int skew,u32 color){
 Pt v[8]={
 meshp(p,x-hw,y,z-hl),meshp(p,x+hw,y,z-hl),meshp(p,x+hw,y,z+hl),meshp(p,x-hw,y,z+hl),
 meshp(p,x-topw,y+h,z-topl+skew),meshp(p,x+topw,y+h,z-topl+skew),meshp(p,x+topw,y+h,z+topl+skew),meshp(p,x-topw,y+h,z+topl+skew)};
 static const unsigned char faces[6][4]={{0,1,3,2},{4,5,7,6},{0,1,4,5},{1,2,5,6},{2,3,6,7},{3,0,7,4}};
 static const int light[]={108,237,171,193,142,210};
 int depth[6],order[6];
 for(int i=0;i<6;i++){order[i]=i;depth[i]=0;for(int j=0;j<4;j++)depth[i]+=v[faces[i][j]].z;}
 for(int i=1;i<6;i++){int k=order[i],j=i;while(j&&depth[k]>depth[order[j-1]]){order[j]=order[j-1];j--;}order[j]=k;}
 for(int i=0;i<6;i++){int k=order[i];const unsigned char*f=faces[k];quad(v[f[0]],v[f[1]],v[f[2]],v[f[3]],shade(color,light[k]));}
}
static void badge(Pose p,int z,int y,int x,int w,int h,u32 c){
 quad(meshp(p,x-w,y-h,z),meshp(p,x+w,y-h,z),meshp(p,x-w,y+h,z),meshp(p,x+w,y+h,z),c);
}
/* Each body section is a real 3D cross-section with bevels; no sprites/textures. */
typedef struct {short z,w,b,t;} ShellRing;
static int car_cross(Scr a,Scr b,Scr c){
 return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
}
static void car_face(Pt a,Pt b,Pt c,Pt d,u32 color){
 /* Consistent outward winding and a projected-area test keep the primitives cheap. */
 if(a.z<125||b.z<125||c.z<125||d.z<125)return;
 if(car_cross(proj(a),proj(b),proj(c))<=0)return;
 quad(a,b,c,d,color);
}
static Pt lerp_pt(Pt a,Pt b,int n){
 return v3(a.x+(b.x-a.x)*n/16,a.y+(b.y-a.y)*n/16,a.z+(b.z-a.z)*n/16);
}
static void body_shell_detail(Pose p,const ShellRing *r,int count,u32 c,unsigned roof,u32 stripe){
 Pt vs[6][8];
 for(int i=0;i<count;i++){
  int x=r[i].w,y=r[i].b,h=r[i].t,z=r[i].z;
  int f=min(18,(h-y)/3);
  vs[i][0]=meshp(p,-x+14,y,z); vs[i][1]=meshp(p,x-14,y,z);
  vs[i][2]=meshp(p,x,y+f,z); vs[i][3]=meshp(p,x,h-f,z);
  vs[i][4]=meshp(p,x-20,h,z); vs[i][5]=meshp(p,-x+20,h,z);
  vs[i][6]=meshp(p,-x,h-f,z); vs[i][7]=meshp(p,-x,y+f,z);
 }
 static const unsigned char light[8]={76,142,192,218,250,231,173,140};
 for(int i=0;i<count-1;i++){
  int k=p.c>=0?count-2-i:i;
  for(int j=1;j<8;j++){
   int n=(j+1)&7;
   u32 col=shade(c,light[j]); if(j==4&&roof)col=shade(roof,light[j]);
   if(stripe&&(j==2||j==6)){
    Pt A=vs[k][j],B=vs[k][n],C=vs[k+1][j],D=vs[k+1][n];
    Pt U=lerp_pt(A,B,7),V=lerp_pt(C,D,7),X=lerp_pt(A,B,10),Y=lerp_pt(C,D,10);
    car_face(A,U,C,V,col);
    car_face(U,X,V,Y,stripe);
    car_face(X,B,Y,D,col);
   }else if(j==4&&count==6&&r[2].t==208&&k==2){
    if(camy>208+p.y)quad(vs[k][j],vs[k][n],vs[k+1][j],vs[k+1][n],col);
   }else car_face(vs[k][j],vs[k][n],vs[k+1][j],vs[k+1][n],col);
  }
 }
 Pt *a=vs[0],*b=vs[count-1];
 car_face(a[1],a[0],a[4],a[5],shade(c,191));
 car_face(a[2],a[1],a[3],a[4],shade(c,169));
 car_face(a[0],a[7],a[5],a[6],shade(c,169)); /* end bevels */
 car_face(b[0],b[1],b[5],b[4],shade(c,218));
 car_face(b[1],b[2],b[4],b[3],shade(c,198));
 car_face(b[7],b[0],b[6],b[5],shade(c,198));
}
static void body_shell(Pose p,const ShellRing *r,int count,u32 c,unsigned roof){body_shell_detail(p,r,count,c,roof,0);}
static void car_end(Pose p,int z,int y,int x,int w,int h,u32 c){
 Pt a=meshp(p,x-w,y-h,z),b=meshp(p,x+w,y-h,z),e=meshp(p,x-w,y+h,z),f=meshp(p,x+w,y+h,z);
 if(z<0)car_face(b,a,f,e,c);else car_face(a,b,e,f,c);
}
static void car_side(Pose p,int x,int y,int z,int h,int l,u32 c){
 Pt a=meshp(p,x,y-h,z-l),b=meshp(p,x,y-h,z+l),e=meshp(p,x,y+h,z-l),f=meshp(p,x,y+h,z+l);
 if(x<0)car_face(a,b,e,f,c);else car_face(b,a,f,e,c);
}
static void car_deck(Pose p,int y,int z,int x,int hw,int hl,u32 c){
 car_face(meshp(p,x-hw,y,z+hl),meshp(p,x+hw,y,z+hl),meshp(p,x-hw,y,z-hl),meshp(p,x+hw,y,z-hl),c);
}
static void car_wheel(Pose p,int side,int z,int w,int profile){
 static const signed char octY[8]={0,25,36,25,0,-25,-36,-25};
 static const signed char octZ[8]={42,30,0,-30,-42,-30,0,30};
 int y=profile?38:36,outer=side*w,inner=side*(w-22);
 Pt a[8],b[8],rim[8];u32 tire=RGB(21,23,36),alloy=RGB(118,137,156),hub=RGB(38,53,68);
 for(int i=0;i<8;i++){
  a[i]=meshp(p,outer,y+octY[i],z+octZ[i]);b[i]=meshp(p,inner,y+octY[i],z+octZ[i]);
  rim[i]=meshp(p,outer+side,y+octY[i]*5/8,z+octZ[i]*5/8);
 }
 Pt mid=meshp(p,outer+side,y,z);
 for(int i=0;i<8;i++){
  int j=(i+1)&7; int l=i<4?250-i*22:153+(i-4)*15;
  if(side<0){
   car_face(b[i],b[j],a[i],a[j],shade(tire,l));
   car_face(a[i],a[j],rim[i],rim[j],shade(tire,l+15));
   car_face(rim[i],rim[j],mid,mid,(i&1)?alloy:hub);
  }else{
   car_face(b[j],b[i],a[j],a[i],shade(tire,l));
   car_face(a[j],a[i],rim[j],rim[i],shade(tire,l+15));
   car_face(rim[j],rim[i],mid,mid,(i&1)?alloy:hub);
  }
 }
}
/* Thick 3D decal segments for the SampleTERM CRT. Opposite end faces wind oppositely. */
static void root_line(Pose p,int z,int x,int y,int X,int Y,int q,u32 c){
 int dx=X-x,dy=Y-y,n=max(ab(dx),ab(dy));if(!n)return;
 int w=-dy*q/n,h=dx*q/n;
 Pt a=meshp(p,x-w,y-h,z),b=meshp(p,X-w,Y-h,z),e=meshp(p,x+w,y+h,z),f=meshp(p,X+w,Y+h,z);
 if(z<0)car_face(b,a,f,e,c);else car_face(a,b,e,f,c);
}
static void root_crt(Pose p,int z,int y,int tiny,int bob){
 const u32 cream=RGB(230,225,199),cyan=RGB(98,248,241),deep=RGB(13,25,48),bevel=RGB(84,101,117);
 int s=tiny?2:1,step=z>0?1:-1;
 /*
  * Three nested octagons form a sloped cream bezel, cyan phosphor
  * outline and dark glass. The animated symbol is still legible from behind.
  */
 static const signed char dx[8]={-77,77,91,91,77,-77,-91,-91};
 static const signed char dy[8]={-38,-38,-24,24,38,38,24,-24};
 Pt v[3][8];
 for(int j=0;j<3;j++)for(int i=0;i<8;i++){
   int a=100-j*13;
   v[j][i]=meshp(p,dx[i]*a/(100*s),y+dy[i]*a/(100*s),z+step*j*2);
 }
 for(int j=0;j<2;j++)for(int i=0;i<8;i++){
   int n=(i+1)&7;
   u32 color=j?cyan:(i==0||i==1||i==7?bevel:cream);
   if(z<0)car_face(v[j][n],v[j][i],v[j+1][n],v[j+1][i],color);
   else car_face(v[j][i],v[j][n],v[j+1][i],v[j+1][n],color);
 }
 /* Dark glass is one convex fan in exactly the inner bezel plane. */
 for(int i=1;i<7;i++){
   if(z<0)car_face(v[2][i],v[2][0],v[2][i+1],v[2][i+1],deep);
   else car_face(v[2][0],v[2][i],v[2][i+1],v[2][i+1],deep);
 }
 int d=z+step*4; /* Inlay shares the glass plane; painter overlays it after the bezel. */
 root_line(p,d,-49/s,y+12/s,-33/s,y,4/s,cyan);
 root_line(p,d,-33/s,y,-49/s,y-12/s,4/s,cyan);
 car_end(p,d,y-12/s,-19/s,6/s,2/s,cyan);
 const signed char xx[]={-5,6,14,24,34,41,53};
 const signed char yy[]={0,0,12,-14,10,0,0};
 for(int i=0;i<6;i++)root_line(p,d,xx[i]/s,y+(yy[i]+(i==2?bob:0))/s,xx[i+1]/s,y+(yy[i+1]+(i==1?bob:0))/s,3/s+1,cyan);
}
/* Original anime cook: big eyes, tied hair, kitchen apron, not a borrowed sprite. */
static void cook_head(Pose p,int y,int z){
 u32 hair=RGB(83,42,66),skin=RGB(252,199,177),ribbon=RGB(248,124,191);
 block(p,0,y,z,30,27,51,25,24,0,skin);
 block(p,0,y+39,z+3,32,28,21,24,23,0,hair);
 block(p,-28,y+9,z-2,9,24,38,10,19,0,hair);block(p,28,y+9,z-2,9,24,38,10,19,0,hair);
 for(int sign=-1;sign<=1;sign+=2){
  car_end(p,z+28,y+25,sign*12,8,7,W);
  car_end(p,z+29,y+25,sign*12,3,5,RGB(47,30,54));
  car_end(p,z+29,y+32,sign*12,9,1,RGB(83,42,66));
  block(p,sign*25,y+47,z-6,13,9,10,6,6,0,ribbon);
 }
 block(p,0,y+55,z-6,27,18,8,19,13,0,W);car_end(p,z+28,y+9,0,6,1,RGB(120,63,79));
}
static void sucker(Pose p,u32 c,int bob){
 const u32 trim=RGB(37,36,53),apron=RGB(249,231,220);
 const u32 pipe=RGB(112,178,192),grip_c=RGB(53,92,111),skin=RGB(252,199,177);
 static const ShellRing casework[]={
  {-183,55,26,70},{-154,82,19,108},{-61,92,17,116},
  {55,87,20,104},{118,75,16,67},{158,52,15,45}
 };
 int near=p.s>=0?1:-1;
 car_wheel(p,-near,-111,104,0);car_wheel(p,-near,92,103,0);
 body_shell_detail(p,casework,6,c,shade(c,234),RGB(253,222,239));
 car_end(p,-185,49,0,44,13,trim);car_end(p,-186,49,0,34,7,RGB(248,189,222));
 car_end(p,159,30,0,39,7,trim);
 car_wheel(p,near,-111,104,0);car_wheel(p,near,92,103,0);
 /* A contrasting hose rises from a pump-side socket to the kitchen glove.
    Its upper endpoint (x=36,z=27,y=142) meets the hand, not the pink shell. */
 block(p,36,69,100,14,13,17,12,11,0,grip_c);
 block(p,36,85,98,8,11,48,7,8,-54,pipe);
 block(p,36,126,44,10,9,16,8,8,-17,grip_c);
 if(empty_vehicle)return;
 block(p,0,109,-10,36,28,58,31,23,0,RGB(190,78,143));
 car_end(p,20,137,0,27,23,apron);car_end(p,-39,132,0,30,6,apron);
 block(p,-36,131,4,10,31,18,9,25,23,skin);
 block(p,36,135,6,9,22,17,8,19,8,skin);
 block(p,36,137,28,10,10,11,8,8,0,skin);
 /* Two-sided little wind deflector, one face visible per camera angle. */
 Pt ga=meshp(p,-33,105,46),gb=meshp(p,33,105,46),gc=meshp(p,-26,127,37),gd=meshp(p,26,127,37);
 car_face(ga,gb,gc,gd,RGB(140,193,213));car_face(gb,ga,gd,gc,RGB(112,164,188));
 cook_head(p,165+bob,-5);
}
static void car(int driver,Pose p,int bob,int steer){
 int id=models[driver];
 if(id==3){sucker(p,paints[driver],bob);return;}
 static const ShellRing gt[]={
  {-176,103,22,57},{-147,115,16,75},{-76,117,15,82},
  {51,109,16,71},{125,106,17,51},{174,86,24,44}};
 static const ShellRing gc[]={{-91,74,68,85},{-42,80,74,128},{27,73,71,125},{87,64,61,72}};
 static const ShellRing vn[]={{-166,104,19,173},{-143,116,13,194},{-103,119,13,208},{53,119,15,208},{121,112,17,175},{165,98,22,73}};
 static const ShellRing ec[]={{-157,101,21,64},{-127,113,14,78},{31,111,14,76},{107,102,17,62},{165,81,22,52}};
 u32 c=paints[driver], trim=RGB(39,44,66), glass=RGB(38,78,101), bevel=RGB(77,119,149);
 u32 lamp=RGB(255,224,153), brake=RGB(251,77,104);
 int near=p.s>=0?1:-1; /* x-position in camera space is -x sin(yaw) in depth. */
 int w=id==1?130:131,az=id==1?-105:-104,bz=id==1?103:110;
 car_wheel(p,-near,az,w,id==1);car_wheel(p,-near,bz,w,id==1);
 if(id==0){
   body_shell(p,gt,6,c,0);
   body_shell(p,gc,4,glass,RGB(56,85,83));
   car_deck(p,129,-6,0,16,28,shade(c,190));
   car_side(p,-117,34,0,7,67,trim);car_side(p,117,34,0,7,67,trim);
   car_end(p,-177,33,0,74,5,trim);car_end(p,-177,50,0,81,6,RGB(75,21,46));
   car_end(p,-178,50,-61,18,4,brake);car_end(p,-178,50,61,18,4,brake);
   car_end(p,175,35,-58,17,4,lamp);car_end(p,175,35,58,17,4,lamp);
   car_end(p,176,26,0,40,4,trim);
   car_deck(p,62,113,-53,18,24,shade(c,152));car_deck(p,62,113,53,18,24,shade(c,152));
   block(p,-71,63,-141,8,7,28,7,6,0,trim);
   block(p,71,63,-141,8,7,28,7,6,0,trim);
   block(p,0,91,-141,111,18,9,101,16,0,shade(c,202));
   car_end(p,-160,97,-83,9,3,lamp);car_end(p,-160,97,83,9,3,lamp);
 }else if(id==1){
   u32 navy=RGB(35,51,76),cream=RGB(226,224,205),silver=RGB(157,171,182);
   u32 cyan=RGB(100,231,236),shadowBlue=RGB(60,79,106);
   int far=-near;
   block(p,far*131,125,116,12,13,16,10,11,0,cream);
   body_shell(p,vn,6,driver==1?navy:shade(c,190),silver);
   /* Rounded CRT van: terminal rear, wraparound front glass, silver running trim. */
   root_crt(p,-169,117,0,0);
   car_end(p,-168,39,0,87,9,silver);
   car_end(p,-169,34,0,63,4,trim);
   car_end(p,-170,50,-84,12,8,brake);
   car_end(p,-170,50,84,12,8,brake);
   car_end(p,-171,51,-84,6,3,cream);
   car_end(p,-171,51,84,6,3,cream);
   car_face(meshp(p,-69,99,155),meshp(p,69,99,155),
            meshp(p,-86,165,126),meshp(p,86,165,126),cyan);
   car_face(meshp(p,-63,104,153),meshp(p,63,104,153),
            meshp(p,-80,159,129),meshp(p,80,159,129),RGB(19,40,59));
   car_face(meshp(p,-65,145,137),meshp(p,-23,145,137),
            meshp(p,-58,155,132),meshp(p,-10,155,132),RGB(48,85,110));
   car_end(p,167,47,0,37,11,shadowBlue);
   root_line(p,170,-24,50,-13,43,3,cyan);
   root_line(p,170,-13,43,-24,36,3,cyan);
   root_line(p,170,-3,43,5,43,2,cyan);
   root_line(p,170,5,43,11,50,2,cyan);
   root_line(p,170,11,50,18,37,2,cyan);
   root_line(p,170,18,37,26,43,2,cyan);
   for(int f=-1;f<=1;f+=2){
    car_side(p,f*120,142,47,22,47,shadowBlue);
    car_side(p,f*121,143,47,17,42,glass);
    car_side(p,f*120,76,-47,8,60,silver);
    car_side(p,f*121,74,-47,3,60,c);
    for(int j=0;j<3;j++)car_side(p,f*121,112+8*j,-64,2,28,RGB(81,103,127));
    car_side(p,f*122,109,43,3,12,cream);
    car_end(p,167,55,f*68,18,10,cream);
    car_end(p,168,57,f*69,12,4,cyan);
   }
   block(p,near*131,125,116,12,13,16,10,11,0,cream);
   /* The shell itself hides the far mirror when facing the opposite side. */
   car_end(p,167,29,0,79,6,silver);
 }else{
   body_shell(p,ec,5,c,shade(c,210));
   block(p,0,72,48,100,18,41,78,10,5,glass);
   car_end(p,67,92,0,66,3,bevel);
   block(p,-37,74,-32,35,31,34,29,25,0,trim);
   block(p,37,74,-32,35,31,34,29,25,0,trim);
   if(!empty_vehicle){
    u32 feathers=RGB(234,216,198);
    block(p,0,100,-9,29,30,29,18,18,8,RGB(230,194,163));
    block(p,0,126,-2,15,16,33+bob,12,13,3,feathers);
    block(p,0,157+bob,4,36,31,44,28,25,7,feathers);
    block(p,0,166+bob,31,21,24,14,17,20,7,GOLD);
    block(p,-36,167+bob,2,8,19,23,7,16,0,RGB(114,105,245));
    block(p,36,167+bob,2,8,19,23,7,16,0,RGB(114,105,245));
   }
   for(int s=-1;s<=1;s+=2){
    car_side(p,s*112,37,7,4,73,RGB(253,193,112));
    car_end(p,-159,49,s*65,19,5,brake);
    car_end(p,-158,31,s*83,8,3,trim);
    car_end(p,166,42,s*57,15,5,lamp);
   }
   car_end(p,-159,46,0,19,5,RGB(224,224,213));
   car_deck(p,65,112,0,52,15,shade(c,177));
 }
 car_wheel(p,near,az,w,id==1);car_wheel(p,near,bz,w,id==1);
 (void)steer;
}

static const short lines[COURSE_COUNT][16]={
 {0,0,0,1900,1900,-2200,-2200,-2200,800,2850,2850,-1800,0,0,0,0},
 {0,0,-2000,-2000,3100,3100,-2550,-2550,0,2500,-1950,-1950,2500,0,0,0},
 {0,0,-1700,-3400,2100,3900,3900,-2100,-3300,0,2700,2700,-2400,0,0,0},
 {0,0,2200,4200,-3800,-3800,1800,3900,0,-3600,3900,3900,-2100,0,0,0},
 {0,0,-4200,4000,4000,-4900,4900,-3900,0,4100,-4500,3300,-2400,0,0,0}
};
static int roadx(int s){
 static const int length[COURSE_COUNT]={13200,10600,11600,10900,9700};
 int len=length[course],t=wrap(s,len*16),i=t/len;
 int q=(t%len)*1024/len,q2=q*q/1024,q3=q2*q/1024;
 int a=lines[course][i],b=lines[course][(i+1)&15];
 return a+(b-a)*(3*q2-2*q3)/1024;
}
static int roady(int s){return (sn(s/(course?600:740))*280+sn(s/(course?970:1130)+16)*105)/256;}
static int bendat(int s){return roadx(s+1300)-2*roadx(s)+roadx(s-1300);}
static int pace(int id){int m=models[id];return m==0?130:m==1?124:m==2?127:134;}
enum {NONE, PULSE, MINE, OIL, TURBO, MARSHAL};
static const char *itemname[]={"CIRCLE: USE ITEM","PULSE","MINE","OIL","TURBO","PIT CREW"};
static const char *pitline[]={"NICE CAR. CHECK YOUR MIRRORS!","THE APEX IS THAT WAY!","DON'T MAKE ME AUDIT YOUR LAP!"};
static int dist[GRID],lanes[GRID],speed,elapsed,dur,lane,boost,burst,marks,place,oldplace,bubbles,bubtype,bubid,talk,offroad,prng=33,old_ai,follow_id,follow_type;
static int pick_at[9],pick_lane[9],worldlen,result_place;
static int finish_at,heaven_mark,heaven_opened;
static int grip,corner,item,hold,shot,shotlane,shotz,crates[32],stun[GRID],ai_pace[GRID],viewbend,trapkind,trapat,traplane,marshal,marshal_lane,uses[6],prize_seen;
/* Deterministic local hazards: world distance selects road patches, time
   selects precipitation. The visible surface and physics use the same test. */
static int race_weather(int tick){
 if(course==CITY){int p=tick%1440;return p>=420&&p<900;}
 if(course==SNOW){int p=tick%1500;return (p>=360&&p<660)||(p>=1070&&p<1250);}
 return 0;
}
static int coast_drift(int s);
static int surface_slip_at(int s,int tick,int x){
 if(s<0)return 0;
 if(course==MUD){int p=s%63000;return (p>=9600&&p<16400)||(p>=33900&&p<40400);}
 if(course==CITY)return race_weather(tick);
 if(course==SNOW){int p=s%88000;return race_weather(tick)||(p>=16300&&p<23900)||(p>=47200&&p<53900);}
 if(course==COAST){int w=coast_drift(s);return w>0&&x>=990-w&&x<=990;}
 return 0;
}
static int wet_speed_loss, wet_last;
enum { HULL_X=250, HULL_Z=326 };
static int oldx[GRID],oldz[GRID],recoil[GRID],contact[GRID],duel_target[GRID],duel_end[GRID],duel_next[GRID];
static int hits[GRID],blocks[GRID],draft,hold_lane,hold_style,pit_mask;
static int *carvel(int id){return id==sel?&speed:&ai_pace[id];}
static int sweepaxis(int x,int next,int half,int *in,int *out){
 int dx=next-x;
 if(!dx)return ab(x)<half;
 int en=(-half-x)*1024/dx,ex=(half-x)*1024/dx;
 if(en>ex){int k=en;en=ex;ex=k;}
 *in=max(*in,en);*out=min(*out,ex);
 return *in<=*out;
}
static void punish(int tail,int lead,int side){
 int *v=carvel(tail),prev=*v;
 int limit=max(0,*carvel(lead)-25-max(0,prev-*carvel(lead))/2);
 *v=min(*v,limit);recoil[tail]=18*side;
 if(!contact[tail]){hits[tail]++;contact[tail]=16;}
 if(tail==sel){grip=0;draft=0;}
}
static void resolve_pair(int a,int b,int swept){
 if((a!=sel&&finish_rank[a])||(b!=sel&&finish_rank[b]))return;
 int ox=oldx[a]-oldx[b],oz=oldz[a]-oldz[b];
 int nx=lanes[a]-lanes[b],nz=dist[a]-dist[b];
 int xi=0,xo=1024,zi=0,zo=1024;
 if(swept){
  if((ox>=HULL_X&&nx>=HULL_X)||(ox<=-HULL_X&&nx<=-HULL_X)||(oz>=HULL_Z&&nz>=HULL_Z)||(oz<=-HULL_Z&&nz<=-HULL_Z))return;
  if(!sweepaxis(ox,nx,HULL_X,&xi,&xo)||!sweepaxis(oz,nz,HULL_Z,&zi,&zo)||max(xi,zi)>min(xo,zo))return;
  if((ab(nx)>=HULL_X||ab(nz)>=HULL_Z)&&ab(ox)>=HULL_X&&ab(oz)>=HULL_Z&&max(xi,zi)==min(xo,zo))return;
 }else if(ab(nx)>=HULL_X||ab(nz)>=HULL_Z)return;
 int rear=(oz<0||(oz==0&&nz>0))?a:b,front=rear==a?b:a;
 int side=lanes[rear]<lanes[front]?-1:lanes[rear]>lanes[front]?1:(rear&1?1:-1);
 if((zi>=xi||ab(oz)>=205)&&ab(oz)>=170){
   int gap=HULL_Z+4;
   if(dist[front]-dist[rear]<gap)dist[rear]=max(0,dist[front]-gap);
   // Only the car that came from behind is braked and kicked sideways.
   punish(rear,front,side);
   return;
 }
 int left=ox<0?a:ox>0?b:nx<0?a:b,right=left==a?b:a;
 if(ab(nz)<HULL_Z||ab(oz)<HULL_Z){
  int middle=(lanes[left]+lanes[right])/2;
  lanes[left]=clip(middle-(HULL_X+4)/2,-1220,1220-HULL_X-4);
  lanes[right]=lanes[left]+HULL_X+4;
  recoil[left]=-12;recoil[right]=12;
  if(ab(oz)>60)punish(rear,front,side);
  else {if(!contact[a]){hits[a]++;contact[a]=16;}if(!contact[b]){hits[b]++;contact[b]=16;}}
 }
}
static void collisions(void){
 for(int i=0;i<GRID;i++)for(int j=i+1;j<GRID;j++)resolve_pair(i,j,1);
 for(int n=0;n<4;n++)for(int i=0;i<GRID;i++)for(int j=i+1;j<GRID;j++)resolve_pair(i,j,0);
}
static int px(int s){return roadx(s)-roadx(dist[sel])-(s-dist[sel])*viewbend/800;}
static int py(int s){return roady(s)-roady(dist[sel]);}
static int zz(int s){return s-dist[sel]+762;}
static void msg(int id,int type){bubid=id;bubtype=type;bubbles=105;prng=(prng*65+37)&65535;talk=(prng>>5)%5;}
static void play(unsigned song){music_play(song);}
static int crate_at(int i){return (i+1)*((worldlen/31)+800);}
static int crate_lane(int i){return ((i*3+course*3)%7-3)*195;}
static int crate_kind(int i){return (i+course*2)%5+1;}
static void use_item(void){
 if(!item||hold)return;
 uses[item]++;
 switch(item){
  case PULSE: shot=29;shotlane=lane;shotz=dist[sel]+100;break;
  case MINE: case OIL: trapkind=item;trapat=dist[sel]-270;traplane=lane;break;
  case TURBO: boost=155;speed+=16;break;
  case MARSHAL: marshal=dist[sel]+1180;marshal_lane=lane<0?-700:700;break;
 }
 item=0;
}
static void setup_race(void){
 dur=course==HELL?5400:course_ticks(course);wet_last=wet_speed_loss=0;elapsed=0;lane=0;speed=0;boost=burst=marks=offroad=0;bubbles=0;result_place=0;
 grip=corner=item=hold=shot=trapkind=marshal=prize_seen=draft=pit_mask=hold_lane=hold_style=0;
 for(int i=0;i<32;i++)crates[i]=0;for(int i=0;i<6;i++)uses[i]=0;
 oldplace=place=GRID;old_ai=-1;follow_id=-1;worldlen=115*dur;
 finish_at=course==HELL?902000:143*dur;heaven_mark=finish_at-30000;heaven_opened=0;
 if(course==HELL)worldlen=finish_at;
 depart_tick=celebrate_tick=finish_count=0;winner=-1;
 for(int i=0;i<GRID;i++){finish_rank[i]=0;standings[i]=i;}
 int grid=0;
 for(int i=0;i<GRID;i++){
  if(i==sel){dist[i]=lanes[i]=0;}
  else {dist[i]=352+(grid/2)*402;lanes[i]=(grid&1)?425:-425;grid++;}
  ai_pace[i]=0;stun[i]=0;recoil[i]=contact[i]=hits[i]=blocks[i]=duel_end[i]=duel_next[i]=0;
 }
 for(int i=0;i<9;i++){pick_at[i]=(i+1)*worldlen/11;pick_lane[i]=(((i*3+course*2+2)%5-2)*240);}
 prestart=180;go_flash=0;paused=0;state=3;music_stop();
}
static int roadside_at(int i){return worldlen*(i?8:4)/11;}
static int roadside_lane(int i){return (i^course)?930:-930;}
static void stop_by_window(int where,int style){
  hold=120;hold_lane=where;hold_style=style;
  speed=0;prng=(prng*65+37)&65535;
}
static int before(int a,int b){
 if(finish_rank[a]||finish_rank[b]){
  if(!finish_rank[a])return 0;if(!finish_rank[b])return 1;
  return finish_rank[a]<finish_rank[b];
 }
 return dist[a]>dist[b]||(dist[a]==dist[b]&&a<b);
}
static void snapshot_results(void){
 for(int i=0;i<GRID;i++)standings[i]=i;
 for(int i=0;i<GRID;i++)for(int j=i+1;j<GRID;j++)if(before(standings[j],standings[i])){int t=standings[i];standings[i]=standings[j];standings[j]=t;}
 winner=standings[0];for(int i=0;i<GRID;i++)if(standings[i]==sel)result_place=i+1;
 place=result_place;if(place==1&&course==unlocked_course&&unlocked_course<HELL)unlocked_course++;msg(sel,place==1?0:1);music_begin_outro();
}
static void mark_finishers(void){
 // Sort same-tick crossings by fraction of step, avoiding index bias.
 for(int pass=0;pass<GRID;pass++){
  int best=-1;
  for(int id=0;id<GRID;id++)if(!finish_rank[id]&&dist[id]>=finish_at){
   if(best<0||(finish_at-oldz[id])*max(1,dist[best]-oldz[best]) < (finish_at-oldz[best])*max(1,dist[id]-oldz[id]))best=id;
  }
  if(best<0)break;
  finish_rank[best]=++finish_count;
 }
}
static void step_race(u32 k,u32 edge){
 for(int i=0;i<GRID;i++){oldx[i]=i==sel?lane:lanes[i];oldz[i]=dist[i];if(contact[i])contact[i]--;}

 if(!elapsed)play(course+1);
 if(edge&(CIRC|R1))use_item();
 int acc=(k&(CROSS|UP))!=0,brake=(k&(SQ|DOWN))!=0;
 int steer=drive_steer;
 int here=dist[sel], bend=bendat(here),wet=surface_slip_at(here,elapsed,lane),weather=race_weather(elapsed);
 wet_last=wet;wet_speed_loss=0;
 corner=ab(bendat(here+2250))>74?((bendat(here+2250)>0)?1:-1):0;
 int drift=(bend*max(0,speed-43))/(course==0?570:course==CITY?520:course==SNOW?505:course==COAST?485:455);
 if(course>=SNOW)drift=clip(drift,-26,26);if(sel==1||sel==3)drift=drift*4/5;
 int target=steer*(15+speed/10+(brake?4:0))/256;
 if(steer)grip+=(target-grip)/(wet?6:3);
 else {grip=wet?grip*3/4:grip/2;if(ab(grip)<2)grip=0;}
 if(wet)drift=drift*5/4;
 int gust=course==SNOW&&weather?sn(elapsed/11)/100:0;
 if(!hold)lane=clip(lane+grip-drift+gust+recoil[sel],-1220,1220);else grip=0;
 recoil[sel]=recoil[sel]*4/5;
 int slip=0;for(int i=0;i<GRID;i++)if(i!=sel&&!finish_rank[i]&&dist[i]-dist[sel]>HULL_Z+40&&dist[i]-dist[sel]<1250&&ab(lanes[i]-lane)<175)slip=1;
 draft=slip?min(50,draft+1):max(0,draft-2);
 offroad=ab(lane)>825;
 int peak=pace(sel)+(sel==0?15:13)+(course==HELL&&sel==1?6:0);
 if(hold){hold--;speed=0;if(!hold){lane=hold_lane*3/4;speed=43;}}
 else if(brake){wet_speed_loss=wet?4:6;speed=max(0,speed-wet_speed_loss);}
 else if(acc)speed=min(peak+(boost?44:0)+(draft>18?7:0),speed+(sel==2?5:sel==3?4:3));
 else speed=max(0,speed-2);
 if(offroad)speed=min(speed,53+(boost?13:0));
 if(boost)boost--;
 int prev=dist[sel];dist[sel]+=speed;
 for(int i=0;i<9;i++)if(!(marks&(1<<i))&&prev<pick_at[i]+65&&dist[sel]>=pick_at[i]-65&&ab(lane-pick_lane[i])<225){
   marks|=1<<i;
   if(marks==511)msg(sel,2);
 }
 if(!item&&!hold)for(int i=0;i<32;i++){int s=crate_at(i);if(!crates[i]&&prev<s+62&&dist[sel]>=s-62&&ab(lane-crate_lane(i))<185){
   crates[i]=1;item=crate_kind(i);break;
 }}
 if(marshal&&prev<marshal+85&&dist[sel]>=marshal-85&&ab(lane-marshal_lane)<250){
  stop_by_window(marshal_lane,0);marshal=0;
 }
 if(marshal&&dist[sel]>marshal+260)marshal=0;
 for(int i=0;i<2;i++){
  int s=roadside_at(i),where=roadside_lane(i);
  if(!hold&&!(pit_mask&(1<<i))&&prev<s+80&&dist[sel]>=s-80&&ab(lane-where)<125){
   stop_by_window(where,i+1);pit_mask|=1<<i;
  }
 }
 int prevshot=shotz;
 if(shot){shot--;shotz+=320;}
 for(int id=0;id<GRID;id++)if(id!=sel){
   if(finish_rank[id])continue;
   int periodic=(elapsed+id*1109)%420;
   int curvature=ab(bendat(dist[id]+700));
   int gap=oldz[id]-oldz[sel];
   int live_duel=gap>HULL_Z+30&&gap<2580&&speed+7>=ai_pace[id]&&!stun[id]&&!hold&&grade[id]>0;
   int ai=pace(id)-6+grade[id]*5+difficulty()*3+(course==HELL?8:0)+(periodic<80?7+grade[id]*3:0)-min(course==HELL?25:course==COAST?35:25,curvature/(course>=COAST?5+grade[id]/2:5+grade[id]));
   // Difficulty changes pace, curve braking and how often the rival defends.
   for(int other=0;other<GRID;other++)if(other!=id&&!finish_rank[other]&&oldz[other]-oldz[id]>320&&oldz[other]-oldz[id]<960&&ab(oldx[id]-oldx[other])<255)ai=min(ai,*carvel(other)+4);
   if(gap< -1250&&elapsed>240)ai+=3+grade[id];
   if(live_duel&&elapsed>=duel_next[id]&&ab(oldx[sel]-oldx[id])<720){
    duel_target[id]=clip(lane+grip*8,-650,650);
    duel_end[id]=elapsed+27+grade[id]*7+(course?7:0);duel_next[id]=elapsed+160-grade[id]*14+id*3-(course?17:0);blocks[id]++;
   }
   if(live_duel&&elapsed<duel_end[id])ai+=5;
   // No teleporting: opponents brake for bends and can take feedback from hazards.
   int ideal=((id*3+id/3)%5-2)*252-clip(bendat(dist[id]+850)*3,-280,280)+sn(elapsed/85+id*12)*110/256;
   int nearest=1100, obstacle=-1;
   for(int other=0;other<GRID;other++)if(other!=id&&!finish_rank[other]){
     int d=oldz[other]-oldz[id];
     if(d>0&&d<nearest&&ab(oldx[id]-oldx[other])<330){nearest=d;obstacle=other;}
   }
   if(obstacle>=0&&grade[id]>0)ideal=clip(oldx[obstacle]+((oldx[obstacle]>=30)?-420:420),-680,680);
   if(live_duel&&elapsed<duel_end[id])ideal=duel_target[id];
   else if(gap< -HULL_Z&&gap> -1650&&ab(oldx[id]-lane)<225)ideal+=(id&1)?360:-360;
   int old=dist[id];
   if(shot&&old>=prevshot-90&&old<=shotz+140&&ab(lanes[id]-shotlane)<255){stun[id]=100;shot=0;msg(id,1);}
   if(trapkind&&old<=trapat+130&&old+max(30,ai_pace[id])>=trapat-125&&ab(lanes[id]-traplane)<245){
     stun[id]=trapkind==MINE?155:118;trapkind=0;msg(id,1);
   }
   ai=min(ai,course==HELL?158:146+difficulty()*2);
   if(stun[id]){stun[id]--;ai=31;ideal+=(id&1)?200:-200;}
   int ds=ai-ai_pace[id];ai_pace[id]+=clip(ds,-4,1+grade[id]);
   lanes[id]=clip(lanes[id]+clip((clip(ideal,-705,705)-lanes[id])/7,-30,30)+recoil[id],-1220,1220);
   recoil[id]=recoil[id]*4/5;
   dist[id]+=ai_pace[id];
 }
 lanes[sel]=lane;collisions();lane=lanes[sel];mark_finishers();
 int front=-1,back=-1,rival_near=-1,nearest=0x7fffffff;
 place=1;
 for(int id=0;id<GRID;id++)if(id!=sel){
  if(front<0||dist[id]>dist[front]){back=front;front=id;}
  else if(back<0||dist[id]>dist[back])back=id;
  int n=ab(dist[id]-dist[sel]);if(n<nearest){nearest=n;rival_near=id;}
  if(before(id,sel))place++;
 }
 if(elapsed>80&&place!=oldplace&&bubtype!=2){
   msg(sel,place<oldplace?0:1);follow_id=rival_near;follow_type=place<oldplace?1:0;
 }else if(!bubbles&&follow_id>=0){
   msg(follow_id,follow_type);follow_id=-1;
 }else if(elapsed>100&&old_ai>=0&&old_ai!=front&&bubbles<15){
   msg(front,0);follow_id=back;follow_type=1;
 }
 if(bubbles)bubbles--;else bubtype=0;
 old_ai=front;oldplace=place;
 ++elapsed;
 if(course==HELL&&!heaven_opened){
  // Azure Pursuit changes section at 87 s. The finish remains a fixed distance.
  if(elapsed==5100)heaven_mark=min(finish_at-30000,dist[sel]+max(speed,80)*120);
  if(elapsed>=5220 || dist[sel]>=finish_at-30000 || (elapsed>=5190&&dist[sel]>=heaven_mark)){
   heaven_mark=dist[sel];heaven_opened=1;
  }
 }
 if((course!=HELL&&elapsed>=dur)||(course==HELL&&finish_rank[sel])){
  snapshot_results();depart_tick=0;celebrate_tick=0;state=DEPART;
 }
}
static int moon_heaven(void){return course==HELL&&state==3&&elapsed>=2340&&elapsed<3000&&!heaven_opened;}
static void moon_sky(void){
 for(int y=0;y<240;y+=14){int g=17+min(8,y/14)*15;rect(0,y,320,14,RGB(g,g,g));}
 int cx=248,cy=65;
 for(int y=-21;y<=21;y++){int x=21;while(x*x+y*y>441)x--;rect(cx-x,cy+y,2*x+1,1,RGB(211,211,211));}
 for(int y=-19;y<=19;y++){int x=19;while(x*x+y*y>361)x--;rect(cx+9-x,cy-5+y,2*x+1,1,RGB(62,62,62));}
 for(int i=0;i<28;i++)rect((i*71+17)%319,46+i*13%52,1,1,RGB(194,194,194));
 int t=elapsed-2580;
 if(t>=0&&t<115){int x=285-t*2,y=50+t/4;for(int k=0;k<12;k++)rect(x+k,y-k/4,1,1,RGB(240-k*12,240-k*12,240-k*12));}
 for(int i=0;i<14;i++){int x=i*24,h=9+i*17%20;rect(x,111-h,19,h,RGB(45,45,45));rect(x,111-h,19,1,RGB(114,114,114));}
 rect(0,112,320,128,RGB(37,37,37));
}
static int escaped(void){return course==HELL&&heaven_opened;}
static u32 blend(u32 a,u32 b,int t){
 return RGB(((a&255)*(256-t)+(b&255)*t)>>8,(((a>>8)&255)*(256-t)+((b>>8)&255)*t)>>8,(((a>>16)&255)*(256-t)+((b>>16)&255)*t)>>8);
}
static u32 heaven_accent(int shift){
 static const u32 neon[]={RGB(251,118,211),RGB(93,220,241),RGB(168,136,250),RGB(255,184,137),RGB(145,232,185)};
 int phase=(frame/360+shift)%5,t=(frame%360)*256/360;
 return blend(neon[phase],neon[(phase+1)%5],t);
}
static void flying_emu(void){
 // Slow drift and a small bob; always above the road, underneath all HUD elements.
 int x=22+(sn(frame/13)+256)*29/256;
 int y=75+sn(frame/7)/80;
 u32 c=heaven_accent(1),outline=RGB(61,37,96),cloth=RGB(247,223,235);
 rect(x-1,y-1,168,14,outline);rect(x,y,166,12,cloth);
 rect(x,y,166,1,c);rect(x,y+11,166,1,c);
 label(x+3,y+3,"VISIT OSCILLUNE.GITHUB.IO !",1,outline);
 // Tether, compact emu silhouette, headphones and animated wings.
 rect(x+166,y+4,10,1,outline);rect(x+176,y+3,4,1,outline);
 int bx=x+182,by=y-4;
 rect(bx-4,by+10,25,11,RGB(121,98,118));
 rect(bx-7,by+12,6,6,RGB(91,70,102));
 rect(bx+14,by+7,7,12,RGB(191,169,166));
 rect(bx+18,by+1,5,12,RGB(191,169,166));
 rect(bx+18,by-4,13,9,RGB(204,182,175));
 rect(bx+29,by-1,8,3,RGB(250,193,113));
 rect(bx+28,by-3,2,2,outline);
 rect(bx+18,by-5,10,2,RGB(75,220,232));
 rect(bx+17,by-3,3,7,RGB(50,99,151));rect(bx+28,by-3,3,6,RGB(50,99,151));
 int flap=sn(frame*5)/65;
 rect(bx+1,by+11+flap,12,5,RGB(163,137,156));
 rect(bx+2,by+13+flap,7,3,RGB(194,168,181));
 rect(bx+15,by+20,7,2,RGB(246,192,132));rect(bx+8,by+21,7,2,RGB(246,192,132));
}
static void heaven_sky(void){
 static const u32 pastel[8]={RGB(58,33,111),RGB(81,43,143),RGB(123,61,169),RGB(174,89,181),RGB(218,124,199),RGB(244,160,214),RGB(252,193,221),RGB(255,215,221)};
 u32 hue=heaven_accent(0);
 for(int y=0;y<240;y+=14){int i=min(7,y/14);rect(0,y,320,14,blend(pastel[i],shade(hue,120+i*17),145));}
 // Static striped sun: pink lower bands, warm golden high arc.
 for(int y=-39;y<=39;y++){
  int x=39;while(x*x+y*y>39*39)x--;
  if(y>=9&&(y%7==5||y%7==6))continue;
  u32 c=y< -10?RGB(255,232,177):y<12?RGB(255,177,190):RGB(250,106,187);
  rect(160-x,64+y,2*x+1,1,c);
 }
 // Twin stepped, stylized wireframe mountains; not a natural coast.
 for(int side=-1;side<=1;side+=2){
  for(int y=0;y<38;y++){
   int half=5+y*2, x=160+side*111;
   rect(x-half,75+y,2*half+1,1,RGB(56,38,100));
   rect(x-half,75+y,1,1,RGB(153,101,222));rect(x+half,75+y,1,1,RGB(153,101,222));
   if(y%9==0)rect(x-half,75+y,2*half+1,1,RGB(98,66,163));
  }
 }
 rect(0,113,320,127,blend(RGB(56,36,95),shade(heaven_accent(2),92),115));
 for(int i=0;i<18;i++){
  int x=i*18, h=3+(i*17)%12;
  rect(x,113-h,12,h,RGB(56,32,93));rect(x+1,113-h,10,1,heaven_accent(2));
 }
 flying_emu();
}
static void sky(int track){
 if(moon_heaven()){moon_sky();return;}
 if(track==HELL&&escaped()){heaven_sky();return;}
 if(track==SNOW){
  static const u32 winter[]={RGB(29,60,101),RGB(42,79,123),RGB(58,99,145),RGB(79,125,168),RGB(104,153,190),RGB(133,176,207),RGB(174,209,221),RGB(220,237,240)};
  int storm=state==3&&race_weather(elapsed);
  for(int y=0;y<240;y+=14)rect(0,y,320,14,storm?shade(winter[min(7,y/14)],210):winter[min(7,y/14)]);
  for(int y=0;y<62;y++){
   int a=y*29/20,b=y*8/7,c=y*5/4;
   rect(71-a,48+y,2*a+1,1,y<24?RGB(217,235,243):RGB(121,155,182));
   rect(233-b,55+y,2*b+1,1,y<21?RGB(224,241,247):RGB(111,150,179));
   rect(143-c,63+y,2*c+1,1,y<18?RGB(238,247,251):RGB(149,181,203));
  }
  for(int x=0;x<320;x+=12){int h=7+(x*19%14);rect(x,120-h,14,h,RGB(56,91,111));}
  return;
 }
 if(track>=COAST){
  int hell=track==HELL&&!escaped();
  static const u32 day[8]={RGB(30,114,208),RGB(44,144,230),RGB(65,171,242),RGB(83,190,244),RGB(110,207,247),RGB(142,222,247),RGB(177,235,248),RGB(218,244,246)};
  static const u32 fire[8]={RGB(25,14,30),RGB(40,19,37),RGB(68,23,42),RGB(102,29,44),RGB(144,39,42),RGB(198,53,35),RGB(237,83,39),RGB(250,126,56)};
  for(int y=0;y<240;y+=14)rect(0,y,320,14,(hell?fire:day)[min(7,y/14)]);
  // Static skyline, no per-frame flicker or lettering over the car.
  for(int y=-18;y<=18;y++){int r=18-y*y/20;rect(251-r,33+y,r*2+1,1,hell?RGB(249,157,65):RGB(255,244,179));}
  // Static distant volcanic silhouette with layered slopes; sunshine and a few soft clouds.
  int vx=139;
  for(int y=0;y<58;y++){
   int half=5+y*4/3;rect(vx-half,55+y,half*2+1,1,hell?RGB(76,31,43):RGB(84,133,143));
   if(y>3)rect(vx-half,55+y,half,1,hell?RGB(52,26,38):RGB(62,115,131));
   if(y<8)rect(vx-4-y/2,55+y,8+y,1,hell?RGB(255,131,39):RGB(226,224,205));
  }
  if(!hell){
   for(int i=0;i<3;i++){int x=18+i*98,y=50+(i&1)*10;rect(x,y,44,3,RGB(215,243,249));rect(x+7,y-3,26,3,RGB(225,248,251));rect(x+12,y-6,13,3,RGB(234,250,253));}
   // Layered jungle canopy deliberately below the horizon, not in the sky.
   for(int x=0;x<126;x+=10){int h=7+(x*19%14);rect(x,111-h,14,h,RGB(32,113,80));rect(x+4,108-h,7,5,RGB(54,149,91));}
   rect(166,112,154,16,RGB(34,169,208));rect(166,116,154,1,RGB(154,232,248));
  }
  return;
 }
 static const u32 dusk[]={RGB(25,20,55),RGB(44,23,73),RGB(72,29,84),RGB(108,43,87),RGB(154,58,92),RGB(203,84,95),RGB(234,119,102),RGB(241,147,108)};
 static const u32 night[]={RGB(9,12,40),RGB(12,20,62),RGB(20,29,82),RGB(27,39,96),RGB(43,50,112),RGB(68,62,130),RGB(100,77,151),RGB(144,94,159)};
 for(int y=0;y<240;y+=14)rect(0,y,320,14,(track?night:dusk)[min(7,y/14)]);
 int sx=track?248:241,sy=67;u32 sun=track?RGB(154,193,254):RGB(255,216,135);
 for(int j=-21;j<=21;j++){int ww=21-ab(j)*ab(j)/24;if(!track&&j>3&&(j%5==1||j%5==2))continue;rect(sx-ww,sy+j,ww*2+1,1,sun);}
 for(int i=0;i<20;i++){int x=(i*89+11)%317,y=12+(i*17)%47;rect(x,y,1+(track&&i%5==0),1,track?RGB(210,205,252):RGB(223,164,179));}
 for(int i=0;i<15;i++){
 int x=i*25-12,h=10+(i*31)%35,b=112;
 if(track){rect(x,b-h,18+(i%3)*3,h,RGB(22,25,59));for(int j=7;j<h;j+=8){rect(x+5,b-h+j,3,2,RGB(110,97,163));if((i+j)&1)rect(x+12,b-h+j,3,2,RGB(207,133,174));}}
 else{for(int j=0;j<25;j+=2){int yy=b-h+ab(j-12)*h/14;rect(x+j,yy,2,b-yy,RGB(68,37,84));}}
 }
}
static void roadstrip(int s,int n,int width,u32 c,int offset){
 int z=zz(s),q=zz(n);
 if(z<125||q<125)return;
 int x=px(s)+offset,X=px(n)+offset,y=py(s),Y=py(n);
 quad(v3(x-width,y,z),v3(x+width,y,z),v3(X-width,Y,q),v3(X+width,Y,q),c);
}
/* Beach sand spills onto the right shoulder and across part of the track.
   Width is based solely on world position and shared segment endpoints. */
static int coast_drift(int s){
 int t=s-worldlen*35/100;
 if(t<0||t>=68000)return 0;
 int band=t/17000,local=t%17000;
 const int lengths[]={12600,15100,10400,16100};
 if(local>=lengths[band])return 0;
 int edge=min(local,lengths[band]-local);
 int shape=785+sn(s/155)*150/256+sn(s/47+29)*107/256;
 return min(edge/3,clip(shape,270,1060));
}
static void coast_sand(int s,int n){
 int a=coast_drift(s),b=coast_drift(n),z=zz(s),q=zz(n);
 if((a<1&&b<1)||z<125||q<125)return;
 int x=px(s),X=px(n),y=py(s),Y=py(n);
 int right=990;
 quad(v3(x+right-a,y,z),v3(x+right,y,z),v3(X+right-b,Y,q),v3(X+right,Y,q),RGB(172,144,106));
 quad(v3(x+right-a*4/5,y,z),v3(x+right,y,z),v3(X+right-b*4/5,Y,q),v3(X+right,Y,q),RGB(210,179,128));
}
/* World-anchored, asymmetric snow pines. Per-side intervals remain at
   least 12 segments even with the two-segment phase variation. */
static unsigned snow_pine_seed(unsigned cell,int side){
 unsigned h=cell*0x9e3779b9u+(side<0?0x83a91433u:0xd54d7271u);
 h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;return h^(h>>16);
}
static void needle(int s,int side,int type){
 int z=zz(s),x=px(s)+side*(1110+(s/176&3)*120),y=py(s);
 if(course==SNOW)x=px(s)+side*(1230+((type>>3)&3)*118);
 if(z<480||z>5500)return;
 Pose p={x,y,z,0,256};
 if(moon_heaven()){
   // Stable moonlit silhouettes; no colour-cycled highlights or flickering narrow bands.
   int h=180+(s/176&7)*30;
   block(p,0,0,0,72,65,h,48,42,0,RGB(56,56,56));
   block(p,0,h,0,44,40,44,10,9,0,RGB(129,129,129));
 }else if(course==HELL&&s>=heaven_mark){
   // Neon roadside monuments, crystalline columns and luminous bands.
   int h=180+(s/176&7)*36;
   block(p,0,0,0,72,65,h,48,42,0,RGB(87,58,150));
   block(p,0,h,0,48,42,55,8,7,0,heaven_accent(side<0?1:3));
   badge(p,-67,h/3,0,58,8,heaven_accent(side<0?3:1));
   if((s/176&7)==2)block(p,side*190,0,24,51,43,h/2,30,27,0,RGB(126,77,164));
 }else if(course==SNOW){
   int h=284+(type&7)*13;
   block(p,0,0,0,18,17,h/2,13,12,0,RGB(69,66,79));
   for(int f=0;f<3;f++){int w=108-f*22;
    block(p,0,52+f*(h/4),0,w,w-8,h/3,10,9,0,RGB(39,81,91));
    block(p,0,78+f*(h/4),0,w*3/4,w*2/3,15,12,10,0,RGB(210,232,240));
   }
 }else if(course==COAST){
   // Lean palm trunk and radial foliage, jungle on left, sparse palms on beach.
   if(side>0&&(s/176&7)!=2)return;
   int h=390+(s/176&3)*42;
   block(p,0,0,0,22,22,h,14,14,15,RGB(138,96,55));
   for(int f=0;f<7;f++){
     int a=f*9,dx=sn(a)*194/256,dz=sn(a+16)*194/256;
     int wx=sn(a+16)*29/256,wz=-sn(a)*29/256;
     u32 leaf=f&1?RGB(30,132,65):RGB(57,171,80);
     quad(meshp(p,-10,h,0),meshp(p,10,h,0),meshp(p,dx/2-wx,h+12,dz/2-wz),meshp(p,dx/2+wx,h+12,dz/2+wz),leaf);
     quad(meshp(p,dx/2-wx,h+12,dz/2-wz),meshp(p,dx/2+wx,h+12,dz/2+wz),meshp(p,dx-4,h-84,dz),meshp(p,dx+4,h-84,dz),shade(leaf,215));
   }
   if(side<0){
    block(p,187,0,20,133,100,119,42,38,0,RGB(37,114,57));
    block(p,240,41,20,111,85,154,32,31,0,RGB(38,136,68));
    block(p,-90,0,-36,53,60,55,17,19,0,RGB(63,156,76));
   }
 }else if(course==HELL){
   int h=150+(s/176&7)*70;
   block(p,0,0,0,122,89,h,32,28,21,RGB(64,35,49));
   block(p,46,0,35,48,42,90+(s/176&3)*40,13,16,0,RGB(218,68,31));
 }else if(course){
   int h=250+(s/176&7)*60;
   block(p,0,0,0,103,84,h,85,73,0,type?RGB(56,51,101):RGB(44,56,110));
   badge(p,-86,h*2/3,0,72,11,type?RED:TEAL);
   badge(p,-86,h/3,-39,18,9,GOLD);
 }else{
   block(p,0,0,0,18,17,316,12,11,0,RGB(85,43,66));
   block(p,0,278,0,118,49,114,15,16,0,RGB(54,116,102));
   block(p,0,284,0,47,105,72,15,18,0,RGB(47,93,85));
 }
}
static void disk(int x,int y,int r,u32 color){
 for(int i=-r;i<=r;i++){int span=r;while(span*span+i*i>r*r)span--;rect(x-span,y+i,2*span+1,1,color);}
}
static void capsule(int s,int xoff,int up,char key,u32 color){
 int z=zz(s);if(z<550||z>4100)return;
 Scr p=proj(v3(px(s)+xoff,py(s)+up,z));
 int r=clip(11000/z,4,16),k=r>=12?2:1;
 disk(p.x+1,p.y+2,r+1,RGB(14,15,34));disk(p.x,p.y,r,shade(color,155));disk(p.x-1,p.y-2,max(2,r-2),color);
 rect(p.x-r/2,p.y-r/2,r/2,1,W);
 char txt[2]={key,0};label(p.x-2*k,p.y-3*k,txt,k,INK);
}
static void marshal_model(Pose p,int pose,u32 suit,int style){
 u32 skin=style==2?RGB(169,107,79):style==1?RGB(232,166,121):RGB(250,177,136);
 u32 hair=style==1?RGB(232,185,83):style==2?RGB(51,32,49):RGB(79,35,49),shoe=RGB(50,35,65),metal=RGB(255,199,70);
 block(p,-22,7,0,16,19,113,13,15,0,skin);block(p,22,7,0,16,19,113,13,15,0,skin);
 block(p,-22,0,-17,17,28,21,15,22,0,shoe);block(p,22,0,-17,17,28,21,15,22,0,shoe);
 block(p,0,110,0,40,25,30,34,21,0,suit);
 block(p,0,138,0,34,22,53,43,24,0,skin);
 block(p,0,169,0,41,26,26,38,22,0,suit);
 block(p,0,192,0,13,13,19,12,11,0,skin);
 block(p,0,210,0,27,25,51,23,23,0,skin);
 block(p,0,246,7,30,26,22,22,22,0,hair);
 block(p,-28,204,7,9,24,43,10,24,0,hair);block(p,28,210,7,9,23,37,8,21,0,hair);
 badge(p,-26,235,0,18,4,shoe);badge(p,-28,225,0,8,2,RGB(169,67,86));
 block(p,-46,129,-1,12,12,58,12,12,0,skin);
 block(p,51,169,-4,13,13,40,10,12,0,skin);
 if(pose){
   int h=207+pose;
   block(p,56,h,-21,23,20,9,23,19,0,metal);
   block(p,56,h+8,-21,7,8,19,6,7,0,metal);
   block(p,56,h+25,-21,14,13,33,25,21,0,metal);
   badge(p,-36,h+43,56,11,4,W);
 }
}
static void devil_model(Pose p){
 u32 red=RGB(221,62,68),amber=RGB(255,154,79),dark=RGB(61,23,54);
 block(p,-24,0,0,19,21,116,15,16,5,dark);block(p,24,0,0,19,21,116,15,16,-5,dark);
 block(p,0,113,0,47,30,91,36,22,0,red);
 block(p,0,208,0,32,28,47,28,24,0,shade(red,178));
 block(p,-27,247,0,11,13,35,3,5,-11,amber);block(p,27,247,0,11,13,35,3,5,11,amber);
 badge(p,-28,240,-6,16,4,amber);badge(p,-28,240,15,16,4,amber);
 block(p,-53,156,0,11,12,52,10,10,0,red);
 block(p,52,139,-7,11,11,77,8,7,0,red);
 block(p,71,94,-8,4,4,183,4,4,0,amber);
 block(p,71,251,-9,21,6,9,21,6,0,amber);
 for(int i=-1;i<=1;i++)block(p,71+i*18,257,-9,4,5,26,2,2,0,amber);
}
static int hell_road(void){return course==HELL&&!moon_heaven()&&!heaven_opened;}
static void roadside_spectators(void){
 if(course==HELL&&!hell_road())return;
 int interval=course==HELL?12500:19500;
 int start=max(2,(dist[sel]+650)/interval);
 for(int i=start;i<=start+1;i++){
   int s=i*interval+650,z=zz(s),side=(i&1)?1:-1;
   if(z<650||z>4100||s>finish_at-300||i>=32)continue;
   Pose p={px(s)+side*1230,py(s),z,0,256};
   if(course==HELL){
      devil_model(p);
      if(z>900){p.x=px(s)-side*1300;p.z+=120;devil_model(p);}
   }else marshal_model(p,0,(i&1)?RGB(94,219,197):RGB(192,121,240),1+(i&1));
 }
}
static u32 crew_color(int style){return style==1?RGB(94,219,197):style==2?RGB(192,121,240):RGB(255,111,135);}
static void finish_marshal(void){
 int s=finish_at-260,z=zz(s);
 if(z<570||z>3450)return;
 Pose p={px(s)-1110,py(s),z,0,256};
 marshal_model(p,0,crew_color(1),1);
 u32 skin=RGB(232,166,121);
 block(p,53,180,-5,13,12,69,11,11,0,skin);
 int top=350+sn(frame*8)/7;
 block(p,58,224,-11,5,5,top-201,4,4,0,RGB(211,219,230));
 for(int v=0;v<3;v++)for(int u=0;u<5;u++){
   int a=u*24,b=a+24,h=top-v*20;
   int dz1=sn(frame*8+u*21)/12,dz2=sn(frame*8+(u+1)*21)/12;
   quad(meshp(p,62+a,h,-10+dz1),meshp(p,62+b,h,-10+dz2),
        meshp(p,62+a,h-20,-10+dz1),meshp(p,62+b,h-20,-10+dz2),
        ((u+v)&1)?RGB(21,23,36):W);
 }
}
static void pickups(void){
 for(int i=8;i>=0;i--)if(!(marks&(1<<i))){
   capsule(pick_at[i],pick_lane[i],114+sn(frame*2+i*7)/18,letter[i],i&1?RGB(117,229,248):RGB(255,205,83));
 }
 static const char keys[]={'?','P','M','O','B','C'};
 for(int i=31;i>=0;i--)if(!crates[i]){int k=crate_kind(i);capsule(crate_at(i),crate_lane(i),88,keys[k],paints[(k-1)%3]);}
 if(trapkind) capsule(trapat,traplane,27,trapkind==OIL?'O':'M',RGB(229,102,126));
 if(shot) capsule(shotz,shotlane,65,'!',RGB(255,115,98));
 if(marshal&&zz(marshal)>=620&&zz(marshal)<3000){
   Pose p={px(marshal)+marshal_lane,py(marshal),zz(marshal),0,256};marshal_model(p,0,crew_color(0),0);
 }
}
static void scene_race(void){
 monoscene=moon_heaven();sky(course);
 camx=lane;camy=465;vanish=77;viewbend=roadx(dist[sel]+400)-roadx(dist[sel]-400);
 int unit=176,base=(dist[sel]/unit)*unit;
 for(int j=29;j>=-2;j--){
  int s=base+j*unit,n=s+unit;
  int i=s/unit;
  int zz0=zz(s);if(zz0<170)continue;
  u32 dirt=course?(i&1?RGB(36,40,75):RGB(40,44,82)):(i&1?RGB(103,59,86):RGB(112,66,91));
  u32 floor=course?(i&1?RGB(53,59,83):RGB(57,62,88)):(i&1?RGB(54,56,81):RGB(62,63,88));
  u32 curb=(i&1)?RGB(233,95,120):RGB(247,206,140);
  if(monoscene){
    // Continuous, low-contrast matte surfaces.  Thin alternating strips and
    // animated neon grid alias heavily when projected onto the LCD.
    dirt=RGB(42,42,42);floor=RGB(66,66,66);curb=RGB(101,101,101);
    roadstrip(s,n,4700,dirt,0);
  }else if(course==HELL&&s>=heaven_mark){
    dirt=(i&1)?RGB(60,40,104):RGB(67,44,114);
    floor=(i&1)?RGB(46,45,79):RGB(54,48,89);
    curb=heaven_accent((i&1)?1:3);
    roadstrip(s,n,4700,dirt,0);
    for(int k=-5;k<=5;k++)if(k)roadstrip(s,n,8,shade(heaven_accent(2),180),k*790);
    if((i&3)==0)roadstrip(s,min(n,s+17),4700,shade(heaven_accent(2),180),0);
  }else if(course==SNOW){
    dirt=(i&1)?RGB(205,228,238):RGB(216,236,245);
    floor=surface_slip_at(s,elapsed,0)?RGB(96,143,161):RGB(104,125,139);curb=RGB(230,244,249);
    roadstrip(s,n,4700,dirt,0);
    roadstrip(s,n,625,RGB(166,202,220),-1500);roadstrip(s,n,510,RGB(183,218,230),1340);
  }else if(course==COAST){
    dirt=(i&1)?RGB(54,130,78):RGB(62,141,81);floor=(i&1)?RGB(62,76,88):RGB(70,84,95);curb=(i&1)?RGB(242,232,193):RGB(210,133,81);
    roadstrip(s,n,4700,dirt,0);
    roadstrip(s,n,2000,RGB(236,213,147),2900);roadstrip(s,n,1400,(i&3)?RGB(35,158,198):RGB(51,178,211),4200);
  }else if(course==HELL){
    dirt=(i&1)?RGB(84,39,51):RGB(97,46,51);floor=(i&1)?RGB(48,40,52):RGB(54,45,56);curb=(i&1)?RGB(240,94,34):RGB(247,181,64);
    roadstrip(s,n,4700,dirt,0);roadstrip(s,n,600,(i&1)?RGB(226,60,23):RGB(247,97,32),-2200);roadstrip(s,n,650,RGB(203,48,29),2350);
  }else{
    if(surface_slip_at(s,elapsed,0)){
     if(course==MUD){floor=(i&1)?RGB(92,59,64):RGB(104,66,66);curb=RGB(170,117,97);}
     else if(course==CITY){floor=(i&1)?RGB(45,63,90):RGB(51,69,100);curb=RGB(125,100,170);}
    }
    roadstrip(s,n,4700,dirt,0);
  }
  roadstrip(s,n,879,curb,0);roadstrip(s,n,829,floor,0);
  if(course==MUD&&surface_slip_at(s,elapsed,0)){
   int p=sn(i*7)/3;roadstrip(s,n,208,RGB(104,72,76),-227+p);roadstrip(s,n,138,RGB(113,81,80),245+p);
  }
  if(course==COAST)coast_sand(s,n);
  if(monoscene){
    roadstrip(s,n,14,RGB(118,118,118),-795);
    roadstrip(s,n,14,RGB(118,118,118),795);
    // Continuous muted lane separators read cleanly without dash strobing.
    roadstrip(s,n,14,RGB(97,97,97),-274);
    roadstrip(s,n,14,RGB(97,97,97),274);
    if((i&7)==2){needle(s,-1,0);needle(s,1,0);}
  }else{
    roadstrip(s,n,9,course?RGB(122,225,239):RGB(247,195,132),-795);
    roadstrip(s,n,9,course?RGB(122,225,239):RGB(247,195,132),795);
    // WHITE LINE uses longer dashes/gaps so they move forward at LCD cadence.
    if(course==SNOW?(i%12)<5:(i&3)<2){roadstrip(s,n,12,W,-274);roadstrip(s,n,12,W,274);}
    if(course==SNOW){
      if(i>=0){
        int pos=i%14;
        unsigned l=snow_pine_seed((unsigned)i/14u,-1),r=snow_pine_seed((unsigned)i/14u,1);
        if(pos==2+(int)(l%3u))needle(s,-1,(int)((l>>8)&31u));
        if(pos==9+(int)(r%3u))needle(s,1,(int)((r>>8)&31u));
      }
    }else if((i&3)==2){needle(s,-1,(i>>2)&1);needle(s,1,(i>>3)&1);}
  }
  /* Draw checkerboard inside the normal depth-sorted pavement loop. */
  for(int row=0;course==HELL&&row<2;row++){
    int from=max(s,finish_at+row*36),to=min(n,finish_at+(row+1)*36);
    if(to>from)for(int tile=0;tile<12;tile++)
       roadstrip(from,to,68,((tile+row)&1)?RGB(21,23,36):W,-750+tile*136);
  }
 }
 // Rock gate at the Hell exit, geometric structure only; wide clearance.
 if(course==HELL){
   int gate=heaven_mark,z=zz(gate);
   if(z>650&&z<4800){
    Pose g={px(gate),py(gate),z,0,256};
    block(g,-1130,0,0,245,210,740,132,170,28,RGB(74,38,50));
    block(g,1130,0,0,245,210,740,132,170,-28,RGB(74,38,50));
    block(g,0,685,0,1230,190,115,1070,141,0,RGB(99,47,51));
   }
 }
 // Small road-level dust on shoulders only, never on the body or HUD.
 if(offroad&&speed>40){
   for(int i=0;i<4;i++){int z=600-i*70,x=lane+(lane<0?-1:1)*(130+i*19),h=10+i*8;
    Pose d={x,5,z,0,256};block(d,0,0,0,24+i*6,27,h,16,14,0,RGB(139,121,101));}
 }
 // Moon Heaven desaturates terrain only; racers, collectibles and moving props retain color.
 monoscene=0;
 pickups();
 roadside_spectators();
 // Draw all vehicles in depth order, without the oversized projected shadow quads.
 int o[GRID],detail=0;for(int i=0;i<GRID;i++)o[i]=i;
 for(int i=0;i<GRID;i++)for(int j=i+1;j<GRID;j++)if(dist[o[j]]>dist[o[i]]){int t=o[i];o[i]=o[j];o[j]=t;}
 for(int j=0;j<GRID;j++){
   int id=o[j],s=dist[id],z=id==sel?805:zz(s);
   if(state==DEPART||state==4){z+=depart_tick*45;if(z>4100)continue;}
   if(finish_rank[id]&&id!=sel&&state==3)continue;
   if(z<530||z>4100)continue;
   int x=id==sel?lane:px(s)+lanes[id],y=id==sel?0:py(s);
   Pose p={x,y,z,id==sel?clip(grip*3,-80,80):clip((roadx(s+160)-roadx(s))*3-viewbend/3,-64,64),248};
   Scr P=proj(v3(x,y,z));if(P.x<-67||P.x>387)continue;
   if(z<2300||id==sel){car(id,p,(speed>1)?(frame&2)*3:0,0);detail++;}
   else{
    u32 c=paints[id];int m=models[id];
    block(p,0,8,0,119,164,54,109,155,0,c);
    block(p,0,62,m==1?-8:19,m==1?109:76,m==1?138:72,m==1?108:m==3?97:45,64,58,8,shade(c,176));
   }
 }
 (void)detail;
 if(course==HELL)finish_marshal();
 for(int i=0;i<2;i++)if(!(pit_mask&(1<<i))){
   int ms=roadside_at(i),z=zz(ms);
   if(z>=610&&z<3100){
    int x=px(ms)+roadside_lane(i);
    Pose m={x,py(ms),z,0,256};if(hell_road())devil_model(m);else marshal_model(m,0,crew_color(i+1),i+1);
   }
 }
 if(hold&&state==3){
   Pose pm={lane+(hold_lane<0?-195:195),0,843,hold_lane<0?-70:70,238};
   if(hell_road())devil_model(pm);else marshal_model(pm,0,crew_color(hold_style),hold_style);
 }
 if(state==3&&race_weather(elapsed)){
  for(int q=0;q<32;q++){
   int x=wrap(q*83+frame*(course==SNOW?3+q%5:-2),328)-4;
   int y=24+wrap(q*67+frame*(course==SNOW?2+q%2:7+q%4),186);
   if(course==SNOW){rect(x,y,3+(q&3),1,(q&1)?RGB(198,223,236):RGB(233,244,249));}
   else{rect(x,y,1,7,RGB(92,134,173));rect(x-1,y+4,1,4,RGB(131,171,202));}
  }
 }
 monoscene=0;
}
static void wordmarks(void){
 int left=9;
 for(int i=0;i<9;i++){char b[2]={letter[i],0};int on=marks&(1<<i);
 rect(left+i*14,218,12,14,on?shade(TEAL,150):RGB(29,35,59));label(left+i*14+4,222,b,1,on?INK:W);}
}
static void hud(void){
 char d[10],n[5];
 panel(8,7,92,25,GOLD);
 label(15,12,"POSITION",1,GOLD);char rank[4]={48+place,47,57,0};label(15,22,rank,1,W);
 panel(110,7,102,25,TEAL);
 if(course==HELL){digits(d,max(0,finish_at-dist[sel])/1000,3);label(123,12,d,2,W);label(167,20,"LEFT",1,TEAL);}
 else{clockstr(d,dur-elapsed);label(123,12,d,2,W);}
 panel(222,7,90,25,RED);digits(n,speed*2,3);label(231,13,n,2,W);label(270,18,"KM/H",1,RED);
 /* One shared baseline, one pixel per car, player outlined without misrepresenting progress. */
 rect(9,34,302,11,INK);rect(12,36,296,7,RGB(50,58,79));
 for(int i=0;i<GRID;i++)if(i!=sel){
   int x=14+clip(dist[i]*286/max(1,finish_at),0,286);
   rect(x,37,1,5,paints[i]);
 }
 int x=14+clip(dist[sel]*286/max(1,finish_at),0,286);
 rect(x-1,35,3,1,W);rect(x-1,43,3,1,W);rect(x,37,1,5,paints[sel]);
 if(hold){
   u32 cc=crew_color(hold_style);panel(27,47,266,25,cc);
   center(50,"PIT CREW",1,cc);center(61,pitline[((prng>>8)+hold_style)%3],1,W);
 }else if(bubbles>0){
   const char *msg=bubtype==2?"TROPHY UNLOCKED!":bubtype==0?good[models[bubid]][talk]:bad[models[bubid]][talk];
   int wide=max(len(msg),len(names[bubid]))*6+18,x=(320-wide)/2;panel(x,47,wide,23,paints[bubid]);center(50,names[bubid],1,paints[bubid]);center(60,msg,1,W);rect(x+9,70,3,3,paints[bubid]);rect(x+8,73,2,1,paints[bubid]);
 }
 panel(6,215,151,20,TEAL);wordmarks();
 panel(164,215,150,20,boost?TEAL:GOLD);
 label(170,221,hold?"PIT CREW":boost?"BOOST":item?itemname[item]:offroad?"OFF ROAD":"PICK UP AN ITEM",1,W);
 if(boost)rect(263,220,clip(boost/4,1,46),7,TEAL);
 if(item&&!boost&&!hold)label(264,221,"CIRCLE",1,GOLD);


}
static void start_lights(void){
 if(state!=3||(!prestart&&!go_flash))return;
 int go=!prestart,n=go?0:(prestart+59)/60;
 u32 color=go?RGB(105,245,143):RGB(255,87,104);
 panel(104,51,112,57,color);
 for(int i=0;i<3;i++){
  int x=133+i*27,lit=go||i<4-n;
  disk(x,67,10,RGB(34,30,45));disk(x,67,8,lit?color:RGB(70,36,49));
  if(lit){rect(x-3,63,4,2,go?RGB(210,255,194):RGB(255,192,185));}
 }
 if(go)center(85,"GO!",2,color);
 else {char count[2]={48+n,0};center(85,count,2,W);}
}
#include "credits_qr.h"
static void menu_footer(int y){
 const u32 key=RGB(101,193,255);
 label(34,y,"CROSS:",1,key);label(76,y,"PICK",1,W);
 label(111,y,"CIRCLE:",1,key);label(159,y,"BACK",1,W);
 label(194,y,"SELECT:",1,key);label(242,y,"INFO",1,W);
}
static void credits_scene(void){
 panel(44,13,232,214,TEAL);
 center(25,"CREDITS",2,TEAL);
 center(49,"visit oscillune.github.io",1,W);
 const int n=sizeof(credits_qr)/sizeof(credits_qr[0]),scale=3,w=(n+8)*scale,x=(320-w)/2,y=63;
 rect(x,y,w,w,RGB(255,255,255));
 for(int i=0;i<n;i++)for(int j=0;j<n;){
  if(credits_qr[i][j]=='0'){j++;continue;}
  int k=j+1;while(k<n&&credits_qr[i][k]=='1')k++;
  rect(x+(4+j)*scale,y+(4+i)*scale,(k-j)*scale,scale,RGB(0,0,0));j=k;
 }
 center(178,"YouTube: @oscillune",1,W);
 center(189,"VERSION " GAME_VERSION,1,TEAL);
 center(201,"OSCILLUNE(c)2026",1,GOLD);
 center(214,"CIRCLE: BACK",1,TEAL);
}
static int showroom_backdrop;
static void menu_scene(int page){
 camx=0;camy=(state==1?280:340);vanish=(state==1?98:122);
 /* The driver showroom sky and tile floor are static. Keep their exact
    pixels in unused VRAM (x=352..671); both display pages use x=0..319. */
 if(state==1&&showroom_backdrop){
  gpu(0x80000000);GP0=xy(352,0);GP0=xy(0,page);GP0=xy(320,240);
 }else{
  sky(state==2?course:0);
  for(int j=11;j>=0;j--){int z=475+j*290;
   for(int i=-6;i<6;i++){int x=i*460;quad(v3(x,0,z),v3(x+460,0,z),v3(x,0,z+290),v3(x+460,0,z+290),((i+j)&1)?RGB(56,53,85):RGB(48,45,75));}
  }
  if(state==1){
   gpu(0x80000000);GP0=xy(0,page);GP0=xy(352,0);GP0=xy(320,240);showroom_backdrop=1;
  }
 }
 int a=frame/5;
 if(state==1){
   /* Background slot is drawn first and slightly higher in the showroom,
      so it stays recognizable behind the large foreground driver. */
   int rear=wrap(sel+2,DRIVER_COUNT),ra=a+rear*4;
   Pose distant={0,140,1860,sn(ra),sn(ra+16)};car(rear,distant,0,0);
   for(int i=0;i<DRIVER_COUNT;i++)if(i!=sel&&i!=rear){
     int x=wrap(i-sel,DRIVER_COUNT)==1?635:-635;
     Pose p={x,0,1335,sn(a+i*4),sn(a+i*4+16)};car(i,p,0,0);
   }
 }
 Pose p={0,0,state==1?844:1020,sn(a),sn(a+16)};
 if(state!=2){car(sel,p,0,0);}
 if(state==0){
   panel(19,15,282,75,TEAL);
   center(34,"HIT SPEED",4,shade(GOLD,127));center(31,"HIT SPEED",4,GOLD);
   center(76,"PSX ARCADE RACING",1,W);
   panel(38,201,244,28,RED);center(206,"PRESS START OR CROSS",1,W);center(217,"visit oscillune.github.io",1,TEAL);
 }else if(state==1){
   panel(20,12,280,42,TEAL);center(18,"SELECT DRIVER",2,TEAL);center(41,"LEFT / RIGHT TO SWITCH",1,W);if(cheat_mode)center(58,"ROOT BABY!",1,GOLD);
   panel(26,177,268,54,paints[sel]);center(181,names[sel],2,paints[sel]);center(198,rides[sel],1,W);center(209,traits[sel],1,GOLD);menu_footer(220);
 }else{
   panel(22,19,276,43,TEAL);center(25,"SELECT COURSE",2,TEAL);center(49,"UP / DOWN TO SWITCH",1,W);
   for(int j=0;j<COURSE_COUNT;j++){int y=65+j*25;
    int locked=j>course_limit();
    panel(25,y,270,23,locked?RGB(73,75,92):j==course?GOLD:shade(TEAL,103));
    label(32,y+4,course_names[j],1,locked?RGB(119,120,139):j==course?GOLD:W);
    if(locked)label(32,y+13,"LOCKED - WIN PREVIOUS COURSE",1,RGB(112,114,133));
    else if(j==HELL)label(32,y+13,"DISTANCE RACE",1,TEAL);
    else {char str[9];clockstr(str,course_ticks(j));label(32,y+13,"TIMED CHASE",1,TEAL);label(230,y+13,str,1,W);}
   }
   panel(25,193,270,37,RED);center(199,"CROSS: GAS   SQUARE: BRAKE",1,GOLD);center(210,"R1 OR CIRCLE: ITEM   9 LETTERS: TROPHY",1,TEAL);menu_footer(221);
 }
 if(state==1&&cheat_pending){panel(27,71,266,82,GOLD);center(81,"ROOT BABY!",2,GOLD);center(106,"IS THAT A SKILL ISSUE?",1,W);center(122,"UNLOCK ALL COURSES?",1,TEAL);center(137,"CROSS: YES   CIRCLE: NO",1,W);}
 if(!music_level)label(271,233,"MUTED",1,W);
}
static void results(void){
 scene_race();hud();
 panel(27,50,266,155,result_place==1?GOLD:RED);
 center(56,course==HELL?"FINAL STANDINGS":"CHASE COMPLETE",2,TEAL);
 for(int i=0;i<GRID;i++){
  int id=standings[i], y=78+i*10;char n[3]={48+i+1,'.',0};
  label(39,y,n,1,id==sel?GOLD:W);rect(61,y,5,6,paints[id]);label(72,y,names[id],1,id==sel?GOLD:W);
  if(id==sel)label(241,y,"YOU",1,GOLD);
 }
 center(173,marks==511?"OSCILLUNE CUP UNLOCKED!":result_place==1?"CROSS: CONTINUE":"CROSS: RETRY",1,W);
 center(188,"CIRCLE: DRIVER SELECT",1,W);
}
static void champion(void){
 sky(HELL);camx=0;camy=180;vanish=112;
 for(int j=9;j>=0;j--)for(int i=-4;i<4;i++){
  int z=475+j*290,x=i*460;
  quad(v3(x,0,z),v3(x+460,0,z),v3(x,0,z+290),v3(x+460,0,z+290),(i+j)&1?RGB(65,40,108):RGB(74,49,121));
  quad(v3(x,1,z),v3(x+8,1,z),v3(x,1,z+290),v3(x+8,1,z+290),RGB(126,94,189));
  quad(v3(x,1,z),v3(x+460,1,z),v3(x,1,z+8),v3(x+460,1,z+8),RGB(126,94,189));
 }
 Pose v={-142,0,580,0,256};empty_vehicle=1;car(winner,v,0,0);empty_vehicle=0;
 int t=min(celebrate_tick,60), hop=celebrate_tick>60?ab(sn(celebrate_tick*2))/8:0;
 Pose p={-142+t*5,hop,565,0,256};
 int type=models[winner];u32 c=paints[winner];
 block(p,-22,0,0,15,20,67,13,15,0,shade(c,130));block(p,22,0,0,15,20,67,13,15,0,shade(c,130));
 block(p,0,63,0,40,26,65,34,23,0,c);
 if(type==0){block(p,0,121,0,35,30,47,30,25,0,c);block(p,0,126,-31,30,33,23,26,30,0,shade(c,200));badge(p,-63,142,0,19,4,W);block(p,-21,161,-8,8,7,8,6,6,0,W);block(p,21,161,-8,8,7,8,6,6,0,W);}
 else if(type==1)root_crt(p,-32,145,1,0);
 else if(type==3){p.c=-256;c=paints[winner];cook_head(p,123,0);car_end(p,27,92,0,32,21,W);car_end(p,-27,92,0,32,12,W);}
 else{block(p,0,125,0,14,14,49,12,12,0,RGB(222,198,174));block(p,0,173,0,30,25,32,24,21,0,RGB(235,219,192));block(p,0,177,-29,20,20,14,17,18,0,GOLD);block(p,-31,170,0,7,18,20,6,15,0,RGB(114,105,245));block(p,31,170,0,7,18,20,6,15,0,RGB(114,105,245));}
 int lift=celebrate_tick>60?45+sn(celebrate_tick*3)/12:0;
 block(p,-49,88,0,12,12,40+(type==0?lift:0),11,11,0,c);
 block(p,49,88,0,12,12,40+(type!=0?lift:0),11,11,0,c);
 panel(22,16,276,51,GOLD);center(22,"VAPORWAVE HEAVEN",2,GOLD);center(44,names[winner],2,c);
 panel(30,203,260,25,TEAL);center(211,"CROSS: FINAL STANDINGS",1,W);
}
static void podium(void){
 sky(course);camx=0;camy=150;vanish=91;
 panel(26,151,268,75,GOLD);
 center(159,"OSCILLUNE CUP",2,GOLD);center(183,"9 / 9 LETTERS  -  NICE DRIVING!",1,W);
 center(210,"CROSS: CONTINUE",1,TEAL);
 Pose m={0,0,495,sn(frame/8)/4,248};marshal_model(m,10+sn(frame/3)/50,RGB(239,82,153),0);
 for(int i=0;i<14;i++){int x=18+(i*47+frame/2)%285,y=25+(frame*2+i*19)%120;rect(x,y,2,2,i&1?GOLD:TEAL);}
}
static void set_music_level(int level){
 music_level=level;if(level)last_music_level=level;music_set_level(level);
}
static void pause_scene(void){
 panel(60,21,200,198,TEAL);
 center(32,"RACE PAUSED",2,TEAL);
 rect(72,52,176,1,shade(TEAL,115));
 static const char *names[]={"RESUME","RESTART RACE","","","CREDITS","EXIT RACE"};
 static const char *music_names[]={"MUSIC: 0","MUSIC: 1","MUSIC: 2"};
 static const char *sfx_names[]={"SFX: 0","SFX: 1","SFX: 2"};
 for(int i=0;i<6;i++){
   int y=58+i*21,chosen=pause_item==i;
   rect(72,y,176,18,chosen?RGB(35,51,75):RGB(22,25,48));
   if(chosen)rect(72,y,3,18,GOLD);
   const char *text=i==2?music_names[music_level]:i==3?sfx_names[sfx_level]:names[i];
   center(y+6,text,1,chosen?GOLD:W);
 }
 center(188,"LEFT/RIGHT OR CROSS: LEVEL",1,TEAL);
 center(201,"CROSS: PICK   CIRCLE: BACK",1,TEAL);
}
static void render(int y){prep(y);if(credits){credits_scene();return;}if(state==3||state==DEPART){scene_race();hud();start_lights();if(paused)pause_scene();}else if(state==4)results();else if(state==5)podium();else if(state==CELEBRATE)champion();else menu_scene(y);}
static void update(u32 now,u32 edge){
 if(credits){if(edge&(SELECT|CIRC|CROSS|START))credits=0;return;}
 if((state==1||state==2)&&(edge&SELECT)&&!cheat_pending){credits=1;return;}
 if(state<3&&(edge&TRI))set_music_level(music_level?0:last_music_level);
 if(state==0){if(edge&(CROSS|START))state=1;return;}
 if(state==1){
  if(cheat_pending){if(edge&CROSS){cheat_mode=1;cheat_pending=0;}else if(edge&CIRC)cheat_pending=0;return;}
  if(!cheat_mode&&(edge&L1)){if(!cheat_taps||frame-cheat_start>120){cheat_start=frame;cheat_taps=0;}if(++cheat_taps>=5){cheat_pending=1;cheat_taps=0;return;}}
  if(edge&LEFT)sel=wrap(sel-1,DRIVER_COUNT);if(edge&RIGHT)sel=wrap(sel+1,DRIVER_COUNT);if(edge&(CROSS|START)){state=2;cheat_taps=0;}else if(edge&CIRC){state=0;cheat_taps=0;}return;}
 if(state==2){if(edge&UP)course=max(0,course-1);if(edge&DOWN)course=min(course_limit(),course+1);if(edge&(CROSS|START)){if(course<=course_limit())setup_race();}else if(edge&CIRC)state=1;return;}
 if(state==3){
  if(paused){
    if(edge&(SELECT|CIRC)){paused=0;music_pause(0);return;}
    if(edge&UP)pause_item=wrap(pause_item-1,6);
    if(edge&DOWN)pause_item=wrap(pause_item+1,6);
    if((pause_item==2||pause_item==3)&&(edge&(LEFT|RIGHT|CROSS))){
      int delta=(edge&LEFT)?-1:1;
      if(pause_item==2)set_music_level(wrap(music_level+delta,3));
      else{sfx_level=wrap(sfx_level+delta,3);sfx_set_level(sfx_level);}
      return;
    }
    if(edge&CROSS){
      if(pause_item==0){paused=0;music_pause(0);}
      else if(pause_item==1)setup_race();
      else if(pause_item==4)credits=1;
      else{paused=0;state=2;play(0);} /* Exit neither awards nor unlocks a course. */
    }
    return;
  }
  if(edge&SELECT){
    paused=1;pause_item=0;music_pause(1);vehicle_audio(0,0,0,0,0,0,0,0);return;
  }
  if(prestart){
   if(prestart==180||prestart==120||prestart==60)start_signal(0,1);
   vehicle_audio(1,sel,0,0,0,models[(sel+1)%GRID],0,1000);
   if(--prestart==0){go_flash=45;start_signal(1,1);}
   return;
  }
  if(go_flash)go_flash--;
  step_race(now,edge);
  int near=-1,gap=2000;
  for(int id=0;id<GRID;id++)if(id!=sel&&!finish_rank[id]&&ab(dist[id]-dist[sel])<gap){near=id;gap=ab(dist[id]-dist[sel]);}
  vehicle_audio(state==3,sel,speed,(now&(SQ|DOWN))!=0,offroad||ab(grip)>22,near<0?0:models[near],near<0?0:ai_pace[near],gap);
  return;
 }
 if(state==DEPART){
  ++depart_tick;
  /* The player's z exceeds the draw horizon at tick 74. */
  if(depart_tick==DEPART_SILENCE)music_stop();
  else if(depart_tick>17&&depart_tick<DEPART_SILENCE){
   unsigned span=DEPART_SILENCE-17,remain=DEPART_SILENCE-depart_tick;
   music_outro_gain(256*remain*remain/(span*span));
  }
  if(depart_tick>=88){state=course==HELL?CELEBRATE:marks==511?5:4;prize_seen=state==5;if(state==5)play(0);}
  return;
 }
 if(state==CELEBRATE){celebrate_tick++;if(edge&(CROSS|START)){state=marks==511?5:4;if(state==5)play(0);}return;}
 if(state==5){prize_seen=1;if(edge&(CROSS|START|CIRC)){music_stop();state=4;}return;}
 if(state==4&&marks==511&&!prize_seen){prize_seen=1;state=5;play(0);return;}
 if(edge&CIRC){state=1;play(0);}else if(edge&(CROSS|START)){if(result_place==1&&course<course_limit())course++;state=2;play(0);}
}
extern unsigned char __bss_start[],__bss_end[];
FN(".text.start") __attribute__((noreturn)) void start(void){
 for(unsigned char *p=__bss_start;p<__bss_end;p++)*p=0;
 prng=33;
 MM32(0x1f801074)=0; GP1=0;GP1=0x03000001;GP1=0x08000001;GP1=0x06c60260;GP1=0x07040010;GP1=0x05000000;gpu(0xe1000600);gpu(0xe6000000);
 MM16(0x1f80104a)=0x40;MM16(0x1f801048)=0x0d;MM16(0x1f80104e)=0x88;
 music_init();
 set_music_level(2);sfx_level=2;sfx_set_level(sfx_level);
 for(int i=0;i<30;i++)vblank();
 int page=256;u32 prev=0;
 splash_render();vblank();GP1=0x05000000;GP1=0x03000000;
 // Start the menu track on the splash and keep servicing CD requests until confirmation.
 play(0);splash_driveby_start();
 // Splash stays until a fresh confirmation press; ignore button held at boot.
 u32 splash_prev=pad();for(;;){vblank();music_tick();u32 p=pad();if((p&~splash_prev)&(START|CROSS))break;splash_prev=p;}
 splash_driveby_stop();
 render(0);vblank();music_tick();GP1=0x05000000;GP1=0x03000000;prev=pad();
 // Hardware root counter 1 counts HBlank lines even if a heavy draw skips VBlank.
 MM16(0x1f801114)=0x0100;MM16(0x1f801110)=0;
 unsigned hprev=MM16(0x1f801110),next_draw=1,draw_clock=0;int lines_acc=0;
 for(;;){
   vblank();unsigned hnow=MM16(0x1f801110);
   lines_acc+=(u16)(hnow-hprev);hprev=hnow;
   int ticks=lines_acc/263;lines_acc%=263;
   if(!ticks)continue;
   u32 now=pad(),edge=now&~prev;prev=now;
   for(int loop=0;loop<ticks;loop++){music_tick();draw_clock++;if(!paused)frame++;update(now,edge);edge=0;}
   QA[0]=0x52414345;QA[1]=state;QA[2]=sel;QA[3]=course;QA[4]=elapsed;QA[5]=dur;QA[6]=dist[sel];QA[7]=speed;
   QA[8]=marks;QA[9]=burst;QA[10]=place;QA[11]=frame;QA[12]=result_place;QA[13]=frame_count;QA[14]=lane;QA[15]=boost;QA[16]=bubid;QA[17]=bubtype;
   QA[18]=item;QA[19]=hold;QA[20]=shot;QA[21]=trapkind;QA[22]=marshal;QA[23]=prize_seen;
   QA[24]=dist[(sel+1)%3];QA[25]=dist[(sel+2)%3];QA[26]=grip;QA[27]=corner;
   for(int i=0;i<5;i++)QA[28+i]=uses[i+1];
   QA[33]=bendat(dist[sel]);QA[34]=marshal_lane;QA[35]=stun[(sel+1)%3]+stun[(sel+2)%3];
   QA[36]=hits[sel];QA[37]=0;for(int i=0;i<GRID;i++)if(i!=sel)QA[37]+=blocks[i];QA[38]=lanes[(sel+1)%3];QA[39]=lanes[(sel+2)%3];QA[40]=draft;
   QA[41]=pit_mask;QA[42]=ai_pace[(sel+1)%3];QA[43]=ai_pace[(sel+2)%3];
   for(int i=0;i<GRID;i++){QA[44+i]=dist[i]; QA[53+i]=lanes[i];} QA[62]=GRID; QA[63]=hits[sel]; QA[64]=winner;QA[65]=finish_count; QA[66]=depart_tick;QA[67]=finish_at;QA[87]=heaven_mark;QA[88]=heaven_opened;QA[89]=prestart;QA[90]=go_flash;QA[91]=moon_heaven(); QA[92]=unlocked_course; QA[93]=cheat_mode; QA[94]=cheat_pending; for(int i=0;i<GRID;i++){QA[68+i]=finish_rank[i];QA[77+i]=standings[i];}
   QA[95]=paused;QA[96]=pause_item;QA[97]=music_level;QA[98]=sfx_level;QA[99]=credits;QA[100]=now;QA[101]=pad_report_mode;QA[102]=(u32)drive_steer;QA[103]=wet_last;QA[104]=race_weather(elapsed);QA[105]=wet_speed_loss;QA[106]=course==COAST?coast_drift(dist[sel]):0;
   if(draw_clock>=next_draw){next_draw=draw_clock+2;render(page);GP1=0x05000000|((u32)page<<10);page^=256;frame_count++;}
 }
}
