/* Pocket City V3: fixed-point raycast city, Rockbox 4.0 */
#include "plugin.h"
#define W LCD_WIDTH
#define H LCD_HEIGHT
#define N 16
#define FP 1024
#define RAYS ((W+1)/2)
static const char city[N][N+1]={
"################","#..............#","#.##........##.#","#.##........##.#","#..............#","#..............#","#..##......##..#","#..##......##..#","#..............#","#..............#","#.##........##.#","#.##........##.#","#..............#","#......##......#","#..............#","################"};
static const int sint[32]={0,200,392,569,724,851,946,1004,1024,1004,946,851,724,569,392,200,0,-200,-392,-569,-724,-851,-946,-1004,-1024,-1004,-946,-851,-724,-569,-392,-200};
struct actor {int x,y,kind,dir;};
static struct actor a[]={{4500,1500,1,0},{7500,4500,1,0},{12500,7500,1,0},{2500,4500,0,0},{5500,7500,0,8},{9500,10500,0,16},{13500,13500,0,24},{6500,1500,0,0},{8500,5500,0,8},{10500,8500,0,16},{5500,10500,0,24},{11500,4500,2,0},{3500,12500,2,0}};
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
static int cf,cs,cxw,cyw,camdir=-1;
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
for(i=0;i<4;i++){j=(i+1)&3;if((X[j]-X[i])*(cyw-Y[i])-(Y[j]-Y[i])*(cxw-X[i])>=0)continue;col(r*(i%2?75:85)/100,g*(i%2?75:85)/100,b*(i%2?75:85)/100);tri(p[i],p[j],p[j+4]);tri(p[i],p[j+4],p[i+4]);}
col(r,g,b);tri(p[4],p[5],p[6]);tri(p[4],p[6],p[7]);
}
static void vehicle(int x,int y,int dir){
int i,j;
for(i=-1;i<=1;i+=2)for(j=-1;j<=1;j+=2)carbox(x,y,dir,75,35,i*190,j*175,0,115,32,33,36);
carbox(x,y,dir,310,170,0,0,45,205,175,48,39);
carbox(x,y,dir,145,145,-15,0,205,340,65,98,115);
carbox(x,y,dir,125,140,-15,0,340,365,185,52,42);
for(i=-1;i<=1;i+=2){carbox(x,y,dir,12,45,-307,i*105,115,155,235,35,30);carbox(x,y,dir,12,45,307,i*105,115,155,240,235,190);}
carbox(x,y,dir,8,55,-319,0,85,115,210,210,195);
}
struct item {int x,y,z,k;};
static struct item items[300];
static void render(void){
int x,y,i,j,n=0,k,h,r,g,b,z,step;struct item t;struct point p;
if(camdir<0)camdir=ang;else if(camdir!=ang){int delta=(ang-camdir+32)&31;camdir=(camdir+(delta<16?1:31))&31;}cf=sint[(camdir+8)&31];cs=sint[camdir];cxw=px-cf*2400/FP;cyw=py-cs*2400/FP;
for(y=0;y<H/3;y+=4){col(90+y/2,145+y/3,205+y/5);rect(0,y,W,4);}
col(86,91,93);rect(0,H/3,W,H-H/3);
for(y=0;y<N;y++)for(x=0;x<N;x++){
int xx=x*FP,yy=y*FP;
if(city[y][x]=='#')continue;
if(!project(xx+512,yy+512,0,&p)||p.z>15000)continue;
if((x==7||x==8)&&(y==7||y==8)){col(72,115,55);quad(xx,yy,xx+FP,yy+FP,0);}
else {col(112,111,105);quad(xx,yy,xx+FP,yy+FP,0);col(69,73,77);quad(xx+100,yy+100,xx+924,yy+924,2);col(181,170,116);quad(xx+490,yy+240,xx+530,yy+650,4);}
}
for(y=0;y<N;y++)for(x=0;x<N;x++)if(city[y][x]=='#'){
int xx=x*FP+512,yy=y*FP+512;
z=((xx-cxw)*cf+(yy-cyw)*cs)/FP;if(z>600&&z<15000){items[n++]=(struct item){xx,yy,z,0};}}
for(i=0;i<(int)ACOUNT;i++)if(a[i].kind>=0&&i!=car){z=((a[i].x-cxw)*cf+(a[i].y-cyw)*cs)/FP;if(z>400)items[n++]=(struct item){a[i].x,a[i].y,z,i+1};}
items[n++]=(struct item){px,py,2400,100};
for(i=1;i<n;i++){t=items[i];j=i;while(j>0&&items[j-1].z<t.z){items[j]=items[j-1];j--;}items[j]=t;}
for(i=0;i<n;i++){
x=items[i].x;y=items[i].y;k=items[i].k;
if(k==0){h=950+((x/FP*13+y/FP*7)&3)*350;r=135+(x/FP%3)*20;g=125+(y/FP%3)*15;b=115;cube(x-510,y-510,x+510,y+510,0,h,r,g,b);
for(j=240;j<h-150;j+=340){col(48,70,83);if(cyw<y)face(x-320,y-512,x+320,y-512,j,j+130);else face(x-320,y+512,x+320,y+512,j,j+130);if(cxw<x)face(x-512,y-320,x-512,y+320,j,j+130);else face(x+512,y-320,x+512,y+320,j,j+130);}
}else if((k==100&&car>=0)||(k!=100&&a[k-1].kind==1)){
vehicle(x,y,k==100?ang:a[k-1].dir);
}else{
step=(tick/3+k)%4*15;r=k==100?65:85+(k*37)%110;g=k==100?95:65+(k*23)%100;b=k==100?130:90+(k*17)%90;if(k!=100&&a[k-1].kind==2){r=35;g=55;b=95;}
cube(x-65,y-55,x-5,y+55,0,230+step,45,51,63);cube(x+5,y-55,x+65,y+55,0,275-step,45,51,63);
cube(x-85,y-65,x+85,y+65,240,470,r,g,b);cube(x-125,y-45,x-85,y+45,230+step,440,r,g,b);cube(x+85,y-45,x+125,y+45,275-step,440,r,g,b);
cube(x-53,y-53,x+53,y+53,470,590,181,135,100);cube(x-55,y-55,x+55,y+55,565,610,45,34,27);
if(k==100&&flash){cube(x+100,y-45,x+180,y+45,350,430,255,215,60);}
}}
for(i=0;i<RAYS;i++)depth[i]=12000;
col(20,25,29);rect(4,H-78,68,68);
for(y=0;y<N;y++)for(x=0;x<N;x++){if(city[y][x]=='#')col(110,110,110);else col(55,60,65);rect(6+x*4,H-76+y*4,4,4);}
for(i=0;i<(int)ACOUNT;i++)if(a[i].kind==2){col(60,130,250);rect(6+a[i].x/256,H-76+a[i].y/256,2,2);}
col(255,255,255);rect(5+px/256,H-77+py/256,3,3);col(45,180,75);rect(4,H-9,68*health/100,5);
{char hud[32];rb->snprintf(hud,sizeof(hud),"AMMO %d",ammo);col(245,245,245);rb->lcd_putsxy(W-80,5,hud);}
for(x=0;x<5;x++){if(x<wanted)col(245,220,100);else col(80,85,90);rb->lcd_putsxy(W-80+x*12,18,"*");}
if(car<0&&nearcar()>=0){col(245,245,245);rb->lcd_putsxy(W/2-55,H-12,"SELECT: enter car");}
rb->lcd_update();
}
enum plugin_status plugin_start(const void *parameter){
int b,n,xx,yy;unsigned i;(void)parameter;
while(1){
render();b=rb->button_get_w_tmo(HZ/25);if(b==BUTTON_MENU)return PLUGIN_OK;
b &= ~BUTTON_REPEAT;
if(b==BUTTON_SCROLL_FWD)ang=(ang+1)&31;
if(b==BUTTON_SCROLL_BACK)ang=(ang+31)&31;
if(b==BUTTON_RIGHT){if(car>=0){vel+=24;if(vel>150)vel=150;}else move(140);}
if(b==BUTTON_LEFT){if(car>=0){vel-=45;if(vel<0)vel=0;}else move(-100);}
if(b==BUTTON_PLAY){if(car>=0)vel=0;else if(ammo>0){int best=-1,bd=8192,fx=sint[(ang+8)&31],fy=sint[ang],dx,dy,z,lat;ammo--;flash=2;if(wanted<5)wanted++;for(i=0;i<ACOUNT;i++){if(a[i].kind<0||a[i].kind==1)continue;dx=a[i].x-px;dy=a[i].y-py;z=(dx*fx+dy*fy)/FP;lat=(-dx*fy+dy*fx)/FP;if(z>0&&z<bd&&ab(lat)<220&&z<depth[RAYS/2]){best=i;bd=z;}}if(best>=0)a[best].kind=-1;}}
if(flash>0)flash--;
if(b==BUTTON_SELECT){if(car>=0){xx=px-sint[ang]*700/FP;yy=py+sint[(ang+8)&31]*700/FP;if(freepos(xx,yy)){a[car].x=px;a[car].y=py;a[car].dir=ang;px=xx;py=yy;car=-1;vel=0;}}else{n=nearcar();if(n>=0){car=n;px=a[n].x;py=a[n].y;ang=a[n].dir;}}}
if(car>=0){move(vel);a[car].x=px;a[car].y=py;if(vel>0&&tick%5==0)vel--;}
for(i=0;i<ACOUNT;i++)if(a[i].kind==0||a[i].kind==2){if(a[i].kind==2&&wanted){int best=0,score=-2147483647,k,s;for(k=0;k<32;k+=4){s=(px-a[i].x)*sint[(k+8)&31]+(py-a[i].y)*sint[k];if(s>score){score=s;best=k;}}a[i].dir=best;if(ab(px-a[i].x)+ab(py-a[i].y)<600&&tick%10==0){health-=5;if(health<=0){health=100;wanted=0;ammo=30;px=2500;py=1500;car=-1;vel=0;}}}xx=a[i].x+sint[(a[i].dir+8)&31]*(a[i].kind==2&&wanted?45:18)/FP;yy=a[i].y+sint[a[i].dir]*(a[i].kind==2&&wanted?45:18)/FP;if(freepos(xx,yy)){a[i].x=xx;a[i].y=yy;}else a[i].dir=(a[i].dir+8)&31;}
tick++;
}
}
