/* Pocket Los Santos: standalone new city and articulated polygon renderer */
#include "plugin.h"
#define W LCD_WIDTH
#define H LCD_HEIGHT
#define N 48
#define FP 1024
#define RAYS ((W+1)/2)
static const char city[N][N+1]={
"################################################",
"#..............................................#",
"#..............................................#",
"#..##....##....##....##....##....##....##....###",
"#..##....##....##....##....##....##....##....###",
"#..............................................#",
"#..............................................#",
"#..............................................#",
"#..............................................#",
"#..##..........##....##....##....##....##....###",
"#..##..........##....##....##....##....##....###",
"#..............................................#",
"#..............................................#",
"#..............................................#",
"#..............................................#",
"#..##....##....##....##....##....##....##....###",
"#..##....##....##....##....##....##....##....###",
"#..............................................#",
"#..............................................#",
"#..............................................#",
"#..............................................#",
"#..##....##....##....##....##....##....##....###",
"#..##....##....##....##....##....##....##....###",
"#..............................................#",
"#..............................................#",
"#..............................................#",
"#..............................................#",
"#..##....##....##....##....##....##....##....###",
"#..##....##....##....##....##....##....##....###",
"#..............................................#",
"#..............................................#",
"#..............................................#",
"#..............................................#",
"#..##....##....##....##....##....##....##....###",
"#..##....##....##....##....##....##....##....###",
"#..............................................#",
"#..............................................#",
"#..............................................#",
"#..............................................#",
"#..##....##....##....##....##....##....##....###",
"#..##....##....##....##....##....##....##....###",
"#..............................................#",
"#..............................................#",
"#..............................................#",
"#..............................................#",
"#..##....##....##....##....##....##....##....###",
"#..##....##....##....##....##....##....##....###",
"################################################"};
static const int sint[32]={0,200,392,569,724,851,946,1004,1024,1004,946,851,724,569,392,200,0,-200,-392,-569,-724,-851,-946,-1004,-1024,-1004,-946,-851,-724,-569,-392,-200};
struct actor {int x,y,kind,dir;};
static struct actor a[]={{4500,1500,1,0},{7500,6500,1,8},{12500,7500,1,16},{18500,1500,1,0},{20500,12500,1,24},{6500,18500,1,8},{2500,4500,0,0},{5500,7500,0,8},{9500,10500,0,16},{13500,13500,0,24},{6500,1500,0,0},{8500,5500,0,8},{10500,8500,0,16},{5500,10500,0,24},{17500,6500,0,0},{20500,8500,0,8},{11500,4500,2,0},{3500,12500,2,0},{19500,19500,2,8},{6500,21500,2,16},{1500,6500,3,0},{6500,1500,3,8},{12500,6500,3,16},{18500,12500,3,24},{24500,18500,3,0},{30500,24500,3,8},{36500,30500,3,16},{42500,36500,3,24},{30500,1500,0,0},{36500,6500,0,8},{42500,12500,0,16},{18500,30500,0,24},{24500,36500,0,0},{30500,42500,0,8}};
#define ACOUNT (sizeof(a)/sizeof(a[0]))
static int px=2500,py=1500,ang=0,car=-1,vel=0,tick=0,wanted=0,ammo=30,flash=0,health=100,depth[RAYS];
static void col(int r,int g,int b){rb->lcd_set_foreground(LCD_RGBPACK(r,g,b));}
static int ab(int x){return x<0?-x:x;}
static int wall(int x,int y){return x<0||y<0||x>=N*FP||y>=N*FP||city[y/FP][x/FP]=='#';}
static int freepos(int x,int y){return !wall(x-130,y-130)&&!wall(x+130,y-130)&&!wall(x-130,y+130)&&!wall(x+130,y+130);}
static int nearcar(void){unsigned i;for(i=0;i<ACOUNT;i++)if(a[i].kind==1&&ab(a[i].x-px)+ab(a[i].y-py)<950)return i;return -1;}
static void move(int d){int dx=sint[(ang+8)&31]*d/FP,dy=sint[ang]*d/FP;if(freepos(px+dx,py))px+=dx;else vel=0;if(freepos(px,py+dy))py+=dy;else vel=0;}
static void rect(int x,int y,int w,int h){if(x<0){w+=x;x=0;}if(y<0){h+=y;y=0;}if(x+w>W)w=W-x;if(y+h>H)h=H-y;if(w>0&&h>0)rb->lcd_fillrect(x,y,w,h);}
/* Elevated polygonal world renderer. Painter sorted ground, buildings and actors. */
struct point {int x,y,z;};
static int cf,cs,cxw,cyw,camdir=-1,walkphase=0;
static int cash=100,mission=0,quiet=0,dead=0,hitcool=0,heat=0,searching=0;
static int fall[ACOUNT];
static void crime(int amount){heat+=amount;if(heat>100)heat=100;wanted=heat>=85?5:heat>=60?4:heat>=35?3:heat>=15?2:1;quiet=0;searching=0;}
static int project(int x,int y,int h,struct point *p){
int dx=x-cxw,dy=y-cyw,z=(dx*cf+dy*cs)/FP,side=(-dx*cs+dy*cf)/FP;
p->z=z;if(z<220)return 0;p->x=W/2+side*150/z;p->y=H/3+(1450-h)*150/z;return 1;
}
static void tri(struct point a,struct point b,struct point c){
struct point t;int y,l,r,m;
if(a.y>b.y){t=a;a=b;b=t;}if(b.y>c.y){t=b;b=c;c=t;}if(a.y>b.y){t=a;a=b;b=t;}
if(c.y==a.y)return;
for(y=a.y<0?0:a.y;y<=c.y&&y<H;y++){
l=a.x+(c.x-a.x)*(y-a.y)/(c.y-a.y);
if(y<b.y&&b.y!=a.y)r=a.x+(b.x-a.x)*(y-a.y)/(b.y-a.y);
else if(c.y!=b.y)r=b.x+(c.x-b.x)*(y-b.y)/(c.y-b.y);else r=b.x;
if(l>r){m=l;l=r;r=m;}rect(l,y,r-l+1,1);
}}
static void quad(int x,int y,int X,int Y,int h){
struct point a,b,c,d;if(!project(x,y,h,&a)||!project(X,y,h,&b)||!project(X,Y,h,&c)||!project(x,Y,h,&d))return;tri(a,b,c);tri(a,c,d);
}
static void face(int x,int y,int X,int Y,int lo,int hi){
struct point a,b,c,d;if(!project(x,y,lo,&a)||!project(X,Y,lo,&b)||!project(X,Y,hi,&c)||!project(x,y,hi,&d))return;tri(a,b,c);tri(a,c,d);
}
static void cube(int x,int y,int X,int Y,int lo,int hi,int r,int g,int b){
col(r*3/4,g*3/4,b*3/4);if(cyw<y)face(x,y,X,y,lo,hi);else face(x,Y,X,Y,lo,hi);
col(r*5/6,g*5/6,b*5/6);if(cxw<x)face(x,y,x,Y,lo,hi);else face(X,y,X,Y,lo,hi);
col(r,g,b);quad(x,y,X,Y,hi);
}
/* Oriented vehicle boxes: local forward and lateral axes rotate with heading. */
static void carbox(int x,int y,int dir,int l,int w,int offset,int side,int lo,int hi,int r,int g,int b){
struct point p[8];int X[4],Y[4],i,j,f=sint[(dir+8)&31],s=sint[dir],u,v;
for(i=0;i<4;i++){u=offset+((i==0||i==3)?-l:l);v=side+(i<2?-w:w);X[i]=x+(u*f-v*s)/FP;Y[i]=y+(u*s+v*f)/FP;if(!project(X[i],Y[i],lo,&p[i])||!project(X[i],Y[i],hi,&p[i+4]))return;}
for(i=0;i<4;i++){j=(i+1)&3;if((X[j]-X[i])*(cyw-Y[i])-(Y[j]-Y[i])*(cxw-X[i])<=0)continue;col(r*(i%2?75:85)/100,g*(i%2?75:85)/100,b*(i%2?75:85)/100);tri(p[i],p[j],p[j+4]);tri(p[i],p[j+4],p[i+4]);}
col(r,g,b);tri(p[4],p[5],p[6]);tri(p[4],p[6],p[7]);
}
static void vehicle(int x,int y,int dir,int moving,int police){
int i,j;
for(i=-1;i<=1;i+=2)for(j=-1;j<=1;j+=2)carbox(x,y,dir,75,35,i*190,j*175,0,115,32,33,36);
for(i=-1;i<=1;i+=2)for(j=-1;j<=1;j+=2)carbox(x,y,dir,35,8,i*190+(moving?sint[(tick*5)&31]*20/FP:0),j*208,35,80,125,130,135);
carbox(x,y,dir,310,170,0,0,45,205,police?225:175,police?225:48,police?230:39);
carbox(x,y,dir,145,145,-15,0,205,340,65,98,115);
carbox(x,y,dir,125,140,-15,0,340,365,police?35:185,police?45:52,police?65:42);
for(i=-1;i<=1;i+=2){carbox(x,y,dir,12,45,-307,i*105,115,155,235,35,30);carbox(x,y,dir,12,45,307,i*105,115,155,240,235,190);}
carbox(x,y,dir,8,55,-319,0,85,115,210,210,195);if(police){carbox(x,y,dir,28,65,0,-65,365,405,tick%8<4?255:80,30,35);carbox(x,y,dir,28,65,0,65,365,405,35,75,tick%8>=4?255:100);}
}
static void person(int x,int y,int dir,int phase,int r,int g,int b,int skin,int cop,int armed){
int swing=sint[phase&31]*85/FP;int lift=ab(swing)/3;
carbox(x,y,dir,55,95,0,0,235,435,r,g,b);
carbox(x,y,dir,55,85,0,0,205,250,45,48,55);
carbox(x,y,dir,36,33,swing/2,-48,95,230,48,57,72);
carbox(x,y,dir,36,33,-swing/2,48,95,230,48,57,72);
carbox(x,y,dir,35,31,swing,-48,15+(swing>0?lift:0),120+(swing>0?lift:0),55,63,78);
carbox(x,y,dir,35,31,-swing,48,15+(swing<0?lift:0),120+(swing<0?lift:0),55,63,78);
carbox(x,y,dir,60,34,swing+15,-48,0,35,25,27,30);
carbox(x,y,dir,60,34,-swing+15,48,0,35,25,27,30);
carbox(x,y,dir,33,29,-swing/2,-120,310,420,r,g,b);
carbox(x,y,dir,33,29,swing/2,120,310,420,r,g,b);
carbox(x,y,dir,29,25,-swing,-120,230,320,skin,skin*3/4,skin*3/5);
carbox(x,y,dir,29,25,swing,120,230,320,skin,skin*3/4,skin*3/5);
carbox(x,y,dir,30,30,0,0,430,475,skin,skin*3/4,skin*3/5);
carbox(x,y,dir,53,51,0,0,470,570,skin,skin*3/4,skin*3/5);
carbox(x,y,dir,55,53,-5,0,550,590,cop?30:45,cop?45:32,cop?75:25);
if(armed)carbox(x,y,dir,60,20,65,120,280,310,45,48,52);
}
static int sight(int x,int y,int X,int Y){int i;for(i=1;i<16;i++)if(wall(x+(X-x)*i/16,y+(Y-y)*i/16))return 0;return 1;}
struct item {int x,y,z,k;};
static struct item items[2400];
static void render(void){
int x,y,i,j,n=0,k,h,r,g,b,z;struct item t;struct point p;
if(camdir<0)camdir=ang;else if(camdir!=ang){int delta=(ang-camdir+32)&31;camdir=(camdir+(delta<16?1:31))&31;}cf=sint[(camdir+8)&31];cs=sint[camdir];cxw=px-cf*2400/FP;cyw=py-cs*2400/FP;
for(y=0;y<H/3;y+=4){col(90+y/2,145+y/3,205+y/5);rect(0,y,W,4);}
col(86,91,93);rect(0,H/3,W,H-H/3);
for(y=0;y<N;y++)for(x=0;x<N;x++){
int xx=x*FP,yy=y*FP;
if(city[y][x]=='#')continue;
if(!project(xx+512,yy+512,0,&p)||p.z>15000)continue;
if(x>=9&&x<=14&&y>=9&&y<=14){col(72,115,55);quad(xx,yy,xx+FP,yy+FP,0);}
else {col(112,111,105);quad(xx,yy,xx+FP,yy+FP,0);col(69,73,77);quad(xx+100,yy+100,xx+924,yy+924,2);col(181,170,116);quad(xx+490,yy+240,xx+530,yy+650,4);}
}
for(y=0;y<N;y++)for(x=0;x<N;x++)if(city[y][x]=='#'){
int xx=x*FP+512,yy=y*FP+512;
z=((xx-cxw)*cf+(yy-cyw)*cs)/FP;if(z>600&&z<15000){items[n++]=(struct item){xx,yy,z,0};}}
for(i=0;i<(int)ACOUNT;i++)if((a[i].kind>=0||fall[i]>0)&&i!=car){z=((a[i].x-cxw)*cf+(a[i].y-cyw)*cs)/FP;if(z>400)items[n++]=(struct item){a[i].x,a[i].y,z,i+1};}
for(y=10;y<=14;y+=2)for(x=10;x<=14;x+=2){int xx=x*FP+512,yy=y*FP+512;z=((xx-cxw)*cf+(yy-cyw)*cs)/FP;if(z>500&&z<11000)items[n++]=(struct item){xx,yy,z,200};}
items[n++]=(struct item){px,py,2400,100};
for(i=1;i<n;i++){t=items[i];j=i;while(j>0&&items[j-1].z<t.z){items[j]=items[j-1];j--;}items[j]=t;}
for(i=0;i<n;i++){
x=items[i].x;y=items[i].y;k=items[i].k;
if(k==200){cube(x-45,y-45,x+45,y+45,0,580,110,78,48);cube(x-240,y-240,x+240,y+240,400,790,62,117,47);cube(x-160,y-160,x+160,y+160,790,990,83,142,62);}
else if(k==0){h=850+((x/FP*13+y/FP*7)&7)*260;r=135+(x/FP%3)*20;g=125+(y/FP%3)*15;b=115;cube(x-510,y-510,x+510,y+510,0,h,r,g,b);
col(190,185,170);quad(x-400,y-400,x+400,y+400,h+8);cube(x-120,y-140,x+120,y+140,h,h+120,125,132,135);for(j=240;j<h-150;j+=340){col(48,70,83);if(cyw<y)face(x-320,y-512,x+320,y-512,j,j+130);else face(x-320,y+512,x+320,y+512,j,j+130);if(cxw<x)face(x-512,y-320,x-512,y+320,j,j+130);else face(x+512,y-320,x+512,y+320,j,j+130);}
}else if((k==100&&car>=0)||(k!=100&&(a[k-1].kind==1||a[k-1].kind==3))){
vehicle(x,y,k==100?ang:a[k-1].dir,k==100?vel>0:a[k-1].kind==3&&wanted,k!=100&&a[k-1].kind==3);
}else if(k!=100&&fall[k-1]>0){int f=fall[k-1]>12?fall[k-1]-12:0;carbox(x,y,a[k-1].dir,260-f*12,85,0,0,0,65+f*35,70,90,115);carbox(x,y,a[k-1].dir,55,50,260-f*12,0,10,100+f*35,175,130,95);
}else{
r=k==100?65:85+(k*37)%110;g=k==100?95:65+(k*23)%100;b=k==100?130:90+(k*17)%90;if(k!=100&&a[k-1].kind==2){r=35;g=55;b=95;}
person(x,y,k==100?ang:a[k-1].dir,k==100?walkphase:(tick*2+k*5)&31,r,g,b,135+(k*19)%80,k!=100&&a[k-1].kind==2,k==100);
if(k==100&&flash)carbox(x,y,ang,55,35,150,120,280,350,255,215,60);
}}
for(i=0;i<RAYS;i++)depth[i]=12000;
col(20,25,29);rect(4,H-78,68,68);
for(y=0;y<N;y++)for(x=0;x<N;x++){if(city[y][x]=='#')col(110,110,110);else col(55,60,65);rect(6+x*64/N,H-76+y*64/N,2,2);}
for(i=0;i<(int)ACOUNT;i++)if(a[i].kind==2||a[i].kind==3){col(60,130,250);rect(6+a[i].x*64/(N*FP),H-76+a[i].y*64/(N*FP),2,2);}
col(255,255,255);rect(5+px*64/(N*FP),H-77+py*64/(N*FP),3,3);col(45,180,75);rect(4,H-9,68*health/100,5);
{char hud[32];rb->snprintf(hud,sizeof(hud),"AMMO %d",ammo);col(245,245,245);rb->lcd_putsxy(W-80,5,hud);}
for(x=0;x<5;x++){if(x<wanted&&(!searching||tick%12<6))col(245,245,245);else col(80,85,90);rb->lcd_putsxy(W-80+x*12,18,"*");}
if(searching)rb->lcd_putsxy(W-110,32,"EVADING POLICE");
if(car<0&&nearcar()>=0){col(245,245,245);rb->lcd_putsxy(W/2-55,H-12,"SELECT: enter car");}
col(235,235,235);rb->lcd_putsxy(4,4,"POCKET LOS SANTOS");
{char msg[48];rb->snprintf(msg,sizeof(msg),"$%d",cash);rb->lcd_putsxy(4,18,msg);}
rb->lcd_putsxy(4,32,mission==0?"JOB 1: Steal a car":mission==1?"JOB 2: Drive to park":mission==2?"JOB 3: Lose the cops":"FREE ROAM");
if(dead){col(25,25,25);rect(0,H/2-20,W,40);col(230,55,55);rb->lcd_putsxy(W/2-25,H/2-5,"WASTED");}rb->lcd_update();
}
/* Original procedural audio, stereo 44.1 kHz PCM, double buffered. */
#define AUDIO_FRAMES 1024
static int16_t audio_buf[2][AUDIO_FRAMES*2] __attribute__((aligned(32)));
static volatile int audio_engine=0,audio_siren=0,audio_intro=1,audio_event=0;
static unsigned audio_phase=0,audio_low=0,audio_time=0,audio_rng=1234567;
static int audio_index=0,audio_left=0,audio_kind=0;
static void audio_more(const void **start,size_t *size){
int i,v,noise,f,env;int16_t *out=audio_buf[audio_index];
static const int notes[]={110,110,131,98,110,165,131,98};
if(audio_event){audio_kind=audio_event;audio_event=0;audio_left=audio_kind==1?6500:audio_kind==4?18000:3500;}
for(i=0;i<AUDIO_FRAMES;i++){
audio_rng=audio_rng*1664525u+1013904223u;noise=(int)((audio_rng>>20)&4095)-2048;v=0;
if(audio_intro){f=notes[(audio_time/11025)%8];audio_low+=f*97;v+=sint[(audio_low>>12)&31]*2;v+=sint[(audio_low>>11)&31]/2;if(audio_time%11025<1800)v+=noise/2;}
else {if(audio_engine){audio_low+=(55+audio_engine)*97;v+=sint[(audio_low>>12)&31]*2+noise/5;}
if(audio_siren){f=650+ab((int)((audio_time/32)%800)-400);audio_phase+=f*97;v+=sint[(audio_phase>>12)&31]*2;}}
if(audio_left>0){env=audio_left;audio_left--;if(audio_kind==1)v+=noise*env/1500;else if(audio_kind==4)v+=sint[(audio_time/45)&31]*env/9000;else v+=noise*env/3500;}
if(v>12000)v=12000;if(v< -12000)v=-12000;out[i*2]=out[i*2+1]=v;audio_time++;
}
*start=out;*size=sizeof(audio_buf[0]);audio_index^=1;
}
static void audio_start(void){rb->audio_stop();rb->pcm_set_frequency(44100);rb->pcm_play_data(audio_more,NULL,NULL,0);}
static void game_audio_stop(void){rb->pcm_play_stop();}
/* Original animated opening, rendered at native LCD resolution. */
static void cinematic(void){
int f,x,y,j,xx,hh,b,fade;
for(f=0;f<100;f++){
b=rb->button_get_w_tmo(0);if(b==BUTTON_SELECT||b==BUTTON_MENU)break;
for(y=0;y<H;y+=3){col(22+y/2,34+y/3,65+y/5);rect(0,y,W,3);}
for(j=0;j<18;j++){xx=((j*43-f*2+800)%800)-120;hh=45+(j*73%110);col(42,49,65);rect(xx,H-65-hh,39,hh+65);for(y=H-60-hh;y<H-65;y+=12)for(x=xx+5;x<xx+35;x+=10){col(115+(j%3)*25,105,76);rect(x,y,4,5);}}
col(22,24,30);rect(0,H-53,W,53);col(190,177,110);for(x=-40;x<W;x+=65)rect(x+(f*5)%65,H-23,30,3);
xx=W-f*5;col(30,35,45);rect(xx,H-53,88,24);col(175,185,195);rect(xx+8,H-49,70,15);col(30,42,58);rect(xx+25,H-64,38,16);col(12,14,18);rect(xx+12,H-35,14,14);rect(xx+65,H-35,14,14);
if(f%8<4){col(255,35,35);rect(xx+28,H-69,14,5);col(85,30,35);rect(0,0,W,5);}else{col(35,105,255);rect(xx+43,H-69,14,5);col(30,50,100);rect(0,0,W,5);}
if(f>35){fade=(f-35)*12;if(fade>255)fade=255;col(12,17,24);rect(0,H/2-32,W,64);col(fade,fade,fade);rb->lcd_putsxy(W/2-65,H/2-15,"POCKET LOS SANTOS");col(fade/2,fade,fade/2);rb->lcd_putsxy(W/2-40,H/2+6,"A CITY OF CRIME");}
col(0,0,0);rect(0,0,W,12);rect(0,H-12,W,12);col(190,190,190);rb->lcd_putsxy(W-100,H-11,"SELECT: SKIP");
rb->lcd_update();rb->sleep(HZ/20);
}}
enum plugin_status plugin_start(const void *parameter){
int b,n,xx,yy;unsigned i;(void)parameter;audio_start();cinematic();
while(1){int y;for(y=0;y<H;y+=4){col(30+y/3,55+y/4,85+y/5);rect(0,y,W,4);}col(28,38,49);for(y=0;y<12;y++)rect(y*29,H/2-(y*37%95),24,H/2+95);col(12,17,22);rect(0,H-62,W,62);col(245,245,245);rb->lcd_putsxy(W/2-65,35,"POCKET LOS SANTOS");col(105,195,120);rb->lcd_putsxy(W/2-32,55,"V4.1  STORY");col(255,255,255);rb->lcd_putsxy(15,H-48,"SELECT  -  STORY MODE");rb->lcd_putsxy(15,H-28,"MENU    -  EXIT");rb->lcd_update();b=rb->button_get(true);if(b==BUTTON_MENU){game_audio_stop();return PLUGIN_OK;}if(b==BUTTON_SELECT){audio_intro=0;audio_event=2;break;}}
while(1){
render();b=rb->button_get_w_tmo(HZ/20);if(b==BUTTON_MENU){game_audio_stop();return PLUGIN_OK;}
b &= ~BUTTON_REPEAT;
if(b==BUTTON_SCROLL_FWD)ang=(ang+1)&31;
if(b==BUTTON_SCROLL_BACK)ang=(ang+31)&31;
if(b==BUTTON_RIGHT){if(car>=0){vel+=24;if(vel>150)vel=150;}else {move(140);audio_event=2;walkphase=(walkphase+4)&31;}}
if(b==BUTTON_LEFT){if(car>=0){vel-=45;if(vel<0)vel=0;}else {move(-100);audio_event=2;walkphase=(walkphase+28)&31;}}
if(b==BUTTON_PLAY){if(car>=0)vel=0;else if(ammo>0){int best=-1,bd=8192,fx=sint[(ang+8)&31],fy=sint[ang],dx,dy,z,lat;ammo--;audio_event=1;flash=2;crime(2);for(i=0;i<ACOUNT;i++){if(a[i].kind<0||a[i].kind==1||a[i].kind==3)continue;dx=a[i].x-px;dy=a[i].y-py;z=(dx*fx+dy*fy)/FP;lat=(-dx*fy+dy*fx)/FP;if(z>0&&z<bd&&ab(lat)<220&&sight(px,py,a[i].x,a[i].y)){best=i;bd=z;}}if(best>=0){crime(a[best].kind==2?22:12);a[best].kind=-1;fall[best]=24;cash+=25;}}}
if(flash>0&&b!=BUTTON_PLAY)flash--;
if(b==BUTTON_SELECT){if(car>=0){xx=px-sint[ang]*700/FP;yy=py+sint[(ang+8)&31]*700/FP;if(freepos(xx,yy)){a[car].x=px;a[car].y=py;a[car].dir=ang;px=xx;py=yy;car=-1;vel=0;}}else{n=nearcar();if(n>=0){car=n;px=a[n].x;py=a[n].y;ang=a[n].dir;crime(5);if(mission==0){mission=1;cash+=100;}}}}
if(hitcool>0)hitcool--;if(car>=0){move(vel);if(vel>55){for(i=0;i<ACOUNT;i++)if((a[i].kind==0||a[i].kind==2)&&ab(a[i].x-px)+ab(a[i].y-py)<330){crime(a[i].kind==2?22:12);a[i].kind=-1;fall[i]=24;audio_event=3;vel=vel*3/4;cash+=20;}}a[car].x=px;a[car].y=py;a[car].dir=ang;if(vel>0&&tick%5==0)vel--;}
for(i=0;i<ACOUNT;i++)if(a[i].kind==0||a[i].kind==2){if(a[i].kind==2&&wanted){int best=0,score=-2147483647,k,s;for(k=0;k<32;k+=4){s=(px-a[i].x)*sint[(k+8)&31]+(py-a[i].y)*sint[k];if(s>score){score=s;best=k;}}a[i].dir=best;if(ab(px-a[i].x)+ab(py-a[i].y)<600&&tick%10==0){health-=5+wanted*2;if(health<=0){health=0;dead=1;}}}xx=a[i].x+sint[(a[i].dir+8)&31]*(a[i].kind==2&&wanted?40+wanted*9:18)/FP;yy=a[i].y+sint[a[i].dir]*(a[i].kind==2&&wanted?45:18)/FP;if(freepos(xx,yy)){a[i].x=xx;a[i].y=yy;}else a[i].dir=(a[i].dir+8)&31;}
if(mission==1&&car>=0&&px>9*FP&&px<15*FP&&py>9*FP&&py<15*FP){mission=2;cash+=250;}for(i=0;i<ACOUNT;i++){if(fall[i]>0)fall[i]--;if(a[i].kind==3&&wanted){int k,best=-1,score=-2147483647,s,dx,dy;for(k=0;k<32;k+=4){dx=sint[(k+8)&31]*(65+wanted*12)/FP;dy=sint[k]*(65+wanted*12)/FP;if(!freepos(a[i].x+dx,a[i].y+dy))continue;s=(px-a[i].x)*sint[(k+8)&31]+(py-a[i].y)*sint[k];if(s>score){score=s;best=k;}}if(best>=0){a[i].dir=best;a[i].x+=sint[(best+8)&31]*(65+wanted*12)/FP;a[i].y+=sint[best]*(65+wanted*12)/FP;}if(ab(a[i].x-px)+ab(a[i].y-py)<700&&tick%12==0){health-=wanted*3;if(health<=0){health=0;dead=1;}}}}
if(wanted){int seen=0;for(i=0;i<ACOUNT;i++)if((a[i].kind==2||a[i].kind==3)&&ab(a[i].x-px)+ab(a[i].y-py)<4200&&sight(a[i].x,a[i].y,px,py))seen=1;if(seen){quiet=0;searching=0;}else{searching=1;if(++quiet>100+wanted*35){wanted=0;heat=0;quiet=0;searching=0;}}}if(mission==2&&!wanted){mission=3;cash+=500;}if(dead){audio_event=4;render();rb->sleep(HZ*2);dead=0;health=100;wanted=0;heat=0;searching=0;quiet=0;ammo=30;cash=cash>100?cash-100:0;px=2500;py=1500;car=-1;vel=0;for(i=16;i<20;i++){a[i].kind=2;fall[i]=0;}}audio_engine=car>=0?25+vel:0;audio_siren=wanted&&!searching;tick++;
}
}
