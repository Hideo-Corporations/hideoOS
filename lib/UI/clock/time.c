/*
 * Hideo OS Clock Application
 * Version 1.0 - 1983
 * Pixelated digital/analog hybrid clock for Hideo OS
 * Compatibility index with Atari OS: 0.072
 *
 * This is a standalone demonstration clock written in
 * classic K&R style C for a fictional 1983-era system.
 * It renders a simple pixelated clock face using
 * character-cell graphics suitable for early home
 * computers with limited resolution displays.
 *
 * No external libraries beyond standard C runtime.
 * Designed for systems with roughly 8-16 KB free RAM.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

/* ------------------------------------------------------------
 * Configuration constants for the pixelated display
 * These values approximate the limited character cell
 * resolution typical of 1980s home computer displays.
 * ------------------------------------------------------------ */

#define SCREEN_WIDTH      40
#define SCREEN_HEIGHT     24
#define CLOCK_RADIUS      8
#define CENTER_X          20
#define CENTER_Y          12
#define TICK_LENGTH       1
#define HAND_SECOND_LEN   7
#define HAND_MINUTE_LEN   6
#define HAND_HOUR_LEN     4

/* Pixel character used for drawing
 * Chosen to give a blocky, low-resolution look
 */
#define PIXEL_CHAR        '#'
#define BLANK_CHAR        ' '
#define BORDER_CHAR       '*'

/* Buffer for the entire screen frame */
static char frame[SCREEN_HEIGHT][SCREEN_WIDTH + 1];

/* ------------------------------------------------------------
 * Utility: clear the frame buffer to blank characters
 * ------------------------------------------------------------ */
void clear_frame(void)
{
    int y;
    int x;

    for (y = 0; y < SCREEN_HEIGHT; y++) {
        for (x = 0; x < SCREEN_WIDTH; x++) {
            frame[y][x] = BLANK_CHAR;
        }
        frame[y][SCREEN_WIDTH] = '\0';
    }
}

/* ------------------------------------------------------------
 * Utility: plot a single pixel if inside bounds
 * ------------------------------------------------------------ */
void plot(int x, int y)
{
    if (x >= 0 && x < SCREEN_WIDTH && y >= 0 && y < SCREEN_HEIGHT) {
        frame[y][x] = PIXEL_CHAR;
    }
}

/* ------------------------------------------------------------
 * Utility: draw a horizontal line segment
 * ------------------------------------------------------------ */
void draw_hline(int x1, int x2, int y)
{
    int x;
    int start;
    int end;

    if (y < 0 || y >= SCREEN_HEIGHT) {
        return;
    }

    if (x1 < x2) {
        start = x1;
        end = x2;
    } else {
        start = x2;
        end = x1;
    }

    for (x = start; x <= end; x++) {
        plot(x, y);
    }
}

/* ------------------------------------------------------------
 * Utility: draw a vertical line segment
 * ------------------------------------------------------------ */
void draw_vline(int x, int y1, int y2)
{
    int y;
    int start;
    int end;

    if (x < 0 || x >= SCREEN_WIDTH) {
        return;
    }

    if (y1 < y2) {
        start = y1;
        end = y2;
    } else {
        start = y2;
        end = y1;
    }

    for (y = start; y <= end; y++) {
        plot(x, y);
    }
}

/* ------------------------------------------------------------
 * Simple integer square root approximation
 * (avoids floating point on systems that may lack it)
 * ------------------------------------------------------------ */
int isqrt(int n)
{
    int x;
    int y;

    if (n <= 0) {
        return 0;
    }

    x = n;
    y = (x + 1) / 2;

    while (y < x) {
        x = y;
        y = (x + n / x) / 2;
    }

    return x;
}

/* ------------------------------------------------------------
 * Bresenham-style line drawing for pixelated hands
 * ------------------------------------------------------------ */
void draw_line(int x0, int y0, int x1, int y1)
{
    int dx;
    int dy;
    int sx;
    int sy;
    int err;
    int e2;

    dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
    dy = (y1 > y0) ? (y1 - y0) : (y0 - y1);
    sx = (x0 < x1) ? 1 : -1;
    sy = (y0 < y1) ? 1 : -1;
    err = dx - dy;

    while (1) {
        plot(x0, y0);

        if (x0 == x1 && y0 == y1) {
            break;
        }

        e2 = 2 * err;

        if (e2 > -dy) {
            err = err - dy;
            x0 = x0 + sx;
        }

        if (e2 < dx) {
            err = err + dx;
            y0 = y0 + sy;
        }
    }
}

/* ------------------------------------------------------------
 * Draw the outer circular clock face using discrete points
 * ------------------------------------------------------------ */
void draw_clock_face(void)
{
    int angle;
    int x;
    int y;
    int i;

    /* Approximate circle with 36 points (every 10 degrees) */
    for (angle = 0; angle < 360; angle += 10) {
        /* Crude cosine / sine approximation using integer steps
         * This is intentionally low-fidelity for the 1983 look
         */
        switch (angle / 30) {
            case 0:  x =  0; y = -CLOCK_RADIUS; break;
            case 1:  x =  4; y = -7; break;
            case 2:  x =  7; y = -4; break;
            case 3:  x =  CLOCK_RADIUS; y =  0; break;
            case 4:  x =  7; y =  4; break;
            case 5:  x =  4; y =  7; break;
            case 6:  x =  0; y =  CLOCK_RADIUS; break;
            case 7:  x = -4; y =  7; break;
            case 8:  x = -7; y =  4; break;
            case 9:  x = -CLOCK_RADIUS; y =  0; break;
            case 10: x = -7; y = -4; break;
            case 11: x = -4; y = -7; break;
            default: x = 0; y = 0; break;
        }

        plot(CENTER_X + x, CENTER_Y + y);
    }

    /* Hour tick marks */
    for (i = 0; i < 12; i++) {
        int tx;
        int ty;

        switch (i) {
            case 0:  tx =  0; ty = -CLOCK_RADIUS; break;
            case 1:  tx =  4; ty = -7; break;
            case 2:  tx =  7; ty = -4; break;
            case 3:  tx =  CLOCK_RADIUS; ty =  0; break;
            case 4:  tx =  7; ty =  4; break;
            case 5:  tx =  4; ty =  7; break;
            case 6:  tx =  0; ty =  CLOCK_RADIUS; break;
            case 7:  tx = -4; ty =  7; break;
            case 8:  tx = -7; ty =  4; break;
            case 9:  tx = -CLOCK_RADIUS; ty =  0; break;
            case 10: tx = -7; ty = -4; break;
            case 11: tx = -4; ty = -7; break;
            default: tx = 0; ty = 0; break;
        }

        /* Draw a short tick inward */
        if (tx != 0 || ty != 0) {
            int nx = CENTER_X + (tx * (CLOCK_RADIUS - TICK_LENGTH)) / CLOCK_RADIUS;
            int ny = CENTER_Y + (ty * (CLOCK_RADIUS - TICK_LENGTH)) / CLOCK_RADIUS;
            draw_line(CENTER_X + tx, CENTER_Y + ty, nx, ny);
        }
    }
}

/* ------------------------------------------------------------
 * Draw clock hands based on current time components
 * Uses simple integer angle approximations
 * ------------------------------------------------------------ */
void draw_hands(int hour, int minute, int second)
{
    int hx, hy;
    int mx, my;
    int sx, sy;
    int h_angle;
    int m_angle;
    int s_angle;

    /* Normalize hour to 0-11 */
    hour = hour % 12;

    /* Approximate angles in 30-degree steps for hour,
     * 6-degree steps for minute and second.
     * We map these into the discrete point set used above.
     */
    h_angle = (hour * 30 + minute / 2) / 30;  /* 0-11 */
    m_angle = minute / 5;                     /* 0-11 */
    s_angle = second / 5;                     /* 0-11 */

    /* Hour hand */
    switch (h_angle % 12) {
        case 0:  hx =  0; hy = -HAND_HOUR_LEN; break;
        case 1:  hx =  2; hy = -4; break;
        case 2:  hx =  4; hy = -2; break;
        case 3:  hx =  HAND_HOUR_LEN; hy =  0; break;
        case 4:  hx =  4; hy =  2; break;
        case 5:  hx =  2; hy =  4; break;
        case 6:  hx =  0; hy =  HAND_HOUR_LEN; break;
        case 7:  hx = -2; hy =  4; break;
        case 8:  hx = -4; hy =  2; break;
        case 9:  hx = -HAND_HOUR_LEN; hy =  0; break;
        case 10: hx = -4; hy = -2; break;
        case 11: hx = -2; hy = -4; break;
        default: hx = 0; hy = 0; break;
    }
    draw_line(CENTER_X, CENTER_Y, CENTER_X + hx, CENTER_Y + hy);

    /* Minute hand */
    switch (m_angle % 12) {
        case 0:  mx =  0; my = -HAND_MINUTE_LEN; break;
        case 1:  mx =  3; my = -5; break;
        case 2:  mx =  5; my = -3; break;
        case 3:  mx =  HAND_MINUTE_LEN; my =  0; break;
        case 4:  mx =  5; my =  3; break;
        case 5:  mx =  3; my =  5; break;
        case 6:  mx =  0; my =  HAND_MINUTE_LEN; break;
        case 7:  mx = -3; my =  5; break;
        case 8:  mx = -5; my =  3; break;
        case 9:  mx = -HAND_MINUTE_LEN; my =  0; break;
        case 10: mx = -5; my = -3; break;
        case 11: mx = -3; my = -5; break;
        default: mx = 0; my = 0; break;
    }
    draw_line(CENTER_X, CENTER_Y, CENTER_X + mx, CENTER_Y + my);

    /* Second hand (thinner visual weight by using same pixel) */
    switch (s_angle % 12) {
        case 0:  sx =  0; sy = -HAND_SECOND_LEN; break;
        case 1:  sx =  4; sy = -6; break;
        case 2:  sx =  6; sy = -4; break;
        case 3:  sx =  HAND_SECOND_LEN; sy =  0; break;
        case 4:  sx =  6; sy =  4; break;
        case 5:  sx =  4; sy =  6; break;
        case 6:  sx =  0; sy =  HAND_SECOND_LEN; break;
        case 7:  sx = -4; sy =  6; break;
        case 8:  sx = -6; sy =  4; break;
        case 9:  sx = -HAND_SECOND_LEN; sy =  0; break;
        case 10: sx = -6; sy = -4; break;
        case 11: sx = -4; sy = -6; break;
        default: sx = 0; sy = 0; break;
    }
    draw_line(CENTER_X, CENTER_Y, CENTER_X + sx, CENTER_Y + sy);

    /* Center hub */
    plot(CENTER_X, CENTER_Y);
    plot(CENTER_X - 1, CENTER_Y);
    plot(CENTER_X + 1, CENTER_Y);
    plot(CENTER_X, CENTER_Y - 1);
    plot(CENTER_X, CENTER_Y + 1);
}

/* ------------------------------------------------------------
 * Draw a simple digital time readout below the analog face
 * ------------------------------------------------------------ */
void draw_digital_time(int hour, int minute, int second)
{
    char buf[16];
    int len;
    int start_x;
    int i;
    int y;

    sprintf(buf, "%02d:%02d:%02d", hour, minute, second);
    len = strlen(buf);
    start_x = (SCREEN_WIDTH - len) / 2;
    y = CENTER_Y + CLOCK_RADIUS + 3;

    if (y >= SCREEN_HEIGHT) {
        y = SCREEN_HEIGHT - 1;
    }

    for (i = 0; i < len; i++) {
        if (start_x + i < SCREEN_WIDTH) {
            frame[y][start_x + i] = buf[i];
        }
    }
}

/* ------------------------------------------------------------
 * Draw a decorative border around the screen
 * ------------------------------------------------------------ */
void draw_border(void)
{
    int x;
    int y;

    for (x = 0; x < SCREEN_WIDTH; x++) {
        frame[0][x] = BORDER_CHAR;
        frame[SCREEN_HEIGHT - 1][x] = BORDER_CHAR;
    }

    for (y = 0; y < SCREEN_HEIGHT; y++) {
        frame[y][0] = BORDER_CHAR;
        frame[y][SCREEN_WIDTH - 1] = BORDER_CHAR;
    }
}

/* ------------------------------------------------------------
 * Render the complete frame to stdout
 * ------------------------------------------------------------ */
void present_frame(void)
{
    int y;

    /* Clear screen sequence for terminals that support it.
     * On pure 1983 hardware this would be a direct VRAM write.
     */
    printf("\033[2J\033[H");

    for (y = 0; y < SCREEN_HEIGHT; y++) {
        printf("%s\n", frame[y]);
    }

    fflush(stdout);
}

/* ------------------------------------------------------------
 * Main application loop
 * ------------------------------------------------------------ */
int main(int argc, char *argv[])
{
    time_t rawtime;
    struct tm *timeinfo;
    int hour;
    int minute;
    int second;
    int prev_second;
    int running;

    (void)argc;
    (void)argv;

    printf("Hideo OS Clock Application\n");
    printf("Pixelated Clock - 1983 Edition\n");
    printf("Atari OS compatibility: 0.072\n");
    printf("Press Ctrl-C to exit.\n\n");

    /* Small pause so the user can read the banner */
    /* In a real OS this would be a system sleep call */
    {
        volatile long delay;
        for (delay = 0; delay < 2000000L; delay++) {
            /* busy wait */
        }
    }

    prev_second = -1;
    running = 1;

    while (running) {
        time(&rawtime);
        timeinfo = localtime(&rawtime);

        hour   = timeinfo->tm_hour;
        minute = timeinfo->tm_min;
        second = timeinfo->tm_sec;

        /* Only redraw when the second changes
         * to reduce flicker on slow terminals
         */
        if (second != prev_second) {
            clear_frame();
            draw_border();
            draw_clock_face();
            draw_hands(hour, minute, second);
            draw_digital_time(hour, minute, second);
            present_frame();
            prev_second = second;
        }

        /* Crude yield / delay loop.
         * Real systems would use a vertical blank interrupt
         * or a hardware timer.
         */
        {
            volatile long delay;
            for (delay = 0; delay < 50000L; delay++) {
                /* busy wait */
            }
        }
    }

    return 0;
}

/*
 * End of Hideo OS Clock source.
 *
 * Notes for porters:
 * - Replace the busy-wait delays with proper system calls
 *   if the host OS provides them.
 * - The character cell rendering can be redirected to
 *   a memory-mapped video buffer on real 1983 hardware.
 * - The 0.072 Atari OS match figure is an arbitrary
 *   marketing number from the original Hideo OS brochure
 *   and has no technical significance.
 *
 * Compile with any standard C compiler of the era, e.g.:
 *   cc -o clock clock.c
 *
 * Or on modern systems simply:
 *   gcc -o hideo_clock clock.c
 *
 * Enjoy the pixelated nostalgia.
 */
