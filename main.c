#include <pspuser.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspkernel.h>
#include <stdlib.h>

PSP_MODULE_INFO("Cursed Realm", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define W 30
#define H 16
#define ENEMIES 4
#define GOAL 10

typedef struct { int x, y, alive; } Enemy;
static volatile int running = 1;

static int exit_callback(int a, int b, void *c) {
    (void)a; (void)b; (void)c; running = 0; return 0;
}
static int callback_thread(SceSize args, void *argp) {
    (void)args; (void)argp;
    int cbid = sceKernelCreateCallback("Exit Callback", exit_callback, NULL);
    if (cbid >= 0) sceKernelRegisterExitCallback(cbid);
    sceKernelSleepThreadCB(); return 0;
}
static void setup_callbacks(void) {
    int thid = sceKernelCreateThread("callback_thread", callback_thread, 0x11, 0xFA0, 0, NULL);
    if (thid >= 0) sceKernelStartThread(thid, 0, NULL);
}
static int wall_at(int x, int y) {
    if (x < 1 || x >= W - 1 || y < 1 || y >= H - 1) return 1;
    if ((x == 8 || x == 9 || x == 20) && y >= 4 && y <= 10) return 1;
    if (y == 6 && x >= 12 && x <= 16) return 1;
    return 0;
}
static void spawn_enemy(Enemy *e, int px, int py) {
    int tries;
    for (tries = 0; tries < 100; ++tries) {
        int side = rand() % 4;
        int x = side < 2 ? (side == 0 ? 1 : W - 2) : 2 + rand() % (W - 4);
        int y = side >= 2 ? (side == 2 ? 1 : H - 2) : 2 + rand() % (H - 4);
        int dx = x - px, dy = y - py;
        if (!wall_at(x, y) && dx * dx + dy * dy > 45) {
            e->x = x; e->y = y; e->alive = 1; return;
        }
    }
    e->x = W - 3; e->y = H - 3; e->alive = 1;
}
static void reset_game(int *px, int *py, int *hp, int *kills, int *tick, int *hurt, Enemy enemies[ENEMIES]) {
    int i;
    *px = W / 2; *py = H / 2; *hp = 5; *kills = 0; *tick = 0; *hurt = 0;
    for (i = 0; i < ENEMIES; ++i) spawn_enemy(&enemies[i], *px, *py);
}
static void draw_title(void) {
    pspDebugScreenClear();
    pspDebugScreenSetXY(5, 2); pspDebugScreenPrintf("================================");
    pspDebugScreenSetXY(9, 4); pspDebugScreenPrintf("C U R S E D   R E A L M");
    pspDebugScreenSetXY(10, 6); pspDebugScreenPrintf("THE FIRST AWAKENING");
    pspDebugScreenSetXY(5, 9); pspDebugScreenPrintf("A strange energy is spreading...");
    pspDebugScreenSetXY(5, 10); pspDebugScreenPrintf("Hunt 10 curses and survive.");
    pspDebugScreenSetXY(5, 13); pspDebugScreenPrintf("D-PAD: Move       X: Space Pulse");
    pspDebugScreenSetXY(9, 16); pspDebugScreenPrintf("PRESS START TO BEGIN");
    pspDebugScreenSetXY(5, 19); pspDebugScreenPrintf("================================");
}

int main(void) {
    int px, py, hp, kills, tick, hurt;
    int i, x, y, pulse_flash = 0, started = 0, paused = 0;
    unsigned int previous = 0;
    Enemy enemies[ENEMIES];
    SceCtrlData pad;

    setup_callbacks();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);
    srand(0xC0FFEE);
    pspDebugScreenInit();
    reset_game(&px, &py, &hp, &kills, &tick, &hurt, enemies);
    draw_title();

    while (running) {
        unsigned int pressed;
        sceCtrlReadBufferPositive(&pad, 1);
        pressed = pad.Buttons & ~previous;
        previous = pad.Buttons;

        if (!started) {
            if (pressed & PSP_CTRL_START) { started = 1; pspDebugScreenClear(); }
            else { draw_title(); sceDisplayWaitVblankStart(); sceKernelDelayThread(50000); continue; }
        }

        if (kills >= GOAL || hp <= 0) {
            pspDebugScreenClear();
            pspDebugScreenSetXY(7, 5);
            pspDebugScreenPrintf(kills >= GOAL ? "CURSED REALM: AREA CLEARED" : "CURSED REALM: MISSION FAILED");
            pspDebugScreenSetXY(8, 7); pspDebugScreenPrintf("Curses banished: %d / %d", kills, GOAL);
            pspDebugScreenSetXY(6, 10); pspDebugScreenPrintf("Press START to play again");
            pspDebugScreenSetXY(8, 12); pspDebugScreenPrintf("Press HOME to exit");
            if (pressed & PSP_CTRL_START) reset_game(&px, &py, &hp, &kills, &tick, &hurt, enemies);
            sceDisplayWaitVblankStart(); sceKernelDelayThread(50000); continue;
        }

        if (pressed & PSP_CTRL_SELECT) paused = !paused;
        if (paused) {
            pspDebugScreenClear();
            pspDebugScreenSetXY(12, 7); pspDebugScreenPrintf("PAUSED");
            pspDebugScreenSetXY(6, 10); pspDebugScreenPrintf("Press SELECT to continue");
            pspDebugScreenSetXY(6, 12); pspDebugScreenPrintf("START: restart mission");
            if (pressed & PSP_CTRL_START) { reset_game(&px, &py, &hp, &kills, &tick, &hurt, enemies); paused = 0; }
            sceDisplayWaitVblankStart(); sceKernelDelayThread(50000); continue;
        }

        if (pad.Buttons & PSP_CTRL_UP)    { if (!wall_at(px, py - 1)) --py; }
        if (pad.Buttons & PSP_CTRL_DOWN)  { if (!wall_at(px, py + 1)) ++py; }
        if (pad.Buttons & PSP_CTRL_LEFT)  { if (!wall_at(px - 1, py)) --px; }
        if (pad.Buttons & PSP_CTRL_RIGHT) { if (!wall_at(px + 1, py)) ++px; }

        if (pressed & PSP_CTRL_CROSS) {
            pulse_flash = 2;
            for (i = 0; i < ENEMIES; ++i) {
                int dx = enemies[i].x - px, dy = enemies[i].y - py;
                if (enemies[i].alive && dx * dx + dy * dy <= 13) { enemies[i].alive = 0; ++kills; }
            }
        }

        ++tick;
        if (tick % 5 == 0) {
            for (i = 0; i < ENEMIES; ++i) {
                int nx, ny;
                if (!enemies[i].alive) { if (kills < GOAL) spawn_enemy(&enemies[i], px, py); continue; }
                nx = enemies[i].x; ny = enemies[i].y;
                if (abs(px - nx) > abs(py - ny)) nx += (px > nx) ? 1 : -1;
                else if (py != ny) ny += (py > ny) ? 1 : -1;
                if (!wall_at(nx, ny)) { enemies[i].x = nx; enemies[i].y = ny; }
                if (abs(enemies[i].x - px) + abs(enemies[i].y - py) <= 1 && hurt == 0) { --hp; hurt = 10; }
            }
        }
        if (hurt > 0) --hurt;
        if (pulse_flash > 0) --pulse_flash;

        {
            char map[H][W + 1];
            for (y = 0; y < H; ++y) {
                for (x = 0; x < W; ++x) map[y][x] = wall_at(x, y) ? '#' : '.';
                map[y][W] = '\0';
            }
            for (i = 0; i < ENEMIES; ++i) if (enemies[i].alive) map[enemies[i].y][enemies[i].x] = 'C';
            if (pulse_flash) {
                for (y = 1; y < H - 1; ++y) for (x = 1; x < W - 1; ++x) {
                    int dx = x - px, dy = y - py;
                    if (dx * dx + dy * dy <= 13 && map[y][x] == '.') map[y][x] = '*';
                }
            }
            map[py][px] = '@';
            pspDebugScreenClear();
            pspDebugScreenSetXY(0, 0);
            pspDebugScreenPrintf("CURSED REALM: THE FIRST AWAKENING\n");
            pspDebugScreenPrintf("HP: %d/5   CURSES: %d/%d   X: PULSE\n", hp, kills, GOAL);
            pspDebugScreenPrintf("================================\n");
            for (y = 0; y < H; ++y) pspDebugScreenPrintf("%s\n", map[y]);
            pspDebugScreenPrintf("\nD-PAD: move   X: space pulse   SELECT: pause\n");
            pspDebugScreenPrintf("@ You   C Curse   # Barrier   * Pulse field\n");
        }
        sceDisplayWaitVblankStart();
        sceKernelDelayThread(65000);
    }
    sceKernelExitGame();
    return 0;
}
