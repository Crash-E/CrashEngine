# Crash Engine

A C++ / DirectX 12 engine built for the engine programming course of the **Master in Advanced Programming for AAA Video Games** at UPC School.

![Editor](https://raw.githubusercontent.com/Crash-E/CrashEngine/master/Docs/editor.png)

## Download

Get the latest build from the [Releases page](https://github.com/Crash-E/CrashEngine/releases).

1. Extract the zip.
2. Run `CrashEngine/Engine.exe`.

Keep `Engine.exe` next to `QuadVS.cso`, `QuadPS.cso` and the `Assets` folder.

**Requirements:** Windows 10/11 (64-bit) and a GPU with DirectX 12 (feature level 12_0).

## Assignment requirements

- [x] Textured quad rendered with DirectX 12
- [x] Grid and axis debug drawing
- [x] Unity-style camera: right mouse + WASD / look, mouse wheel zoom, Alt + left mouse orbit, F focus, Shift speed-up
- [x] ImGui window showing FPS
- [x] ImGui toggles for the grid and axis
- [x] Four samplers: wrap / clamp, bilinear / point
- [x] Mipmap support, with mipmap generation for textures that have none
- [x] No deformation when the window is resized

## Extra features

**Editor**
- Dockable ImGui editor where each module registers its own panel
- Console with the engine log
- Hardware info (CPU, RAM, GPU, VRAM) and an About window

**Quad**
- Runtime texture loading by file name (DDS, TGA, PNG, JPG)
- Material controls: tint, UV tiling and offset
- Transform: position, rotation, scale

**Camera**
- Field of view and clip plane settings
- Move speed, Shift boost, zoom and arrow-key turn speed settings
- Mouse sensitivity and invert Y
- Arrow-key camera rotation
- Focus and reset buttons

**Timers**
- Frame time and FPS graphs
- Play, pause and single-frame step
- Time scale with presets
- Frame limiter with presets

**Renderer and window**
- Background colour and VSync toggle
- Windowed, borderless and fullscreen modes
- Resolution presets and custom size

![Texture](https://raw.githubusercontent.com/Crash-E/CrashEngine/master/Docs/texture.png)

## Controls

| Input | Action |
|---|---|
| Right mouse + move | Look around |
| Right mouse + W / A / S / D | Move forward / left / back / right |
| Right mouse + E / Q | Move up / down |
| Shift (while moving) | Move faster |
| Mouse wheel | Zoom |
| Alt + left mouse | Orbit around the quad |
| F | Focus on the quad |
| Arrow keys | Rotate the camera |

## Editor

All panels open from the top menu bar.

| Menu | Panel | Contents |
|---|---|---|
| View | Quad | Texture, sampler, material, transform, grid / axis toggles |
| View | Camera | Field of view, clip planes, speeds, mouse sensitivity, invert Y, focus / reset |
| View | Renderer | Background colour, VSync |
| View | Timers | FPS and frame time, graphs, pause / step, time scale, frame limit |
| View | Console | Engine log |
| View | Window Options | Window mode and resolution |
| Help | Hardware | CPU, RAM, GPU and VRAM info |
| Help | About | Engine info and libraries |

**FPS:** View → Timers.

**Loading a texture:** put the file in `Assets/`, type its name in Quad → Texture → File, and press Enter or **Load**.

![Camera](https://raw.githubusercontent.com/Crash-E/CrashEngine/master/Docs/camera.png)

## Building from source

1. Open `Source/Engine.sln` in **Visual Studio 2022**.
2. Select **x64** and **Debug** or **Release**.
3. Build and run. The debugging working directory is `$(SolutionDir)..\Game`.

Shaders are compiled with Shader Model 6.0.

## Third-party libraries

- [Dear ImGui](https://github.com/ocornut/imgui) (docking branch)
- [DirectXTex](https://github.com/microsoft/DirectXTex)
- [DirectX Tool Kit](https://github.com/microsoft/DirectXTK) (Keyboard, Mouse, SimpleMath)
- [debug-draw](https://github.com/glampert/debug-draw)
- [WinPixEventRuntime](https://devblogs.microsoft.com/pix/winpixeventruntime/)

Their licences are in the `Licences` folder of the release.

## Credits

- *The Starry Night* by Vincent van Gogh (1889), public domain, via [Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Van_Gogh_-_Starry_Night_-_Google_Art_Project.jpg)
- `dog.dds` provided with the course materials

## Author

Walid Nakad

## License

MIT. See [LICENCE.md](LICENCE.md).
