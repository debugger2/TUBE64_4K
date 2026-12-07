![logo](https://user-images.githubusercontent.com/88702500/131208084-aa793cc4-2f1c-48a4-8819-586c376180df.png)

![s5_result](https://user-images.githubusercontent.com/88702500/131208173-4758d8b1-0629-48b9-a53e-1b4c90115a90.png)

64-bit version of DOS game Tube (Bullfrog, 1994)

For detailed description please, see my previous repository: https://github.com/rep-stosw/tube-game-dos

Releases for Windows and Linux: https://github.com/rep-stosw/tube64/tree/main/Tube64/bin

Gameplay: https://www.youtube.com/watch?v=dgaLhOj14e8

Play game in browser: https://clobberasm.itch.io/tube

Tech discussion: https://gamedev.ru/flame/forum/?id=262348&page=8&m=5430353#m119

---

## Hi-res edition (branch `feature/hires-renderer`)

This fork renders the game natively at high resolutions (1080p, 1440p, 4K) instead of upscaling the 320x200 picture.

![hires](docs/hires-2560x1440.jpg)

*2560x1440, fullscreen, filtered tunnel, supersampled 3D models, soft shadows and bullet glow.*

### What is new

- **Native high-resolution tunnel.** The tunnel is re-rendered at the output resolution (up to 6x) with bilinear texture filtering, using the recovered tunnel geometry. Multi-threaded on Windows.
- **Hi-res 3D models.** Ships, enemies, obstacles, crystals and bullets are re-rasterized with sub-pixel vertices and 3x3 / 2x2 supersampling, so their edges are smooth. The HUD and 2D sprites stay pixel-art on top.
- **Fullscreen with letterboxing.** `Screen Scale: 0` in `tube.cfg` starts borderless fullscreen at the desktop resolution, F11 toggles fullscreen.
- **New starfield.** Stars are drawn at full resolution (more of them at higher resolutions), with varied size and brightness, and only on the open background, never over the tunnel.
- **Soft shadows.** Every 3D object casts a blurred shadow on the tunnel surface under it.
- **Bullet glow.** Shots light up the tunnel walls around them.
- **Longer view distance.** `Depth Stretch` in `tube.cpp` config (the last setting in `tube.cfg`): `1.44` shows the tunnel and all objects 44% further, `1.0` is the original distance. The game logic is unchanged, so enemies appear at the same game distance and only look further away (the depth is still 16-bit inside the game).
- **Hotkeys that work at any time during a game** (no `jty` code needed): `=` or numpad `+` adds a life (a heart is shown), `I` toggles invincibility (shown in the window title), `L` finishes the current level.

The window must be at least about 480x300 for the hi-res renderer; smaller windows use the original low-resolution path (without depth stretch).

The full list of changes is in [TUBE_CHANGES.MD](TUBE_CHANGES.MD).
