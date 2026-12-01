3D Polygon Mesh Viewer & Shading Simulator
==========================================

Overview
--------
Interactive educational OpenGL/GLUT application for learning 3D computer graphics,
geometry representation, transformations, and 2D/3D projections.
Includes:
- 5 Custom 3D polygon meshes: Cube, Pyramid, Sphere, Human Figure, Cylinder.
- Visual step-by-step mesh build demonstration (Vertices -> Edges -> Faces -> Solid) with Euler characteristic check (V - E + F).
- Exploded polygon view showing individual face elements.
- Face normal vectors and vertex index labels.
- 2D Projection Panel: Real-time CPU-computed 2D projection with interactive parameter control.
- 11 Classic Projections:
    * Orthographic (Front, Top, Side)
    * Axonometric (Isometric, Dimetric, Trimetric)
    * Oblique (Cavalier 45 deg / L=1.0, Cabinet 63.4 deg / L=0.5)
    * Perspective (1-Point, 2-Point, 3-Point)
- Projection Gallery: Full-window simultaneous view of all 11 projections.
- Complete 3D Transformations: Translation, Scaling, Rotation, Reflection, Shearing (6 axes: XY, XZ, YX, YZ, ZX, ZY), and Composite accumulation.
- Real-time mathematical matrix displays in standard row form and sample vertex mapping.
- Interactive mouse buttons, hover effects, orbit, panning, zooming, and right-click context menu.

Works on macOS (Terminal + Makefile), Linux, and Windows (Code::Blocks + MinGW or mingw32-make).


================================================================================
Windows — Code::Blocks / MinGW
================================================================================

Requirements
------------
- Code::Blocks with MinGW (GCC 8.1.0 or newer)
- freeglut (headers in include/GL, libraries in lib/, and DLLs in bin/)

Steps
-----
1. Open ComputerGraphicsLab.cbp in Code::Blocks.
2. Build (Ctrl+F9), then Run (Ctrl+F10).

Or build via command line:
   mingw32-make
   bin\ComputerGraphicsLab.exe


================================================================================
macOS / Linux — BUILD AND RUN
================================================================================

Requirements
------------
- macOS: Xcode Command Line Tools (xcode-select --install)
- Linux: g++, freeglut3-dev, libgl1-mesa-dev, libglu1-mesa-dev

Quick start:
   chmod +x build-mac.sh
   ./build-mac.sh --run

Or using make directly:
   make
   make run


================================================================================
Controls Reference
================================================================================

Five Objects
------------
1                 Cube
2                 Pyramid
3                 Sphere (uses coarse 8x12 mesh during build demo, fine 16x24 in normal view)
4                 3D Human Figure
5                 Cylinder (16 slices, triangulated quads, triangle-fan end caps)

Mesh Join Demo & Geometry Inspection
------------------------------------
B                 Toggle step-by-step Mesh Build Demonstration
Enter             Pause or resume auto-play in build mode
. / >             Step forward one step
, / <             Step backward one step
Arrow Left/Right  Step backward / forward while in build mode
E                 Toggle Exploded polygon view
[ / ]             Decrease / increase explode distance
N                 Toggle face normal vectors (yellow/green lines with tips)
L                 Toggle vertex index labels (automatically hidden if > 80 vertices)

Projections & 2D View
---------------------
P                 Cycle projection forward (Shift+P or lowercase p to cycle backward)
K                 Toggle full-window Projection Gallery (view all 11 projections at once)
Mouse Drag in 2D  Adjust projection parameters:
                  - Oblique: adjust receding angle
                  - Perspective: adjust focal / center-of-projection distance d
                  - Dimetric / Trimetric: adjust rotation angles

3D Transformations
------------------
G                 Translation mode
C                 Scaling mode
R                 Rotation mode
F                 Reflection mode (YZ, XZ, XY)
H                 Shearing mode (XY, XZ, YX, YZ, ZX, ZY)
M                 Toggle composite transformation mode (accumulate matrices)
V                 View / Inspect mode
X / Y / Z         Select active coordinate axis
+ / -             Increase / decrease active transformation value
Tab (in shear)    Cycle shear component (XY, XZ, YX, YZ, ZX, ZY)
Ctrl + Left Drag  Adjust active transformation horizontally with mouse drag

Mouse & Camera
--------------
Left drag in 3D   Orbit camera view
Shift + Left drag Pan camera view
Mouse wheel       Zoom in / out (Windows / freeglut)
Page Up / Down    Zoom in / out (macOS / cross-platform)
Space             Toggle auto-rotation
0                 Reset all transformations, camera, and modes
F1                Toggle Controls Help overlay
Esc               Close help overlay / exit gallery / exit build demo / exit app
Right click       Full context menu (Objects, Transformations, Projections, Display, Demo, Reset)
Left click        Click on-screen buttons (with hover highlights)


================================================================================
Project Files
================================================================================
main.cpp                 Application entry, UI layout, events, 3D viewport, toolbar
objects.cpp / .h         Mesh definitions (Cube, Pyramid, Sphere, Human, Cylinder),
                         mesh build-up animation, normals, labels, exploded view
transformations.cpp / .h 4x4 matrix math, transformations (translate, scale, rotate,
                         reflect, shear, composite)
projections.cpp / .h     CPU-computed 2D projections (Orthographic, Axonometric, Oblique,
                         Perspective), 2D panel drawing, and 11-projection gallery
mac_drawable.mm / .h     macOS Retina backing pixel helpers
ComputerGraphicsLab.cbp  Code::Blocks project file
Makefile                 Cross-platform Makefile for macOS, Linux, and Windows MinGW
build-mac.sh             macOS helper build script
README.txt               This documentation file
