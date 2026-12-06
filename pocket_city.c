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
static void render(void){
int x,y,k,d,dx,dy,rx,ry,hh,top,shade,tx,ty,fx=sint[(ang+8)&31],fy=sint[ang],sx=-fy,sy=fx;
int order[ACOUNT],dist[ACOUNT],j,tmp,lat,z,sw,sh,cx,base;unsigned i;
int camx=px,camy=py,back=car>=0?1450:1050, horizon=H*42/100;
while(back>100){camx=px-fx*back/FP;camy=py-fy*back/FP;if(freepos(camx,camy))break;back-=100;}
if(!freepos(camx,camy)){camx=px;camy=py;}
for(y=0;y<horizon;y+=4){col(90+y/2,145+y/2,205+y/4);rect(0,y,W,4);}
for(y=horizon+1;y<H;y+=4){
int fd=H*FP/(y-horizon),wx,wy,gx,gy;
for(x=0;x<W;x+=4){
wx=camx+(fx+sx*(x-W/2)/(W/2))*fd/FP;
wy=camy+(fy+sy*(x-W/2)/(W/2))*fd/FP;
gx=wx&1023;gy=wy&1023;
shade=fd/180;if(shade>45)shade=45;
if(((wx/FP==7||wx/FP==8)&&(wy/FP==7||wy/FP==8))){col(65-shade/2,105-shade/2,48-shade/2);}
else if((gx<150||gx>874)||(gy<150||gy>874)){col(145-shade,140-shade,128-shade);}
else if((gx>490&&gx<535&&gy<480)||(gy>490&&gy<535&&gx<480)){col(175-shade,165-shade,110-shade);}
else {int grain=((wx>>5)^(wy>>5))&7;col(76-shade+grain,79-shade+grain,82-shade+grain);}
rect(x,y,4,4);
}}
col(100,105,110);rect(0,horizon,W,1);
for(k=0;k<RAYS;k++){
x=k*2;dx=fx+sx*(x-W/2)/ (W/2);dy=fy+sy*(x-W/2)/(W/2);
rx=camx;ry=camy;
for(d=64;d<12288;d+=128){rx=camx+dx*d/FP;ry=camy+dy*d/FP;if(wall(rx,ry))break;}
depth[k]=d;hh=H*FP/d;if(hh>H*3)hh=H*3;top=horizon-hh/4;
shade=155-d/100;if(shade<45)shade=45;
tx=rx%FP;ty=ry%FP;
if(tx<90||tx>934)shade=shade*3/4;
{
int material=((rx/FP)*13+(ry/FP)*7)&3;
int seam=((tx+ty)&255)<12;
int s=shade-(seam?18:0);
if(material==0)col(s,s+5,s+12);
else if(material==1)col(s+25,s-8,s-15);
else if(material==2)col(s+12,s+8,s-3);
else col(s-12,s+6,s+22);
rect(x,top,2,hh);
}
for(y=top+hh/9;y<top+hh-hh/9;y+=hh/4+1){
if(((tx+ty)/140)%3!=0&&hh>12){col(shade/3,shade/2,shade*2/3);rect(x,y,2,hh/8+1);col(shade/2,shade*2/3,shade*3/4);rect(x,y,2,1);}}
}
for(i=0;i<ACOUNT;i++){order[i]=i;dist[i]=ab(a[i].x-camx)+ab(a[i].y-camy);}
for(i=0;i<ACOUNT;i++)for(j=i+1;j<(int)ACOUNT;j++)if(dist[order[i]]<dist[order[j]]){tmp=order[i];order[i]=order[j];order[j]=tmp;}
for(i=0;i<ACOUNT;i++){
j=order[i];if(j==car||a[j].kind<0)continue;dx=a[j].x-camx;dy=a[j].y-camy;z=(dx*fx+dy*fy)/FP;lat=(dx*sx+dy*sy)/FP;if(z<180)continue;
cx=W/2+lat*(W/2)/z;base=horizon+H*FP/z;sh=H*(a[j].kind==1?420:650)/z;sw=H*(a[j].kind==1?650:230)/z;if(sw<2)sw=2;if(sh<3)sh=3;
for(x=cx-sw/2;x<cx+sw/2;x++){if(x<0||x>=W||z>=depth[x/2])continue;
col(28,30,30);rect(x,base-2,1,3);
if(a[j].kind==1){col(175,45+j*12,38);rect(x,base-sh,1,sh-2);if(ab(x-cx)>sw/3){col(20,22,25);rect(x,base-sh/4,1,sh/4);}if(ab(x-cx)<sw/3){col(65,100,125);rect(x,base-sh,1,sh/3);}if(ab(x-cx)>sw/4){col(240,60,35);rect(x,base-sh/3,1,2);}else{col(210,210,195);rect(x,base-sh/5,1,2);}}
else{
int u=(x-cx)*100/sw, q=ab(u), step=(tick/4+j)%4;
int skin=125+(j*29)%90, shirtR=55+(j*43)%130, shirtG=55+(j*67)%130, shirtB=65+(j*31)%120;
int facing=((a[j].dir-ang+32)&31), front=facing>10&&facing<22;
int light=100-z/180;if(light<55)light=55;
if(a[j].kind==2){shirtR=35;shirtG=52;shirtB=95;}
/* Shoes, independently animated legs, fitted torso, neck and head. */
if(q<34&&q>5){
int stride=((u<0)?step:3-step)*sh/55;
col(43*light/100,49*light/100,58*light/100);
rect(x,base-sh*39/100,1,sh*37/100-stride);
col(24,25,27);rect(x,base-sh/20-stride,1,sh/20+1);
}
if(q<35){
col(shirtR*light/100,shirtG*light/100,shirtB*light/100);
rect(x,base-sh*76/100,1,sh*39/100);
if(q>25){col(shirtR*light/140,shirtG*light/140,shirtB*light/140);rect(x,base-sh*70/100,1,sh*28/100);}
if(q<6){col(shirtR*light/120,shirtG*light/120,shirtB*light/120);rect(x,base-sh*70/100,1,sh*30/100);}
}
if(q>=35&&q<49){
int swing=(u<0?step:3-step)*sh/60;
col(shirtR*light/100,shirtG*light/100,shirtB*light/100);rect(x,base-sh*73/100+swing,1,sh/7);
col(skin*light/100,(skin*3/4)*light/100,(skin*3/5)*light/100);rect(x,base-sh*59/100+swing,1,sh/6);
}
if(q<12){col(skin*light/100,skin*3*light/400,skin*3*light/500);rect(x,base-sh*81/100,1,sh/12);}
if(q<23){
int curve=q*q*sh/65000;
col(skin*light/100,skin*3*light/400,skin*3*light/500);rect(x,base-sh+curve,1,sh*19/100-curve*2);
col(35+j%3*20,28+j%3*13,24+j%3*9);rect(x,base-sh+curve,1,sh/19+1);
if(front&&q>5&&q<14&&sh>35){col(35,32,30);rect(x,base-sh*92/100,1,1);}
if(front&&q<9&&sh>50){col(100,65,55);rect(x,base-sh*85/100,1,1);}
if(a[j].kind==2){col(25,38,65);rect(x,base-sh,1,sh/17+1);}
}
if(a[j].kind==2&&u>8&&u<18){col(220,190,70);rect(x,base-sh*68/100,1,sh/28+1);}

}
}}
/* Chase camera foreground: player and vehicle rear view. */
if(car>=0){
int bx=W/2, by=H-29;
col(32,34,36);rect(bx-48,by-12,96,15);
col(22,24,28);rect(bx-44,by-24,14,27);rect(bx+30,by-24,14,27);
col(115,24,20);rect(bx-43,by-39,86,32);
col(190,48,37);rect(bx-39,by-45,78,23);
col(155,37,30);rect(bx-30,by-63,60,23);
col(56,83,99);rect(bx-25,by-59,50,16);
col(105,139,150);rect(bx-23,by-58,46,2);
col(235,46,32);rect(bx-39,by-25,19,8);rect(bx+20,by-25,19,8);
col(220,218,195);rect(bx-12,by-21,24,7);
col(48,49,51);rect(bx-40,by-10,80,5);
}else{
int bx=W/2,by=H-22, stride=(tick/3)%4;
col(35,37,38);rect(bx-17,by-2,34,4);
col(43,52,64);rect(bx-11,by-37,9,32-stride);rect(bx+2,by-37,9,29+stride);
col(24,26,28);rect(bx-12,by-6-stride,11,6);rect(bx+2,by-9+stride,11,6);
col(65,92,120);rect(bx-15,by-70,30,35);
col(87,116,145);rect(bx-12,by-69,24,6);
col(46,66,88);rect(bx-14,by-48,28,12);
col(65,92,120);rect(bx-20,by-67,6,17);rect(bx+14,by-67,6,17);
col(181,133,99);rect(bx-20,by-50+stride,6,15);rect(bx+14,by-50-stride,6,15);
col(181,133,99);rect(bx-5,by-77,10,9);rect(bx-9,by-91,18,16);
col(48,36,28);rect(bx-8,by-94,16,13);rect(bx-10,by-90,20,8);
col(42,44,48);rect(bx+18,by-48,6,15);
if(flash){col(255,210,65);rect(bx+18,by-56,9,9);}
col(230,230,230);rect(bx-4,horizon,9,1);rect(bx,horizon-4,1,9);
}
/* Minimap and compact HUD. */
col(20,25,29);rect(4,H-78,68,68);
for(y=0;y<N;y++)for(x=0;x<N;x++){if(city[y][x]=='#')col(100,105,108);else col(58,64,66);rect(6+x*4,H-76+y*4,4,4);}
for(i=0;i<ACOUNT;i++){if(a[i].kind==2){col(70,145,250);rect(6+a[i].x/256,H-76+a[i].y/256,2,2);}else if(a[i].kind==1){col(220,210,120);rect(6+a[i].x/256,H-76+a[i].y/256,2,2);}}
col(245,245,245);rect(5+px/256,H-77+py/256,3,3);
col(30,35,38);rect(4,H-9,68,5);col(75,190,90);rect(4,H-9,68*health/100,5);
{char hud[32];rb->snprintf(hud,sizeof(hud),"AMMO %d",ammo);col(240,240,240);rb->lcd_putsxy(W-80,5,hud);}
for(x=0;x<5;x++){if(x<wanted)col(245,220,100);else col(80,85,90);rb->lcd_putsxy(W-80+x*12,18,"*");}
if(car<0&&nearcar()>=0){col(240,240,240);rb->lcd_putsxy(W/2-55,H-12,"SELECT: enter car");}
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
if(b==BUTTON_PLAY){if(car>=0)vel=0;else if(ammo>0){int best=-1,bd=8192,fx=sint[(ang+8)&31],fy=sint[ang],dx,dy,z,lat;ammo--;flash=2;if(wanted<5)wanted++;for(i=0;i<ACOUNT;i++){if(a[i].kind<0||a[i].kind==1)continue;dx=a[i].x-px;dy=a[i].y-py;z=(dx*fx+dy*fy)/FP;lat=(-dx*fy+dy*fx)/FP;if(z>0&&z<bd&&ab(lat)<220&&z+1050<depth[RAYS/2]){best=i;bd=z;}}if(best>=0)a[best].kind=-1;}}
if(flash>0)flash--;
if(b==BUTTON_SELECT){if(car>=0){xx=px-sint[ang]*700/FP;yy=py+sint[(ang+8)&31]*700/FP;if(freepos(xx,yy)){a[car].x=px;a[car].y=py;px=xx;py=yy;car=-1;vel=0;}}else{n=nearcar();if(n>=0){car=n;px=a[n].x;py=a[n].y;}}}
if(car>=0){move(vel);a[car].x=px;a[car].y=py;if(vel>0&&tick%5==0)vel--;}
for(i=0;i<ACOUNT;i++)if(a[i].kind==0||a[i].kind==2){if(a[i].kind==2&&wanted){int best=0,score=-2147483647,k,s;for(k=0;k<32;k+=4){s=(px-a[i].x)*sint[(k+8)&31]+(py-a[i].y)*sint[k];if(s>score){score=s;best=k;}}a[i].dir=best;if(ab(px-a[i].x)+ab(py-a[i].y)<600&&tick%10==0){health-=5;if(health<=0){health=100;wanted=0;ammo=30;px=2500;py=1500;car=-1;vel=0;}}}xx=a[i].x+sint[(a[i].dir+8)&31]*(a[i].kind==2&&wanted?45:18)/FP;yy=a[i].y+sint[a[i].dir]*(a[i].kind==2&&wanted?45:18)/FP;if(freepos(xx,yy)){a[i].x=xx;a[i].y=yy;}else a[i].dir=(a[i].dir+8)&31;}
tick++;
}
}
