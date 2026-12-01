# PROJECT MANUSCRIPT & TECHNICAL REPORT

## 3D COMPUTER GRAPHICS LEARNING SIMULATOR: POLYGON MESH TOPOLOGY, 3D AFFINE TRANSFORMATIONS, AND CLASSICAL PROJECTIONS

---

### **TABLE OF CONTENTS**
1. [Abstract](#1-abstract)
2. [Introduction & Pedagogical Motivation](#2-introduction--pedagogical-motivation)
3. [System Architecture & Module Decomposition](#3-system-architecture--module-decomposition)
4. [Polygon Mesh Topology & Representation](#4-polygon-mesh-topology--representation)
   - 4.1 Data Structures (`Mesh`, `Vertex3`, `Edge`, `Triangle`)
   - 4.2 Mathematical Construction of 5 Geometric Models
   - 4.3 4-Phase Step-by-Step Mesh Join Demonstration
   - 4.4 Topological Invariant: Euler-Poincaré Characteristic ($V - E + F = 2$)
   - 4.5 Exploded View & Face Normal Vectors
5. [Mathematical Formulation of 3D Affine Transformations](#5-mathematical-formulation-of-3d-affine-transformations)
   - 5.1 Homogeneous Coordinates & $4 \times 4$ Column-Major Matrix Representation
   - 5.2 Translation (Rigid Displacement)
   - 5.3 Scaling (Radial Dilation & Volume Determinant)
   - 5.4 3D Trigonometric Rotation (Orthogonal Matrices)
   - 5.5 3D Shearing & Invariant Coordinate Planes
   - 5.6 3D Reflection & Handedness/Orientation Inversion ($\det = -1.00$)
   - 5.7 Composite Transformation Matrix Chains & Non-Commutativity
6. [CPU-Computed Classical Projections (11 Models)](#6-cpu-computed-classical-projections-11-models)
   - 6.1 Classification of Projections
   - 6.2 Orthographic Projections (Front, Top, Side)
   - 6.3 Axonometric Projections (Isometric, Dimetric, Trimetric)
   - 6.4 Oblique Projections (Cavalier, Cabinet)
   - 6.5 Perspective Projections & Homogeneous Perspective Division (1, 2, 3-Point)
   - 6.6 The 11-Projection Comparison Gallery
7. [Visual Analysis & Dual-Mesh Comparative Rendering](#7-visual-analysis--dual-mesh-comparative-rendering)
   - 7.1 Occlusion Prevention & Reference Blueprint Mesh
   - 7.2 Dynamic Geometric Cues (Radial Rays, Displacement Vectors, Mirror Sheets)
   - 7.3 Real-Time Learning Panel & Monospaced Matrix Inspection
8. [Comprehensive User Interface & Control Mapping](#8-comprehensive-user-interface--control-mapping)
9. [Viva-Voce & Oral Defense Examination Preparation (Top 10 Q&A)](#9-viva-voce--oral-defense-examination-preparation-top-10-qa)
10. [Conclusion & Technical References](#10-conclusion--technical-references)

---

## 1. ABSTRACT

This project presents the design, mathematical formulation, and software implementation of an interactive **3D Computer Graphics Learning Simulator**. Built strictly on modern C++ (C++11), OpenGL (Fixed-Function Pipeline), GLU, and FreeGLUT, the simulator serves as an open educational laboratory for exploring the foundational principles of computer graphics. 

Unlike traditional graphics applications that delegate geometric processing entirely to black-box graphics drivers, this simulator calculates all geometric transformations, polygon assembly routines, and 11 distinct classical projection models on the CPU in explicit matrix form. The system features:
1. **Parametric Mesh Topology**: Five procedural 3D polyhedral models (Cube, Pyramid, Sphere, 3D Human Figure, and a custom 16-slice Cylinder with triangulated quad-walls and triangle-fan caps), accompanied by a 4-phase step-by-step mesh join animation verifying the Euler-Poincaré topological characteristic ($\chi = V - E + F = 2$).
2. **Visual Analysis of 3D Affine Transformations**: Translation, Scaling, Rotation, Shearing across 6 planes, and Reflection across arbitrary coordinate planes. Transformations are visualized using non-occluding dual-mesh rendering (cyan reference wireframe vs. vibrant orange/magenta transformed solid) and 3D visual analysis cues (radial expansion rays, stationary invariant planes, glowing semi-transparent mirror panes, and displacement vectors).
3. **Explicit 2D Projections**: Real-time CPU computation of 11 classical projections spanning Orthographic, Axonometric, Oblique, and Perspective models with homogeneous coordinate clipping and perspective division.

---

## 2. INTRODUCTION & PEDAGOGICAL MOTIVATION

In undergraduate Computer Graphics curricula, students often encounter a significant conceptual gap between theoretical matrix algebra on paper and visual hardware rendering on screen:
- **Transformation Obscurity**: When an object is scaled uniformly or translated on an empty background without a static reference frame, human perception often cannot distinguish between scaling, translation, or camera motion.
- **Topological Invisibility**: Most 3D engines treat meshes as monolithic vertex arrays, obscuring the relationship between raw 0D vertices, 1D edge connectivity, and 2D triangular surface faces.
- **Projection Abstraction**: Standard OpenGL libraries automatically execute projections inside vertex shaders or driver matrices (`glFrustum`, `glOrtho`), leaving students unaware of how world-space points $(x, y, z)$ map to 2D image coordinates $(x', y')$.

This simulator bridges these gaps by providing an interactive visual laboratory that renders the mathematical intermediary steps directly on screen in real time.

---

## 3. SYSTEM ARCHITECTURE & MODULE DECOMPOSITION

The project is structured into four decoupled, highly cohesive C++ modules:

```
[ Application Root ]
       │
       ├── objects.h / objects.cpp
       │     └─ Polygon Mesh Topologies, Procedural Generators, Mesh-Join Animation
       │
       ├── transformations.h / transformations.cpp
       │     └─ Mat4 Column-Major Conventions, 3D Affine Transformations, Matrix Math
       │
       ├── projections.h / projections.cpp
       │     └─ 11 Projection Models, CPU Screen Mapping, Gallery View
       │
       └── main.cpp
             └─ Dynamic UI Layout, Event Handling, Dual-Mesh Viewport, Visual Analysis Cues
```

### Module Responsibilities:
- **`objects.cpp/.h`**: Manages polyhedral geometry, vertex storage, edge de-duplication, triangle winding order, exploded polygon rendering, normal generation, and Euler verification.
- **`transformations.cpp/.h`**: Provides a pure software matrix library implementing 3D affine operations using column-major $4 \times 4$ matrices (`typedef double Mat4[16]`).
- **`projections.cpp/.h`**: Computes view-projection transforms, clip coordinates, and normalized display coordinates across 11 classical projection families.
- **`main.cpp`**: Orchestrates GLUT event loops, hardware scissor-based UI layout, mouse drag manipulation, and visual cues.

---

## 4. POLYGON MESH TOPOLOGY & REPRESENTATION

### 4.1 Data Structures

A 3D surface mesh in the simulator is defined topologically as a Boundary Representation (B-Rep) polyhedral complex:

```cpp
struct Vertex3 {
    double x, y, z;
};

struct Edge {
    int a, b;  /* Ordered indices into vertex buffer */
};

struct Triangle {
    int v0, v1, v2;  /* Counter-Clockwise (CCW) front-facing indices */
};

struct Mesh {
    const char* name;
    Vertex3 vertices[MAX_VERTICES];
    Edge edges[MAX_EDGES];
    Triangle triangles[MAX_TRIANGLES];
    int vertexCount;
    int edgeCount;
    int triangleCount;
};
```

**Edge De-duplication**: When polygons share boundaries, raw triangulation creates duplicate edge segments. The procedural builder applies an edge-matching filter that sorts indices ($a < b$) and verifies uniqueness, ensuring edge arrays represent true topological 1-skeletons.

---

### 4.2 Mathematical Construction of 5 Geometric Models

1. **Regular Hexahedron (Cube)**:
   - Defined by 8 vertices spanning $[-0.8, +0.8]$ along $X, Y, Z$.
   - 6 rectangular faces triangulated into 12 triangles and 12 unique topological edges.
2. **Right Square Pyramid**:
   - 4 base vertices at $y = -0.8$ forming a square in the $XZ$ plane, and 1 apex vertex at $(0, 1.2, 0)$.
   - 6 triangles (2 for base, 4 lateral faces) and 8 unique edges.
3. **UV Sphere**:
   - Generated parametrically using spherical coordinates:
     $$x = R \cos\theta \cos\phi, \quad y = R \sin\phi, \quad z = R \sin\theta \cos\phi$$
     where azimuthal angle $\theta \in [0, 2\pi]$ and elevation angle $\phi \in [-\pi/2, \pi/2]$.
   - In Normal Mode: 16 stacks $\times$ 24 slices ($V = 362, E = 744, F = 384$).
   - In Mesh-Join Demo Mode: A coarser discretization of 8 stacks $\times$ 12 slices ($V = 86, E = 180, F = 96$) allows individual vertices and edges to be tracked visually.
4. **Articulated 3D Human Figure**:
   - Composed of 10 hierarchical body segments (head, torso, upper/lower arms, thighs, calves) constructed with exact edge-boundary sharing ($V = 80, E = 120, F = 120$).
5. **Right Circular Cylinder (Custom Implementation)**:
   - Built with 16 circumferential slices and height $H = 1.6$:
     $$\theta_i = \frac{2\pi i}{16}, \quad x_i = R \cos\theta_i, \quad z_i = R \sin\theta_i, \quad i \in [0, 15]$$
   - **Lateral Surface**: 16 quad panels split into 32 triangles connecting top and bottom rings.
   - **End Caps**: Top cap ($y = +0.8$) and bottom cap ($y = -0.8$) constructed as **Triangle Fans** around explicit center vertices $v_{\text{top}} = (0, +0.8, 0)$ and $v_{\text{bot}} = (0, -0.8, 0)$ (16 triangles each).
   - Total: $V = 34$, $E = 80$, $F = 64$.

---

### 4.3 4-Phase Step-by-Step Mesh Join Demonstration

Activated by pressing **`B`**, the simulator executes an animated deconstruction and reconstruction of the polygon surface:
- **Phase 1: Vertices ($0 \le \text{step} < V$)**: Points appear in 3D space with numeric index labels ($v_0, v_1, v_2, \dots$).
- **Phase 2: Edges ($V \le \text{step} < V + E$)**: Wireframe edges connect corresponding vertices, with the active edge highlighted in vibrant gold.
- **Phase 3: Faces ($V + E \le \text{step} < V + E + F$)**: Triangular facets are filled one-by-one with unique chromatic colors. The active face displays its vertex triple (e.g., `Face 5 = (v1, v5, v6)`).
- **Phase 4: Solid Shading ($\text{step} \ge V + E + F$)**: Smooth Gouraud/Phong lighting is enabled across the unified manifold.

---

### 4.4 Topological Invariant: Euler-Poincaré Characteristic

For any orientable, simply connected polyhedral surface homeomorphic to a 2-sphere ($S^2$), the alternating sum of vertices ($V$), edges ($E$), and faces ($F$) is invariant:

$$\chi = V - E + F = 2$$

The simulator verifies this formula during mesh creation and displays the live check:
- **Cube**: $8 - 12 + 6 = 2$ (with triangulated quad faces: $8 - 18 + 12 = 2$).
- **Pyramid**: $5 - 8 + 5 = 2$ (triangulated base: $5 - 9 + 6 = 2$).
- **Cylinder**: $34 - 80 + 64 = 2 - 2g = 2$ ($g = 0$, genus zero).
- **Sphere**: $86 - 180 + 96 = 2$.

---

### 4.5 Exploded View & Face Normal Vectors

- **Exploded View (Key `E`)**: Each triangle $k$ is translated along its outward surface normal unit vector $\hat{n}_k$ by distance $d$:
  $$\vec{v}'_i = \vec{v}_i + d \cdot \hat{n}_k, \quad \hat{n}_k = \frac{(\vec{v}_1 - \vec{v}_0) \times (\vec{v}_2 - \vec{v}_0)}{\|(\vec{v}_1 - \vec{v}_0) \times (\vec{v}_2 - \vec{v}_0)\|}$$
  This reveals that 3D shapes are hollow boundary surfaces assembled from 2D planar polygons.
- **Face Normals (Key `N`)**: Short yellow vectors are drawn from face centroids along $\hat{n}_k$, illustrating front-face orientation.

---

## 5. MATHEMATICAL FORMULATION OF 3D AFFINE TRANSFORMATIONS

### 5.1 Homogeneous Coordinates & Matrix Convention

Points in 3D Euclidean space are represented as homogeneous 4-vectors:

$$P = \begin{bmatrix} x \\ y \\ z \\ 1 \end{bmatrix}$$

The simulator adheres strictly to the **OpenGL column-major convention**, where a 1D array of 16 doubles maps to matrix indices:

$$M = \begin{bmatrix} 
m[0] & m[4] & m[8]  & m[12] \\
m[1] & m[5] & m[9]  & m[13] \\
m[2] & m[6] & m[10] & m[14] \\
m[3] & m[7] & m[11] & m[15] 
\end{bmatrix}$$

Vector-matrix transformation evaluates via column-vector post-multiplication: $P' = M \cdot P$.

---

### 5.2 Translation (Rigid Displacement)

Translation displaces every vertex uniformly by offset vector $\vec{T} = (t_x, t_y, t_z)$:

$$T(t_x, t_y, t_z) = \begin{bmatrix} 
1 & 0 & 0 & t_x \\
0 & 1 & 0 & t_y \\
0 & 0 & 1 & t_z \\
0 & 0 & 0 & 1 
\end{bmatrix}, \quad \begin{bmatrix} x' \\ y' \\ z' \\ 1 \end{bmatrix} = \begin{bmatrix} x + t_x \\ y + t_y \\ z + t_z \\ 1 \end{bmatrix}$$

- **Properties**: $\det(T) = 1.00$. Lengths, angles, orientation, and volume are preserved (isometry).

---

### 5.3 Scaling (Radial Dilation & Volume Determinant)

Scaling multiplies coordinate values along the principal axes:

$$S(s_x, s_y, s_z) = \begin{bmatrix} 
s_x & 0 & 0 & 0 \\
0 & s_y & 0 & 0 \\
0 & 0 & s_z & 0 \\
0 & 0 & 0 & 1 
\end{bmatrix}, \quad \begin{bmatrix} x' \\ y' \\ z' \\ 1 \end{bmatrix} = \begin{bmatrix} s_x \cdot x \\ s_y \cdot y \\ s_z \cdot z \\ 1 \end{bmatrix}$$

- **Geometric Interpretation**: Vertices dilate radially outward from $(0,0,0)$.
- **Volume Ratio**: The determinant of the transformation matrix directly equals the volume expansion factor:
  $$\det(S) = s_x \cdot s_y \cdot s_z \implies \text{Volume}' = \det(S) \cdot \text{Volume}_0$$

---

### 5.4 3D Trigonometric Rotation

Rotations about the principal Cartesian axes by angle $\theta$:

$$R_x(\theta) = \begin{bmatrix}
1 & 0 & 0 & 0 \\
0 & \cos\theta & -\sin\theta & 0 \\
0 & \sin\theta & \cos\theta & 0 \\
0 & 0 & 0 & 1
\end{bmatrix}, \quad
R_y(\theta) = \begin{bmatrix}
\cos\theta & 0 & \sin\theta & 0 \\
0 & 1 & 0 & 0 \\
-\sin\theta & 0 & \cos\theta & 0 \\
0 & 0 & 0 & 1
\end{bmatrix}, \quad
R_z(\theta) = \begin{bmatrix}
\cos\theta & -\sin\theta & 0 & 0 \\
\sin\theta & \cos\theta & 0 & 0 \\
0 & 0 & 1 & 0 \\
0 & 0 & 0 & 1
\end{bmatrix}$$

- **Properties**: Orthogonal matrices ($R^{-1} = R^T$, $\det(R) = +1.00$). Rigid-body isometry.

---

### 5.5 3D Shearing & Invariant Coordinate Planes

Shearing slants an object by displacing coordinates proportionally to an orthogonal axis distance:

$$Sh_{xy}(s) = \begin{bmatrix} 
1 & s & 0 & 0 \\
0 & 1 & 0 & 0 \\
0 & 0 & 1 & 0 \\
0 & 0 & 0 & 1 
\end{bmatrix} \implies \begin{cases} x' = x + s \cdot y \\ y' = y \\ z' = z \end{cases}$$

- **Invariant Plane**: For $Sh_{xy}$, the plane $y = 0$ is completely stationary ($x' = x + s(0) = x$). Parallel planes slide with displacement $\Delta x \propto y$.
- **Determinant & Invariant**: Because the matrix is triangular with unit diagonals:
  $$\det(Sh) = 1.00$$
  **Volume is strictly preserved**, although angles and perpendicularity are distorted.

---

### 5.6 3D Reflection & Handedness/Orientation Inversion

Reflection inverts coordinates across a mirror plane:

$$M_{yz} = \begin{bmatrix} 
-1 & 0 & 0 & 0 \\
0 & 1 & 0 & 0 \\
0 & 0 & 1 & 0 \\
0 & 0 & 0 & 1 
\end{bmatrix}, \quad
M_{xz} = \begin{bmatrix} 
1 & 0 & 0 & 0 \\
0 & -1 & 0 & 0 \\
0 & 0 & 1 & 0 \\
0 & 0 & 0 & 1 
\end{bmatrix}, \quad
M_{xy} = \begin{bmatrix} 
1 & 0 & 0 & 0 \\
0 & 1 & 0 & 0 \\
0 & 0 & -1 & 0 \\
0 & 0 & 0 & 1 
\end{bmatrix}$$

- **Topological Inversion**:
  $$\det(M_{\text{refl}}) = -1.00$$
  A negative determinant indicates an **orientation-reversing transformation**:
  1. Handedness flips: A right-handed coordinate frame transforms into a left-handed frame.
  2. Polygon face winding order reverses (counter-clockwise front faces become clockwise back faces).
  3. Perpendicular distance to the mirror plane is conserved: $d(P, \text{plane}) = d(P', \text{plane})$.

---

### 5.7 Composite Transformation Matrix Chains & Non-Commutativity

When chaining multiple affine transformations (e.g., Translate $\to$ Rotate $\to$ Scale), individual transformation matrices multiply sequentially:

$$M_{\text{composite}} = M_k \cdot M_{k-1} \cdots M_2 \cdot M_1$$

Matrix multiplication is **associative but non-commutative**:

$$T(\vec{t}) \cdot R(\theta) \neq R(\theta) \cdot T(\vec{t})$$

The simulator maintains a live composite sequence log demonstrating matrix multiplication ordering.

---

## 6. CPU-COMPUTED CLASSICAL PROJECTIONS (11 MODELS)

Every projection in `projections.cpp` maps a 3D world coordinate $P = (x, y, z, 1)^T$ to a clip-space coordinate $P_c = M_{\text{proj}} \cdot P$, followed by homogeneous perspective division:

$$x' = \frac{x_c}{w_c}, \quad y' = \frac{y_c}{w_c}$$

```
                           [ 3D Projections ]
                                   │
         ┌─────────────────────────┴─────────────────────────┐
         ▼                                                   ▼
   [ Parallel ]                                        [ Perspective ]
         │                                                   │
  ┌──────┴──────┐                                     ┌──────┼──────┐
  ▼             ▼                                     ▼      ▼      ▼
[Ortho]     [Oblique]                              [1-Pt]  [2-Pt] [3-Pt]
  │             │
  ├─ Front      ├─ Cavalier (45°, s=1.0)
  ├─ Top        └─ Cabinet (63.4°, s=0.5)
  ├─ Side
  └─ Axonometric
       ├─ Isometric (35.264°, 45°)
       ├─ Dimetric
       └─ Trimetric
```

---

### 6.1 Orthographic Projections
Direct parallel projection down the Cartesian axes:
- **Front**: Looking down $-Z \implies x' = x, \; y' = y$.
- **Top**: Looking down $-Y \implies x' = x, \; y' = -z$.
- **Side**: Looking down $-X \implies x' = z, \; y' = y$.

---

### 6.2 Axonometric Projections
Parallel projections where the projection plane intersects coordinate axes at equal or differing angles:
- **Isometric**: View direction makes equal angles with all three coordinate axes. Achieved by rotating $45^\circ$ around $Y$, followed by $\theta = \arcsin(\tan 30^\circ) \approx 35.264^\circ$ around $X$:
  $$M_{\text{iso}} = R_x(35.264^\circ) \cdot R_y(45.0^\circ)$$
  Foreshortening ratio is identical across all three axes ($1 : 1 : 1$).
- **Dimetric**: Foreshortening ratios are equal across two axes ($R_x(20.7^\circ) \cdot R_y(22.2^\circ)$).
- **Trimetric**: Differing foreshortening ratios across all three axes ($R_x(15.0^\circ) \cdot R_y(30.0^\circ)$).

---

### 6.3 Oblique Projections
Projectors are not perpendicular to the projection plane:
$$x' = x + z \cdot L \cos\alpha, \quad y' = y + z \cdot L \sin\alpha$$
- **Cavalier Projection**: Angle $\alpha = 45^\circ$, scale ratio $L = 1.0$. Preserves exact lengths along all three axes; depth lines remain unshortened.
- **Cabinet Projection**: Angle $\alpha = 63.435^\circ$ ($\arctan(2)$), scale ratio $L = 0.5$. Receding lines are shortened by half to produce a realistic appearance.

---

### 6.4 Perspective Projections & Vanishing Points
Projectors converge at a single projection reference point (center of projection):

$$M_{\text{persp}} = \begin{bmatrix}
1 & 0 & 0 & 0 \\
0 & 1 & 0 & 0 \\
0 & 0 & 1 & 0 \\
p_x & p_y & p_z & 1
\end{bmatrix}$$

- **1-Point Perspective**: Projectors converge along one principal axis ($p_z = -1/d$). Lines parallel to $Z$ converge at a single vanishing point; $X$ and $Y$ remain orthogonal.
- **2-Point Perspective**: Camera tilted relative to two axes ($p_x, p_z \neq 0$). Produces two vanishing points on the horizon line.
- **3-Point Perspective**: Camera tilted relative to all three axes ($p_x, p_y, p_z \neq 0$). Verticals converge toward a third vertical vanishing point.

---

### 6.5 The 11-Projection Comparison Gallery
Pressing **`K`** launches an interactive $4 \times 3$ grid rendering all 11 projections simultaneously. This allows direct side-by-side inspection of how foreshortening, parallelism, and perspective convergence alter the same 3D geometry.

---

## 7. VISUAL ANALYSIS & DUAL-MESH COMPARATIVE RENDERING

### 7.1 Occlusion Prevention & Reference Blueprint Mesh

In typical graphics programs, applying a transformation to an object modifies its vertices in place. If an object is scaled up by $1.6\times$, it encloses and occludes its original volume. 

The simulator introduces a **Dual-Mesh Comparative Pipeline**:
1. **Stationary Blueprint Mesh**: The unmodified base object is drawn at $(0,0,0)$ in high-contrast **cyan wireframe** with highlighted vertex dots. Being a wireframe, it never occludes interior or exterior geometry.
2. **Transformed Solid Mesh**: The transformed mesh is rendered in vibrant **solid orange** (or magenta for reflection) with Gouraud shading.
3. **Elimination of Z-Fighting**: By assigning wireframe to the original blueprint and solid rasterization to the transformed object, coplanar face flickering (z-fighting) is eliminated.

---

### 7.2 Dynamic Geometric Cues

During each transformation mode, procedural geometric visual aids are drawn in 3D:
- **Scaling Cues**: Dashed yellow rays originate at $(0,0,0)$ and pierce through each original vertex to the corresponding scaled vertex, proving radial expansion.
- **Shearing Cues**: A glowing semi-transparent quad represents the stationary invariant coordinate plane ($y=0$), while directed yellow vectors show the proportional displacement of parallel layers.
- **Reflection Cues**: A semi-transparent glowing pink mirror pane is positioned at the plane of reflection. Dotted rays connect real vertices to virtual vertices perpendicular to the mirror, marking piercing points on the glass.
- **Translation Cues**: A 3D lime-green arrow vector connects $(0,0,0)$ to $(t_x, t_y, t_z)$, while parallel dotted paths link each vertex.
- **Rotation Cues**: The 3D rotation axis is drawn as a colored ray (Red for X, Green for Y, Blue for Z) with an angular arc showing $\theta$.

---

### 7.3 Real-Time Learning Panel & Monospaced Matrix Inspection

The bottom learning panel features:
1. **Interactive Sub-Toolbar**: Instant action buttons (`[+0.2 Enlarge]`, `[-0.2 Shrink]`, `[Pulse Anim]`, `[Wave Anim]`, `[Auto-Spin]`).
2. **Algebraic Formula Card**: Displays the matrix equation for the active mode.
3. **Live Vertex Calculation**: Computes and displays the exact numerical evaluation of Vertex 0 ($v_0 \to v'_0$) in real time.
4. **Physical Invariant Badge**: Evaluates the $4 \times 4$ determinant $\det(M)$ to confirm volume scaling factors, rigid isometries ($\det = 1.00$), and handedness inversions ($\det = -1.00$).
5. **Monospaced $4 \times 4$ Matrix Card**: Formatted using the fixed-pitch font `GLUT_BITMAP_8_BY_13` with `"%7.2f"` alignment to guarantee bracket bounds.

---

## 8. COMPREHENSIVE USER INTERFACE & CONTROL MAPPING

| Key / Input | Action Category | Description |
| :--- | :--- | :--- |
| **`1` .. `5`** | Object Selection | Select Cube (`1`), Pyramid (`2`), Sphere (`3`), Human Figure (`4`), Cylinder (`5`) |
| **`W` / `S`** | Render Mode | Toggle Wireframe outline / Solid shaded lighting |
| **`O` / `T`** | Comparison Mode | Show Original only (`O`) / Show Original + Transformed together (`T`) |
| **`E` / `[` / `]`** | Exploded Surface | Toggle Exploded View (`E`) / Decrease (`[`) / Increase (`]`) explode distance |
| **`N` / `L`** | Surface Inspection | Toggle Face Normal vectors (`N`) / Vertex index labels (`L`) |
| **`G` / `C` / `R`** | Transformations | Enter Translation (`G`), Scaling (`C`), or Rotation (`R`) mode |
| **`F` / `H` / `M`** | Transformations | Enter Reflection (`F`), Shearing (`H`), or Composite pipeline mode (`M`) |
| **`X` / `Y` / `Z`** | Axis Selection | Select active transformation axis ($X$, $Y$, or $Z$) |
| **`+` / `-`** | Parameter Tuning | Increase / Decrease active transformation value |
| **`Tab`** | Shearing / Reflection | Cycle through 6 shearing planes ($xy, xz, yx, yz, zx, zy$) or reflection planes |
| **`P` / `Shift+P`** | Projections | Cycle through 11 classical projections forward / backward |
| **`K`** | Projection Gallery | Open / Close full-screen 11-projection simultaneous comparison gallery |
| **`B`** | Mesh Assembly | Toggle 4-Phase step-by-step mesh build-up animation |
| **`Enter` / `,` / `.`** | Build Controls | Pause or Resume animation (`Enter`) / Step Backward (`,`) / Step Forward (`.`) |
| **Left Mouse Drag** | 3D Viewport | Orbit camera freely around the target object |
| **Shift + Left Drag** | 3D Viewport | Pan camera laterally in screen space |
| **Ctrl + Left Drag** | 3D Viewport | Interactively adjust active transformation magnitude with mouse |
| **Scroll Wheel** | 3D Viewport | Smoothly zoom camera in / out |
| **`0` / `Esc`** | System Control | Reset all transformations & camera (`0`) / Close overlays or exit (`Esc`) |

---

## 9. VIVA-VOCE & ORAL DEFENSE EXAMINATION PREPARATION (TOP 10 Q&A)

### Q1: Why do we use $4 \times 4$ homogeneous matrices for 3D transformations instead of $3 \times 3$?
**Answer:** A $3 \times 3$ matrix can only represent linear transformations (scaling, rotation, shearing), in which the origin $(0,0,0)$ remains fixed ($M \cdot \vec{0} = \vec{0}$). Translation is an affine transformation, not a linear one ($\vec{x}' = \vec{x} + \vec{t}$). By augmenting 3D space with a homogeneous fourth dimension $w=1$, translation can be represented as a shear in 4D space, enabling translation, rotation, scaling, and perspective projections to be multiplied together into a single composite $4 \times 4$ matrix.

### Q2: What is the physical and geometric meaning of $\det(M) = -1.00$ in reflection?
**Answer:** The determinant of a transformation matrix represents the signed scaling factor of volume. A determinant of $\det = +1.00$ indicates that volume and spatial orientation (handedness) are preserved. A negative determinant ($\det = -1.00$) indicates that the spatial coordinate system has been inverted from right-handed to left-handed. Geometrically, this flips the winding order of all polygon vertices from counter-clockwise (front-facing) to clockwise (back-facing), requiring face normal vectors to be inverted.

### Q3: Why does shearing preserve the volume of a 3D object ($\det = 1.00$)?
**Answer:** In shearing (e.g., $x' = x + s \cdot y$), cross-sectional slices parallel to the invariant plane slide laterally. Because the displacement occurs strictly parallel to the slice, the perpendicular height $h$ between any two slices and the surface area $A$ of each slice remain unchanged. By Cavalieri's Principle:
$$\text{Volume} = \int A(y) \, dy = \text{constant}$$
Algebraically, the shearing matrix is an upper or lower triangular matrix with ones along its main diagonal, so its determinant is the product of its diagonal elements: $1 \cdot 1 \cdot 1 \cdot 1 = 1.00$.

### Q4: How is Euler's formula $V - E + F = 2$ applied in 3D polygon mesh validation?
**Answer:** For any simple, closed 2-manifold polyhedral mesh without self-intersections or holes (genus $g=0$, homeomorphic to a sphere), the Euler-Poincaré characteristic must equal 2. In this simulator, after procedural mesh construction, the vertex count ($V$), de-duplicated edge count ($E$), and triangle count ($F$) are evaluated. If $V - E + F \neq 2$, it indicates topological defects such as unshared vertices, missing facets, or non-manifold edges.

### Q5: How was the 5th object (Cylinder) constructed without using built-in GLUT primitives?
**Answer:** The Cylinder is generated procedurally from scratch in `objects.cpp`. 16 vertices are generated along a top circle at $y = +0.8$ and 16 along a bottom circle at $y = -0.8$ using trigonometric equations:
$$x = R\cos\theta, \quad z = R\sin\theta$$
The side cylindrical wall is built by splitting each of the 16 quad panels into 2 triangles (32 triangles). The top and bottom caps are capped using **Triangle Fans** connected to explicit center vertices at $(0, +0.8, 0)$ and $(0, -0.8, 0)$ (16 triangles per cap), resulting in a closed, watertight 2-manifold with 34 vertices, 80 edges, and 64 triangles.

### Q6: What is the mathematical difference between Cavalier and Cabinet oblique projections?
**Answer:** In oblique projections, projectors intersect the projection plane at an oblique angle $\beta$. The foreshortening factor for depth lines is $L = \cot\beta$:
- In **Cavalier Projection**, $\beta = 45^\circ \implies L = \cot 45^\circ = 1.0$. The receding $Z$-axis is drawn at its full true length, which preserves measurements but makes the object appear elongated to human eyes.
- In **Cabinet Projection**, $\beta = \arctan(2) \approx 63.435^\circ \implies L = \cot 63.435^\circ = 0.5$. The receding axis is foreshortened to half its length, producing a realistic appearance that matches human perception.

### Q7: Why is matrix multiplication order crucial in composite transformations?
**Answer:** Matrix multiplication is non-commutative: $A \cdot B \neq B \cdot A$. If an object is translated away from the origin by $\vec{T}$ and then rotated by $R$, it revolves in a wide orbit around the origin: $P' = R \cdot (T \cdot P)$. Conversely, if it is rotated first and then translated, it rotates in place around its own local center and is then shifted: $P' = T \cdot (R \cdot P)$. 

### Q8: What is homogeneous perspective division and why is it necessary?
**Answer:** A linear matrix multiplication can only represent parallel projections directly. To model perspective convergence, lines must converge toward a center of projection, which requires dividing coordinates by depth $z$: $x' = x / (z/d)$. Because division cannot be expressed as a linear combination of $(x, y, z)$, the depth term is stored in the fourth homogeneous coordinate $w_c = -z/d$. Hardware and software graphics pipelines then perform **Perspective Division**:
$$x_{\text{ndc}} = \frac{x_c}{w_c}, \quad y_{\text{ndc}} = \frac{y_c}{w_c}$$
This step converts 4D projective space into 3D Normalized Device Coordinates (NDC).

### Q9: How was the UI text and button overlap bug resolved?
**Answer:** Previously, buttons and text coordinates were hardcoded using fixed pixel offsets that overlapped on different window sizes. We replaced this with a dynamic running cursor layout system (`PanelLayout` and `curY`). Every title, button row, and label measures its exact string pixel dimensions using `glutBitmapWidth` and increments `curY` dynamically. Buttons flow and wrap onto subsequent rows when exceeding the panel width, while `drawWrappedText` breaks long sentences into multi-line paragraphs. Additionally, `glScissor` clips rendering to each panel's boundary so text cannot bleed into neighboring viewports.

### Q10: How does the simulator prevent visual occlusion when demonstrating scaling?
**Answer:** If an object is scaled up by $1.6\times$ and drawn solid, it completely encloses and hides the original $1.0\times$ object inside it. To solve this, the simulator uses **Dual-Mesh Comparative Rendering**: the original reference object is rendered as an open **cyan wireframe** with vertex dots, while the scaled object is rendered as a **solid shaded orange** mesh. The wireframe permits complete visibility through its faces, while yellow radial rays connect the corners, illustrating the dilation from $(0,0,0)$.

---

## 10. CONCLUSION & TECHNICAL REFERENCES

The **3D Computer Graphics Learning Simulator** provides a comprehensive environment for studying 3D computer graphics. By pairing mathematical formulations with interactive visual feedback—including dual-mesh transformation cues, 11 classical projections, step-by-step mesh join topology, and real-time matrix inspection—the simulator makes complex graphics concepts accessible and engaging.

### Key References:
1. **Foley, J. D., van Dam, A., Feiner, S. K., & Hughes, J. F.** *Computer Graphics: Principles and Practice*, Addison-Wesley.
2. **Hearn, D., & Baker, M. P.** *Computer Graphics with OpenGL*, Pearson Prentice Hall.
3. **Euler, L.** *Elementa doctrinae solidorum*, Novi Commentarii Academiae Scientiarum Petropolitanae, 1758 (Topological Foundations of Polyhedral Complexes).
4. **OpenGL Architecture Review Board (ARB)**. *OpenGL Programming Guide (The Red Book): The Official Guide to Learning OpenGL*, Addison-Wesley.
5. **Woo, M., Neider, J., Davis, T., & Shreiner, D.** *OpenGL Reference Manual (The Blue Book)*, Addison-Wesley.
