/* bump_hires.c — bump mapping haute resolution, chargement PNG au runtime
   resolution : detecte la taille max de l'ecran (cap 4x = 1280x800)
   usage : bump_hires [map1.png ...]   (sans arg : scanne le repertoire du binaire)

   Touches :
     Tab       map suivante            Espace   trajectoire suivante
     P         pause                   R        reset position lumiere
     5/6/7/8   relief x1/x2/x3/x4     1/2/3/4  dezoom (320 / 640 / 960 / 1280)
     Q / Esc   quitter                                                            */

#define BUMP_SDL_SCALE_QUALITY "1"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "video.h"
#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_MAPS 16
#define MAX_SCALE 4   /* fenetre max 1280x800 */


static void resize_bilinear(const unsigned char *src, int sw, int sh,
                             byte *dst, int dw, int dh)
{
    int x, y;
    for (y = 0; y < dh; y++) {
        for (x = 0; x < dw; x++) {
            float fx  = x * (sw - 1) / (float)(dw - 1);
            float fy  = y * (sh - 1) / (float)(dh - 1);
            int   ix  = (int)fx,  iy  = (int)fy;
            float dx  = fx - ix,  dy  = fy - iy;
            int   ix1 = (ix + 1 < sw) ? ix + 1 : ix;
            int   iy1 = (iy + 1 < sh) ? iy + 1 : iy;
            float v   = src[iy  * sw + ix ] * (1-dx) * (1-dy)
                      + src[iy  * sw + ix1] *    dx  * (1-dy)
                      + src[iy1 * sw + ix ] * (1-dx) *    dy
                      + src[iy1 * sw + ix1] *    dx  *    dy;
            dst[y * dw + x] = (byte)v;
        }
    }
}

static int load_map(const char *path, byte *dst, int dw, int dh)
{
    int w, h, c;
    unsigned char *data = stbi_load(path, &w, &h, &c, 1);
    if (!data) { fprintf(stderr, "impossible de charger : %s\n", path); return -1; }
    resize_bilinear(data, w, h, dst, dw, dh);
    stbi_image_free(data);
    return 0;
}

static int cmp_str(const void *a, const void *b)
{
    return strcmp(*(const char **)a, *(const char **)b);
}

static const char *bin_dir(const char *argv0)
{
    static char dir[512];
    strncpy(dir, argv0, sizeof dir - 1);
    dir[sizeof dir - 1] = '\0';
    char *slash = strrchr(dir, '/');
    if (slash && slash != dir) { *slash = '\0'; return dir; }
    return ".";
}

static const char *map_basename(const char *path)
{
    const char *s = strrchr(path, '/');
    s = s ? s + 1 : path;
    static char buf[64];
    strncpy(buf, s, sizeof buf - 1);
    buf[sizeof buf - 1] = '\0';
    char *dot = strrchr(buf, '.');
    if (dot) *dot = '\0';
    return buf;
}

static void set_map_title(const char *path, int idx, int total)
{
    char title[80];
    snprintf(title, sizeof title, "%s  [%d/%d]", map_basename(path), idx + 1, total);
    SDL_SetWindowTitle(_win, title);
}

static int scan_png(const char *dir, char paths[MAX_MAPS][256])
{
    DIR *d = opendir(dir);
    if (!d) return 0;
    int n = 0;
    struct dirent *e;
    while ((e = readdir(d)) && n < MAX_MAPS) {
        const char *name = e->d_name;
        size_t len = strlen(name);
        if (len > 4 && (strcmp(name + len - 4, ".png") == 0
                     || strcmp(name + len - 4, ".PNG") == 0)) {
            snprintf(paths[n++], 256, "%s/%s", dir, name);
        }
    }
    closedir(d);
    const char *ptrs[MAX_MAPS];
    int i;
    for (i = 0; i < n; i++) ptrs[i] = paths[i];
    qsort(ptrs, n, sizeof *ptrs, cmp_str);
    char tmp[MAX_MAPS][256];
    for (i = 0; i < n; i++) strncpy(tmp[i], ptrs[i], 255);
    for (i = 0; i < n; i++) strncpy(paths[i], tmp[i], 255);
    return n;
}

int main(int argc, char **argv)
{
    /* detecte la resolution logique de l'ecran, cap a MAX_SCALE */
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Rect bounds;
    SDL_GetDisplayBounds(0, &bounds);
    SDL_Quit();

    int scale = 1;
    while (scale < MAX_SCALE
           && 320 * (scale + 1) <= bounds.w
           && 200 * (scale + 1) <= bounds.h) scale++;
    int rw = 320 * scale, rh = 200 * scale;
    SetResolution(rw, rh);

    static char   scanned[MAX_MAPS][256];
    const char   *files[MAX_MAPS];
    int           nmaps, i;

    if (argc >= 2) {
        nmaps = (argc - 1 < MAX_MAPS) ? argc - 1 : MAX_MAPS;
        for (i = 0; i < nmaps; i++) files[i] = argv[i + 1];
    } else {
        nmaps = scan_png(bin_dir(argv[0]), scanned);
        for (i = 0; i < nmaps; i++) files[i] = scanned[i];
        if (nmaps == 0) {
            fprintf(stderr, "aucun .png trouve dans %s\n"
                            "usage: bump_hires map1.png [map2.png ...]\n",
                            bin_dir(argv[0]));
            return 1;
        }
    }

    /* touches */
    printf("\n"
           "  bump_hires  %dx%d (scale %dx)  —  %d map(s)\n"
           "\n"
           "  Tab       map suivante          Espace   trajectoire suivante\n"
           "  P         pause                 R        reset lumiere\n"
           "  5/6/7/8   relief x4/x6/x8/x10   1/2/3/4  dezoom\n"
           "  Q / Esc   quitter\n"
           "\n",
           rw, rh, scale, nmaps);

    printf("  maps charges :\n");
    for (i = 0; i < nmaps; i++)
        printf("    [%d] %s\n", i + 1, files[i]);
    printf("\n");

    if (InitMode13h() < 0) return 1;
    set_map_title(files[0], 0, nmaps);

    /* palette complete 0-255 : BumpN normalise sa sortie sur 0-255 */
    for (i = 0; i < 256; i++) SetColor(i, 0, 0, 0);
    Fadepalette(0, 0,0,0, 255, 24,53,44);

    byte **maps = malloc(nmaps * sizeof *maps);
    if (!maps) { CloseMode(); return 1; }
    for (i = 0; i < nmaps; i++) {
        maps[i] = malloc(rw * rh);
        if (!maps[i] || load_map(files[i], maps[i], rw, rh) < 0) {
            CloseMode(); return 1;
        }
    }

    byte *vtmp = calloc(rw * rh, 1);
    if (!vtmp) { CloseMode(); return 1; }

    int    cur_map   = 0;
    int    x = 0, y = 0, dx = 2 * scale, dy = 1 * scale;
    int    traj = 0;
    double t = 0.0;
    static const double PI = 3.14159265358979;

    const double TICK_MS  = 1000.0 / 70.0;
    Uint64 freq_cnt = SDL_GetPerformanceFrequency();
    Uint64 last     = SDL_GetPerformanceCounter();
    double accum    = 0.0;

    while (!VideoQuit()) {
        VideoHandleEvents();

        { Uint64 now = SDL_GetPerformanceCounter();
          accum += (double)(now - last) * 1000.0 / (double)freq_cnt;
          last   = now;
          if (accum > TICK_MS * 5) accum = TICK_MS * 5;
        }

        while (!VideoQuit() && !VideoPaused() && accum >= TICK_MS) {
            accum -= TICK_MS;
            if (VideoReset())    { x=0; y=0; dx=2*scale; dy=1*scale; t=0.0; }
            if (VideoNextTraj()) { traj    = (traj    + 1) % 4; t = 0.0; }
            if (VideoNextMap())  { cur_map = (cur_map + 1) % nmaps; set_map_title(files[cur_map], cur_map, nmaps); }

            double cx = rw * 0.5,  cy = rh * 0.5;
            double rx = rw * 0.59, ry = rh * 0.65;

            switch (traj) {
            case 0:
                x += dx;  if (x < -rw/6 || x >= rw + rw/6) dx = -dx;
                y += dy;  if (y < -rh/6 || y >= rh + rh/6) dy = -dy;
                break;
            case 1:
                x = (int)(cx + rx * sin(t * 0.009));
                y = (int)(cy + ry * cos(t * 0.009));
                break;
            case 2:
                x = (int)(cx + rx * sin(t * 0.013));
                y = (int)(cy + ry * sin(t * 0.009 + PI/2.0));
                break;
            case 3:
                x = (int)(cx + rx * sin(t * 0.011 + 1.5 * sin(t * 0.003)));
                y = (int)(cy + ry * sin(t * 0.007 + 1.5 * sin(t * 0.004)));
                break;
            }
            t += 1.0;
            BumpN(maps[cur_map], vtmp, rw, rh, scale, x, y, VideoHeightAmp());
        }

        Copy2Screen(vtmp);
    }

    CloseMode();
    free(vtmp);
    for (i = 0; i < nmaps; i++) free(maps[i]);
    free(maps);
    return 0;
}
