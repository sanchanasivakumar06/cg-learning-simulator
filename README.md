# 3D Polygon Mesh Viewer & Shading Simulator (`cg-learning-simulator`)

An interactive **OpenGL (Fixed-Function Pipeline) + GLUT / FreeGLUT** educational simulator built in C++11 for exploring **3D polygon mesh topology, affine transformations, and classical 2D/3D projections**.

Every geometric transformation, mesh construction, and projection is computed explicitly on the **CPU** so students and learners can inspect the exact $4 \times 4$ matrices, vertex coordinates, Euler invariants, and visual transformation cues in real time.

---

## Features

### 1. Five Procedural 3D Polygon Meshes (`1` – `5`)
Each object is built procedurally as a custom `Mesh` (vertices, de-duplicated edges, and triangles) rather than built-in GLUT primitives:
1. **Cube** (`1`) — 8 vertices, 12 edges (18 with face diagonals), 12 triangles
2. **Pyramid** (`2`) — 5 vertices, 8/9 edges, 6 triangles
3. **Sphere** (`3`) — Parametric UV sphere (`16 x 24` in normal view; coarser `8 x 12` during the mesh build-up demo so steps can be followed easily)
4. **3D Human Figure** (`4`) — Articulated multi-part polyhedral figure
5. **Cylinder** (`5`) — Custom 16-slice cylinder with side quads split into triangles and top/bottom caps built as triangle fans around center vertices

### 2. Step-by-Step Mesh Join Demo & Topology Inspection
- **4-Phase Build Animation (`B`)**:
  - **Phase 1**: Vertices appear one by one with index labels (`v0`, `v1`, ...)
  - **Phase 2**: Edges connect existing vertices, highlighting the newest edge
  - **Phase 3**: Triangular faces fill in with distinct colors and display the active triple (e.g., `Face 5 = (v1, v5, v6)`)
  - **Phase 4**: Full shaded solid surface
  - Live **Euler Characteristic Check**: displays $V$, $E$, $F$, and $V - E + F$
- **Exploded Polygon View (`E`, `[` / `]`)**: Pushes every triangle outward along its normal so individual polygons are clearly visible
- **Face Normals (`N`)**: Renders outward-pointing surface normal vectors
- **Vertex Index Labels (`L`)**: Displays vertex IDs in 3D view (automatically skipped above 80 vertices to prevent clutter)

### 3. Interactive 3D Affine Transformations (Dual-Mesh + Visual Cues)
All transformations apply before projection and render **both** the cyan wireframe reference mesh and the orange/magenta transformed solid mesh simultaneously with 3D visual cues:
- **Translation (`G`)**: Displacement vector arrow $\vec{T} = (t_x, t_y, t_z)$ and vertex motion paths
- **Scaling (`C`)**: Radial expansion/contraction rays from the origin, determinant volume ratio $\det(M)$, uniform/per-axis toggle, and **Pulse Animation**
- **Rotation (`R`)**: 3D rotation axis line, circular angle arc, and **Auto-Spin**
- **Reflection (`F`)**: Glowing semi-transparent mirror plane ($YZ$, $XZ$, or $XY$), dotted perpendicular rays piercing the mirror, offset comparison toggle, and handedness check ($\det(M) = -1.00$)
- **Shearing (`H`)**: All 6 shear components ($sh_{xy}, sh_{xz}, sh_{yx}, sh_{yz}, sh_{zx}, sh_{zy}$), highlighted invariant stationary plane, yellow displacement vectors, volume-preservation proof ($\det(M) = 1.00$), and **Wave Animation**
- **Composite Transformations (`M`)**: Accumulates sequential transformation matrices in order (`T * R * S ...`) with a live operation log

### 4. CPU-Computed 2D Projection Panel & 11-Projection Gallery
Computed on the CPU in `projections.cpp` / `projections.h` and rendered in the right-hand **2D Projection View** with a grid, $x'/y'$ axes, mapped vertex coordinates $(x, y, z) \to (x', y')$, and the $4 \times 4$ projection matrix:
- **Orthographic**: Front ($-Z$), Top ($-Y$), Side ($-X$)
- **Axonometric**: Isometric, Dimetric, Trimetric
- **Oblique**: Cavalier ($45^\circ, L=1.0$), Cabinet ($63.4^\circ, L=0.5$)
- **Perspective**: 1-Point, 2-Point, 3-Point (with homogeneous perspective division)
- **Full-Window Gallery (`K`)**: View all **11 classical projections** side-by-side simultaneously

---

## How to Run

### Prerequisites
- **Windows**: [Code::Blocks](https://www.codeblocks.org/) with MinGW (`g++` / `mingw32-make`). Required `freeglut` headers (`include/GL/`), link libraries (`lib/`), and runtime DLL (`bin/libfreeglut.dll`) are already bundled in this repository.
- **macOS**: Xcode Command Line Tools (`xcode-select --install`) — uses system OpenGL & GLUT frameworks.
- **Linux**: `g++`, `freeglut3-dev`, `libgl1-mesa-dev`, `libglu1-mesa-dev`.

---

### Option 1: Windows — Quick Run (Pre-built Executable)
1. Clone or download this repository:
   ```bash
   git clone https://github.com/sanchanasivakumar06/cg-learning-simulator.git
   cd cg-learning-simulator
   ```
2. Double-click **`run.bat`** (or run from PowerShell / Command Prompt):
   ```powershell
   .\run.bat
   ```
   Or launch the compiled binary directly:
   ```powershell
   .\bin\ComputerGraphicsLab.exe
   ```

### Option 2: Windows — Code::Blocks IDE
1. Open **`ComputerGraphicsLab.cbp`** in Code::Blocks.
2. Press **`F9`** (Build and Run) — or **`Ctrl+F9`** to build and **`Ctrl+F10`** to run.

### Option 3: Windows — Command Line (`build.bat` or `mingw32-make`)
Using the bundled batch scripts (automatically adds `C:\Program Files\CodeBlocks\MinGW\bin` to `PATH`):
```powershell
.\build.bat
.\run.bat
```
Or manually with `g++` / `mingw32-make`:
```powershell
$env:PATH = "C:\Program Files\CodeBlocks\MinGW\bin;" + $env:PATH
mingw32-make
.\bin\ComputerGraphicsLab.exe
```

### Option 4: macOS
```bash
chmod +x build-mac.sh
./build-mac.sh --run
```
Or using `make`:
```bash
make
make run
```

### Option 5: Linux (Ubuntu / Debian)
```bash
sudo apt update
sudo apt install g++ freeglut3-dev libgl1-mesa-dev libglu1-mesa-dev
make
make run
```

---

## Controls Reference

| Key / Input | Category | Action |
| :--- | :--- | :--- |
| **`1` .. `5`** | Objects | Select Cube (`1`), Pyramid (`2`), Sphere (`3`), Human Figure (`4`), Cylinder (`5`) |
| **`W` / `S`** | Display | Toggle Wireframe / Solid shaded view |
| **`O` / `T`** | Display | Show Original only (`O`) / Original + Transformed (`T`) |
| **`E` / `[` / `]`** | Display | Toggle Exploded View (`E`) / Adjust explode distance (`[` / `]`) |
| **`N` / `L`** | Display | Toggle Face Normals (`N`) / Vertex Index Labels (`L`) |
| **`B`** | Mesh Demo | Toggle 4-phase Mesh Build-Up Demonstration |
| **`Enter` / `,` / `.`** | Mesh Demo | Pause or resume (`Enter`) / Step backward (`,`) / Step forward (`.`) |
| **`G` / `C` / `R`** | Transforms | Translation (`G`), Scaling (`C`), Rotation (`R`) |
| **`F` / `H` / `M`** | Transforms | Reflection (`F`), Shearing (`H`), Composite mode (`M`) |
| **`V`** | Transforms | View / Camera inspection mode |
| **`X` / `Y` / `Z`** | Transforms | Select active axis ($X$, $Y$, or $Z$) |
| **`+` / `-`** | Transforms | Increase / decrease active transformation value |
| **`Tab`** | Transforms | Cycle shear planes (`XY..ZY`) or reflection planes |
| **`P` / `Shift+P`** | Projections | Cycle forward / backward through the 11 projections |
| **`K`** | Projections | Open / close the 11-projection Gallery view |
| **Left Drag (3D)** | Camera | Orbit camera (`Shift + Drag` to pan, Mouse Wheel / `PgUp` / `PgDn` to zoom) |
| **Ctrl + Left Drag** | Transforms | Adjust active transformation horizontally with mouse |
| **Drag in 2D Panel** | Projections | Adjust oblique angle, perspective distance $d$, or dimetric/trimetric angles |
| **`Space`** | Camera | Toggle camera auto-spin |
| **`0` / `F1` / `Esc`** | System | Reset all (`0`) / Toggle Help (`F1`) / Close overlay or exit (`Esc`) |
| **Right Click** | Menu | Open full GLUT context menu |

---

## Project Structure

```text
cg-learning-simulator/
├── main.cpp                 # Window setup, dynamic UI layout, 3D cues, input handlers
├── objects.cpp / .h         # 5 procedural meshes, mesh build demo, normals, labels, exploded view
├── transformations.cpp / .h # 4x4 column-major matrix math & 3D affine transformations
├── projections.cpp / .h     # CPU 2D projections (11 models), 2D viewport & gallery
├── mac_drawable.mm / .h     # macOS Retina backing pixel helper
├── ComputerGraphicsLab.cbp  # Code::Blocks project file (Windows MinGW)
├── Makefile                 # Cross-platform Makefile (Windows MinGW, macOS, Linux)
├── build.bat / run.bat      # Windows MinGW build & launch helper scripts
├── build-mac.sh             # macOS build helper script
├── include/GL/              # Bundled freeglut headers for Windows
├── lib/                     # Bundled freeglut import/static libraries for Windows
├── bin/                     # Pre-built Windows binary & freeglut DLLs
├── PROJECT_MANUSCRIPT.md    # Academic manuscript, derivations, and viva Q&A
└── README.txt               # Plain-text quick reference
```
