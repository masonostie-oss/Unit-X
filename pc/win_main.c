/* win_main.c - Ironfall Windows front end (make windows). The window, input and timing come from
   ow-core's Windows layer (ow-core/plat/ow_win.c), shared with Voxel X; this file maps keys and draws
   with OpenGL 1.1. Fixed 30 Hz sim. Wireframe debug view, like the old SDL2 one.
   WASD move, mouse look, Space jump, Ctrl/Shift crouch+slide, left mouse fire, R reset, Esc quit.
   Finishing a run saves the best ghost to best.owg next to the exe; it replays as an orange ring.
   Floats here are for drawing only; the simulation in core/ stays integer. */
#include "plat/ow_win.h"
#include <GL/gl.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "ow_game.h"

static OwWin win;
#define W win.w
#define H win.h

static int down(int vk) { return win.focused && win.held[vk]; }
static float M(fx32 v) { return v / 4096.0f; }

static void box(const ow_solid *s)
{
    float a[3] = { M(s->min.x), M(s->min.y), M(s->min.z) }, b[3] = { M(s->max.x), M(s->max.y), M(s->max.z) };
    static const int e[12][2] = {{0,1},{2,3},{4,5},{6,7},{0,2},{1,3},{4,6},{5,7},{0,4},{1,5},{2,6},{3,7}};
    float c[8][3]; int i;
    for (i = 0; i < 8; i++) { c[i][0] = (i & 1) ? b[0] : a[0]; c[i][1] = (i & 2) ? b[1] : a[1]; c[i][2] = (i & 4) ? b[2] : a[2]; }
    if (s->flags & OW_S_WALLRUN) glColor3ub(255, 170, 0); else glColor3ub(110, 120, 130);
    glBegin(GL_LINES);
    for (i = 0; i < 12; i++) { glVertex3fv(c[e[i][0]]); glVertex3fv(c[e[i][1]]); }
    glEnd();
}

static void ring(float x, float y, float z, float rad)
{
    int i; glBegin(GL_LINE_LOOP);
    for (i = 0; i < 16; i++) { float a = i * 0.3927f; glVertex3f(x + cosf(a) * rad, y + sinf(a) * rad, z); }
    glEnd();
}

/* camera: the sim looks along (sin yaw cos pitch, sin pitch, cos yaw cos pitch) with +x on the right */
static void camera(const ow_game *g)
{
    const float k = 6.2831853f / 65536.0f;
    float yaw = g->p.yaw * k, pitch = (int16_t)g->p.pitch * k, roll = g->p.roll * k;
    float ex = M(g->p.pos.x), ey = M(g->p.pos.y) + (g->p.crouch ? 0.9f : 1.6f), ez = M(g->p.pos.z);
    float sy = sinf(yaw), cy = cosf(yaw), sp = sinf(pitch), cp = cosf(pitch);
    float r[3] = { cy, 0, -sy }, u[3] = { -sp * sy, cp, -sp * cy }, f[3] = { sy * cp, sp, cy * cp };
    float m[16] = {
        r[0], u[0], -f[0], 0,
        r[1], u[1], -f[1], 0,
        r[2], u[2], -f[2], 0,
        -(r[0]*ex + r[1]*ey + r[2]*ez), -(u[0]*ex + u[1]*ey + u[2]*ez), (f[0]*ex + f[1]*ey + f[2]*ez), 1 };
    float n = 0.05f, fz = 200.0f, t = n * 0.7f, aspect = (float)W / (float)H;
    glViewport(0, 0, W, H);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glFrustum(-t * aspect, t * aspect, -t, t, n, fz);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glRotatef(-roll * 57.29578f, 0, 0, 1);
    glMultMatrixf(m);
}

static void hud(const ow_game *g)
{
    float sp = ow_speed(g) / 4096.0f;
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0, W, H, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glColor3ub(255, 255, 255);
    glBegin(GL_LINES);
    glVertex2f(W / 2.0f - 8, H / 2.0f); glVertex2f(W / 2.0f + 8, H / 2.0f);
    glVertex2f(W / 2.0f, H / 2.0f - 8); glVertex2f(W / 2.0f, H / 2.0f + 8);
    glEnd();
    if (sp > 7) glColor3ub(255, 170, 0); else glColor3ub(0, 230, 255);   /* speedometer bar */
    glRectf(20, H - 30.0f, 20 + sp * 12, H - 18.0f);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show)
{
    char dir[256];
    (void)prev; (void)cmd;
    ow_win_exe_dir(dir, sizeof dir);                        /* best.owg sits next to the exe */
    if (!ow_win_open(&win, inst, "Ironfall", 1280, 720, 0)) { ow_win_alert(&win, "Could not start OpenGL."); return 1; }
    ow_win_show(&win, show);

    static ow_game g, ghost_g;
    static uint8_t rec[OW_MAX_TICKS * 8], best[OW_MAX_TICKS * 8];
    uint32_t best_len = 0, best_ticks = 0; int have_best = 0, saved = 0;
    ow_ghost gh; ow_ghost_reader rd;
    { FILE *f = fopen("best.owg", "rb"); if (f) { best_len = (uint32_t)fread(best, 1, sizeof best, f); fclose(f); have_best = best_len >= 8; } }
    ow_init_gauntlet(&g); ow_init_gauntlet(&ghost_g); ow_ghost_begin(&gh, rec, sizeof rec); ow_ghost_read_begin(&rd, best, best_len);

    long acc = 0, mdx = 0, mdy = 0; unsigned frame = 0;   /* acc counts ms x 30, so 1000 = one tick */
    while (ow_win_pump(&win) && !win.pressed[VK_ESCAPE]) {
        int ms = ow_win_elapsed(&win, 1), dx, dy;
        if (!ms) continue;
        ow_win_look(&win, 1, &dx, &dy); mdx += dx; mdy += dy;
        acc += (long)ms * OW_TICK_HZ;
        if (acc > 8000) acc = 8000;                           /* after a stall, don't run a burst of catch-up ticks */
        while (acc >= 1000) {
            acc -= 1000;
            ow_input in; memset(&in, 0, sizeof in);
            in.mx = (int8_t)((down('D') - down('A')) * 100); in.my = (int8_t)((down('W') - down('S')) * 100);
            in.dyaw = (int16_t)(mdx * 20); in.dpitch = (int16_t)(-mdy * 20); mdx = mdy = 0;
            in.buttons = (down(VK_SPACE) ? OW_B_JUMP : 0) | ((down(VK_CONTROL) || down(VK_SHIFT)) ? OW_B_CROUCH : 0) |
                         (down(VK_LBUTTON) ? OW_B_FIRE : 0) | (down('R') ? OW_B_RESET : 0);
            if (in.buttons & OW_B_RESET) {
                ow_init_gauntlet(&g); ow_init_gauntlet(&ghost_g); ow_ghost_begin(&gh, rec, sizeof rec);
                ow_ghost_read_begin(&rd, best, best_len); saved = 0; continue;
            }
            if (!g.done) { ow_ghost_push(&gh, &in); ow_step(&g, &in); }
            else if (!saved) {
                ow_ghost_end(&gh);
                if (!have_best || g.finish_tick < best_ticks) {
                    FILE *f = fopen("best.owg", "wb"); if (f) { fwrite(rec, 1, gh.len, f); fclose(f); }
                    memcpy(best, rec, gh.len); best_len = gh.len; best_ticks = g.finish_tick; have_best = 1;
                }
                saved = 1;
            }
            { ow_input gi; if (have_best && !ghost_g.done && ow_ghost_read(&rd, &gi)) ow_step(&ghost_g, &gi); }
        }
        ow_win_end_frame(&win);
        glClearColor(18 / 255.0f, 22 / 255.0f, 30 / 255.0f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        camera(&g);
        { int i; for (i = 0; i < g.n_solids; i++) box(&g.solids[i]);
          glColor3ub(0, 230, 255);
          for (i = 0; i < g.n_targets; i++) if (g.targets[i].alive) ring(M(g.targets[i].pos.x), M(g.targets[i].pos.y), M(g.targets[i].pos.z), 0.7f); }
        if (have_best) { glColor3ub(255, 140, 0); ring(M(ghost_g.p.pos.x), M(ghost_g.p.pos.y) + 1.0f, M(ghost_g.p.pos.z), 0.3f); }
        glDisable(GL_DEPTH_TEST);
        hud(&g);
        ow_win_swap(&win);
        if ((frame++ % 6) == 0) {
            char t[96]; uint32_t tk = g.done ? g.finish_tick : g.tick;
            snprintf(t, sizeof t, "Ironfall Gauntlet  %u.%02us  %.1f m/s  %s", (unsigned)(tk / OW_TICK_HZ),
                     (unsigned)(tk % OW_TICK_HZ * 100 / OW_TICK_HZ), ow_speed(&g) / 4096.0, g.done ? "CLEAR (R to retry)" : "");
            SetWindowTextA(win.hwnd, t);
        }
    }
    { int a, b; ow_win_look(&win, 0, &a, &b); }
    return 0;
}
