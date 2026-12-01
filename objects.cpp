#include "objects.h"
#include "transformations.h"

#if defined(_WIN32)
#include <windows.h>
#include <GL/freeglut.h>
#elif defined(__APPLE__)
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <cstdio>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static void addVertex(Mesh* m, double x, double y, double z) {
    m->vertices[m->vertexCount++] = {x, y, z};
}

static void addTri(Mesh* m, int a, int b, int c) {
    m->triangles[m->triangleCount++] = {a, b, c};
}

static void addEdge(Mesh* m, int a, int b) {
    if (a > b) { int t = a; a = b; b = t; }
    for (int i = 0; i < m->edgeCount; ++i) {
        if (m->edges[i].a == a && m->edges[i].b == b) return;
    }
    m->edges[m->edgeCount++] = {a, b};
}

static void addTriEdges(Mesh* m, int a, int b, int c) {
    addEdge(m, a, b);
    addEdge(m, b, c);
    addEdge(m, c, a);
}

static void appendBox(Mesh* m, double cx, double cy, double cz, double sx, double sy, double sz) {
    int base = m->vertexCount;
    double hx = sx * 0.5, hy = sy * 0.5, hz = sz * 0.5;
    addVertex(m, cx - hx, cy - hy, cz - hz);
    addVertex(m, cx + hx, cy - hy, cz - hz);
    addVertex(m, cx + hx, cy + hy, cz - hz);
    addVertex(m, cx - hx, cy + hy, cz - hz);
    addVertex(m, cx - hx, cy - hy, cz + hz);
    addVertex(m, cx + hx, cy - hy, cz + hz);
    addVertex(m, cx + hx, cy + hy, cz + hz);
    addVertex(m, cx - hx, cy + hy, cz + hz);
    int v = base;
    addTri(m, v, v + 1, v + 2); addTri(m, v, v + 2, v + 3);
    addTri(m, v + 4, v + 6, v + 5); addTri(m, v + 4, v + 7, v + 6);
    addTri(m, v, v + 4, v + 5); addTri(m, v, v + 5, v + 1);
    addTri(m, v + 2, v + 6, v + 7); addTri(m, v + 2, v + 7, v + 3);
    addTri(m, v, v + 3, v + 7); addTri(m, v, v + 7, v + 4);
    addTri(m, v + 1, v + 5, v + 6); addTri(m, v + 1, v + 6, v + 2);
    for (int i = 0; i < 12; ++i) {
        Triangle t = m->triangles[m->triangleCount - 12 + i];
        addTriEdges(m, t.v0, t.v1, t.v2);
    }
}

static void buildCube(Mesh* m) {
    m->name = "Cube";
    appendBox(m, 0, 0, 0, 1.6, 1.6, 1.6);
}

static void buildPyramid(Mesh* m) {
    m->name = "Pyramid";
    addVertex(m, -1.0, -0.8, -1.0);
    addVertex(m,  1.0, -0.8, -1.0);
    addVertex(m,  1.0, -0.8,  1.0);
    addVertex(m, -1.0, -0.8,  1.0);
    addVertex(m,  0.0,  1.2,  0.0);
    addTri(m, 0, 1, 2); addTri(m, 0, 2, 3);
    addTri(m, 0, 4, 1);
    addTri(m, 1, 4, 2);
    addTri(m, 2, 4, 3);
    addTri(m, 3, 4, 0);
    for (int i = 0; i < m->triangleCount; ++i) {
        Triangle t = m->triangles[i];
        addTriEdges(m, t.v0, t.v1, t.v2);
    }
}

static void buildSphere(Mesh* m, int stacks, int slices) {
    m->name = "Sphere";
    for (int i = 0; i <= stacks; ++i) {
        double phi = M_PI * i / stacks;
        double y = std::cos(phi);
        double r = std::sin(phi);
        for (int j = 0; j <= slices; ++j) {
            double theta = 2.0 * M_PI * j / slices;
            double x = r * std::cos(theta);
            double z = r * std::sin(theta);
            addVertex(m, x * 1.2, y * 1.2, z * 1.2);
        }
    }
    for (int i = 0; i < stacks; ++i) {
        for (int j = 0; j < slices; ++j) {
            int a = i * (slices + 1) + j;
            int b = a + slices + 1;
            addTri(m, a, b, a + 1);
            addTri(m, b, b + 1, a + 1);
        }
    }
    for (int i = 0; i < m->triangleCount; ++i) {
        Triangle t = m->triangles[i];
        addTriEdges(m, t.v0, t.v1, t.v2);
    }
}

static void buildHuman(Mesh* m) {
    m->name = "3D Human Figure";
    appendBox(m, 0, 2.0, 0, 0.55, 0.55, 0.55);
    appendBox(m, 0, 1.0, 0, 1.0, 1.2, 0.45);
    appendBox(m, -0.85, 1.15, 0, 0.35, 1.0, 0.35);
    appendBox(m,  0.85, 1.15, 0, 0.35, 1.0, 0.35);
    appendBox(m, -0.35, -0.35, 0, 0.4, 1.3, 0.4);
    appendBox(m,  0.35, -0.35, 0, 0.4, 1.3, 0.4);
}

/* 5th Object: Cylinder (16 slices, side quads split into triangles, top and bottom caps as triangle fans) */
static void buildCylinder(Mesh* m, int slices) {
    m->name = "Cylinder";
    const double radius = 0.85;
    const double halfH = 0.85;

    /* Bottom ring: indices 0 .. slices-1 */
    for (int j = 0; j < slices; ++j) {
        double theta = 2.0 * M_PI * j / slices;
        double x = radius * std::cos(theta);
        double z = radius * std::sin(theta);
        addVertex(m, x, -halfH, z);
    }

    /* Top ring: indices slices .. 2*slices-1 */
    for (int j = 0; j < slices; ++j) {
        double theta = 2.0 * M_PI * j / slices;
        double x = radius * std::cos(theta);
        double z = radius * std::sin(theta);
        addVertex(m, x, halfH, z);
    }

    /* Bottom center: index 2*slices */
    int bCenter = m->vertexCount;
    addVertex(m, 0.0, -halfH, 0.0);

    /* Top center: index 2*slices + 1 */
    int tCenter = m->vertexCount;
    addVertex(m, 0.0, halfH, 0.0);

    /* Side quads split into triangles */
    for (int j = 0; j < slices; ++j) {
        int b0 = j;
        int b1 = (j + 1) % slices;
        int t0 = slices + j;
        int t1 = slices + ((j + 1) % slices);

        /* Outward CCW winding */
        addTri(m, b0, b1, t1);
        addTri(m, b0, t1, t0);
    }

    /* Bottom cap: triangle fan around bCenter (pointing down -Y) */
    for (int j = 0; j < slices; ++j) {
        int b0 = j;
        int b1 = (j + 1) % slices;
        addTri(m, bCenter, b1, b0);
    }

    /* Top cap: triangle fan around tCenter (pointing up +Y) */
    for (int j = 0; j < slices; ++j) {
        int t0 = slices + j;
        int t1 = slices + ((j + 1) % slices);
        addTri(m, tCenter, t0, t1);
    }

    /* Build edges */
    for (int i = 0; i < m->triangleCount; ++i) {
        Triangle t = m->triangles[i];
        addTriEdges(m, t.v0, t.v1, t.v2);
    }
}

void meshFree(Mesh* mesh) {
    if (mesh->vertices) std::free(mesh->vertices);
    if (mesh->triangles) std::free(mesh->triangles);
    if (mesh->edges) std::free(mesh->edges);
    std::memset(mesh, 0, sizeof(Mesh));
}

void meshBuild(ObjectType type, Mesh* mesh, bool coarse) {
    meshFree(mesh);
    int maxV = 8192, maxT = 16384, maxE = 32768;
    mesh->vertices = (Vertex3*)std::malloc(sizeof(Vertex3) * maxV);
    mesh->triangles = (Triangle*)std::malloc(sizeof(Triangle) * maxT);
    mesh->edges = (Edge*)std::malloc(sizeof(Edge) * maxE);
    mesh->vertexCount = mesh->triangleCount = mesh->edgeCount = 0;

    switch (type) {
        case OBJ_CUBE: buildCube(mesh); break;
        case OBJ_PYRAMID: buildPyramid(mesh); break;
        case OBJ_SPHERE:
            /* Coarse mesh for step-by-step mesh demo (8 stacks x 12 slices) */
            if (coarse) buildSphere(mesh, 8, 12);
            else        buildSphere(mesh, 16, 24);
            break;
        case OBJ_HUMAN: buildHuman(mesh); break;
        case OBJ_CYLINDER: buildCylinder(mesh, 16); break;
        default: buildCube(mesh); break;
    }
}

void meshDrawWireframe(const Mesh* mesh, float r, float g, float b, int showVertices) {
    glColor3f(r, g, b);
    glLineWidth(showVertices ? 2.2f : 1.6f);
    glBegin(GL_LINES);
    for (int i = 0; i < mesh->edgeCount; ++i) {
        const Vertex3& a = mesh->vertices[mesh->edges[i].a];
        const Vertex3& bv = mesh->vertices[mesh->edges[i].b];
        glVertex3d(a.x, a.y, a.z);
        glVertex3d(bv.x, bv.y, bv.z);
    }
    glEnd();
    if (showVertices) {
        glPointSize(4.0f);
        glColor3f(r * 0.7f + 0.3f, g, b);
        glBegin(GL_POINTS);
        for (int i = 0; i < mesh->vertexCount; ++i) {
            glVertex3d(mesh->vertices[i].x, mesh->vertices[i].y, mesh->vertices[i].z);
        }
        glEnd();
    }
}

void meshDrawSolid(const Mesh* mesh, float r, float g, float b) {
    glColor3f(r, g, b);
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < mesh->triangleCount; ++i) {
        const Triangle& t = mesh->triangles[i];
        const Vertex3& a = mesh->vertices[t.v0];
        const Vertex3& b = mesh->vertices[t.v1];
        const Vertex3& c = mesh->vertices[t.v2];
        double ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z;
        double vx = c.x - a.x, vy = c.y - a.y, vz = c.z - a.z;
        double nx = uy * vz - uz * vy;
        double ny = uz * vx - ux * vz;
        double nz = ux * vy - uy * vx;
        glNormal3d(nx, ny, nz);
        glVertex3d(a.x, a.y, a.z);
        glVertex3d(b.x, b.y, b.z);
        glVertex3d(c.x, c.y, c.z);
    }
    glEnd();
}

void meshDrawExploded(const Mesh* mesh, double explodeDist,
                      float solidR, float solidG, float solidB,
                      float wireR, float wireG, float wireB) {
    glEnable(GL_LIGHTING);
    glColor3f(solidR, solidG, solidB);

    /* Draw shifted triangles */
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < mesh->triangleCount; ++i) {
        const Triangle& t = mesh->triangles[i];
        const Vertex3& a = mesh->vertices[t.v0];
        const Vertex3& b = mesh->vertices[t.v1];
        const Vertex3& c = mesh->vertices[t.v2];

        double cx = (a.x + b.x + c.x) / 3.0;
        double cy = (a.y + b.y + c.y) / 3.0;
        double cz = (a.z + b.z + c.z) / 3.0;
        double d = std::sqrt(cx * cx + cy * cy + cz * cz);
        double dx = 0, dy = 0, dz = 0;
        if (d > 1e-4) {
            dx = (cx / d) * explodeDist;
            dy = (cy / d) * explodeDist;
            dz = (cz / d) * explodeDist;
        }

        double ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z;
        double vx = c.x - a.x, vy = c.y - a.y, vz = c.z - a.z;
        double nx = uy * vz - uz * vy;
        double ny = uz * vx - ux * vz;
        double nz = ux * vy - uy * vx;
        glNormal3d(nx, ny, nz);

        glVertex3d(a.x + dx, a.y + dy, a.z + dz);
        glVertex3d(b.x + dx, b.y + dy, b.z + dz);
        glVertex3d(c.x + dx, c.y + dy, c.z + dz);
    }
    glEnd();

    /* Draw edges around each exploded triangle so individual polygons stand out */
    glDisable(GL_LIGHTING);
    glLineWidth(2.0f);
    glColor3f(wireR, wireG, wireB);
    glBegin(GL_LINES);
    for (int i = 0; i < mesh->triangleCount; ++i) {
        const Triangle& t = mesh->triangles[i];
        const Vertex3& a = mesh->vertices[t.v0];
        const Vertex3& b = mesh->vertices[t.v1];
        const Vertex3& c = mesh->vertices[t.v2];

        double cx = (a.x + b.x + c.x) / 3.0;
        double cy = (a.y + b.y + c.y) / 3.0;
        double cz = (a.z + b.z + c.z) / 3.0;
        double d = std::sqrt(cx * cx + cy * cy + cz * cz);
        double dx = 0, dy = 0, dz = 0;
        if (d > 1e-4) {
            dx = (cx / d) * explodeDist;
            dy = (cy / d) * explodeDist;
            dz = (cz / d) * explodeDist;
        }

        glVertex3d(a.x + dx, a.y + dy, a.z + dz);
        glVertex3d(b.x + dx, b.y + dy, b.z + dz);

        glVertex3d(b.x + dx, b.y + dy, b.z + dz);
        glVertex3d(c.x + dx, c.y + dy, c.z + dz);

        glVertex3d(c.x + dx, c.y + dy, c.z + dz);
        glVertex3d(a.x + dx, a.y + dy, a.z + dz);
    }
    glEnd();
}

void meshDrawNormals(const Mesh* mesh, double length, float r, float g, float b) {
    glDisable(GL_LIGHTING);
    glColor3f(r, g, b);
    glLineWidth(1.8f);
    glBegin(GL_LINES);
    for (int i = 0; i < mesh->triangleCount; ++i) {
        const Triangle& t = mesh->triangles[i];
        const Vertex3& a = mesh->vertices[t.v0];
        const Vertex3& b = mesh->vertices[t.v1];
        const Vertex3& c = mesh->vertices[t.v2];

        double cx = (a.x + b.x + c.x) / 3.0;
        double cy = (a.y + b.y + c.y) / 3.0;
        double cz = (a.z + b.z + c.z) / 3.0;

        double ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z;
        double vx = c.x - a.x, vy = c.y - a.y, vz = c.z - a.z;
        double nx = uy * vz - uz * vy;
        double ny = uz * vx - ux * vz;
        double nz = ux * vy - uy * vx;
        double nd = std::sqrt(nx * nx + ny * ny + nz * nz);
        if (nd > 1e-6) {
            nx /= nd; ny /= nd; nz /= nd;
        }

        glVertex3d(cx, cy, cz);
        glVertex3d(cx + nx * length, cy + ny * length, cz + nz * length);
    }
    glEnd();

    /* Draw normal arrow tips */
    glPointSize(4.0f);
    glColor3f(1.0f, 1.0f, 0.4f);
    glBegin(GL_POINTS);
    for (int i = 0; i < mesh->triangleCount; ++i) {
        const Triangle& t = mesh->triangles[i];
        const Vertex3& a = mesh->vertices[t.v0];
        const Vertex3& b = mesh->vertices[t.v1];
        const Vertex3& c = mesh->vertices[t.v2];

        double cx = (a.x + b.x + c.x) / 3.0;
        double cy = (a.y + b.y + c.y) / 3.0;
        double cz = (a.z + b.z + c.z) / 3.0;

        double ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z;
        double vx = c.x - a.x, vy = c.y - a.y, vz = c.z - a.z;
        double nx = uy * vz - uz * vy;
        double ny = uz * vx - ux * vz;
        double nz = ux * vy - uy * vx;
        double nd = std::sqrt(nx * nx + ny * ny + nz * nz);
        if (nd > 1e-6) {
            nx /= nd; ny /= nd; nz /= nd;
        }
        glVertex3d(cx + nx * length, cy + ny * length, cz + nz * length);
    }
    glEnd();
}

void meshDrawVertexLabels(const Mesh* mesh, float r, float g, float b, int maxVerticesToLabel) {
    if (mesh->vertexCount > maxVerticesToLabel) return;
    glDisable(GL_LIGHTING);
    glColor3f(r, g, b);
    for (int i = 0; i < mesh->vertexCount; ++i) {
        const Vertex3& v = mesh->vertices[i];
        glRasterPos3d(v.x * 1.05, v.y * 1.05, v.z * 1.05);
        char buf[16];
        std::snprintf(buf, sizeof(buf), "v%d", i);
        for (const char* c = buf; *c; ++c) {
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_10, *c);
        }
    }
}

static void hsvToRgb(float h, float s, float v, float* r, float* g, float* b) {
    h = h - std::floor(h);
    float hPrime = h * 6.0f;
    int i = (int)hPrime;
    float f = hPrime - i;
    float p = v * (1.0f - s);
    float q = v * (1.0f - s * f);
    float t = v * (1.0f - s * (1.0f - f));
    switch (i % 6) {
        case 0: *r = v; *g = t; *b = p; break;
        case 1: *r = q; *g = v; *b = p; break;
        case 2: *r = p; *g = v; *b = t; break;
        case 3: *r = p; *g = q; *b = v; break;
        case 4: *r = t; *g = p; *b = v; break;
        default:*r = v; *g = p; *b = q; break;
    }
}

int meshBuildTotalSteps(const Mesh* mesh) {
    if (!mesh) return 1;
    return mesh->vertexCount + mesh->edgeCount + mesh->triangleCount + 1;
}

int meshDrawBuildStep(const Mesh* mesh, int step,
                      int* outPhase, int* outSubStep, int* outSubTotal,
                      char* outFaceText, int faceTextSize) {
    int V = mesh->vertexCount;
    int E = mesh->edgeCount;
    int F = mesh->triangleCount;

    if (outFaceText && faceTextSize > 0) outFaceText[0] = '\0';

    int phase = 1;
    int subStep = 0;
    int subTotal = 1;

    if (step < V) {
        /* Phase 1: Vertices appearing one by one */
        phase = 1;
        subStep = step;
        subTotal = V;

        glDisable(GL_LIGHTING);

        /* Draw past vertices */
        glPointSize(6.0f);
        glColor3f(0.2f, 0.85f, 0.95f);
        glBegin(GL_POINTS);
        for (int i = 0; i <= step && i < V; ++i) {
            glVertex3d(mesh->vertices[i].x, mesh->vertices[i].y, mesh->vertices[i].z);
        }
        glEnd();

        /* Highlight newest vertex */
        if (step >= 0 && step < V) {
            glPointSize(10.0f);
            glColor3f(1.0f, 0.9f, 0.2f);
            glBegin(GL_POINTS);
            glVertex3d(mesh->vertices[step].x, mesh->vertices[step].y, mesh->vertices[step].z);
            glEnd();
        }

        /* Draw labels for visible vertices */
        glColor3f(1.0f, 1.0f, 1.0f);
        for (int i = 0; i <= step && i < V; ++i) {
            glRasterPos3d(mesh->vertices[i].x * 1.08, mesh->vertices[i].y * 1.08, mesh->vertices[i].z * 1.08);
            char buf[16];
            std::snprintf(buf, sizeof(buf), "v%d", i);
            for (const char* c = buf; *c; ++c)
                glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
        }
    } else if (step < V + E) {
        /* Phase 2: Edges connecting vertices */
        phase = 2;
        subStep = step - V;
        subTotal = E;

        glDisable(GL_LIGHTING);

        /* All vertices faintly */
        glPointSize(4.0f);
        glColor3f(0.4f, 0.6f, 0.7f);
        glBegin(GL_POINTS);
        for (int i = 0; i < V; ++i) {
            glVertex3d(mesh->vertices[i].x, mesh->vertices[i].y, mesh->vertices[i].z);
        }
        glEnd();

        /* Draw established edges */
        glLineWidth(2.0f);
        glColor3f(0.25f, 0.80f, 0.90f);
        glBegin(GL_LINES);
        for (int i = 0; i < subStep && i < E; ++i) {
            const Vertex3& a = mesh->vertices[mesh->edges[i].a];
            const Vertex3& bv = mesh->vertices[mesh->edges[i].b];
            glVertex3d(a.x, a.y, a.z);
            glVertex3d(bv.x, bv.y, bv.z);
        }
        glEnd();

        /* Highlight newest edge in thick bright yellow */
        if (subStep >= 0 && subStep < E) {
            glLineWidth(4.0f);
            glColor3f(1.0f, 0.90f, 0.15f);
            glBegin(GL_LINES);
            const Vertex3& a = mesh->vertices[mesh->edges[subStep].a];
            const Vertex3& bv = mesh->vertices[mesh->edges[subStep].b];
            glVertex3d(a.x, a.y, a.z);
            glVertex3d(bv.x, bv.y, bv.z);
            glEnd();

            /* Highlight its two endpoints */
            glPointSize(8.0f);
            glColor3f(1.0f, 0.5f, 0.1f);
            glBegin(GL_POINTS);
            glVertex3d(a.x, a.y, a.z);
            glVertex3d(bv.x, bv.y, bv.z);
            glEnd();
        }
    } else if (step < V + E + F) {
        /* Phase 3: Faces filled one by one with distinct colors */
        phase = 3;
        subStep = step - (V + E);
        subTotal = F;

        /* Faint wireframe underlying structure */
        glDisable(GL_LIGHTING);
        glLineWidth(1.0f);
        glColor3f(0.20f, 0.25f, 0.32f);
        glBegin(GL_LINES);
        for (int i = 0; i < E; ++i) {
            const Vertex3& a = mesh->vertices[mesh->edges[i].a];
            const Vertex3& bv = mesh->vertices[mesh->edges[i].b];
            glVertex3d(a.x, a.y, a.z);
            glVertex3d(bv.x, bv.y, bv.z);
        }
        glEnd();

        /* Filled faces */
        glEnable(GL_LIGHTING);
        for (int i = 0; i <= subStep && i < F; ++i) {
            const Triangle& t = mesh->triangles[i];
            const Vertex3& a = mesh->vertices[t.v0];
            const Vertex3& b = mesh->vertices[t.v1];
            const Vertex3& c = mesh->vertices[t.v2];

            /* Distinct color using golden ratio */
            float hue = i * 0.618033988749895f;
            float fr, fg, fb;
            hsvToRgb(hue, 0.80f, 0.95f, &fr, &fg, &fb);

            if (i == subStep) {
                /* Newest face: glowing or extra bright */
                fr = fr * 0.5f + 0.5f;
                fg = fg * 0.5f + 0.5f;
                fb = fb * 0.5f + 0.5f;
            }

            glColor3f(fr, fg, fb);
            glBegin(GL_TRIANGLES);
            double ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z;
            double vx = c.x - a.x, vy = c.y - a.y, vz = c.z - a.z;
            double nx = uy * vz - uz * vy;
            double ny = uz * vx - ux * vz;
            double nz = ux * vy - uy * vx;
            glNormal3d(nx, ny, nz);
            glVertex3d(a.x, a.y, a.z);
            glVertex3d(b.x, b.y, b.z);
            glVertex3d(c.x, c.y, c.z);
            glEnd();
        }

        /* Border on the newest face */
        if (subStep >= 0 && subStep < F) {
            glDisable(GL_LIGHTING);
            glLineWidth(3.0f);
            glColor3f(1.0f, 1.0f, 1.0f);
            const Triangle& t = mesh->triangles[subStep];
            const Vertex3& a = mesh->vertices[t.v0];
            const Vertex3& b = mesh->vertices[t.v1];
            const Vertex3& c = mesh->vertices[t.v2];
            glBegin(GL_LINE_LOOP);
            glVertex3d(a.x, a.y, a.z);
            glVertex3d(b.x, b.y, b.z);
            glVertex3d(c.x, c.y, c.z);
            glEnd();

            if (outFaceText && faceTextSize > 0) {
                std::snprintf(outFaceText, faceTextSize, "Face %d = (v%d, v%d, v%d)",
                              subStep, t.v0, t.v1, t.v2);
            }
        }
    } else {
        /* Phase 4: Full shaded solid */
        phase = 4;
        subStep = 1;
        subTotal = 1;
        glEnable(GL_LIGHTING);
        meshDrawSolid(mesh, 0.20f, 0.75f, 0.85f);
        glDisable(GL_LIGHTING);
        meshDrawWireframe(mesh, 1.0f, 1.0f, 1.0f, 0);
    }

    if (outPhase) *outPhase = phase;
    if (outSubStep) *outSubStep = subStep;
    if (outSubTotal) *outSubTotal = subTotal;
    return phase;
}

void meshCopyTransformed(const Mesh* src, Mesh* dst, const double matrix[16]) {
    if (!dst->vertices || dst->vertexCount != src->vertexCount) {
        meshFree(dst);
        dst->vertices = (Vertex3*)std::malloc(sizeof(Vertex3) * src->vertexCount);
        dst->triangles = (Triangle*)std::malloc(sizeof(Triangle) * src->triangleCount);
        dst->edges = (Edge*)std::malloc(sizeof(Edge) * src->edgeCount);
        dst->vertexCount = src->vertexCount;
        dst->triangleCount = src->triangleCount;
        dst->edgeCount = src->edgeCount;
        std::memcpy(dst->triangles, src->triangles, sizeof(Triangle) * src->triangleCount);
        std::memcpy(dst->edges, src->edges, sizeof(Edge) * src->edgeCount);
        dst->name = src->name;
    }
    Mat4 m;
    matCopy((const double*)matrix, m);
    for (int i = 0; i < src->vertexCount; ++i) {
        transformPoint(m, src->vertices[i].x, src->vertices[i].y, src->vertices[i].z,
                       &dst->vertices[i].x, &dst->vertices[i].y, &dst->vertices[i].z);
    }
}

const char* objectName(ObjectType type) {
    switch (type) {
        case OBJ_CUBE: return "Cube";
        case OBJ_PYRAMID: return "Pyramid";
        case OBJ_SPHERE: return "Sphere";
        case OBJ_HUMAN: return "3D Human Figure";
        case OBJ_CYLINDER: return "Cylinder";
        default: return "Object";
    }
}
