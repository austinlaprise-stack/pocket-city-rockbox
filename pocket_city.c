/*
 * Pocket City: Crime Stories
 * Original lightweight pseudo-3D driving game for Rockbox.
 * Target: iPod Classic 6G (ipod6g).
 * GPL-2.0-or-later.
 */
#include "plugin.h"

#define ROAD_TOP 76
#define TRAFFIC_COUNT 6
#define FRAME_WAIT (HZ / 25)

struct car { int x, y, active, lane; };
static struct car traffic[TRAFFIC_COUNT];
static int player_x, speed, distance, cash, wanted, health, frame_no;
static bool mission_done, busted, cruise;
static int steer_target;

static void color(int r, int g, int b)
{
    rb->lcd_set_foreground(LCD_RGBPACK(r, g, b));
}

static void text(int x, int y, const char *s)
{
    rb->lcd_putsxy(x, y, s);
}

static void reset_game(void)
{
    int i;
    player_x = steer_target = LCD_WIDTH / 2;
    cruise = true;
    speed = distance = cash = wanted = frame_no = 0;
    health = 100;
    mission_done = busted = false;
    for (i = 0; i < TRAFFIC_COUNT; i++)
        traffic[i].active = false;
}

/* Integer perspective projection, painter's order, no floating point. */
static int project(int z) { return 12000 / (z + 80); }
static int roadhalf(int y) { return 10 + (y - ROAD_TOP) * 140 / (LCD_HEIGHT - ROAD_TOP); }
static void quad(int a,int b,int c,int d,int y,int h)
{
    int i;
    if(h<1) return;
    for(i=0;i<h;i++) {
        int l=a+(c-a)*i/h, r=b+(d-b)*i/h;
        if(y+i>=0 && y+i<LCD_HEIGHT) rb->lcd_drawline(l,y+i,r,y+i);
    }
}
static void draw_city(void)
{
    int y,i,side,z,p,x,w,h,base,shade,xx,yy;
    int cx=LCD_WIDTH/2;
    for(y=0;y<ROAD_TOP;y+=3) {
        color(85+y,125+y,175+y/2);
        rb->lcd_fillrect(0,y,LCD_WIDTH,3);
    }
    for(i=0;i<24;i++) {
        h=12+(i*37)%45;
        color(100+i%3*12,120+i%3*10,137+i%3*9);
        rb->lcd_fillrect(i*14,ROAD_TOP-h,12,h);
    }
    for(y=ROAD_TOP;y<LCD_HEIGHT;y++) {
        int half=roadhalf(y);
        color(105,112,105); rb->lcd_drawline(0,y,LCD_WIDTH-1,y);
        color(160,157,147); rb->lcd_drawline(cx-half-10,y,cx+half+10,y);
        shade=48+(y%3)*2;
        color(shade,shade+2,shade+5); rb->lcd_drawline(cx-half,y,cx+half,y);
        color(205,205,190);
        rb->lcd_drawpixel(cx-half+2,y); rb->lcd_drawpixel(cx+half-2,y);
    }
    for(i=15;i>=0;i--) {
        z=40+i*90-distance%90; if(z<0) continue;
        p=project(z); base=ROAD_TOP+p;
        if(base>=LCD_HEIGHT) continue;
        w=1+p/35; h=1+p*p/1600;
        color(235,220,160);
        rb->lcd_fillrect(cx-w/2,base,w,h);
        for(side=-1;side<=1;side+=2) {
            x=cx+side*(roadhalf(base)+p/3+9);
            w=4+p/2; h=p*(2+((i+distance/90+side+31)%3))/2;
            shade=95+((i+distance/90+side+31)%4)*18;
            color(43,47,48);
            quad(x-w/2,x+w/2,x-w/2+side*p/4,x+w/2+side*p/4,base,3+p/10);
            color(shade-28,shade-24,shade-18);
            quad(x-w/2,x+w/2,x-w/2+side*p/5,x+w/2+side*p/5,base-h,h);
            color(shade,shade+5,shade+9);
            rb->lcd_fillrect(x-w/2,base-h,w,h);
            color(185,194,198);
            rb->lcd_drawline(x-w/2,base-h,x+w/2,base-h);
            if(w>9) {
                int step=4+p/13;
                for(yy=base-h+3;yy<base-3;yy+=step)
                    for(xx=x-w/2+3;xx<x+w/2-2;xx+=step) {
                        color(48,72,91);
                        rb->lcd_fillrect(xx,yy,step/2,step/2);
                    }
            }
            if(p>15) {
                x=cx+side*(roadhalf(base)+5);
                color(55,60,64);
                rb->lcd_drawline(x,base,x,base-p/2);
                rb->lcd_drawline(x,base-p/2,x-side*p/8,base-p/2);
                color(240,235,198);
                rb->lcd_fillrect(x-side*p/8-1,base-p/2,3,2);
            }
        }
    }
}
static void render_car(int x,int y,int w,int r,int g,int b)
{
    int h=w/2;
    if(w<4) return;
    color(28,29,31); quad(x-w/2-3,x+w/2+3,x-w/2-5,x+w/2+5,y+h-3,5);
    color(16,17,19);
    rb->lcd_fillrect(x-w/2-2,y+h/3,4,h-2);
    rb->lcd_fillrect(x+w/2-2,y+h/3,4,h-2);
    color(r,g,b);
    quad(x-w/3,x+w/3,x-w/2,x+w/2,y-h/3,h/2+1);
    color(42,65,83);
    quad(x-w/4,x+w/4,x-w/3,x+w/3,y-h/4,h/3+1);
    color(r,g,b);
    quad(x-w/2,x+w/2,x-w/2+1,x+w/2-1,y+h/6,h*2/3);
    color(r/2,g/2,b/2);
    rb->lcd_fillrect(x-w/2+1,y+h*2/3,w-2,h/3);
    color(240,55,40);
    rb->lcd_fillrect(x-w/2+2,y+h/2,w/5+1,2+h/10);
    rb->lcd_fillrect(x+w/2-w/5-3,y+h/2,w/5+1,2+h/10);
    color(220,220,205);
    rb->lcd_fillrect(x-w/10,y+h*2/3,w/5+1,2+h/12);
    color(85,89,92);
    rb->lcd_drawline(x-w/2+2,y+h-1,x+w/2-2,y+h-1);
}
static void draw_player(void)
{
    render_car(player_x,LCD_HEIGHT-48,54,190,45,32);
}
static void draw_traffic(void)
{
    int i,j,order[TRAFFIC_COUNT],t,y,w;
    for(i=0;i<TRAFFIC_COUNT;i++) order[i]=i;
    for(i=0;i<TRAFFIC_COUNT;i++) for(j=i+1;j<TRAFFIC_COUNT;j++)
        if(traffic[order[i]].y>traffic[order[j]].y) {
            t=order[i];order[i]=order[j];order[j]=t;
        }
    for(j=0;j<TRAFFIC_COUNT;j++) {
        i=order[j]; if(!traffic[i].active) continue;
        y=traffic[i].y; w=5+(y-ROAD_TOP)*42/(LCD_HEIGHT-ROAD_TOP);
        render_car(traffic[i].x,y,w, i%3==0?175:55,i%3==1?155:85,i%3==2?175:100);
    }
}

static void draw_hud(void)
{
    char line[40];
    int i;
    color(5, 8, 12);
    rb->lcd_fillrect(0, 0, LCD_WIDTH, 16);
    color(245, 245, 245);
    rb->snprintf(line, sizeof(line), "POCKET CITY  $%d", cash);
    text(4, 3, line);
    rb->snprintf(line, sizeof(line), "SPD %d", speed);
    text(LCD_WIDTH - 68, 3, line);
    color(5, 8, 12);
    rb->lcd_fillrect(4, 20, 52, 6);
    color(50, 210, 90);
    rb->lcd_fillrect(5, 21, health / 2, 4);
    color(245, 245, 245);
    text(62, 19, "HEALTH");
    for (i = 0; i < 5; i++) {
        color(i < wanted ? 255 : 90, i < wanted ? 205 : 90,
              i < wanted ? 45 : 90);
        rb->lcd_fillrect(LCD_WIDTH - 70 + i * 12, 20, 8, 8);
    }
}

static void update_game(void)
{
    int i, limit = LCD_WIDTH / 2 - 35;
    if (speed > 0) distance += speed / 8 + 1;
    if (cruise && speed < 65 && frame_no % 3 == 0) speed++;
    if (!cruise && speed > 0 && frame_no % 8 == 0) speed--;
    player_x += (steer_target - player_x) / 3;
    if (player_x != steer_target && steer_target-player_x<3 && steer_target-player_x>-3) player_x=steer_target;
    for (i = 0; i < TRAFFIC_COUNT; i++) {
        if (!traffic[i].active && (frame_no + i * 19) % 53 == 0) {
            traffic[i].active = true;
            traffic[i].y = ROAD_TOP + 4;
            traffic[i].lane = (frame_no / 53 + i) % 2;
            traffic[i].x = LCD_WIDTH / 2 + (traffic[i].lane ? 20 : -20);
        }
        if (traffic[i].active) {
            traffic[i].y += speed ? 1 + (speed * (traffic[i].y - ROAD_TOP + 20)) / 2200 : 0;
            traffic[i].x = LCD_WIDTH / 2 + (traffic[i].lane ? 1 : -1) * roadhalf(traffic[i].y) / 2;
            if (traffic[i].y > LCD_HEIGHT - 35) {
                if (traffic[i].x > player_x - 30 &&
                    traffic[i].x < player_x + 30) {
                    health -= 18;
                    speed = 15;
                    if (wanted < 5) wanted++;
                }
                traffic[i].active = false;
            }
        }
    }
    if (steer_target < LCD_WIDTH / 2 - limit) steer_target = LCD_WIDTH / 2 - limit;
    if (steer_target > LCD_WIDTH / 2 + limit) steer_target = LCD_WIDTH / 2 + limit;
    if (player_x < LCD_WIDTH / 2 - limit) player_x = LCD_WIDTH / 2 - limit;
    if (player_x > LCD_WIDTH / 2 + limit) player_x = LCD_WIDTH / 2 + limit;
    if (!mission_done && distance > 900) {
        mission_done = true;
        cash += 250;
        if (wanted > 0) wanted--;
    }
    if (health <= 0) busted = true;
}

static void draw_game(void)
{
    char msg[40];
    draw_city();
    draw_traffic();
    draw_player();
    draw_hud();
    color(255, 245, 190);
    text(5, LCD_HEIGHT - 13, mission_done ?
         "MISSION COMPLETE +$250" : "MISSION: DRIVE 900m");
    if (wanted && (frame_no / 8) % 2 == 0) {
        color(255, 60, 60);
        text(LCD_WIDTH / 2 - 38, 34, "POLICE SEARCHING");
    }
    if (busted) {
        color(0, 0, 0);
        rb->lcd_fillrect(30, LCD_HEIGHT / 2 - 25, LCD_WIDTH - 60, 52);
        color(255, 255, 255);
        rb->lcd_drawrect(30, LCD_HEIGHT / 2 - 25, LCD_WIDTH - 60, 52);
        text(LCD_WIDTH / 2 - 32, LCD_HEIGHT / 2 - 15, "BUSTED!");
        rb->snprintf(msg, sizeof(msg), "Cash earned: $%d", cash);
        text(LCD_WIDTH / 2 - 48, LCD_HEIGHT / 2, msg);
        text(LCD_WIDTH / 2 - 55, LCD_HEIGHT / 2 + 13, "SELECT: retry");
    }
    rb->lcd_update();
}

enum plugin_status plugin_start(const void *parameter)
{
    int button;
    (void)parameter;
    reset_game();
    while (1) {
        rb->lcd_clear_display();
        if (!busted) update_game();
        draw_game();
        button = rb->button_get_w_tmo(FRAME_WAIT);
        if (button == BUTTON_MENU) return PLUGIN_OK;
        if (busted) {
            if (button == BUTTON_SELECT) reset_game();
            continue;
        }
        switch (button) {
        case BUTTON_SCROLL_BACK:
        case BUTTON_SCROLL_BACK | BUTTON_REPEAT: steer_target -= 12; break;
        case BUTTON_SCROLL_FWD:
        case BUTTON_SCROLL_FWD | BUTTON_REPEAT: steer_target += 12; break;
        case BUTTON_RIGHT:
        case BUTTON_RIGHT | BUTTON_REPEAT:
            speed += 7; if (speed > 100) speed = 100; break;
        case BUTTON_LEFT:
        case BUTTON_LEFT | BUTTON_REPEAT:
            cruise = false;
            speed -= 12; if (speed < 0) speed = 0; break;
        case BUTTON_PLAY: cruise = !cruise; break;
        case BUTTON_SELECT:
            speed += 25; if (speed > 100) speed = 100;
            if (wanted < 5) wanted++;
            break;
        default: break;
        }
        frame_no++;
    }
    return PLUGIN_OK;
}
