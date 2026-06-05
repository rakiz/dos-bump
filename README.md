# dos-bump

A bump-mapping demo for DOS, written in 1997 as part of the French demoscene group **K!Prod** / **DefCoN Mag**.

It takes a 320×200 grayscale height map and lights it in real time with a moving point light that bounces around the screen. Runs in VGA Mode 13h (320×200, 256 colors).

## Running

You need [DOSBox](https://www.dosbox.com/) (or any DOS emulator):

```
dosbox BUMP.EXE
```

Press any key to quit.

## Building

You need:
- [Turbo Assembler (TASM)](https://en.wikipedia.org/wiki/Turbo_Assembler) — `tasmx`
- [Watcom C/C++ 386](https://en.wikipedia.org/wiki/Watcom_C/C%2B%2B) — `wcl386`
- [4DOS](https://en.wikipedia.org/wiki/4DOS) or TakeCommand (for `.BTM` scripts)

```
MK
```

## How it works

- **Height map** — `MAP4.RAW` is a raw 320×200 8-bit image where each byte is a height value
- **Surface normals** — for each pixel, the gradient is approximated from its four neighbours: `nx = map[x+1,y] − map[x−1,y]`, `ny = map[x,y+1] − map[x,y−1]`
- **Diffuse lighting** — the contribution from the X axis is `bx = 145 − |nx + (xlight − column)|`; same idea for Y with `cy = 135 − |ny + (ylight − row)|`; final brightness is `(bx × cy) >> 8`
- **Moving light** — the light bounces diagonally across the screen (±50 pixels off-screen allowed), giving the surface a constantly shifting illumination
- **Palette** — a gradient from black (index 0) to a warm brownish-green (index 82) maps the brightness output; the bump algorithm produces values in the 0–76 range which falls neatly within this gradient

## Files

| File | Description |
|---|---|
| `VGA.C` | Main loop — init, light animation, display |
| `GFX320.ASM` | Video library — SetColor, WaitVbl, VSwpscr, VClrbuf, **Bump** |
| `GFX320.H` | Interface C vers GFX320.ASM + Fadepalette |
| `GIF.C` | Chargement GIF/PCX (utilitaire, non utilisé dans cette démo) |
| `TYPE.H` | Typedefs de base (byte, word, dword) |
| `MAP4.RAW` | Height map brute 320×200 (4 octets d'entête + 64000 octets) |
| `MK.BTM` | Script de compilation |
| `BUMP.EXE` | Binaire DOS pré-compilé |

## Modern port (Mac / Windows / Linux)

A native SDL2 port lives in [`modern/`](modern/). Same behavior as the original — same algorithm, same palette, same bouncing light.

```bash
cd modern
make               # requires SDL2 (brew install sdl2 / apt install libsdl2-dev)
./build/bump
```

| Key | Action |
|---|---|
| `1` `2` `3` `4` | Zoom ×1 ×2 ×3 ×4 |
| `P` | Pause / resume |
| `R` | Reset light position |
| `Q` / `Escape` | Quit |

## Credits

- Code: **ArraKiS / K!Prod**
- First used in **DefCoN #1**, June 1997

## License

MIT — see [LICENSE](LICENSE).
