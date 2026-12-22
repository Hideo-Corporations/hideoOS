/*
 * Hideo OS – Pixelated Purple-to-Cyan Logo (1974–1984 style)
 * Compile: gcc -o hideo_logo hideo_logo.c `sdl2-config --cflags --libs`
 * Run:     ./hideo_logo
 */

#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#define WINDOW_W   640
#define WINDOW_H   480
#define PIXEL_SIZE 8          /* each "logical" pixel is 8×8 real pixels */

/* Logical logo size (in big pixels) */
#define LOGO_W  32
#define LOGO_H  24

/* Simple 1-bit mask for a chunky "H" (1 = on, 0 = off) */
static const uint8_t logo_mask[LOGO_H][LOGO_W] = {
    /* 0 */ {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    /* 1 */ {0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0},
    /* 2 */ {0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0},
    /* 3 */ {0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0},
    /* 4 */ {0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0},
    /* 5 */ {0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0},
    /* 6 */ {0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0},
    /* 7 */ {0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0},
    /* 8 */ {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0},
    /* 9 */ {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0},
    /*10 */ {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0},
    /*11 */ {0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0},
    /*12 */ {0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0},
    /*13 */ {0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0},
    /*14 */ {0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0},
    /*15 */ {0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0},
    /*16 */ {0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0},
    /*17 */ {0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0},
    /*18 */ {0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0},
    /*19 */ {0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0},
    /*20 */ {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    /*21 */ {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    /*22 */ {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    /*23 */ {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
};

/* Linear interpolation between two colours */
static void lerp_color(Uint8 r1, Uint8 g1, Uint8 b1,
                       Uint8 r2, Uint8 g2, Uint8 b2,
                       float t,
                       Uint8 *r, Uint8 *g, Uint8 *b)
{
    *r = (Uint8)(r1 + t * (r2 - r1));
    *g = (Uint8)(g1 + t * (g2 - g1));
    *b = (Uint8)(b1 + t * (b2 - b1));
}

int main(int argc, char *argv[])
{
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *win = SDL_CreateWindow(
        "Hideo OS – 1974-1984 Pixel Logo",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WINDOW_W, WINDOW_H,
        SDL_WINDOW_SHOWN);

    if (!win) {
        fprintf(stderr, "Could not create window: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
    if (!ren) {
        fprintf(stderr, "Could not create renderer: %s\n", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }

    /* Centre the logo */
    int offset_x = (WINDOW_W - LOGO_W * PIXEL_SIZE) / 2;
    int offset_y = (WINDOW_H - LOGO_H * PIXEL_SIZE) / 2;

    bool running = true;
    SDL_Event e;

    while (running) {
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT)
                running = false;
            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE)
                running = false;
        }

        /* Clear to classic black */
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
        SDL_RenderClear(ren);

        /* Draw the pixelated logo with purple → cyan vertical gradient */
        for (int y = 0; y < LOGO_H; y++) {
            float t = (float)y / (LOGO_H - 1);   /* 0 = top, 1 = bottom */

            /* Purple (top) → Cyan (bottom) */
            Uint8 r, g, b;
            lerp_color(128, 0, 192,   /* purple-ish */
                       0, 220, 220,   /* cyan */
                       t, &r, &g, &b);

            SDL_SetRenderDrawColor(ren, r, g, b, 255);

            for (int x = 0; x < LOGO_W; x++) {
                if (logo_mask[y][x]) {
                    SDL_Rect pixel = {
                        offset_x + x * PIXEL_SIZE,
                        offset_y + y * PIXEL_SIZE,
                        PIXEL_SIZE,
                        PIXEL_SIZE
                    };
                    SDL_RenderFillRect(ren, &pixel);
                }
            }
        }

        SDL_RenderPresent(ren);
        SDL_Delay(16);   /* \~60 fps */
    }

    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
