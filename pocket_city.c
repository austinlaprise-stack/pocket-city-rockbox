/*
 * Pocket City: Crime Stories
 * Original lightweight pseudo-3D driving game for Rockbox.
 * Target: iPod Classic 6G (ipod6g).
 * GPL-2.0-or-later.
 */
#include "plugin.h"
PLUGIN_HEADER

#define ROAD_TOP 54
#define TRAFFIC_COUNT 3
#define FRAME_WAIT (HZ / 25)

struct car { int x, y, active, lane; };
static struct car traffic[TRAFFIC_COUNT];
static int player_x, speed, distance, cash, wanted, health, frame_no;
static bool mission_done, busted;

static void color(int r, int g, int b)
{
    rb->lcd_set_foreground(LCD_RGBPACK(r, g, b));
}

static void text(int x, int y, const char *s)
{
    rb->lcd_putsxy(x, y, s);
}

static void building(int x, int y, int w, int h, int shade)
{
    color(shade, shade, shade);
    rb->lcd_fillrect(x, y, w, h);
    color(18, 22, 30);
    rb->lcd_drawrect(x, y, w, h);
    color(230, 190, 95);
    if (w > 12 && h > 20) {
        int xx, yy;
        for (yy = y + 7; yy < y + h - 5; yy += 13)
            for (xx = x + 4; xx < x + w - 4; xx += 10)
                rb->lcd_fillrect(xx, yy, 4, 5);
    }
}

static void reset_game(void)
{
    int i;
    player_x = LCD_WIDTH / 2;
    speed = distance = cash = wanted = frame_no = 0;
    health = 100;
    mission_done = busted = false;
    for (i = 0; i < TRAFFIC_COUNT; i++)
        traffic[i].active = false;
}

static void draw_city(void)
{
    int y, phase = (distance / 3) % 24;
    int cx = LCD_WIDTH / 2;
    color(28, 42, 65);
    rb->lcd_fillrect(0, 0, LCD_WIDTH, ROAD_TOP);
    color(52, 67, 82);
    rb->lcd_fillrect(0, 31, 35, 23);
    rb->lcd_fillrect(39, 21, 27, 33);
    rb->lcd_fillrect(LCD_WIDTH - 68, 27, 30, 27);
    rb->lcd_fillrect(LCD_WIDTH - 34, 17, 34, 37);

    color(65, 75, 65);
    rb->lcd_fillrect(0, ROAD_TOP, LCD_WIDTH, LCD_HEIGHT - ROAD_TOP);
    color(35, 38, 42);
    for (y = ROAD_TOP; y < LCD_HEIGHT; y++) {
        int half = 19 + (LCD_WIDTH / 2 - 31) * (y - ROAD_TOP) /
                   (LCD_HEIGHT - ROAD_TOP);
        rb->lcd_drawline(cx - half, y, cx + half, y);
    }
    color(230, 220, 150);
    rb->lcd_drawline(cx - 19, ROAD_TOP, 12, LCD_HEIGHT - 1);
    rb->lcd_drawline(cx + 19, ROAD_TOP, LCD_WIDTH - 12, LCD_HEIGHT - 1);
    color(245, 225, 150);
    for (y = 0; y < 7; y++) {
        int yy = ROAD_TOP + ((y * 29 + phase) % (LCD_HEIGHT - ROAD_TOP));
        int half = 2 + (yy - ROAD_TOP) / 18;
        rb->lcd_fillrect(cx - half / 2, yy, half, 5);
    }
    building(3, 20 + phase * 2 - 22, 24, 40, 72);
    building(32, 20 + phase * 2 - 42, 19, 60, 88);
    building(LCD_WIDTH - 27, 20 + phase * 2 - 30, 24, 48, 76);
    building(LCD_WIDTH - 54, 20 + phase * 2 - 51, 20, 69, 92);
}

static void draw_player(void)
{
    int x = player_x, y = LCD_HEIGHT - 42;
    color(20, 20, 20);
    rb->lcd_fillrect(x - 18, y + 17, 36, 7);
    color(185, 35, 35);
    rb->lcd_fillrect(x - 16, y, 32, 22);
    color(235, 70, 48);
    rb->lcd_fillrect(x - 12, y - 4, 24, 9);
    color(70, 120, 145);
    rb->lcd_fillrect(x - 9, y - 2, 18, 6);
    color(15, 15, 18);
    rb->lcd_fillrect(x - 19, y + 4, 4, 12);
    rb->lcd_fillrect(x + 15, y + 4, 4, 12);
    color(255, 235, 150);
    rb->lcd_fillrect(x - 13, y + 17, 6, 3);
    rb->lcd_fillrect(x + 7, y + 17, 6, 3);
}

static void draw_traffic(void)
{
    int i;
    for (i = 0; i < TRAFFIC_COUNT; i++) {
        int w, h, x, y;
        if (!traffic[i].active) continue;
        x = traffic[i].x; y = traffic[i].y;
        w = 12 + y / 18; h = 9 + y / 20;
        color(25, 25, 30);
        rb->lcd_fillrect(x - w/2 - 2, y + h - 2, w + 4, 4);
        color(traffic[i].lane ? 40 : 45,
              traffic[i].lane ? 75 : 105,
              traffic[i].lane ? 135 : 175);
        rb->lcd_fillrect(x - w/2, y, w, h);
        color(150, 190, 210);
        rb->lcd_fillrect(x - w/3, y + 2, (w * 2) / 3, 3);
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
    if (speed < 100 && frame_no % 3 == 0) speed++;
    for (i = 0; i < TRAFFIC_COUNT; i++) {
        if (!traffic[i].active && (frame_no + i * 19) % 53 == 0) {
            traffic[i].active = true;
            traffic[i].y = ROAD_TOP + 4;
            traffic[i].lane = (frame_no / 53 + i) % 2;
            traffic[i].x = LCD_WIDTH / 2 + (traffic[i].lane ? 20 : -20);
        }
        if (traffic[i].active) {
            traffic[i].y += 1 + speed / 18;
            if (traffic[i].y > LCD_HEIGHT - 35) {
                if (traffic[i].x > player_x - 18 &&
                    traffic[i].x < player_x + 18) {
                    health -= 18;
                    speed = 15;
                    if (wanted < 5) wanted++;
                }
                traffic[i].active = false;
            }
        }
    }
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
        case BUTTON_LEFT:
        case BUTTON_SCROLL_BACK: player_x -= 8; break;
        case BUTTON_SCROLL_FWD:  player_x += 8; break;
        case BUTTON_RIGHT:
            speed += 5; if (speed > 100) speed = 100; break;
        case BUTTON_PLAY:
            speed -= 8; if (speed < 0) speed = 0; break;
        case BUTTON_SELECT:
            speed += 18; if (speed > 100) speed = 100;
            if (wanted < 5) wanted++;
            break;
        default: break;
        }
        frame_no++;
    }
    return PLUGIN_OK;
}
