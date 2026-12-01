#include "projections.h"

#if defined(_WIN32)
#include <windows.h>
#include <GL/freeglut.h>
#elif defined(__APPLE__)
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <cstdio>
#include <cmath>
#include <cstring>
#include <cstdlib>

static double pDeg2Rad(double d) { return d * M_PI / 180.0; }

void initProjectionParams(ProjectionParams* p) {
    p->obliqueAngleDeg = 45.0;
    p->obliqueFactor = 1.0;
    p->perspDist = 4.5;
    p->dimetricAngleY = 20.7;
    p->dimetricAngleX = 22.2;
    p->trimetricAngleY = 30.0;
    p->trimetricAngleX = 15.0;
    p->persp2AngleY = 30.0;
    p->persp3AngleY = 30.0;
    p->persp3AngleX = 20.0;
}

void computeProjectionMatrix(ProjectionType type, const ProjectionParams* p, Mat4 outM) {
    matIdentity(outM);

    switch (type) {
        case PROJ_ORTHO_FRONT:
            outM[10] = 0.0;
            break;

        case PROJ_ORTHO_TOP:
            outM[0] = 1.0;
            outM[5] = 0.0;
            outM[6] = -1.0;
            outM[10] = 0.0;
            break;

        case PROJ_ORTHO_SIDE:
            outM[0] = 0.0;
            outM[8] = 1.0;
            outM[5] = 1.0;
            outM[10] = 0.0;
            break;

        case PROJ_AXONO_ISOMETRIC: {
            Mat4 ry, rx, rot;
            matIdentity(ry);
            matRotateY(ry, 45.0);
            matIdentity(rx);
            matRotateX(rx, 35.264);
            matMultiply(rx, ry, rot);
            rot[2] = rot[6] = rot[10] = rot[14] = 0.0;
            matCopy(rot, outM);
            break;
        }

        case PROJ_AXONO_DIMETRIC: {
            Mat4 ry, rx, rot;
            matIdentity(ry);
            matRotateY(ry, p->dimetricAngleY);
            matIdentity(rx);
            matRotateX(rx, p->dimetricAngleX);
            matMultiply(rx, ry, rot);
            rot[2] = rot[6] = rot[10] = rot[14] = 0.0;
            matCopy(rot, outM);
            break;
        }

        case PROJ_AXONO_TRIMETRIC: {
            Mat4 ry, rx, rot;
            matIdentity(ry);
            matRotateY(ry, p->trimetricAngleY);
            matIdentity(rx);
            matRotateX(rx, p->trimetricAngleX);
            matMultiply(rx, ry, rot);
            rot[2] = rot[6] = rot[10] = rot[14] = 0.0;
            matCopy(rot, outM);
            break;
        }

        case PROJ_OBLIQUE_CAVALIER: {
            double rad = pDeg2Rad(p->obliqueAngleDeg);
            double L = 1.0;
            outM[0] = 1.0;
            outM[5] = 1.0;
            outM[8] = L * std::cos(rad);
            outM[9] = L * std::sin(rad);
            outM[10] = 0.0;
            break;
        }

        case PROJ_OBLIQUE_CABINET: {
            double rad = pDeg2Rad(p->obliqueAngleDeg);
            double L = 0.5;
            outM[0] = 1.0;
            outM[5] = 1.0;
            outM[8] = L * std::cos(rad);
            outM[9] = L * std::sin(rad);
            outM[10] = 0.0;
            break;
        }

        case PROJ_PERSP_1POINT: {
            double d = p->perspDist;
            if (std::abs(d) < 0.1) d = 0.1;
            outM[0] = 1.0;
            outM[5] = 1.0;
            outM[10] = 0.0;
            outM[11] = 1.0 / d;
            outM[15] = 1.0;
            break;
        }

        case PROJ_PERSP_2POINT: {
            Mat4 ry, persp;
            matIdentity(ry);
            matRotateY(ry, p->persp2AngleY);

            matIdentity(persp);
            double d = p->perspDist;
            if (std::abs(d) < 0.1) d = 0.1;
            persp[0] = 1.0;
            persp[5] = 1.0;
            persp[10] = 0.0;
            persp[11] = 1.0 / d;
            persp[15] = 1.0;

            matMultiply(persp, ry, outM);
            break;
        }

        case PROJ_PERSP_3POINT: {
            Mat4 ry, rx, rot, persp;
            matIdentity(ry);
            matRotateY(ry, p->persp3AngleY);
            matIdentity(rx);
            matRotateX(rx, p->persp3AngleX);
            matMultiply(rx, ry, rot);

            matIdentity(persp);
            double d = p->perspDist;
            if (std::abs(d) < 0.1) d = 0.1;
            persp[0] = 1.0;
            persp[5] = 1.0;
            persp[10] = 0.0;
            persp[11] = 1.0 / d;
            persp[15] = 1.0;

            matMultiply(persp, rot, outM);
            break;
        }

        default:
            break;
    }
}

void projectPoint2D(const Mat4 m, double x, double y, double z, double* px, double* py) {
    double X = m[0] * x + m[4] * y + m[8] * z + m[12];
    double Y = m[1] * x + m[5] * y + m[9] * z + m[13];
    double W = m[3] * x + m[7] * y + m[11] * z + m[15];
    if (std::abs(W) < 1e-6) W = (W < 0.0 ? -1e-6 : 1e-6);
    *px = X / W;
    *py = Y / W;
}

const char* projectionName(ProjectionType type) {
    switch (type) {
        case PROJ_ORTHO_FRONT: return "Orthographic: Front View";
        case PROJ_ORTHO_TOP: return "Orthographic: Top View";
        case PROJ_ORTHO_SIDE: return "Orthographic: Side View";
        case PROJ_AXONO_ISOMETRIC: return "Axonometric: Isometric";
        case PROJ_AXONO_DIMETRIC: return "Axonometric: Dimetric";
        case PROJ_AXONO_TRIMETRIC: return "Axonometric: Trimetric";
        case PROJ_OBLIQUE_CAVALIER: return "Oblique: Cavalier (45 deg, L=1.0)";
        case PROJ_OBLIQUE_CABINET: return "Oblique: Cabinet (63.4 deg, L=0.5)";
        case PROJ_PERSP_1POINT: return "Perspective: 1-Point";
        case PROJ_PERSP_2POINT: return "Perspective: 2-Point";
        case PROJ_PERSP_3POINT: return "Perspective: 3-Point";
        default: return "Projection";
    }
}

const char* projectionCategory(ProjectionType type) {
    switch (type) {
        case PROJ_ORTHO_FRONT:
        case PROJ_ORTHO_TOP:
        case PROJ_ORTHO_SIDE:
            return "Orthographic (Parallel)";
        case PROJ_AXONO_ISOMETRIC:
        case PROJ_AXONO_DIMETRIC:
        case PROJ_AXONO_TRIMETRIC:
            return "Axonometric (Rotated Ortho)";
        case PROJ_OBLIQUE_CAVALIER:
        case PROJ_OBLIQUE_CABINET:
            return "Oblique (Angled Projectors)";
        case PROJ_PERSP_1POINT:
        case PROJ_PERSP_2POINT:
        case PROJ_PERSP_3POINT:
            return "Perspective (Converging Rays)";
        default:
            return "Projection";
    }
}

const char* projectionDescription(ProjectionType type) {
    switch (type) {
        case PROJ_ORTHO_FRONT:
            return "Viewing down -Z. True X and Y dimensions preserved.";
        case PROJ_ORTHO_TOP:
            return "Viewing down -Y. Horizontal plane (X vs -Z).";
        case PROJ_ORTHO_SIDE:
            return "Viewing down -X. Profile plane (Z vs Y).";
        case PROJ_AXONO_ISOMETRIC:
            return "Equal scale on all 3 axes (theta=35.3 deg, phi=45 deg).";
        case PROJ_AXONO_DIMETRIC:
            return "Two axes foreshortened equally; one axis scaled differently.";
        case PROJ_AXONO_TRIMETRIC:
            return "All three axes foreshortened at different ratios.";
        case PROJ_OBLIQUE_CAVALIER:
            return "Front face true scale. Receding axis full length (L=1.0) at 45 deg.";
        case PROJ_OBLIQUE_CABINET:
            return "Front face true scale. Receding axis half length (L=0.5) at 63.4 deg.";
        case PROJ_PERSP_1POINT:
            return "One vanishing point along Z. Depth lines converge.";
        case PROJ_PERSP_2POINT:
            return "Two vanishing points along horizon line.";
        case PROJ_PERSP_3POINT:
            return "Three vanishing points. Width, height, and depth converge.";
        default:
            return "";
    }
}

const char* projectionFormula(ProjectionType type) {
    switch (type) {
        case PROJ_ORTHO_FRONT: return "x' = x,  y' = y";
        case PROJ_ORTHO_TOP: return "x' = x,  y' = -z";
        case PROJ_ORTHO_SIDE: return "x' = z,  y' = y";
        case PROJ_AXONO_ISOMETRIC: return "P_ortho * Rx(35.26 deg) * Ry(45 deg)";
        case PROJ_AXONO_DIMETRIC: return "P_ortho * Rx(theta) * Ry(phi)";
        case PROJ_AXONO_TRIMETRIC: return "P_ortho * Rx(theta) * Ry(phi)";
        case PROJ_OBLIQUE_CAVALIER: return "x' = x + z*cos(theta), y' = y + z*sin(theta)";
        case PROJ_OBLIQUE_CABINET: return "x' = x + 0.5*z*cos(theta), y' = y + 0.5*z*sin(theta)";
        case PROJ_PERSP_1POINT: return "x' = x / (1 + z/d),  y' = y / (1 + z/d)";
        case PROJ_PERSP_2POINT: return "P_persp * Ry(theta)";
        case PROJ_PERSP_3POINT: return "P_persp * Rx(phi) * Ry(theta)";
        default: return "";
    }
}

static void drawTextHelper(int x, int y, const char* s, void* font = GLUT_BITMAP_HELVETICA_12) {
    glRasterPos2i(x, y);
    for (const char* c = s; *c; ++c)
        glutBitmapCharacter(font, *c);
}

static int textWidthHelper(void* font, const char* s) {
    int w = 0;
    for (const char* c = s; *c; ++c)
        w += glutBitmapWidth(font, *c);
    return w;
}

static int drawWrappedTextHelper(int x, int startY, int maxWidth, const char* text, void* font, int lineSpacing) {
    if (!text || !*text) return startY;
    char buffer[512];
    std::strncpy(buffer, text, sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = '\0';

    char* word = std::strtok(buffer, " ");
    char currentLine[512] = "";
    int y = startY;

    while (word != nullptr) {
        char testLine[512];
        if (currentLine[0] == '\0') {
            std::snprintf(testLine, sizeof(testLine), "%s", word);
        } else {
            std::snprintf(testLine, sizeof(testLine), "%s %s", currentLine, word);
        }

        if (textWidthHelper(font, testLine) <= maxWidth) {
            std::strcpy(currentLine, testLine);
        } else {
            if (currentLine[0] != '\0') {
                drawTextHelper(x, y, currentLine, font);
                y += lineSpacing;
            }
            std::strcpy(currentLine, word);
        }
        word = std::strtok(nullptr, " ");
    }
    if (currentLine[0] != '\0') {
        drawTextHelper(x, y, currentLine, font);
        y += lineSpacing;
    }
    return y;
}

static void fillRectHelper(int x, int y, int w, int h, float r, float g, float b, float a = 1.0f) {
    glColor4f(r, g, b, a);
    glBegin(GL_QUADS);
    glVertex2i(x, y);
    glVertex2i(x + w, y);
    glVertex2i(x + w, y + h);
    glVertex2i(x, y + h);
    glEnd();
}

static void strokeRectHelper(int x, int y, int w, int h, float r, float g, float b) {
    glColor3f(r, g, b);
    glLineWidth(1.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2i(x, y);
    glVertex2i(x + w, y);
    glVertex2i(x + w, y + h);
    glVertex2i(x, y + h);
    glEnd();
}

/* Helper to project and render a mesh as a 2D flat wireframe inside a canvas rect */
static void renderMesh2D(const Mesh* mesh, const Mat4 projM,
                         int cx, int cy, double scale,
                         float r, float g, float b, float lineWidth) {
    if (!mesh || mesh->vertexCount == 0 || mesh->edgeCount == 0) return;

    int count = mesh->vertexCount;
    double* sx = (double*)std::malloc(sizeof(double) * count);
    double* sy = (double*)std::malloc(sizeof(double) * count);
    if (!sx || !sy) {
        if (sx) std::free(sx);
        if (sy) std::free(sy);
        return;
    }

    for (int i = 0; i < count; ++i) {
        double px, py;
        projectPoint2D(projM, mesh->vertices[i].x, mesh->vertices[i].y, mesh->vertices[i].z, &px, &py);
        sx[i] = cx + px * scale;
        sy[i] = cy - py * scale;
    }

    glLineWidth(lineWidth);
    glColor3f(r, g, b);
    glBegin(GL_LINES);
    for (int i = 0; i < mesh->edgeCount; ++i) {
        int a = mesh->edges[i].a;
        int bv = mesh->edges[i].b;
        if (a >= 0 && a < count && bv >= 0 && bv < count) {
            glVertex2d(sx[a], sy[a]);
            glVertex2d(sx[bv], sy[bv]);
        }
    }
    glEnd();

    glPointSize(3.5f);
    glColor3f(r * 0.8f + 0.2f, g * 0.8f + 0.2f, b * 0.8f + 0.2f);
    glBegin(GL_POINTS);
    for (int i = 0; i < count; ++i) {
        glVertex2d(sx[i], sy[i]);
    }
    glEnd();

    std::free(sx);
    std::free(sy);
}

void draw2DProjectionView(int panelX, int panelY, int panelW, int panelH,
                          ProjectionType type, const ProjectionParams* params,
                          const Mesh* origMesh, const Mesh* transMesh,
                          bool showBoth, const Mat4 transformMat,
                          bool isHovered, bool isDragging) {
    (void)transformMat;

    Mat4 projM;
    computeProjectionMatrix(type, params, projM);

    /* Background for 2D panel */
    fillRectHelper(panelX, panelY, panelW, panelH, 0.08f, 0.09f, 0.12f);

    int margin = 10;
    int innerX = panelX + margin;
    int innerW = panelW - margin * 2;
    int curY = panelY + 8;

    /* Section Title */
    curY += 8;
    glColor3f(0.36f, 0.88f, 1.0f);
    drawTextHelper(innerX, curY + 12, "2D Projection View", GLUT_BITMAP_HELVETICA_12);
    curY += 12 + 6;

    /* Projection Name & Category */
    glColor3f(1.0f, 0.88f, 0.25f);
    drawTextHelper(innerX, curY + 11, projectionName(type), GLUT_BITMAP_HELVETICA_12);
    curY += 15;

    glColor3f(0.70f, 0.78f, 0.88f);
    drawTextHelper(innerX, curY + 10, projectionCategory(type), GLUT_BITMAP_HELVETICA_10);
    curY += 15;

    /* Keep 2D drawing box square with 10 px margin inside the panel */
    int maxBoxH = (panelY + panelH) - curY - 170;
    if (maxBoxH > innerW) maxBoxH = innerW;
    if (maxBoxH < 120) maxBoxH = 120;
    int boxSize = maxBoxH;

    int canvasX = panelX + (panelW - boxSize) / 2;
    int canvasY = curY;
    int canvasW = boxSize;
    int canvasH = boxSize;

    /* Canvas background and border */
    fillRectHelper(canvasX, canvasY, canvasW, canvasH, 0.04f, 0.05f, 0.07f);
    if (isHovered || isDragging) {
        strokeRectHelper(canvasX, canvasY, canvasW, canvasH, 0.45f, 0.85f, 1.0f);
    } else {
        strokeRectHelper(canvasX, canvasY, canvasW, canvasH, 0.26f, 0.32f, 0.42f);
    }

    int cx = canvasX + canvasW / 2;
    int cy = canvasY + canvasH / 2;
    double scale = (canvasH / 2) * 0.44;

    /* 2D Grid */
    glColor3f(0.16f, 0.20f, 0.26f);
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    for (int g = -5; g <= 5; ++g) {
        int gx = cx + (int)(g * scale);
        int gy = cy + (int)(g * scale);
        if (gx >= canvasX && gx <= canvasX + canvasW) {
            glVertex2i(gx, canvasY);
            glVertex2i(gx, canvasY + canvasH);
        }
        if (gy >= canvasY && gy <= canvasY + canvasH) {
            glVertex2i(canvasX, gy);
            glVertex2i(canvasX + canvasW, gy);
        }
    }
    glEnd();

    /* 2D Axes: X in red, Y in green */
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glColor3f(1.0f, 0.25f, 0.25f);
    glVertex2i(canvasX + 4, cy);
    glVertex2i(canvasX + canvasW - 4, cy);
    glColor3f(0.25f, 0.95f, 0.35f);
    glVertex2i(cx, canvasY + canvasH - 4);
    glVertex2i(cx, canvasY + 4);
    glEnd();

    /* Axis label markings inside the box with 4 px inset so they are never cut */
    glColor3f(1.0f, 0.35f, 0.35f);
    drawTextHelper(canvasX + canvasW - 16, cy - 4, "x'", GLUT_BITMAP_HELVETICA_10);
    glColor3f(0.35f, 1.0f, 0.45f);
    drawTextHelper(cx + 4, canvasY + 14, "y'", GLUT_BITMAP_HELVETICA_10);
    glColor3f(0.6f, 0.65f, 0.72f);
    drawTextHelper(cx - 10, cy + 12, "O", GLUT_BITMAP_HELVETICA_10);

    /* Render original mesh in Cyan */
    renderMesh2D(origMesh, projM, cx, cy, scale, 0.15f, 0.90f, 0.95f, 1.4f);

    /* Render transformed mesh in Orange */
    if (showBoth || transMesh != origMesh) {
        renderMesh2D(transMesh, projM, cx, cy, scale, 1.00f, 0.50f, 0.10f, 2.0f);
    }

    curY = canvasY + canvasH + 8;

    /* Interactive hint under canvas */
    glColor3f(0.36f, 0.88f, 1.0f);
    char dragBuf[128] = "Drag 2D: Adjust projection parameters";
    switch (type) {
        case PROJ_OBLIQUE_CAVALIER:
        case PROJ_OBLIQUE_CABINET:
            std::snprintf(dragBuf, sizeof(dragBuf), "Drag 2D: Oblique angle = %.1f deg", params->obliqueAngleDeg);
            break;
        case PROJ_PERSP_1POINT:
        case PROJ_PERSP_2POINT:
        case PROJ_PERSP_3POINT:
            std::snprintf(dragBuf, sizeof(dragBuf), "Drag 2D: Focal distance d = %.2f", params->perspDist);
            break;
        case PROJ_AXONO_DIMETRIC:
            std::snprintf(dragBuf, sizeof(dragBuf), "Drag 2D: Dimetric Y=%.1f X=%.1f", params->dimetricAngleY, params->dimetricAngleX);
            break;
        case PROJ_AXONO_TRIMETRIC:
            std::snprintf(dragBuf, sizeof(dragBuf), "Drag 2D: Trimetric Y=%.1f X=%.1f", params->trimetricAngleY, params->trimetricAngleX);
            break;
        default:
            break;
    }
    curY = drawWrappedTextHelper(innerX, curY + 10, innerW, dragBuf, GLUT_BITMAP_HELVETICA_10, 13);
    curY += 2;

    /* Description (Word-wrapped) */
    glColor3f(0.88f, 0.90f, 0.95f);
    curY = drawWrappedTextHelper(innerX, curY + 10, innerW, projectionDescription(type), GLUT_BITMAP_HELVETICA_10, 13);
    curY += 2;

    /* Formula line (Word-wrapped) */
    char fbuf[160];
    std::snprintf(fbuf, sizeof(fbuf), "Formula: %s", projectionFormula(type));
    glColor3f(1.0f, 0.85f, 0.25f);
    curY = drawWrappedTextHelper(innerX, curY + 10, innerW, fbuf, GLUT_BITMAP_HELVETICA_10, 13);
    curY += 2;

    /* Sample vertex mapping */
    if (transMesh && transMesh->vertexCount > 0) {
        double vx = transMesh->vertices[0].x;
        double vy = transMesh->vertices[0].y;
        double vz = transMesh->vertices[0].z;
        double px, py;
        projectPoint2D(projM, vx, vy, vz, &px, &py);
        char vbuf[128];
        std::snprintf(vbuf, sizeof(vbuf), "v0: (%.2f, %.2f, %.2f) -> (%.2f, %.2f)", vx, vy, vz, px, py);
        glColor3f(0.40f, 0.95f, 0.55f);
        drawTextHelper(innerX, curY + 11, vbuf, GLUT_BITMAP_HELVETICA_10);
        curY += 15;
    }

    /* 4x4 Projection Matrix Box (Monospaced font, computed exact width, 10px margin) */
    char sampleRow[64];
    std::snprintf(sampleRow, sizeof(sampleRow), "| %7.2f %7.2f %7.2f %7.2f |", 0.0, 0.0, 0.0, 0.0);
    int matTextW = textWidthHelper(GLUT_BITMAP_8_BY_13, sampleRow);
    int matBoxW = matTextW + 16;
    if (matBoxW > innerW) matBoxW = innerW;
    int matBoxX = panelX + (panelW - matBoxW) / 2;
    int matBoxY = curY + 2;
    int matBoxH = 68;

    fillRectHelper(matBoxX, matBoxY, matBoxW, matBoxH, 0.04f, 0.05f, 0.08f);
    strokeRectHelper(matBoxX, matBoxY, matBoxW, matBoxH, 0.28f, 0.34f, 0.44f);

    glColor3f(0.36f, 0.88f, 1.0f);
    drawTextHelper(matBoxX + 8, matBoxY + 12, "CPU Projection Matrix (4x4):", GLUT_BITMAP_HELVETICA_10);

    glColor3f(0.95f, 0.96f, 0.98f);
    for (int r = 0; r < 4; ++r) {
        char mbuf[96];
        std::snprintf(mbuf, sizeof(mbuf), "| %7.2f %7.2f %7.2f %7.2f |",
                      projM[0 * 4 + r], projM[1 * 4 + r], projM[2 * 4 + r], projM[3 * 4 + r]);
        drawTextHelper(matBoxX + 8, matBoxY + 25 + r * 11, mbuf, GLUT_BITMAP_8_BY_13);
    }
}

void drawProjectionGallery(int winW, int winH,
                           const ProjectionParams* params,
                           const Mesh* origMesh, const Mesh* transMesh,
                           bool showBoth, ProjectionType currentSelected) {
    fillRectHelper(0, 0, winW, winH, 0.04f, 0.05f, 0.07f, 0.98f);

    glColor3f(0.36f, 0.88f, 1.0f);
    drawTextHelper(24, 30, "Projection Gallery (All 11 Projections)", GLUT_BITMAP_HELVETICA_18);
    glColor3f(0.75f, 0.80f, 0.88f);
    drawTextHelper(winW - 360, 30, "Press 'K' or 'Esc' to exit gallery", GLUT_BITMAP_HELVETICA_12);

    int cols = 4;
    int rows = 3;
    int marginX = 24;
    int marginY = 50;
    int bottomPad = 30;
    int availW = winW - marginX * 2;
    int availH = winH - marginY - bottomPad;
    int gap = 14;
    int cellW = (availW - (cols - 1) * gap) / cols;
    int cellH = (availH - (rows - 1) * gap) / rows;

    for (int i = 0; i < (int)PROJ_COUNT; ++i) {
        ProjectionType pt = (ProjectionType)i;
        int col = i % cols;
        int row = i / cols;
        int cellX = marginX + col * (cellW + gap);
        int cellY = marginY + row * (cellH + gap);

        bool isCurrent = (pt == currentSelected);

        fillRectHelper(cellX, cellY, cellW, cellH, 0.08f, 0.09f, 0.12f);
        if (isCurrent) {
            strokeRectHelper(cellX, cellY, cellW, cellH, 1.0f, 0.85f, 0.2f);
            strokeRectHelper(cellX + 1, cellY + 1, cellW - 2, cellH - 2, 1.0f, 0.85f, 0.2f);
        } else {
            strokeRectHelper(cellX, cellY, cellW, cellH, 0.20f, 0.24f, 0.30f);
        }

        if (isCurrent) {
            glColor3f(1.0f, 0.85f, 0.2f);
        } else {
            glColor3f(0.36f, 0.88f, 1.0f);
        }
        drawTextHelper(cellX + 8, cellY + 16, projectionName(pt), GLUT_BITMAP_HELVETICA_10);

        int canvasY = cellY + 22;
        int canvasH = cellH - 26;
        int canvasW = cellW - 16;
        int canvasX = cellX + 8;

        int ccx = canvasX + canvasW / 2;
        int ccy = canvasY + canvasH / 2;
        double cscale = (canvasH / 2) * 0.48;

        Mat4 m;
        computeProjectionMatrix(pt, params, m);

        glLineWidth(1.0f);
        glColor3f(0.18f, 0.22f, 0.28f);
        glBegin(GL_LINES);
        glVertex2i(canvasX, ccy);
        glVertex2i(canvasX + canvasW, ccy);
        glVertex2i(ccx, canvasY);
        glVertex2i(ccx, canvasY + canvasH);
        glEnd();

        renderMesh2D(origMesh, m, ccx, ccy, cscale, 0.15f, 0.85f, 0.90f, 1.2f);

        if (showBoth || transMesh != origMesh) {
            renderMesh2D(transMesh, m, ccx, ccy, cscale, 1.00f, 0.50f, 0.10f, 1.6f);
        }
    }

    glColor3f(0.40f, 0.95f, 0.55f);
    drawTextHelper(24, winH - 10, "Cyan = Original Mesh  |  Orange = Transformed Mesh  |  Yellow box = Active projection", GLUT_BITMAP_HELVETICA_12);
}
