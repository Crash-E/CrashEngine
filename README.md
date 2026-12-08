# Crash Engine

A C++ / DirectX 12 engine built for the engine programming course of the **Master in Advanced Programming for AAA Video Games** at UPC School. This first version is a 3D quad and texture viewer with a dockable ImGui editor.

**GitHub:** https://github.com/Crash-E/CrashEngine

![Editor](Docs/editor.png)

## How to run

1. Download the latest zip from the [Releases page](https://github.com/Crash-E/CrashEngine/releases) and extract it.
2. Run `CrashEngine/CrashEngine.exe`.

Keep the exe next to `QuadVS.cso`, `QuadPS.cso` and the `Assets` folder.

**Requirements:** Windows 10/11 (64-bit) and a GPU with DirectX 12 (feature level 12_0).

## Controls

| Input | Action |
|---|---|
| Right mouse + move | Free look |
| Right mouse + W / A / S / D | Move forward / left / back / right |
| Right mouse + E / Q | Move up / down |
| Shift (while moving) | Double movement speed |
| Mouse wheel | Zoom in / out |
| Alt + left mouse | Orbit around the quad |
| F | Focus the camera on the quad |
| Arrow keys | Rotate the camera |

**Loading a texture:** put the file in `Assets/`, type its name in **Quad → Texture → File**, and press Enter or **Load**. The **Dog** and **Test** buttons load the two included textures.

## Assignment requirements

- [x] Release build with only the files needed to run (exe, compiled shaders, textures)
- [x] Texture loaded automatically at start, on a 3D quad at the world origin
- [x] Grid and axis at the origin
- [x] Unity-like camera controls:
  - [x] Right click: WASD movement and free look
  - [x] Mouse wheel zoom
  - [x] Alt + left click orbit
  - [x] F to focus
  - [x] Shift doubles movement speed
- [x] ImGui options for:
  - [x] Frames per second (**View → Timers**)
  - [x] Show / hide grid and axis (**View → Quad → Debug draw**)
  - [x] Wrap + Bilinear, Clamp + Bilinear, Wrap + Point, Clamp + Point (**View → Quad → Texture → Sampler**)
- [x] Textures use mipmaps, with mip filtering under bilinear sampling
- [x] Mipmaps generated with DirectXTex for textures that have none
- [x] No deformation when the window's aspect ratio changes

![Texture](Docs/texture.png)

## Additional features

**Main menu**
- **View** and **Help** menus, built automatically from the panels each module registers

**Console**
- Engine log with a Clear button

**Editor info**
- **Hardware:** CPU cores, RAM, GPU name, VRAM total / budget / in use
- **About:** engine info, libraries and licence

**Configuration**
- **Renderer:** background colour, VSync, back buffer info
- **Timers:** FPS and frame time stats and graphs, play / pause / single-frame step, time scale with presets, frame limiter with presets
- **Camera:** field of view, near / far planes, move speed, Shift boost, zoom speed, arrow-key turn speed, mouse sensitivity, invert Y, position, focus and reset buttons
- **Window Options:** windowed / borderless / fullscreen, custom resolution and presets (720p, 900p, 1080p)

**Properties**
- **Quad:** runtime texture loading by file name (DDS, TGA, PNG, JPG) with size and mip info, sampler selection, tint, UV tiling and offset, position / rotation / scale, grid and axis toggles

![Camera](Docs/camera.png)

## Notes for the teachers

- **Module architecture:** `Application` owns a list of modules (timer, input, renderer, resources, descriptors, samplers, camera, quad, editor). `init`, `update` and `render` run in order, and `cleanUp` runs in reverse.
- **Editor panels:** any module can expose a panel by overriding `getName()` and `drawEditor()`. `EditorModule` collects them at startup and adds them to the View menu, so new modules get a panel without changes to the editor.
- **Requirement 5 is split across two panels:** the FPS is in **Timers**, and the grid / axis toggles and samplers are in **Quad**. Both open from the **View** menu.
- **Quad UVs** go from -0.2 to 1.2, like the reference image, so the difference between wrap and clamp is visible at the edges.
- **Textures** load from `Assets/` relative to the exe. Uncompressed textures without mipmaps get them generated with DirectXTex.
- **Debug builds** enable the D3D12 debug layer and break on warnings. On exit, `ReportLiveObjects` reports no live D3D12 / DXGI objects.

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
