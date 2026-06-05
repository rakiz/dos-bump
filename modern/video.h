/* video.h — couche SDL2 pour dos-bump
   remplace GFX320.ASM (SetColor, WaitVbl, VSwpscr, VClrbuf) et la proc Bump_
   utilise par bump.c (320x200 fixe) et bump_hires.c (resolution quelconque) */
#ifndef VIDEO_H
#define VIDEO_H

#include <SDL.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned char  byte;
typedef unsigned short word;
typedef unsigned int   dword;

/* ---- resolution de rendu ------------------------------------------------ */
/* bump.c laisse les valeurs par defaut (320x200).
   bump_hires.c appelle SetResolution() avant InitMode13h(). */
static int _rw = 320, _rh = 200;

#ifdef __GNUC__
__attribute__((unused))
#endif
static void SetResolution(int w, int h) { _rw = w; _rh = h; }

/* ---- palette ------------------------------------------------------------ */

static uint32_t _pal[256];

static void SetColor(int i, int r, int g, int b)
{
    _pal[i] = (0xFF<<24) | ((r*255/63)<<16) | ((g*255/63)<<8) | (b*255/63);
}

static void Fadepalette(int cstart, int r1, int g1, int b1,
                        int cend,   int r2, int g2, int b2)
{
    int i, rval, gval, bval;
    for (i = cstart; i <= cend; i++) {
        rval = i * (r2-r1+1) / (cend-cstart+1);
        gval = i * (g2-g1+1) / (cend-cstart+1);
        bval = i * (b2-b1+1) / (cend-cstart+1);
        SetColor(i, rval, gval, bval);
    }
}

/* ---- bump mapping ------------------------------------------------------- */

/* traduction C de Bump_ (GFX320.ASM) — 320x200 uniquement, utilisee par bump.c */
#ifdef __GNUC__
__attribute__((unused))
#endif
static void Bump(const byte *src, byte *dst, int xlight, int ylight)
{
    const byte *s = src + 321;
    byte       *d = dst + 321;
    int i, yp = ylight;
    for (i = 198; i > 0; i--) {
        int j, xp = xlight;
        for (j = 318; j > 0; j--) {
            int nx  = (int)s[ 1] - (int)s[-1];
            int ny  = (int)s[320] - (int)s[-320];
            int abx = nx + xp;  if (abx < 0) abx = -abx;
            int bx  = 145 - abx;
            if (bx > 0) {
                int aby = ny + yp;  if (aby < 0) aby = -aby;
                int cy  = 135 - aby;
                *d = (cy > 0) ? (byte)((bx * cy) >> 8) : 0;
            } else { *d = 0; }
            d++; s++; xp--;
        }
        yp--;
        d += 2; s += 2;
    }
}

/* version haute resolution — w/h quelconques, scale = w/320.
   height_amp : amplification du relief (1=normal, 2-4=plus prononce).
   Sortie normalisee sur 0-255 : surface plate sous lumiere directe → 255.
   Pas de debordement palette (max 80M << INT_MAX meme a scale=16). */
#ifdef __GNUC__
__attribute__((unused))
#endif
static void BumpN(const byte *src, byte *dst, int w, int h, int scale,
                  int xlight, int ylight, int height_amp)
{
    int bx_t  = 145 * scale;
    int cy_t  = 135 * scale;
    int R2    = bx_t * bx_t;            /* rayon au carre — cercle de rayon bx_t */
    int cy_sc = bx_t * 1024 / cy_t;    /* normalise l'axe Y pour obtenir un cercle */

    const byte *s = src + w + 1;
    byte       *d = dst + w + 1;
    int i, yp = ylight;
    for (i = h - 2; i > 0; i--) {
        int j, xp = xlight;
        for (j = w - 2; j > 0; j--) {
            int nx = ((int)s[ 1] - (int)s[-1]) * height_amp;
            int ny = ((int)s[ w] - (int)s[-w]) * height_amp;
            int ax = nx + xp;
            int ay = ((ny + yp) * cy_sc) >> 10;   /* normalise vers l'espace X */
            int r2 = ax * ax + ay * ay;
            *d = (r2 < R2) ? (byte)((R2 - r2) * 255 / R2) : 0;
            d++; s++; xp--;
        }
        yp--;
        d += 2; s += 2;
    }
}

/* ---- SDL2 ---------------------------------------------------------------- */

static SDL_Window   *_win    = NULL;
static SDL_Renderer *_ren    = NULL;
static SDL_Texture  *_tex    = NULL;
static int           _quit   = 0;
static int           _paused = 0;
static int           _reset  = 0;

/* qualite de scaling SDL : "0" = pixel parfait (bump), "1" = bilineaire (bump_hires)
   defini avant #include "video.h" si necessaire */
#ifndef BUMP_SDL_SCALE_QUALITY
#define BUMP_SDL_SCALE_QUALITY "0"
#endif

static int InitMode13h(void)
{
    if (SDL_Init(SDL_INIT_VIDEO) < 0) return -1;
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, BUMP_SDL_SCALE_QUALITY);
    _win = SDL_CreateWindow("bump",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        _rw, _rh, 0);
    if (!_win) { SDL_Quit(); return -1; }
    _ren = SDL_CreateRenderer(_win, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!_ren) { SDL_DestroyWindow(_win); SDL_Quit(); return -1; }
    _tex = SDL_CreateTexture(_ren,
        SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, _rw, _rh);
    if (!_tex) {
        SDL_DestroyRenderer(_ren); SDL_DestroyWindow(_win); SDL_Quit(); return -1;
    }
    return 0;
}

static void CloseMode(void)
{
    SDL_DestroyTexture(_tex);
    SDL_DestroyRenderer(_ren);
    SDL_DestroyWindow(_win);
    SDL_Quit();
}

static void Copy2Screen(const byte *buf)
{
    void *px; int pitch, i;
    SDL_LockTexture(_tex, NULL, &px, &pitch);
    uint32_t *out = (uint32_t *)px;
    for (i = 0; i < _rw * _rh; i++)
        out[i] = _pal[(unsigned char)buf[i]];
    SDL_UnlockTexture(_tex);
    {
        int ww, wh;
        SDL_GetWindowSize(_win, &ww, &wh);
        SDL_Rect dst = {0, 0, ww, wh};
        SDL_RenderClear(_ren);
        SDL_RenderCopy(_ren, _tex, NULL, &dst);
        SDL_RenderPresent(_ren);
    }
}

static int _next_traj  = 0;
static int _next_map   = 0;
static int _height_amp = 4;   /* pente minimum x4, touches 5-8 : x4/x6/x8/x10 */

static int  VideoQuit(void)      { return _quit; }
static int  VideoPaused(void)    { return _paused; }
static int  VideoReset(void)     { int r = _reset;     _reset     = 0; return r; }
static int  VideoNextTraj(void)  { int r = _next_traj; _next_traj = 0; return r; }
#ifdef __GNUC__
__attribute__((unused))
#endif
static int  VideoNextMap(void)   { int r = _next_map;  _next_map  = 0; return r; }
#ifdef __GNUC__
__attribute__((unused))
#endif
static int  VideoHeightAmp(void) { return _height_amp; }

static void VideoHandleEvents(void)
{
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) { _quit = 1; return; }
        if (ev.type != SDL_KEYDOWN) continue;
        switch (ev.key.keysym.sym) {
        case SDLK_ESCAPE: case SDLK_q: _quit = 1;                           break;
        /* 1-4 : taille d'affichage */
        case SDLK_1: SDL_SetWindowSize(_win,  320,  200);                    break;
        case SDLK_2: SDL_SetWindowSize(_win,  640,  400);                    break;
        case SDLK_3: SDL_SetWindowSize(_win,  960,  600);                    break;
        case SDLK_4: SDL_SetWindowSize(_win, 1280,  800);                    break;
        /* 5-8 : amplification du relief x4 / x6 / x8 / x10 */
        case SDLK_5: _height_amp =  4;                                       break;
        case SDLK_6: _height_amp =  6;                                       break;
        case SDLK_7: _height_amp =  8;                                       break;
        case SDLK_8: _height_amp = 10;                                       break;
        case SDLK_p:          _paused    ^= 1;                               break;
        case SDLK_r:          _reset      = 1;                               break;
        case SDLK_SPACE:      _next_traj  = 1;                               break;
        case SDLK_TAB:        _next_map   = 1;                               break;
        }
    }
}

#endif /* VIDEO_H */
