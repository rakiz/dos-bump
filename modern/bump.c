#include "video.h"
#include "build/map4_raw.h"
#include <math.h>
#include <string.h>

int main(void)
{
    if (InitMode13h() < 0) return 1;

    /* palette : tout noir, puis degrade de 0 a 82 */
    int i;
    for (i = 0; i < 256; i++) SetColor(i, 0, 0, 0);
    Fadepalette(0, 0,0,0, 82, 24,53,44);

    /* MAP4.RAW = 4 octets d'entete + 320x200 octets bruts */
    static byte vbuf[320*200], vtmp[320*200];
    memcpy(vbuf, MAP4_RAW + 4, 320*200);  /* on saute l'entete */
    memset(vtmp, 0, sizeof vtmp);

    /* la lumiere se balade selon la trajectoire courante */
    int x=0, y=0, dx=5, dy=3;
    int traj = 0;
    double t = 0.0;
    static const double PI = 3.14159265358979;

    /* timestep fixe au rythme VGA d'origine (~70 Hz), decouple du refresh ecran */
    const double TICK_MS = 1000.0 / 70.0;
    Uint64 freq = SDL_GetPerformanceFrequency();
    Uint64 last = SDL_GetPerformanceCounter();
    double accum = 0.0;

    while (!VideoQuit()) {
        VideoHandleEvents();

        { Uint64 now = SDL_GetPerformanceCounter();
          accum += (double)(now - last) * 1000.0 / (double)freq;
          last = now;
          if (accum > TICK_MS * 5) accum = TICK_MS * 5;  /* evite le spiral of death */
        }

        while (!VideoQuit() && !VideoPaused() && accum >= TICK_MS) {
            accum -= TICK_MS;
            if (VideoReset())    { x=0; y=0; dx=5; dy=3; t=0.0; }
            if (VideoNextTraj()) { traj = (traj + 1) % 4; t = 0.0; }

            switch (traj) {
            case 0: /* rebond original */
                x += dx;  if (x < -50 || x >= 370) dx = -dx;
                y += dy;  if (y < -50 || y >= 250) dy = -dy;
                break;
            case 1: /* cercle */
                x = (int)(160.0 + 190.0 * sin(t * 0.026));
                y = (int)(100.0 + 130.0 * cos(t * 0.026));
                break;
            case 2: /* lissajous 3:2 */
                x = (int)(160.0 + 190.0 * sin(t * 0.039));
                y = (int)(100.0 + 130.0 * sin(t * 0.026 + PI/2.0));
                break;
            case 3: /* FM - frequences incommensurables, se repete jamais */
                x = (int)(160.0 + 190.0 * sin(t * 0.031 + 1.5 * sin(t * 0.007)));
                y = (int)(100.0 + 130.0 * sin(t * 0.019 + 1.5 * sin(t * 0.011)));
                break;
            }
            t += 1.0;
            Bump(vbuf, vtmp, x, y);
        }

        Copy2Screen(vtmp);
    }

    CloseMode();
    return 0;
}
