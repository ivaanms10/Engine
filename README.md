# Engine

A small DirectX 12 engine with an ImGui-based editor, made for the Game Engines course.
Assignment 1: a simple 3D quad and texture viewer.

- Author: Iván Morales Sánchez
- GitHub: https://github.com/ivaanms10/Engine

## How to use

Run `Engine/Engine.exe`. The texture `Game/Assets/Textures/dog.dds` is loaded at start and
shown on a quad at the origin of the world, together with a grid and an axis triad.

### Camera controls

| Input | Action |
|---|---|
| Right mouse button + mouse | Free look |
| Right mouse button + W / A / S / D | Move forward / left / backward / right |
| Right mouse button + Q / E | Move down / up |
| Hold Shift | Doubles the movement speed |
| Mouse wheel | Zoom in / out |
| Alt + left mouse button + mouse | Orbit around the quad |
| F | Focus the camera on the quad |

The camera ignores the mouse while it is over an ImGui window.

### Texture Viewer Options window

- FPS counter.
- Show grid / Show axis.
- Sampler: Linear/Wrap, Linear/Clamp, Point/Wrap and Point/Clamp.

## Additional functionality

- Extra sampler options: anisotropic filtering (16x) and Mirror / Border address modes.
- Console window that shows everything sent to `LOG`, with filter and error/warning colors.
- Configuration window: framerate and frame time graphs, window options (size, fullscreen,
  resizable, refresh rate) and hardware information (CPU, RAM, GPU, VRAM usage).
- About window (Help menu) with the engine information, libraries and license.
- Dockable ImGui windows and a main menu bar (File, View, Help).