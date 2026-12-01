/*
 * 3D Polygon Mesh Viewer & Shading Simulator
 * OpenGL fixed pipeline + GLUT/freeglut
 */

#if defined(_WIN32)
#include <windows.h>
#endif

#if defined(_WIN32)
#include <GL/freeglut.h>
#elif defined(__APPLE__)
#include <GLUT/glut.h>
#include "mac_drawable.h"
#else
#include <GL/glut.h>
#endif

#include "objects.h"
#include "transformations.h"
#include "projections.h"

#include <cstdio>
#include <cstring>
#include <cmath>
#include <cstdlib>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Window sizes and event sizes */
static int gWinW = 1260;
static int gWinH = 820;
static int gGlutW = 1260;
static int gGlutH = 820;

/* Layout Dimensions */
static const int TOP_H = 64;
static const int LEARN_H = 260;   /* 260 px for title + buttons + explanation + matrix */
static const int STATUS_H = 28;
static const int LEFT_W = 250;    /* 250 px */
static const int RIGHT_W = 340;   /* 340 px */
static const int UI_PAD = 12;

static const int BOT_H = LEARN_H + STATUS_H;

/* High-Contrast Palette */
static const float COL_TOP[]    = {0.11f, 0.13f, 0.17f};
static const float COL_SIDE[]   = {0.09f, 0.10f, 0.13f};
static const float COL_LEARN[]  = {0.07f, 0.08f, 0.11f};
static const float COL_STATUS[] = {0.05f, 0.06f, 0.08f};
static const float COL_BORDER[] = {0.26f, 0.31f, 0.40f};
static const float COL_TITLE[]  = {1.00f, 1.00f, 1.00f};
static const float COL_TEXT[]   = {0.95f, 0.96f, 0.98f};
static const float COL_MUTED[]  = {0.70f, 0.74f, 0.82f};
static const float COL_ACCENT[] = {0.36f, 0.88f, 1.00f};
static const float COL_HINT[]   = {0.40f, 0.95f, 1.00f};
static const float COL_OK[]     = {0.40f, 0.95f, 0.55f};
static const float COL_GOLD[]   = {1.00f, 0.85f, 0.20f};
static const float COL_PINK[]   = {1.00f, 0.45f, 0.85f};

struct UiLayout {
    int winW, winH;
    int midTop;
    int learnTop;
    int statusTop;
    int midH;
    int vpBottom;
    int vpW;
};

struct PanelLayout {
    int x, y;
    int w, h;
    int pad;
    int innerX;
    int innerW;
    int curY;
};

enum ButtonId {
    BTN_NONE = 0,
    /* Objects */
    BTN_OBJ_CUBE = 1,
    BTN_OBJ_PYRAMID,
    BTN_OBJ_SPHERE,
    BTN_OBJ_HUMAN,
    BTN_OBJ_CYLINDER,
    /* Display */
    BTN_DISP_WIRE,
    BTN_DISP_SOLID,
    BTN_DISP_ORIG,
    BTN_DISP_BOTH,
    BTN_DISP_EXPLODE,
    BTN_DISP_NORMALS,
    BTN_DISP_LABELS,
    /* Transformations */
    BTN_MODE_VIEW,
    BTN_MODE_TRANS,
    BTN_MODE_SCALE,
    BTN_MODE_ROT,
    BTN_MODE_REFLECT,
    BTN_MODE_SHEAR,
    BTN_MODE_COMP,
    /* Projections */
    BTN_PROJ_PREV,
    BTN_PROJ_NEXT,
    BTN_PROJ_GALLERY,
    /* Mesh demo */
    BTN_DEMO_BUILD,
    BTN_HELP,
    BTN_RESET,

    /* Interactive Transformation Sub-Buttons */
    BTN_XFORM_AXIS_X,
    BTN_XFORM_AXIS_Y,
    BTN_XFORM_AXIS_Z,
    BTN_XFORM_UNIFORM,
    BTN_XFORM_PLUS,
    BTN_XFORM_MINUS,
    BTN_XFORM_RESET,
    BTN_XFORM_ANIM,
    BTN_XFORM_SHEAR_0,
    BTN_XFORM_SHEAR_1,
    BTN_XFORM_SHEAR_2,
    BTN_XFORM_SHEAR_3,
    BTN_XFORM_SHEAR_4,
    BTN_XFORM_SHEAR_5,
    BTN_XFORM_REFL_YZ,
    BTN_XFORM_REFL_XZ,
    BTN_XFORM_REFL_XY,
    BTN_XFORM_REFL_OFFSET,
    BTN_XFORM_VIEW_FRONT,
    BTN_XFORM_VIEW_TOP,
    BTN_XFORM_VIEW_SIDE,
    BTN_XFORM_VIEW_ISO,
    BTN_XFORM_COMP_TRANS,
    BTN_XFORM_COMP_SCALE,
    BTN_XFORM_COMP_ROT,
    BTN_XFORM_COMP_SHEAR,
    BTN_XFORM_COMP_REFL,
    BTN_XFORM_COMP_CLEAR
};

struct UiButton {
    int id;
    int x, y, w, h;
    const char* label;
    bool active;
    bool hovered;
};

#define MAX_BUTTONS 64
static UiButton gButtons[MAX_BUTTONS];
static int gButtonCount = 0;

static void clearButtons() {
    gButtonCount = 0;
}

static void registerButton(int id, int x, int y, int w, int h, const char* label, bool active) {
    if (gButtonCount >= MAX_BUTTONS) return;
    gButtons[gButtonCount].id = id;
    gButtons[gButtonCount].x = x;
    gButtons[gButtonCount].y = y;
    gButtons[gButtonCount].w = w;
    gButtons[gButtonCount].h = h;
    gButtons[gButtonCount].label = label;
    gButtons[gButtonCount].active = active;
    gButtons[gButtonCount].hovered = false;
    gButtonCount++;
}

static struct AppState {
    ObjectType objectType;
    TransformMode mode;
    AxisChoice axis;
    int shearKind; /* 0=XY, 1=XZ, 2=YX, 3=YZ, 4=ZX, 5=ZY */

    bool wireframeOn;
    bool solidOn;
    bool showBoth;
    bool wireLearnMode;
    bool compositeMode;

    /* Mesh Build-Up Mode (Key B) */
    bool buildMode;
    int buildStep;
    bool buildPaused;
    int buildTimer;
    char buildFaceText[128];

    /* Exploded view & display features */
    bool explodeOn;
    double explodeDist;
    bool showNormals;
    bool showVertexLabels;

    /* 2D Projection & Gallery */
    ProjectionType projType;
    ProjectionParams projParams;
    bool galleryOpen;
    bool showHelp;

    /* Mouse & Drag states */
    bool dragging3D;
    bool dragging2D;
    int lastMouseX, lastMouseY;
    int mouseHoverX, mouseHoverY;

    /* Transformations */
    double tx, ty, tz;
    double sx, sy, sz;
    double rx, ry, rz;
    ReflectPlane reflect;
    double shXY, shXZ, shYX, shYZ, shZX, shZY;
    bool reflectOffset;
    bool uniformScale;
    bool xformAnim;
    double animTime;

    Mat4 compositeMatrix;
    char compositeLog[512];

    Mesh baseMesh;
    Mesh transformedMesh;

    /* Camera */
    double camAz, camEl, camDist;
    double camPanX, camPanY;
    bool autoSpin;

    char statusMsg[160];
} g;

static void syncWindowSize() {
    gGlutW = glutGet(GLUT_WINDOW_WIDTH);
    gGlutH = glutGet(GLUT_WINDOW_HEIGHT);
    if (gGlutW < 1) gGlutW = 1;
    if (gGlutH < 1) gGlutH = 1;

#if defined(__APPLE__)
    int pw = 0, ph = 0;
    macDrawablePixels(&pw, &ph);
    if (pw > 0 && ph > 0) {
        gWinW = pw;
        gWinH = ph;
        return;
    }
#endif
    gWinW = gGlutW;
    gWinH = gGlutH;
}

static void mouseToPixels(int& x, int& y) {
    if (gGlutW < 1 || gGlutH < 1) return;
    x = (int)(x * (gWinW / (double)gGlutW));
    y = (int)(y * (gWinH / (double)gGlutH));
}

static UiLayout uiLayout() {
    UiLayout u;
    u.winW = gWinW;
    u.winH = gWinH;
    u.midTop = TOP_H;
    u.learnTop = gWinH - LEARN_H - STATUS_H;
    u.statusTop = gWinH - STATUS_H;
    u.midH = u.learnTop - u.midTop;
    if (u.midH < 1) u.midH = 1;
    u.vpBottom = BOT_H;
    u.vpW = u.winW - LEFT_W - RIGHT_W;
    if (u.vpW < 1) u.vpW = 1;
    return u;
}

static void panelInit(PanelLayout& p, int x, int y, int w, int h, int pad = 12) {
    p.x = x;
    p.y = y;
    p.w = w;
    p.h = h;
    p.pad = pad;
    p.innerX = x + pad;
    p.innerW = w - pad * 2;
    p.curY = y + pad;
}

static void panelPushScissor(const PanelLayout& p) {
    glEnable(GL_SCISSOR_TEST);
    glScissor(p.x, gWinH - (p.y + p.h), p.w, p.h);
}

static void panelPopScissor() {
    glDisable(GL_SCISSOR_TEST);
}

static double matDeterminant4x4(const Mat4 m) {
    /* For standard affine transformation matrices (bottom row = [0, 0, 0, 1]),
       det(M) equals the determinant of the upper-left 3x3 submatrix.
       Column-major: m[col * 4 + row] */
    double m00 = m[0], m01 = m[4], m02 = m[8];
    double m10 = m[1], m11 = m[5], m12 = m[9];
    double m20 = m[2], m21 = m[6], m22 = m[10];

    return m00 * (m11 * m22 - m12 * m21)
         - m01 * (m10 * m22 - m12 * m20)
         + m02 * (m10 * m21 - m11 * m20);
}

static void resetTransforms() {
    g.tx = g.ty = g.tz = 0;
    g.sx = g.sy = g.sz = 1;
    g.rx = g.ry = g.rz = 0;
    g.reflect = REFLECT_YZ;
    g.reflectOffset = true;
    g.uniformScale = false;
    g.xformAnim = false;
    g.animTime = 0.0;
    g.shXY = g.shXZ = g.shYX = g.shYZ = g.shZX = g.shZY = 0;
    matIdentity(g.compositeMatrix);
    std::snprintf(g.compositeLog, sizeof(g.compositeLog), "(empty sequence)");
    std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Transforms reset.");
}

static void resetAll() {
    resetTransforms();
    g.showBoth = true;
    g.camAz = 35;
    g.camEl = 18;
    g.camDist = 8.5;
    g.camPanX = 0.0;
    g.camPanY = 0.0;
    g.autoSpin = false;
    g.explodeOn = false;
    g.explodeDist = 0.6;
    g.showNormals = false;
    g.showVertexLabels = false;
    g.buildMode = false;
    g.buildStep = 0;
    g.galleryOpen = false;
    g.showHelp = false;
    initProjectionParams(&g.projParams);
}

static void rebuildMatrix(Mat4 m) {
    matIdentity(m);
    if (g.compositeMode) {
        matCopy(g.compositeMatrix, m);
        return;
    }
    switch (g.mode) {
        case MODE_TRANSLATE:
            matTranslate(m, g.tx, g.ty, g.tz);
            break;
        case MODE_SCALE:
            matScale(m, g.sx, g.sy, g.sz);
            break;
        case MODE_ROTATE:
            matRotateX(m, g.rx);
            matRotateY(m, g.ry);
            matRotateZ(m, g.rz);
            break;
        case MODE_REFLECT:
            matReflectPlane(m, g.reflect);
            break;
        case MODE_SHEAR:
            if (g.shXY) matShear(m, 0, 1, g.shXY);
            if (g.shXZ) matShear(m, 0, 2, g.shXZ);
            if (g.shYX) matShear(m, 1, 0, g.shYX);
            if (g.shYZ) matShear(m, 1, 2, g.shYZ);
            if (g.shZX) matShear(m, 2, 0, g.shZX);
            if (g.shZY) matShear(m, 2, 1, g.shZY);
            break;
        default:
            break;
    }
}

static void appendCompositeStep(const char* label) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s%s", g.compositeLog[0] == '(' ? "" : " -> ", label);
    if (std::strlen(g.compositeLog) + std::strlen(buf) < sizeof(g.compositeLog) - 1)
        std::strncat(g.compositeLog, buf, sizeof(g.compositeLog) - std::strlen(g.compositeLog) - 1);
}

static bool modeAdjustsTransform() {
    return g.mode != MODE_VIEW;
}

static void setTransformMode(TransformMode m, const char* msg) {
    g.mode = m;
    g.xformAnim = false;
    std::snprintf(g.statusMsg, sizeof(g.statusMsg), "%s", msg);

    /* Provide immediate educational default transformation if currently at identity */
    if (m == MODE_SCALE) {
        if (g.sx == 1.0 && g.sy == 1.0 && g.sz == 1.0) {
            g.sx = 1.6; g.sy = 1.0; g.sz = 1.0;
        }
    } else if (m == MODE_SHEAR) {
        if (g.shXY == 0.0 && g.shXZ == 0.0 && g.shYX == 0.0 && g.shYZ == 0.0 && g.shZX == 0.0 && g.shZY == 0.0) {
            g.shXY = 0.65;
            g.shearKind = 0;
        }
    } else if (m == MODE_REFLECT) {
        g.reflectOffset = true;
    } else if (m == MODE_TRANSLATE) {
        if (g.tx == 0.0 && g.ty == 0.0 && g.tz == 0.0) {
            g.tx = 1.6; g.ty = 0.8; g.tz = 0.0;
        }
    } else if (m == MODE_ROTATE) {
        if (g.rx == 0.0 && g.ry == 0.0 && g.rz == 0.0) {
            g.ry = 45.0;
        }
    }
}

static void adjustActive(double delta) {
    if (g.compositeMode && modeAdjustsTransform()) {
        Mat4 step, tmp;
        matIdentity(step);
        switch (g.mode) {
            case MODE_TRANSLATE:
                if (g.axis == AXIS_X) g.tx += delta;
                else if (g.axis == AXIS_Y) g.ty += delta;
                else g.tz += delta;
                matIdentity(step);
                matTranslate(step, g.axis == AXIS_X ? delta : 0, g.axis == AXIS_Y ? delta : 0, g.axis == AXIS_Z ? delta : 0);
                matMultiply(g.compositeMatrix, step, tmp);
                matCopy(tmp, g.compositeMatrix);
                appendCompositeStep("Translate");
                break;
            case MODE_SCALE: {
                double f = 1.0 + delta * 0.05;
                if (g.axis == AXIS_X) g.sx *= f;
                else if (g.axis == AXIS_Y) g.sy *= f;
                else g.sz *= f;
                matIdentity(step);
                matScale(step, g.axis == AXIS_X ? f : 1, g.axis == AXIS_Y ? f : 1, g.axis == AXIS_Z ? f : 1);
                matMultiply(g.compositeMatrix, step, tmp);
                matCopy(tmp, g.compositeMatrix);
                appendCompositeStep("Scale");
                break;
            }
            case MODE_ROTATE:
                if (g.axis == AXIS_X) g.rx += delta * 5;
                else if (g.axis == AXIS_Y) g.ry += delta * 5;
                else g.rz += delta * 5;
                matIdentity(step);
                if (g.axis == AXIS_X) matRotateX(step, delta * 5);
                else if (g.axis == AXIS_Y) matRotateY(step, delta * 5);
                else matRotateZ(step, delta * 5);
                matMultiply(g.compositeMatrix, step, tmp);
                matCopy(tmp, g.compositeMatrix);
                appendCompositeStep("Rotate");
                break;
            case MODE_REFLECT:
                if (delta > 0) g.reflect = (ReflectPlane)((g.reflect + 1) % 3);
                else g.reflect = (ReflectPlane)((g.reflect + 2) % 3);
                matIdentity(step);
                matReflectPlane(step, g.reflect);
                matMultiply(g.compositeMatrix, step, tmp);
                matCopy(tmp, g.compositeMatrix);
                appendCompositeStep("Reflect");
                break;
            case MODE_SHEAR: {
                int target = 0, shear = 1;
                switch (g.shearKind) {
                    case 0: target = 0; shear = 1; break;
                    case 1: target = 0; shear = 2; break;
                    case 2: target = 1; shear = 0; break;
                    case 3: target = 1; shear = 2; break;
                    case 4: target = 2; shear = 0; break;
                    default: target = 2; shear = 1; break;
                }
                double* p = &g.shXY;
                p += g.shearKind;
                *p += delta * 0.1;
                matIdentity(step);
                matShear(step, target, shear, delta * 0.1);
                matMultiply(g.compositeMatrix, step, tmp);
                matCopy(tmp, g.compositeMatrix);
                appendCompositeStep("Shear");
                break;
            }
            default:
                break;
        }
        return;
    }

    switch (g.mode) {
        case MODE_TRANSLATE:
            if (g.axis == AXIS_X) g.tx += delta * 0.2;
            else if (g.axis == AXIS_Y) g.ty += delta * 0.2;
            else g.tz += delta * 0.2;
            break;
        case MODE_SCALE: {
            double f = 1.0 + delta * 0.05;
            if (g.uniformScale) {
                g.sx *= f; g.sy *= f; g.sz *= f;
            } else if (g.axis == AXIS_X) g.sx *= f;
            else if (g.axis == AXIS_Y) g.sy *= f;
            else g.sz *= f;
            break;
        }
        case MODE_ROTATE:
            if (g.axis == AXIS_X) g.rx += delta * 4;
            else if (g.axis == AXIS_Y) g.ry += delta * 4;
            else g.rz += delta * 4;
            break;
        case MODE_SHEAR: {
            double* p = &g.shXY;
            p += g.shearKind;
            *p += delta * 0.1;
            break;
        }
        case MODE_REFLECT:
            if (delta > 0) g.reflect = (ReflectPlane)((g.reflect + 1) % 3);
            else g.reflect = (ReflectPlane)((g.reflect + 2) % 3);
            break;
        default:
            break;
    }
}

static void adjustCameraAzimuth(double delta) {
    g.camAz += delta * 3.0;
}

static void adjustCameraElevation(double delta) {
    g.camEl += delta * 2.0;
    if (g.camEl > 89.0) g.camEl = 89.0;
    if (g.camEl < -89.0) g.camEl = -89.0;
}

static const char* shearComponentName(int k) {
    static const char* names[] = {"XY: x' = x + s*y", "XZ: x' = x + s*z",
                                  "YX: y' = y + s*x", "YZ: y' = y + s*z",
                                  "ZX: z' = z + s*x", "ZY: z' = z + s*y"};
    if (k < 0 || k > 5) return "?";
    return names[k];
}

static void setColor(const float c[3]) { glColor3f(c[0], c[1], c[2]); }

static void drawText(int x, int y, const char* s, void* font = GLUT_BITMAP_HELVETICA_12) {
    glRasterPos2i(x, y);
    for (const char* c = s; *c; ++c)
        glutBitmapCharacter(font, *c);
}

static int textWidth(void* font, const char* s) {
    int w = 0;
    for (const char* c = s; *c; ++c)
        w += glutBitmapWidth(font, *c);
    return w;
}

static void drawTextRight(int rightEdge, int y, const char* s, void* font = GLUT_BITMAP_HELVETICA_12) {
    drawText(rightEdge - textWidth(font, s), y, s, font);
}

static int drawWrappedText(int x, int startY, int maxWidth, const char* text, void* font = GLUT_BITMAP_HELVETICA_12, int lineSpacing = 16) {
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

        if (textWidth(font, testLine) <= maxWidth) {
            std::strcpy(currentLine, testLine);
        } else {
            if (currentLine[0] != '\0') {
                drawText(x, y, currentLine, font);
                y += lineSpacing;
            }
            std::strcpy(currentLine, word);
        }
        word = std::strtok(nullptr, " ");
    }
    if (currentLine[0] != '\0') {
        drawText(x, y, currentLine, font);
        y += lineSpacing;
    }
    return y;
}

static void fillRect(int x, int y, int w, int h, float r, float gr, float b, float a = 1.f) {
    glColor4f(r, gr, b, a);
    glBegin(GL_QUADS);
    glVertex2i(x, y);
    glVertex2i(x + w, y);
    glVertex2i(x + w, y + h);
    glVertex2i(x, y + h);
    glEnd();
}

static void fillRectColor(int x, int y, int w, int h, const float c[3]) {
    fillRect(x, y, w, h, c[0], c[1], c[2]);
}

static void strokeRect(int x, int y, int w, int h, float r, float g, float b) {
    glColor3f(r, g, b);
    glLineWidth(1.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2i(x, y);
    glVertex2i(x + w, y);
    glVertex2i(x + w, y + h);
    glVertex2i(x, y + h);
    glEnd();
}

static void drawHLine(int x, int y, int w) {
    setColor(COL_BORDER);
    fillRect(x, y, w, 1, COL_BORDER[0], COL_BORDER[1], COL_BORDER[2]);
}

static void drawVLine(int x, int y, int h) {
    setColor(COL_BORDER);
    fillRect(x, y, 1, h, COL_BORDER[0], COL_BORDER[1], COL_BORDER[2]);
}

static void drawButtonUI(const UiButton& btn) {
    float bgR = 0.15f, bgG = 0.17f, bgB = 0.22f;
    float borderR = 0.32f, borderG = 0.38f, borderB = 0.48f;
    float textR = 0.95f, textG = 0.95f, textB = 0.98f;

    if (btn.active) {
        bgR = 0.20f; bgG = 0.45f; bgB = 0.70f;
        borderR = 0.45f; borderG = 0.88f; borderB = 1.0f;
        textR = 1.0f; textG = 1.0f; textB = 1.0f;
    } else if (btn.hovered) {
        bgR = 0.24f; bgG = 0.28f; bgB = 0.36f;
        borderR = 0.60f; borderG = 0.75f; borderB = 0.95f;
        textR = 1.0f; textG = 1.0f; textB = 1.0f;
    }

    fillRect(btn.x, btn.y, btn.w, btn.h, bgR, bgG, bgB);

    glColor3f(borderR, borderG, borderB);
    glLineWidth(1.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2i(btn.x, btn.y);
    glVertex2i(btn.x + btn.w, btn.y);
    glVertex2i(btn.x + btn.w, btn.y + btn.h);
    glVertex2i(btn.x, btn.y + btn.h);
    glEnd();

    void* font = GLUT_BITMAP_HELVETICA_10;
    int tw = textWidth(font, btn.label);
    int tx = btn.x + (btn.w - tw) / 2;
    int ty = btn.y + btn.h / 2 + 3;
    glColor3f(textR, textG, textB);
    drawText(tx, ty, btn.label, font);
}

struct ButtonDef {
    int id;
    const char* label;
    bool active;
};

/* Button flow layout: auto-width based on label + 16px, auto-wrapping on innerW */
static void panelAddButtons(PanelLayout& p, const ButtonDef* defs, int count,
                            void* font = GLUT_BITMAP_HELVETICA_10,
                            int btnH = 22, int gapX = 6, int gapY = 6) {
    int curX = p.innerX;
    int rowY = p.curY;
    int rowCount = 0;

    for (int i = 0; i < count; ++i) {
        int tw = textWidth(font, defs[i].label);
        int bw = tw + 16;
        if (bw < 34) bw = 34;

        if (curX + bw > p.innerX + p.innerW && rowCount > 0) {
            curX = p.innerX;
            rowY += btnH + gapY;
            rowCount = 0;
        }

        registerButton(defs[i].id, curX, rowY, bw, btnH, defs[i].label, defs[i].active);
        curX += bw + gapX;
        rowCount++;
    }

    p.curY = rowY + btnH + gapY;
}

static void drawSectionTitle(PanelLayout& p, const char* title, void* font = GLUT_BITMAP_HELVETICA_12, const float color[3] = COL_ACCENT) {
    p.curY += 8; /* at least 8 px empty space above */
    setColor(color);
    drawText(p.innerX, p.curY + 12, title, font);
    p.curY += 12 + 6; /* at least 6 px space below */
}

static void beginScreenUI() {
    glViewport(0, 0, gWinW, gWinH);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, gWinW, gWinH, 0);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
}

static void endScreenUI() {
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_DEPTH_TEST);
}

static void setObject(ObjectType t) {
    g.objectType = t;
    meshBuild(g.objectType, &g.baseMesh, (g.buildMode && t == OBJ_SPHERE));
    std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Selected object: %s", objectName(t));
}

static void cycleProjection(int step) {
    int p = (int)g.projType + step;
    if (p < 0) p = PROJ_COUNT - 1;
    if (p >= PROJ_COUNT) p = 0;
    g.projType = (ProjectionType)p;
    std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Projection: %s", projectionName(g.projType));
}

static void drawPanelBackgrounds(const UiLayout& u) {
    fillRectColor(0, 0, u.winW, TOP_H, COL_TOP);
    fillRectColor(0, u.midTop, LEFT_W, u.midH, COL_SIDE);
    fillRectColor(u.winW - RIGHT_W, u.midTop, RIGHT_W, u.midH, COL_SIDE);
    fillRectColor(0, u.learnTop, u.winW, LEARN_H, COL_LEARN);
    fillRectColor(0, u.statusTop, u.winW, STATUS_H, COL_STATUS);

    drawHLine(0, TOP_H - 1, u.winW);
    drawHLine(0, u.learnTop - 1, u.winW);
    drawHLine(0, u.statusTop - 1, u.winW);
    drawVLine(LEFT_W - 1, u.midTop, u.midH);
    drawVLine(u.winW - RIGHT_W, u.midTop, u.midH);
}

static void drawHeaderBar(const UiLayout& u) {
    PanelLayout p;
    panelInit(p, 0, 0, u.winW, TOP_H, 12);
    panelPushScissor(p);

    /* Header buttons right-aligned inside window with 12px margin, right to left */
    void* btnFont = GLUT_BITMAP_HELVETICA_10;
    int btnH = 24;
    int btnY = (TOP_H - btnH) / 2;
    int curRight = u.winW - 12;

    int wReset = textWidth(btnFont, "Reset (0)") + 16;
    curRight -= wReset;
    registerButton(BTN_RESET, curRight, btnY, wReset, btnH, "Reset (0)", false);
    curRight -= 8;

    int wHelp = textWidth(btnFont, "Help (F1)") + 16;
    curRight -= wHelp;
    registerButton(BTN_HELP, curRight, btnY, wHelp, btnH, "Help (F1)", g.showHelp);
    curRight -= 8;

    int wGallery = textWidth(btnFont, "Gallery (K)") + 16;
    curRight -= wGallery;
    registerButton(BTN_PROJ_GALLERY, curRight, btnY, wGallery, btnH, "Gallery (K)", g.galleryOpen);

    /* Header text on left */
    setColor(COL_TITLE);
    drawText(p.innerX, 24, "3D Polygon Mesh Viewer & Shading Simulator", GLUT_BITMAP_HELVETICA_18);

    char topic[220];
    const char* modeLabel = g.compositeMode ? "Composite (accumulating)" : modeName(g.mode);
    std::snprintf(topic, sizeof(topic), "Object: %s  |  Mode: %s  |  Axis: %c  |  Proj: %s",
                  objectName(g.objectType), modeLabel,
                  g.axis == AXIS_X ? 'X' : (g.axis == AXIS_Y ? 'Y' : 'Z'),
                  projectionName(g.projType));

    int maxTopicW = curRight - p.innerX - 16;
    setColor(COL_TEXT);
    drawWrappedText(p.innerX, 48, maxTopicW, topic, GLUT_BITMAP_HELVETICA_12, 16);

    panelPopScissor();
}

static void drawLeftSidebar(const UiLayout& u) {
    PanelLayout p;
    panelInit(p, 0, u.midTop, LEFT_W, u.midH, 12);
    panelPushScissor(p);

    /* Section 1: Objects */
    drawSectionTitle(p, "Objects (Keys 1-5)");

    static const ButtonDef objDefs[] = {
        {BTN_OBJ_CUBE, "1.Cube", false},
        {BTN_OBJ_PYRAMID, "2.Pyramid", false},
        {BTN_OBJ_SPHERE, "3.Sphere", false},
        {BTN_OBJ_HUMAN, "4.Human", false},
        {BTN_OBJ_CYLINDER, "5.Cylinder", false}
    };
    ButtonDef activeObjs[5];
    for (int i = 0; i < 5; ++i) {
        activeObjs[i] = objDefs[i];
        activeObjs[i].active = (g.objectType == (ObjectType)i);
    }
    panelAddButtons(p, activeObjs, 5);

    /* Section 2: Display Controls */
    drawSectionTitle(p, "Display Controls");

    ButtonDef dispDefs[] = {
        {BTN_DISP_WIRE, "Wire (W)", g.wireframeOn},
        {BTN_DISP_SOLID, "Solid (S)", g.solidOn},
        {BTN_DISP_ORIG, "Orig (O)", !g.showBoth},
        {BTN_DISP_BOTH, "Both (T)", g.showBoth},
        {BTN_DISP_EXPLODE, "Explode (E)", g.explodeOn},
        {BTN_DISP_NORMALS, "Norm (N)", g.showNormals},
        {BTN_DISP_LABELS, "Lbl (L)", g.showVertexLabels}
    };
    panelAddButtons(p, dispDefs, 7);

    /* Section 3: Mesh Join Demo */
    drawSectionTitle(p, "Mesh Join Demo");

    ButtonDef demoDefs[] = {
        {BTN_DEMO_BUILD, g.buildMode ? "Exit Demo (B)" : "Build Demo (B)", g.buildMode}
    };
    panelAddButtons(p, demoDefs, 1, GLUT_BITMAP_HELVETICA_10, 24);

    p.curY += 6;

    /* Color Legend Card */
    int cardH = 38;
    fillRect(p.innerX, p.curY, p.innerW, cardH, 0.06f, 0.08f, 0.11f);
    strokeRect(p.innerX, p.curY, p.innerW, cardH, 0.24f, 0.30f, 0.38f);
    glColor3f(0.15f, 0.95f, 1.0f);
    drawText(p.innerX + 8, p.curY + 14, "Cyan   = Original", GLUT_BITMAP_HELVETICA_10);
    glColor3f(1.0f, 0.55f, 0.15f);
    drawText(p.innerX + 8, p.curY + 28, "Orange = Transformed", GLUT_BITMAP_HELVETICA_10);

    panelPopScissor();
}

static void drawRightSidebar(const UiLayout& u) {
    PanelLayout p;
    panelInit(p, u.winW - RIGHT_W, u.midTop, RIGHT_W, u.midH, 10);
    panelPushScissor(p);

    /* Top projection control buttons */
    ButtonDef projNav[] = {
        {BTN_PROJ_PREV, "< Prev", false},
        {BTN_PROJ_NEXT, "Next >", false}
    };
    panelAddButtons(p, projNav, 2, GLUT_BITMAP_HELVETICA_10, 22);

    Mat4 M;
    rebuildMatrix(M);

    int mouseX = g.mouseHoverX;
    int mouseY = g.mouseHoverY;
    bool isHovered = (mouseX >= p.x && mouseX <= p.x + p.w && mouseY >= p.curY && mouseY <= p.curY + 220);

    draw2DProjectionView(p.x, p.curY, p.w, p.h - (p.curY - p.y),
                         g.projType, &g.projParams,
                         &g.baseMesh, &g.transformedMesh,
                         g.showBoth || (g.mode != MODE_VIEW), M,
                         isHovered, g.dragging2D);

    panelPopScissor();
}

static void drawMatrixBox4x4(int boxX, int boxY, const char* title, const Mat4 m, void* font = GLUT_BITMAP_8_BY_13) {
    char sampleRow[64];
    std::snprintf(sampleRow, sizeof(sampleRow), "| %7.2f %7.2f %7.2f %7.2f |", 0.0, 0.0, 0.0, 0.0);
    int tw = textWidth(font, sampleRow);
    int padX = 10;
    int padY = 8;
    int boxW = tw + padX * 2;
    int titleH = 14;
    int lineH = 14;
    int boxH = padY + titleH + 4 + 4 * lineH + padY;

    fillRect(boxX, boxY, boxW, boxH, 0.04f, 0.05f, 0.08f, 0.95f);
    strokeRect(boxX, boxY, boxW, boxH, 0.30f, 0.36f, 0.48f);

    setColor(COL_ACCENT);
    drawText(boxX + padX, boxY + padY + 10, title, GLUT_BITMAP_HELVETICA_10);

    setColor(COL_TEXT);
    int rowY = boxY + padY + titleH + 4 + 11;
    for (int r = 0; r < 4; ++r) {
        char line[64];
        std::snprintf(line, sizeof(line), "| %7.2f %7.2f %7.2f %7.2f |",
                      m[0 * 4 + r], m[1 * 4 + r], m[2 * 4 + r], m[3 * 4 + r]);
        drawText(boxX + padX, rowY + r * lineH, line, font);
    }
}

static void drawLearningPanel(const UiLayout& u) {
    PanelLayout p;
    panelInit(p, 0, u.learnTop, u.winW, LEARN_H, 14);
    panelPushScissor(p);

    Mat4 M;
    rebuildMatrix(M);
    double vx = g.baseMesh.vertices[0].x;
    double vy = g.baseMesh.vertices[0].y;
    double vz = g.baseMesh.vertices[0].z;
    double ox, oy, oz;
    transformPoint(M, vx, vy, vz, &ox, &oy, &oz);

    /* 4x4 Transformation Matrix Card Box placed on right of learning panel */
    char sampleRow[64];
    std::snprintf(sampleRow, sizeof(sampleRow), "| %7.2f %7.2f %7.2f %7.2f |", 0.0, 0.0, 0.0, 0.0);
    int matTextW = textWidth(GLUT_BITMAP_8_BY_13, sampleRow);
    int matBoxW = matTextW + 20;
    int matrixX = u.winW - RIGHT_W - matBoxW - 14;
    int matrixY = p.y + 12;

    drawMatrixBox4x4(matrixX, matrixY, "4x4 Matrix [Standard Row Form]:", M, GLUT_BITMAP_8_BY_13);

    /* Title at top */
    drawSectionTitle(p, "Transformations & Visual Analysis", GLUT_BITMAP_HELVETICA_18, COL_TITLE);

    /* Mode Buttons row placed BELOW the title */
    ButtonDef modeDefs[] = {
        {BTN_MODE_VIEW,    "View (V)",  g.mode == MODE_VIEW},
        {BTN_MODE_TRANS,   "Trans (G)", g.mode == MODE_TRANSLATE},
        {BTN_MODE_SCALE,   "Scale (C)", g.mode == MODE_SCALE},
        {BTN_MODE_ROT,     "Rot (R)",   g.mode == MODE_ROTATE},
        {BTN_MODE_REFLECT, "Refl (F)",  g.mode == MODE_REFLECT},
        {BTN_MODE_SHEAR,   "Shear (H)", g.mode == MODE_SHEAR},
        {BTN_MODE_COMP,    "Comp (M)",  g.compositeMode}
    };
    int availContentW = matrixX - p.innerX - 16;
    panelAddButtons(p, modeDefs, 7, GLUT_BITMAP_HELVETICA_10, 22, 6, 6);

    p.curY += 4;

    /* Row 2: Sub-toolbar buttons specific to the active transformation mode */
    if (g.mode == MODE_SCALE) {
        ButtonDef scaleDefs[] = {
            {BTN_XFORM_AXIS_X, "Axis: X", (!g.uniformScale && g.axis == AXIS_X)},
            {BTN_XFORM_AXIS_Y, "Axis: Y", (!g.uniformScale && g.axis == AXIS_Y)},
            {BTN_XFORM_AXIS_Z, "Axis: Z", (!g.uniformScale && g.axis == AXIS_Z)},
            {BTN_XFORM_UNIFORM, "Uniform (XYZ)", g.uniformScale},
            {BTN_XFORM_PLUS,   "+0.2 Enlarge", false},
            {BTN_XFORM_MINUS,  "-0.2 Shrink", false},
            {BTN_XFORM_ANIM,   g.xformAnim ? "Stop Pulse" : "Pulse Anim", g.xformAnim},
            {BTN_XFORM_RESET,  "Reset Scale", false}
        };
        panelAddButtons(p, scaleDefs, 8, GLUT_BITMAP_HELVETICA_10, 20, 5, 4);
    } else if (g.mode == MODE_SHEAR) {
        ButtonDef shearDefs[] = {
            {BTN_XFORM_SHEAR_0, "Shear XY", g.shearKind == 0},
            {BTN_XFORM_SHEAR_1, "Shear XZ", g.shearKind == 1},
            {BTN_XFORM_SHEAR_2, "Shear YX", g.shearKind == 2},
            {BTN_XFORM_SHEAR_3, "Shear YZ", g.shearKind == 3},
            {BTN_XFORM_SHEAR_4, "Shear ZX", g.shearKind == 4},
            {BTN_XFORM_SHEAR_5, "Shear ZY", g.shearKind == 5},
            {BTN_XFORM_PLUS,    "+0.15 Shear", false},
            {BTN_XFORM_MINUS,   "-0.15 Shear", false},
            {BTN_XFORM_ANIM,    g.xformAnim ? "Stop Wave" : "Wave Anim", g.xformAnim},
            {BTN_XFORM_RESET,   "Reset Shear", false}
        };
        panelAddButtons(p, shearDefs, 10, GLUT_BITMAP_HELVETICA_10, 20, 4, 4);
    } else if (g.mode == MODE_REFLECT) {
        ButtonDef reflDefs[] = {
            {BTN_XFORM_REFL_YZ, "Mirror: YZ (X=0)", g.reflect == REFLECT_YZ},
            {BTN_XFORM_REFL_XZ, "Mirror: XZ (Y=0)", g.reflect == REFLECT_XZ},
            {BTN_XFORM_REFL_XY, "Mirror: XY (Z=0)", g.reflect == REFLECT_XY},
            {BTN_XFORM_REFL_OFFSET, g.reflectOffset ? "Mirror: Offset [ON]" : "Mirror: Center [OFF]", g.reflectOffset},
            {BTN_XFORM_RESET,   "Reset Refl", false}
        };
        panelAddButtons(p, reflDefs, 5, GLUT_BITMAP_HELVETICA_10, 20, 5, 4);
    } else if (g.mode == MODE_TRANSLATE) {
        ButtonDef transDefs[] = {
            {BTN_XFORM_AXIS_X, "Axis: X", g.axis == AXIS_X},
            {BTN_XFORM_AXIS_Y, "Axis: Y", g.axis == AXIS_Y},
            {BTN_XFORM_AXIS_Z, "Axis: Z", g.axis == AXIS_Z},
            {BTN_XFORM_PLUS,   "+0.25 Move", false},
            {BTN_XFORM_MINUS,  "-0.25 Move", false},
            {BTN_XFORM_ANIM,   g.xformAnim ? "Stop Pulse" : "Pulse Anim", g.xformAnim},
            {BTN_XFORM_RESET,  "Reset Trans", false}
        };
        panelAddButtons(p, transDefs, 7, GLUT_BITMAP_HELVETICA_10, 20, 5, 4);
    } else if (g.mode == MODE_ROTATE) {
        ButtonDef rotDefs[] = {
            {BTN_XFORM_AXIS_X, "Axis: X", g.axis == AXIS_X},
            {BTN_XFORM_AXIS_Y, "Axis: Y", g.axis == AXIS_Y},
            {BTN_XFORM_AXIS_Z, "Axis: Z", g.axis == AXIS_Z},
            {BTN_XFORM_PLUS,   "+15 deg", false},
            {BTN_XFORM_MINUS,  "-15 deg", false},
            {BTN_XFORM_ANIM,   (g.xformAnim || g.autoSpin) ? "Stop Spin" : "Auto-Spin", (g.xformAnim || g.autoSpin)},
            {BTN_XFORM_RESET,  "Reset Rot", false}
        };
        panelAddButtons(p, rotDefs, 7, GLUT_BITMAP_HELVETICA_10, 20, 5, 4);
    } else if (g.mode == MODE_VIEW) {
        ButtonDef viewDefs[] = {
            {BTN_XFORM_VIEW_FRONT, "Front View", false},
            {BTN_XFORM_VIEW_TOP,   "Top View", false},
            {BTN_XFORM_VIEW_SIDE,  "Side View", false},
            {BTN_XFORM_VIEW_ISO,   "Iso 3D View", false},
            {BTN_XFORM_ANIM,       g.autoSpin ? "Stop Orbit" : "Auto-Orbit", g.autoSpin},
            {BTN_XFORM_RESET,      "Reset Camera", false}
        };
        panelAddButtons(p, viewDefs, 6, GLUT_BITMAP_HELVETICA_10, 20, 5, 4);
    } else if (g.compositeMode) {
        ButtonDef compDefs[] = {
            {BTN_XFORM_COMP_TRANS, "+ Step: Trans", false},
            {BTN_XFORM_COMP_SCALE, "+ Step: Scale", false},
            {BTN_XFORM_COMP_ROT,   "+ Step: Rot", false},
            {BTN_XFORM_COMP_SHEAR, "+ Step: Shear", false},
            {BTN_XFORM_COMP_REFL,  "+ Step: Refl", false},
            {BTN_XFORM_COMP_CLEAR, "Clear All Steps", false}
        };
        panelAddButtons(p, compDefs, 6, GLUT_BITMAP_HELVETICA_10, 20, 5, 4);
    }

    p.curY += 6;

    /* Educational Card: Full Width of available content area */
    int cardY = p.curY;
    int cardH = (u.learnTop + LEARN_H - 10) - cardY;
    if (cardH < 100) cardH = 100;

    float bgR = 0.07f, bgG = 0.09f, bgB = 0.13f;
    float borderR = 0.35f, borderG = 0.70f, borderB = 0.95f;

    if (g.mode == MODE_SCALE) {
        borderR = 1.0f; borderG = 0.85f; borderB = 0.20f;
    } else if (g.mode == MODE_SHEAR) {
        borderR = 1.0f; borderG = 0.60f; borderB = 0.15f;
    } else if (g.mode == MODE_REFLECT) {
        borderR = 1.0f; borderG = 0.40f; borderB = 0.85f;
    } else if (g.mode == MODE_TRANSLATE) {
        borderR = 0.35f; borderG = 0.95f; borderB = 0.50f;
    } else if (g.mode == MODE_ROTATE) {
        borderR = 0.30f; borderG = 0.80f; borderB = 1.0f;
    }

    fillRect(p.innerX, cardY, availContentW, cardH, bgR, bgG, bgB, 0.95f);
    strokeRect(p.innerX, cardY, availContentW, cardH, borderR, borderG, borderB);

    int textX = p.innerX + 12;
    int ty = cardY + 16;
    double det = matDeterminant4x4(M);

    if (g.mode == MODE_SCALE) {
        glColor3f(1.0f, 0.88f, 0.20f);
        drawText(textX, ty, "WHAT SCALING DOES TO THE CUBE: Radial Dilation from Origin (0,0,0)", GLUT_BITMAP_HELVETICA_12);
        ty += 18;

        glColor3f(0.92f, 0.95f, 0.98f);
        char fStr[160];
        std::snprintf(fStr, sizeof(fStr), "Formula: x' = Sx*x,  y' = Sy*y,  z' = Sz*z  |  Active Scale: (Sx = %.2f, Sy = %.2f, Sz = %.2f)",
                      g.sx, g.sy, g.sz);
        drawText(textX, ty, fStr, GLUT_BITMAP_HELVETICA_10);
        ty += 16;

        glColor3f(0.40f, 0.95f, 0.55f);
        char mStr[200];
        std::snprintf(mStr, sizeof(mStr), "Sample Vertex 0: (%+5.2f, %+5.2f, %+5.2f)  -->  (%+5.2f, %+5.2f, %+5.2f)  |  det(M) = %5.2f (Volume scaled %.2fx)",
                      vx, vy, vz, ox, oy, oz, det, det);
        drawText(textX, ty, mStr, GLUT_BITMAP_8_BY_13);
        ty += 18;

        glColor3f(0.35f, 0.90f, 1.0f);
        drawText(textX, ty, "Visual Cues: Cyan wireframe = 1x1 Reference Cube  |  Orange solid = Scaled Cube  |  Yellow radial expansion rays", GLUT_BITMAP_HELVETICA_10);
        ty += 16;

        glColor3f(1.0f, 0.75f, 0.30f);
        drawText(textX, ty, "Controls: Click [+0.2 Enlarge] / [-0.2 Shrink] or drag with Ctrl+Mouse. Click [Pulse Anim] for live animation.", GLUT_BITMAP_HELVETICA_10);
    } else if (g.mode == MODE_SHEAR) {
        glColor3f(1.0f, 0.88f, 0.20f);
        drawText(textX, ty, "WHAT SHEARING DOES TO THE CUBE: Sliding Parallel Layers like a Deck of Cards", GLUT_BITMAP_HELVETICA_12);
        ty += 18;

        glColor3f(0.92f, 0.95f, 0.98f);
        char fStr[160];
        std::snprintf(fStr, sizeof(fStr), "Formula: x' = x + sh*y (Layers shift proportional to distance)  |  Active: %s = %+.2f",
                      shearComponentName(g.shearKind), (&g.shXY)[g.shearKind]);
        drawText(textX, ty, fStr, GLUT_BITMAP_HELVETICA_10);
        ty += 16;

        glColor3f(0.40f, 0.95f, 0.55f);
        char mStr[200];
        std::snprintf(mStr, sizeof(mStr), "Sample Vertex 0: (%+5.2f, %+5.2f, %+5.2f)  -->  (%+5.2f, %+5.2f, %+5.2f)  |  det(M) = %5.2f (Volume strictly preserved!)",
                      vx, vy, vz, ox, oy, oz, det);
        drawText(textX, ty, mStr, GLUT_BITMAP_8_BY_13);
        ty += 18;

        glColor3f(0.35f, 0.90f, 1.0f);
        drawText(textX, ty, "Visual Cues: Cyan wireframe = Orthogonal Reference Cube  |  Orange = Slanted Parallelepiped  |  Yellow displacement vectors", GLUT_BITMAP_HELVETICA_10);
        ty += 16;

        glColor3f(1.0f, 0.75f, 0.30f);
        drawText(textX, ty, "Controls: Click [Shear XY..ZY] to pick shear plane, [+0.15]/[-0.15] to adjust, or [Wave Anim] for continuous waving.", GLUT_BITMAP_HELVETICA_10);
    } else if (g.mode == MODE_REFLECT) {
        glColor3f(1.0f, 0.50f, 0.90f);
        drawText(textX, ty, "WHAT REFLECTION DOES TO THE CUBE: Mirror Inversion across Coordinate Plane", GLUT_BITMAP_HELVETICA_12);
        ty += 18;

        glColor3f(0.92f, 0.95f, 0.98f);
        char fStr[160];
        std::snprintf(fStr, sizeof(fStr), "Formula: Normal coordinate negated across mirror  |  Active Plane: %s  |  det(M) = -1.00 (Handedness Inverted)",
                      reflectPlaneName(g.reflect));
        drawText(textX, ty, fStr, GLUT_BITMAP_HELVETICA_10);
        ty += 16;

        glColor3f(0.40f, 0.95f, 0.55f);
        char mStr[200];
        std::snprintf(mStr, sizeof(mStr), "Sample Vertex 0: (%+5.2f, %+5.2f, %+5.2f)  -->  (%+5.2f, %+5.2f, %+5.2f)  |  d(v, mirror) = d(v', mirror) preserved!",
                      vx, vy, vz, ox, oy, oz);
        drawText(textX, ty, mStr, GLUT_BITMAP_8_BY_13);
        ty += 18;

        glColor3f(0.35f, 0.90f, 1.0f);
        drawText(textX, ty, "Visual Cues: Pink Mirror Sheet in center  |  Cyan = Real Cube  |  Magenta = Virtual Mirror Image  |  Dotted normal rays", GLUT_BITMAP_HELVETICA_10);
        ty += 16;

        glColor3f(1.0f, 0.75f, 0.30f);
        drawText(textX, ty, "Controls: Click [Mirror: YZ/XZ/XY] to change mirror orientation. Toggle [Mirror: Offset] to inspect side-by-side reflection.", GLUT_BITMAP_HELVETICA_10);
    } else if (g.mode == MODE_TRANSLATE) {
        glColor3f(0.35f, 0.95f, 0.55f);
        drawText(textX, ty, "WHAT TRANSLATION DOES TO THE CUBE: Rigid Displacement along 3D Vector T", GLUT_BITMAP_HELVETICA_12);
        ty += 18;

        glColor3f(0.92f, 0.95f, 0.98f);
        char fStr[160];
        std::snprintf(fStr, sizeof(fStr), "Formula: [x', y', z'] = [x, y, z] + [tx, ty, tz]  |  Vector T = (%+.2f, %+.2f, %+.2f)",
                      g.tx, g.ty, g.tz);
        drawText(textX, ty, fStr, GLUT_BITMAP_HELVETICA_10);
        ty += 16;

        glColor3f(0.40f, 0.95f, 0.55f);
        char mStr[200];
        std::snprintf(mStr, sizeof(mStr), "Sample Vertex 0: (%+5.2f, %+5.2f, %+5.2f)  -->  (%+5.2f, %+5.2f, %+5.2f)  |  det(M) = %5.2f (Rigid Isometry)",
                      vx, vy, vz, ox, oy, oz, det);
        drawText(textX, ty, mStr, GLUT_BITMAP_8_BY_13);
        ty += 18;

        glColor3f(0.35f, 0.90f, 1.0f);
        drawText(textX, ty, "Visual Cues: Cyan wireframe = Original Cube at (0,0,0)  |  Orange solid = Moved Cube  |  Green 3D Vector Arrow", GLUT_BITMAP_HELVETICA_10);
        ty += 16;

        glColor3f(1.0f, 0.75f, 0.30f);
        drawText(textX, ty, "Controls: Click [+0.25 Move] / [-0.25 Move] or drag with Ctrl+Mouse. Click [Pulse Anim] to oscillate back and forth.", GLUT_BITMAP_HELVETICA_10);
    } else if (g.mode == MODE_ROTATE) {
        glColor3f(0.30f, 0.85f, 1.0f);
        drawText(textX, ty, "WHAT ROTATION DOES TO THE CUBE: Circular Motion about Coordinate Axis", GLUT_BITMAP_HELVETICA_12);
        ty += 18;

        glColor3f(0.92f, 0.95f, 0.98f);
        char fStr[160];
        std::snprintf(fStr, sizeof(fStr), "Formula: Standard 3D trigonometric rotation matrix R(theta)  |  Angles: (Rx=%.1f, Ry=%.1f, Rz=%.1f deg)",
                      g.rx, g.ry, g.rz);
        drawText(textX, ty, fStr, GLUT_BITMAP_HELVETICA_10);
        ty += 16;

        glColor3f(0.40f, 0.95f, 0.55f);
        char mStr[200];
        std::snprintf(mStr, sizeof(mStr), "Sample Vertex 0: (%+5.2f, %+5.2f, %+5.2f)  -->  (%+5.2f, %+5.2f, %+5.2f)  |  det(M) = %5.2f (Rigid Isometry)",
                      vx, vy, vz, ox, oy, oz, det);
        drawText(textX, ty, mStr, GLUT_BITMAP_8_BY_13);
        ty += 18;

        glColor3f(0.35f, 0.90f, 1.0f);
        drawText(textX, ty, "Visual Cues: Cyan wireframe = Unrotated Cube  |  Orange solid = Rotated Cube  |  Colored 3D Axis Line & Circular Angle Arc", GLUT_BITMAP_HELVETICA_10);
        ty += 16;

        glColor3f(1.0f, 0.75f, 0.30f);
        drawText(textX, ty, "Controls: Click [+15 deg] / [-15 deg] or [Auto-Spin] to spin continuously. Pick Axis X/Y/Z to change rotation axis.", GLUT_BITMAP_HELVETICA_10);
    } else if (g.compositeMode) {
        glColor3f(1.0f, 0.85f, 0.20f);
        drawText(textX, ty, "COMPOSITE TRANSFORMATION PIPELINE: Sequential Matrix Multiplications", GLUT_BITMAP_HELVETICA_12);
        ty += 18;

        glColor3f(0.92f, 0.95f, 0.98f);
        char seq[160];
        std::snprintf(seq, sizeof(seq), "Sequence: %s", g.compositeLog);
        drawText(textX, ty, seq, GLUT_BITMAP_HELVETICA_10);
        ty += 16;

        glColor3f(0.40f, 0.95f, 0.55f);
        char mStr[200];
        std::snprintf(mStr, sizeof(mStr), "Sample Vertex 0: (%+5.2f, %+5.2f, %+5.2f)  -->  (%+5.2f, %+5.2f, %+5.2f)  |  det(M_total) = %5.2f",
                      vx, vy, vz, ox, oy, oz, det);
        drawText(textX, ty, mStr, GLUT_BITMAP_8_BY_13);
        ty += 18;

        glColor3f(0.35f, 0.90f, 1.0f);
        drawText(textX, ty, "Key Rule: Matrix multiplication is non-commutative: Translate * Rotate != Rotate * Translate!", GLUT_BITMAP_HELVETICA_10);
        ty += 16;

        glColor3f(1.0f, 0.75f, 0.30f);
        drawText(textX, ty, "Controls: Click [+ Step: Trans/Scale/Rot/Shear] to append transformations, or [Clear All Steps] to start over.", GLUT_BITMAP_HELVETICA_10);
    } else {
        glColor3f(0.35f, 0.85f, 1.0f);
        drawText(textX, ty, "3D VIEW & CAMERA INSPECTION MODE", GLUT_BITMAP_HELVETICA_12);
        ty += 18;

        glColor3f(0.92f, 0.95f, 0.98f);
        drawText(textX, ty, "Controls: Left-Drag = Orbit camera  |  Shift+Drag = Pan view  |  Mouse Wheel = Zoom in/out", GLUT_BITMAP_HELVETICA_10);
        ty += 16;

        glColor3f(0.40f, 0.95f, 0.55f);
        char camStr[160];
        std::snprintf(camStr, sizeof(camStr), "Camera Angles: Azimuth = %.1f deg,  Elevation = %.1f deg,  Distance = %.1f units",
                      g.camAz, g.camEl, g.camDist);
        drawText(textX, ty, camStr, GLUT_BITMAP_HELVETICA_10);
        ty += 18;

        glColor3f(0.35f, 0.90f, 1.0f);
        drawText(textX, ty, "Click any transform button above (Trans, Scale, Rot, Refl, Shear) to see how the Cube is transformed immediately!", GLUT_BITMAP_HELVETICA_10);
        ty += 16;

        glColor3f(1.0f, 0.75f, 0.30f);
        drawText(textX, ty, "Click Front/Top/Side/Iso View buttons above to align camera with standard orthogonal projection planes.", GLUT_BITMAP_HELVETICA_10);
    }

    panelPopScissor();
}

static void drawStatusBar(const UiLayout& u) {
    PanelLayout p;
    panelInit(p, 0, u.statusTop, u.winW, STATUS_H, 12);
    panelPushScissor(p);

    glColor3f(0.40f, 0.95f, 0.55f);
    drawText(p.innerX, u.statusTop + STATUS_H - 8, g.statusMsg, GLUT_BITMAP_HELVETICA_12);

    glColor3f(0.75f, 0.80f, 0.88f);
    drawTextRight(u.winW - p.pad, u.statusTop + STATUS_H - 8,
                  "F1: Help  |  K: Gallery  |  B: Mesh Demo  |  E: Explode  |  P: Projections",
                  GLUT_BITMAP_HELVETICA_12);

    panelPopScissor();
}

static void drawBuildModeInfoBox(const UiLayout& u) {
    if (!g.buildMode) return;

    int boxW = 340;
    int boxH = 110;
    int boxX = LEFT_W + UI_PAD;
    int boxY = u.midTop + UI_PAD;

    fillRect(boxX, boxY, boxW, boxH, 0.08f, 0.10f, 0.14f, 0.92f);
    glColor3f(0.45f, 0.88f, 1.0f);
    glLineWidth(1.5f);
    glBegin(GL_LINE_LOOP);
    glVertex2i(boxX, boxY);
    glVertex2i(boxX + boxW, boxY);
    glVertex2i(boxX + boxW, boxY + boxH);
    glVertex2i(boxX, boxY + boxH);
    glEnd();

    int y = boxY + 18;
    glColor3f(1.0f, 0.85f, 0.2f);
    drawText(boxX + 12, y, "Mesh Build-Up Demonstration", GLUT_BITMAP_HELVETICA_12);
    y += 18;

    char line[128];
    int V = g.baseMesh.vertexCount;
    int E = g.baseMesh.edgeCount;
    int F = g.baseMesh.triangleCount;
    int chi = V - E + F;

    glColor3f(0.40f, 0.95f, 0.55f);
    std::snprintf(line, sizeof(line), "Euler Check: V=%d, E=%d, F=%d  |  V - E + F = %d", V, E, F, chi);
    drawText(boxX + 12, y, line, GLUT_BITMAP_HELVETICA_12);
    y += 18;

    if (g.buildFaceText[0] != '\0') {
        glColor3f(1.0f, 0.90f, 0.40f);
        drawText(boxX + 12, y, g.buildFaceText, GLUT_BITMAP_HELVETICA_12);
    } else {
        glColor3f(1.0f, 1.0f, 1.0f);
        if (g.buildStep < V) {
            std::snprintf(line, sizeof(line), "Phase 1: Vertices (v%d of %d)", g.buildStep, V);
        } else if (g.buildStep < V + E) {
            std::snprintf(line, sizeof(line), "Phase 2: Edges (%d of %d)", g.buildStep - V, E);
        } else if (g.buildStep < V + E + F) {
            std::snprintf(line, sizeof(line), "Phase 3: Faces (%d of %d)", g.buildStep - (V + E), F);
        } else {
            std::snprintf(line, sizeof(line), "Phase 4: Full Solid Shaded");
        }
        drawText(boxX + 12, y, line, GLUT_BITMAP_HELVETICA_12);
    }
    y += 18;

    glColor3f(0.36f, 0.88f, 1.0f);
    std::snprintf(line, sizeof(line), "%s  |  Keys: Enter (pause),  , / . (step)",
                  g.buildPaused ? "[PAUSED]" : "[PLAYING]");
    drawText(boxX + 12, y, line, GLUT_BITMAP_HELVETICA_12);
}

static void drawHelpOverlay(int winW, int winH) {
    if (!g.showHelp) return;

    fillRect(0, 0, winW, winH, 0.04f, 0.05f, 0.07f, 0.94f);

    int cardW = 760;
    int cardH = 540;
    int cardX = (winW - cardW) / 2;
    int cardY = (winH - cardH) / 2;

    fillRect(cardX, cardY, cardW, cardH, 0.09f, 0.11f, 0.15f);
    glColor3f(0.36f, 0.88f, 1.0f);
    glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2i(cardX, cardY);
    glVertex2i(cardX + cardW, cardY);
    glVertex2i(cardX + cardW, cardY + cardH);
    glVertex2i(cardX, cardY + cardH);
    glEnd();

    int y = cardY + 28;
    glColor3f(1.0f, 0.85f, 0.25f);
    drawText(cardX + 24, y, "3D Polygon Mesh Viewer & Shading Simulator - Controls Reference", GLUT_BITMAP_HELVETICA_18);
    y += 26;

    static const char* helpSections[] = {
        "OBJECTS & DISPLAY:",
        "  1..5             Select Cube, Pyramid, Sphere, Human Figure, Cylinder",
        "  W / S            Toggle wireframe / solid shading",
        "  O / T            Show original only / Show original + transformed together",
        "  E / [ / ]        Toggle exploded polygon view / adjust explode distance",
        "  N / L            Toggle face normals / vertex index labels (skipped if >80 vertices)",
        "",
        "TRANSFORMATIONS, SHEARING & REFLECTION:",
        "  G / C / R        Translation / Scaling / Rotation modes",
        "  F / H / M        Reflection / Shearing / Composite transformation mode",
        "  X / Y / Z        Choose active coordinate axis",
        "  + / -            Adjust active transformation value",
        "  Tab (in shear)   Cycle shear components: XY, XZ, YX, YZ, ZX, ZY",
        "  Ctrl + Left Drag Drag horizontally to adjust active transformation with mouse",
        "",
        "PROJECTIONS & 2D VIEW:",
        "  P / Shift+P      Cycle 11 projections forward / backward",
        "  K / Esc          Open / close full-window 11-projection Gallery",
        "  Mouse Drag in 2D Adjust projection parameters (angles, perspective distance)",
        "",
        "MESH JOIN DEMO & NAVIGATION:",
        "  B                Toggle step-by-step mesh build animation (vertices -> edges -> faces -> solid)",
        "  Enter / , / .    Pause or resume auto-play / Step backward / Step forward",
        "  Left Drag        Orbit camera (Space to auto-rotate)",
        "  Shift+Left Drag  Pan camera view",
        "  Wheel / PgUp/Dn  Zoom camera in / out",
        "  0 / Esc          Reset all / Close overlay or exit"
    };

    for (const char* l : helpSections) {
        if (l[0] != ' ' && l[0] != '\0') {
            glColor3f(0.36f, 0.88f, 1.0f);
        } else {
            glColor3f(0.95f, 0.96f, 0.98f);
        }
        drawText(cardX + 28, y, l, GLUT_BITMAP_HELVETICA_12);
        y += 18;
    }

    glColor3f(0.40f, 0.95f, 0.55f);
    drawTextRight(cardX + cardW - 24, cardY + cardH - 16, "Press F1 or Esc to close help", GLUT_BITMAP_HELVETICA_12);
}

static void drawButtons() {
    for (int i = 0; i < gButtonCount; ++i) {
        gButtons[i].hovered = (g.mouseHoverX >= gButtons[i].x &&
                               g.mouseHoverX <= gButtons[i].x + gButtons[i].w &&
                               g.mouseHoverY >= gButtons[i].y &&
                               g.mouseHoverY <= gButtons[i].y + gButtons[i].h);
        drawButtonUI(gButtons[i]);
    }
}

static void drawPanelUI() {
    UiLayout u = uiLayout();
    clearButtons();
    beginScreenUI();
    drawPanelBackgrounds(u);
    drawHeaderBar(u);
    drawLeftSidebar(u);
    drawRightSidebar(u);
    drawLearningPanel(u);
    drawStatusBar(u);
    drawBuildModeInfoBox(u);
    drawButtons();
    if (g.galleryOpen) {
        drawProjectionGallery(gWinW, gWinH, &g.projParams, &g.baseMesh, &g.transformedMesh, g.showBoth, g.projType);
    }
    if (g.showHelp) {
        drawHelpOverlay(gWinW, gWinH);
    }
    endScreenUI();
}

static void drawGridAndAxes() {
    glDisable(GL_LIGHTING);

    glLineWidth(1.f);
    glColor3f(0.20f, 0.24f, 0.32f);
    glBegin(GL_LINES);
    for (int i = -10; i <= 10; ++i) {
        glVertex3f((float)i, 0.f, -10.f);
        glVertex3f((float)i, 0.f, 10.f);
        glVertex3f(-10.f, 0.f, (float)i);
        glVertex3f(10.f, 0.f, (float)i);
    }
    glEnd();

    const float axisLen = 3.5f;
    glLineWidth(3.f);
    glBegin(GL_LINES);
    glColor3f(1.f, 0.20f, 0.20f);
    glVertex3f(0.f, 0.f, 0.f);
    glVertex3f(axisLen, 0.f, 0.f);

    glColor3f(0.20f, 1.f, 0.30f);
    glVertex3f(0.f, 0.f, 0.f);
    glVertex3f(0.f, axisLen, 0.f);

    glColor3f(0.25f, 0.50f, 1.f);
    glVertex3f(0.f, 0.f, 0.f);
    glVertex3f(0.f, 0.f, axisLen);
    glEnd();

    glLineWidth(1.5f);
    glBegin(GL_LINES);
    glColor3f(0.55f, 0.15f, 0.15f);
    glVertex3f(0.f, 0.f, 0.f);
    glVertex3f(-axisLen * 0.35f, 0.f, 0.f);
    glColor3f(0.15f, 0.55f, 0.20f);
    glVertex3f(0.f, 0.f, 0.f);
    glVertex3f(0.f, -axisLen * 0.35f, 0.f);
    glColor3f(0.15f, 0.28f, 0.60f);
    glVertex3f(0.f, 0.f, 0.f);
    glVertex3f(0.f, 0.f, -axisLen * 0.35f);
    glEnd();
}

static void drawReflectionPlaneHint() {
    if (g.mode != MODE_REFLECT) return;

    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glColor4f(0.95f, 0.30f, 0.85f, 0.28f);
    glBegin(GL_QUADS);
    if (g.reflect == REFLECT_YZ) {
        glVertex3f(0, -3.5, -3.5); glVertex3f(0, 3.5, -3.5); glVertex3f(0, 3.5, 3.5); glVertex3f(0, -3.5, 3.5);
    } else if (g.reflect == REFLECT_XZ) {
        glVertex3f(-3.5, 0, -3.5); glVertex3f(3.5, 0, -3.5); glVertex3f(3.5, 0, 3.5); glVertex3f(-3.5, 0, 3.5);
    } else {
        glVertex3f(-3.5, -3.5, 0); glVertex3f(3.5, -3.5, 0); glVertex3f(3.5, 3.5, 0); glVertex3f(-3.5, 3.5, 0);
    }
    glEnd();

    glLineWidth(2.5f);
    glColor4f(1.0f, 0.50f, 0.90f, 0.85f);
    glBegin(GL_LINE_LOOP);
    if (g.reflect == REFLECT_YZ) {
        glVertex3f(0, -3.5, -3.5); glVertex3f(0, 3.5, -3.5); glVertex3f(0, 3.5, 3.5); glVertex3f(0, -3.5, 3.5);
    } else if (g.reflect == REFLECT_XZ) {
        glVertex3f(-3.5, 0, -3.5); glVertex3f(3.5, 0, -3.5); glVertex3f(3.5, 0, 3.5); glVertex3f(-3.5, 0, 3.5);
    } else {
        glVertex3f(-3.5, -3.5, 0); glVertex3f(3.5, -3.5, 0); glVertex3f(3.5, 3.5, 0); glVertex3f(-3.5, 3.5, 0);
    }
    glEnd();

    glLineWidth(1.0f);
    glColor4f(1.0f, 0.60f, 0.95f, 0.35f);
    glBegin(GL_LINES);
    for (float k = -3.0f; k <= 3.0f; k += 1.5f) {
        if (g.reflect == REFLECT_YZ) {
            glVertex3f(0, k, -3.5f); glVertex3f(0, k, 3.5f);
            glVertex3f(0, -3.5f, k); glVertex3f(0, 3.5f, k);
        } else if (g.reflect == REFLECT_XZ) {
            glVertex3f(k, 0, -3.5f); glVertex3f(k, 0, 3.5f);
            glVertex3f(-3.5f, 0, k); glVertex3f(3.5f, 0, k);
        } else {
            glVertex3f(k, -3.5f, 0); glVertex3f(k, 3.5f, 0);
            glVertex3f(-3.5f, k, 0); glVertex3f(3.5f, k, 0);
        }
    }
    glEnd();

    glDisable(GL_BLEND);
}

static void drawTransformationCues() {
    int count = g.baseMesh.vertexCount;
    if (count <= 0) return;

    glDisable(GL_LIGHTING);

    if (g.mode == MODE_SCALE) {
        /* Origin marker */
        glPointSize(7.0f);
        glColor3f(1.0f, 0.90f, 0.20f);
        glBegin(GL_POINTS);
        glVertex3d(0.0, 0.0, 0.0);
        glEnd();

        /* Dashed radial rays from origin through vertices */
        glEnable(GL_LINE_STIPPLE);
        glLineStipple(2, 0xAAAA);
        glLineWidth(1.6f);
        glColor3f(1.0f, 0.85f, 0.30f);
        glBegin(GL_LINES);
        int limit = count > 32 ? 32 : count;
        for (int i = 0; i < limit; ++i) {
            const Vertex3& v1 = g.transformedMesh.vertices[i];
            glVertex3d(0.0, 0.0, 0.0);
            glVertex3d(v1.x, v1.y, v1.z);
        }
        glEnd();
        glDisable(GL_LINE_STIPPLE);

        /* Connect v0 to v1 showing expansion */
        glLineWidth(2.2f);
        glColor3f(0.35f, 0.95f, 0.55f);
        glBegin(GL_LINES);
        for (int i = 0; i < limit; ++i) {
            const Vertex3& v0 = g.baseMesh.vertices[i];
            const Vertex3& v1 = g.transformedMesh.vertices[i];
            glVertex3d(v0.x, v0.y, v0.z);
            glVertex3d(v1.x, v1.y, v1.z);
        }
        glEnd();

        /* Highlight scaled vertices in orange */
        glPointSize(5.0f);
        glColor3f(1.0f, 0.50f, 0.10f);
        glBegin(GL_POINTS);
        for (int i = 0; i < limit; ++i) {
            const Vertex3& v1 = g.transformedMesh.vertices[i];
            glVertex3d(v1.x, v1.y, v1.z);
        }
        glEnd();
    } else if (g.mode == MODE_SHEAR) {
        /* Invariant stationary plane */
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0.20f, 0.70f, 0.90f, 0.22f);
        glBegin(GL_QUADS);
        double sR = 2.4;
        if (g.shearKind == 0 || g.shearKind == 1) {
            glVertex3d(-sR, 0, -sR); glVertex3d(sR, 0, -sR);
            glVertex3d(sR, 0, sR);   glVertex3d(-sR, 0, sR);
        } else if (g.shearKind == 2 || g.shearKind == 3) {
            glVertex3d(0, -sR, -sR); glVertex3d(0, sR, -sR);
            glVertex3d(0, sR, sR);   glVertex3d(0, -sR, sR);
        } else {
            glVertex3d(-sR, -sR, 0); glVertex3d(sR, -sR, 0);
            glVertex3d(sR, sR, 0);   glVertex3d(-sR, sR, 0);
        }
        glEnd();

        glLineWidth(2.0f);
        glColor3f(0.30f, 0.90f, 1.0f);
        glBegin(GL_LINE_LOOP);
        if (g.shearKind == 0 || g.shearKind == 1) {
            glVertex3d(-sR, 0, -sR); glVertex3d(sR, 0, -sR);
            glVertex3d(sR, 0, sR);   glVertex3d(-sR, 0, sR);
        } else if (g.shearKind == 2 || g.shearKind == 3) {
            glVertex3d(0, -sR, -sR); glVertex3d(0, sR, -sR);
            glVertex3d(0, sR, sR);   glVertex3d(0, -sR, sR);
        } else {
            glVertex3d(-sR, -sR, 0); glVertex3d(sR, -sR, 0);
            glVertex3d(sR, sR, 0);   glVertex3d(-sR, sR, 0);
        }
        glEnd();
        glDisable(GL_BLEND);

        /* Yellow displacement vectors connecting corresponding vertices */
        glLineWidth(2.4f);
        glColor3f(1.0f, 0.90f, 0.15f);
        glBegin(GL_LINES);
        for (int i = 0; i < count; ++i) {
            const Vertex3& v0 = g.baseMesh.vertices[i];
            const Vertex3& v1 = g.transformedMesh.vertices[i];
            glVertex3d(v0.x, v0.y, v0.z);
            glVertex3d(v1.x, v1.y, v1.z);
        }
        glEnd();

        glPointSize(5.5f);
        glColor3f(1.0f, 0.50f, 0.10f);
        glBegin(GL_POINTS);
        for (int i = 0; i < count; ++i) {
            const Vertex3& v1 = g.transformedMesh.vertices[i];
            glVertex3d(v1.x, v1.y, v1.z);
        }
        glEnd();
    } else if (g.mode == MODE_REFLECT) {
        double offX = g.reflectOffset ? ((g.reflect == REFLECT_YZ) ? 1.35 : 0.0) : 0.0;
        double offY = g.reflectOffset ? ((g.reflect == REFLECT_XZ) ? 1.35 : 0.0) : 0.0;
        double offZ = g.reflectOffset ? ((g.reflect == REFLECT_XY) ? 1.35 : 0.0) : 0.0;

        /* Dotted rays connecting original and reflected vertices through the mirror */
        glEnable(GL_LINE_STIPPLE);
        glLineStipple(2, 0xAAAA);
        glLineWidth(1.8f);
        glColor3f(1.0f, 0.60f, 0.95f);
        glBegin(GL_LINES);
        for (int i = 0; i < count; ++i) {
            glVertex3d(g.baseMesh.vertices[i].x + offX,
                       g.baseMesh.vertices[i].y + offY,
                       g.baseMesh.vertices[i].z + offZ);
            glVertex3d(g.transformedMesh.vertices[i].x - offX,
                       g.transformedMesh.vertices[i].y - offY,
                       g.transformedMesh.vertices[i].z - offZ);
        }
        glEnd();
        glDisable(GL_LINE_STIPPLE);

        /* Piercing points where rays cross the mirror */
        glPointSize(5.0f);
        glColor3f(1.0f, 0.88f, 0.25f);
        glBegin(GL_POINTS);
        for (int i = 0; i < count; ++i) {
            double mx = 0.5 * (g.baseMesh.vertices[i].x + offX + g.transformedMesh.vertices[i].x - offX);
            double my = 0.5 * (g.baseMesh.vertices[i].y + offY + g.transformedMesh.vertices[i].y - offY);
            double mz = 0.5 * (g.baseMesh.vertices[i].z + offZ + g.transformedMesh.vertices[i].z - offZ);
            glVertex3d(mx, my, mz);
        }
        glEnd();
    } else if (g.mode == MODE_TRANSLATE) {
        /* Green 3D Vector Arrow from origin to (tx, ty, tz) */
        glLineWidth(3.0f);
        glColor3f(0.35f, 0.95f, 0.45f);
        glBegin(GL_LINES);
        glVertex3d(0.0, 0.0, 0.0);
        glVertex3d(g.tx, g.ty, g.tz);
        glEnd();

        glPointSize(7.0f);
        glBegin(GL_POINTS);
        glVertex3d(g.tx, g.ty, g.tz);
        glEnd();

        /* Dotted lines from v0 to v1 */
        glEnable(GL_LINE_STIPPLE);
        glLineStipple(2, 0xAAAA);
        glLineWidth(1.6f);
        glColor3f(0.50f, 0.90f, 1.0f);
        glBegin(GL_LINES);
        int limit = count > 32 ? 32 : count;
        for (int i = 0; i < limit; ++i) {
            const Vertex3& v0 = g.baseMesh.vertices[i];
            const Vertex3& v1 = g.transformedMesh.vertices[i];
            glVertex3d(v0.x, v0.y, v0.z);
            glVertex3d(v1.x, v1.y, v1.z);
        }
        glEnd();
        glDisable(GL_LINE_STIPPLE);
    } else if (g.mode == MODE_ROTATE) {
        /* Colored Rotation Axis line */
        glLineWidth(2.5f);
        if (g.axis == AXIS_X)      glColor3f(1.0f, 0.30f, 0.30f);
        else if (g.axis == AXIS_Y) glColor3f(0.30f, 1.0f, 0.40f);
        else                       glColor3f(0.30f, 0.60f, 1.0f);

        double aLen = 3.2;
        glBegin(GL_LINES);
        if (g.axis == AXIS_X)      { glVertex3d(-aLen, 0, 0); glVertex3d(aLen, 0, 0); }
        else if (g.axis == AXIS_Y) { glVertex3d(0, -aLen, 0); glVertex3d(0, aLen, 0); }
        else                       { glVertex3d(0, 0, -aLen); glVertex3d(0, 0, aLen); }
        glEnd();

        /* Circular angle arc around rotation axis */
        glLineWidth(1.8f);
        glColor3f(1.0f, 0.88f, 0.25f);
        glBegin(GL_LINE_STRIP);
        double curAngle = (g.axis == AXIS_X) ? g.rx : ((g.axis == AXIS_Y) ? g.ry : g.rz);
        double radAng = curAngle * (3.14159265358979323846 / 180.0);
        int segments = 24;
        double rArc = 1.3;
        for (int s = 0; s <= segments; ++s) {
            double th = radAng * ((double)s / segments);
            if (g.axis == AXIS_Y) {
                glVertex3d(rArc * std::sin(th), 0.0, rArc * std::cos(th));
            } else if (g.axis == AXIS_X) {
                glVertex3d(0.0, rArc * std::cos(th), rArc * std::sin(th));
            } else {
                glVertex3d(rArc * std::cos(th), rArc * std::sin(th), 0.0);
            }
        }
        glEnd();
    }
}

static void drawMeshObject(const Mesh* mesh, float solidR, float solidG, float solidB,
                           float wireR, float wireG, float wireB) {
    if (g.explodeOn) {
        meshDrawExploded(mesh, g.explodeDist, solidR, solidG, solidB, wireR, wireG, wireB);
    } else {
        if (g.solidOn)
            meshDrawSolid(mesh, solidR, solidG, solidB);
        if (g.wireframeOn || g.wireLearnMode)
            meshDrawWireframe(mesh, wireR, wireG, wireB, g.wireLearnMode);
    }

    if (g.showNormals) {
        meshDrawNormals(mesh, 0.35, 1.0f, 0.90f, 0.20f);
    }
    if (g.showVertexLabels) {
        meshDrawVertexLabels(mesh, 1.0f, 1.0f, 1.0f, 80);
    }
}

static void draw3DViewport() {
    UiLayout u = uiLayout();
    const int vpW = u.vpW;
    const int vpH = u.midH;
    if (vpW < 1 || vpH < 1) return;

    glViewport(LEFT_W, u.vpBottom, vpW, vpH);
    glScissor(LEFT_W, u.vpBottom, vpW, vpH);
    glEnable(GL_SCISSOR_TEST);

    glClearColor(0.05f, 0.06f, 0.08f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (double)vpW / (double)vpH, 0.1, 100.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    const double lookY = 0.45;
    const double el = g.camEl * M_PI / 180.0;
    const double az = g.camAz * M_PI / 180.0;
    const double ex = g.camDist * std::cos(el) * std::sin(az);
    const double ey = lookY + g.camDist * std::sin(el);
    const double ez = g.camDist * std::cos(el) * std::cos(az);
    gluLookAt(ex, ey, ez, 0.0, lookY, 0.0, 0.0, 1.0, 0.0);

    glTranslated(g.camPanX, g.camPanY, 0.0);

    GLfloat lightPos[] = {5.f, 7.f, 6.f, 1.f};
    GLfloat lightAmb[] = {0.25f, 0.25f, 0.28f, 1.f};
    GLfloat lightDiff[] = {0.85f, 0.85f, 0.88f, 1.f};
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHTING);
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiff);
    glEnable(GL_NORMALIZE);
    glEnable(GL_DEPTH_TEST);

    drawGridAndAxes();
    drawReflectionPlaneHint();

    Mat4 M;
    rebuildMatrix(M);
    meshCopyTransformed(&g.baseMesh, &g.transformedMesh, M);

    if (g.buildMode) {
        int ph = 1, ss = 0, st = 1;
        meshDrawBuildStep(&g.baseMesh, g.buildStep, &ph, &ss, &st, g.buildFaceText, sizeof(g.buildFaceText));
    } else {
        int sideBySide = (g.objectType == OBJ_HUMAN && g.showBoth);
        float off = sideBySide ? 2.2f : 0.f;

        if (g.mode == MODE_VIEW) {
            if (g.showBoth || sideBySide) {
                glPushMatrix();
                if (sideBySide) glTranslated(-off, 0, 0);
                drawMeshObject(&g.baseMesh, 0.15f, 0.72f, 0.88f, 0.1f, 1.0f, 1.0f);
                glPopMatrix();

                glPushMatrix();
                if (sideBySide) glTranslated(off, 0, 0);
                drawMeshObject(&g.transformedMesh, 0.98f, 0.48f, 0.08f, 1.0f, 0.90f, 0.15f);
                glPopMatrix();
            } else {
                drawMeshObject(&g.baseMesh, 0.15f, 0.72f, 0.88f, 0.1f, 1.0f, 1.0f);
            }
        } else if (g.mode == MODE_REFLECT && g.reflectOffset) {
            /* Reflection with textbook offset demonstration across the mirror plane */
            double offX = (g.reflect == REFLECT_YZ) ? 1.35 : 0.0;
            double offY = (g.reflect == REFLECT_XZ) ? 1.35 : 0.0;
            double offZ = (g.reflect == REFLECT_XY) ? 1.35 : 0.0;

            /* Original reference object in cyan wireframe + translucent solid */
            glPushMatrix();
            glTranslated(offX, offY, offZ);
            meshDrawWireframe(&g.baseMesh, 0.20f, 0.85f, 1.0f, 1);
            if (g.solidOn) meshDrawSolid(&g.baseMesh, 0.10f, 0.45f, 0.55f);
            glPopMatrix();

            /* Reflected virtual object in magenta solid + wireframe */
            glPushMatrix();
            glTranslated(-offX, -offY, -offZ);
            drawMeshObject(&g.transformedMesh, 0.95f, 0.35f, 0.80f, 1.0f, 0.65f, 0.95f);
            glPopMatrix();

            drawTransformationCues();
        } else {
            /* All other transformations (Scale, Shear, Rotate, Translate, Composite, or non-offset Reflect):
               ALWAYS draw the original reference mesh in clean cyan wireframe with vertex dots,
               AND the transformed mesh in solid shaded orange (or magenta for reflect). */
            glPushMatrix();
            meshDrawWireframe(&g.baseMesh, 0.20f, 0.85f, 1.0f, 1);
            glPopMatrix();

            glPushMatrix();
            if (g.mode == MODE_REFLECT) {
                drawMeshObject(&g.transformedMesh, 0.95f, 0.35f, 0.80f, 1.0f, 0.65f, 0.95f);
            } else {
                drawMeshObject(&g.transformedMesh, 0.98f, 0.48f, 0.08f, 1.0f, 0.90f, 0.15f);
            }
            glPopMatrix();

            drawTransformationCues();
        }
    }

    glDisable(GL_SCISSOR_TEST);
}

static void display() {
    syncWindowSize();
    glViewport(0, 0, gWinW, gWinH);
    glDisable(GL_SCISSOR_TEST);
    glClearColor(0.05f, 0.06f, 0.08f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    draw3DViewport();
    drawPanelUI();
    glutSwapBuffers();
}

static void timer(int) {
    if (g.autoSpin) {
        g.camAz += 0.5;
        if (g.mode == MODE_ROTATE && !g.compositeMode)
            g.ry += 0.8;
    }

    if (g.xformAnim) {
        g.animTime += 0.04;
        if (g.mode == MODE_SCALE) {
            double sVal = 1.0 + 0.65 * std::sin(g.animTime * 2.0);
            if (sVal < 0.2) sVal = 0.2;
            if (g.uniformScale) {
                g.sx = g.sy = g.sz = sVal;
            } else if (g.axis == AXIS_X) g.sx = sVal;
            else if (g.axis == AXIS_Y) g.sy = sVal;
            else g.sz = sVal;
        } else if (g.mode == MODE_SHEAR) {
            double shVal = 0.85 * std::sin(g.animTime * 2.0);
            (&g.shXY)[g.shearKind] = shVal;
        } else if (g.mode == MODE_ROTATE) {
            if (g.axis == AXIS_X) g.rx = std::fmod(g.rx + 1.2, 360.0);
            else if (g.axis == AXIS_Y) g.ry = std::fmod(g.ry + 1.2, 360.0);
            else g.rz = std::fmod(g.rz + 1.2, 360.0);
        } else if (g.mode == MODE_TRANSLATE) {
            double tVal = 1.6 * std::sin(g.animTime * 2.0);
            if (g.axis == AXIS_X) g.tx = tVal;
            else if (g.axis == AXIS_Y) g.ty = tVal;
            else g.tz = tVal;
        }
    }

    if (g.buildMode && !g.buildPaused) {
        g.buildTimer++;
        if (g.buildTimer >= 10) {
            g.buildTimer = 0;
            int total = meshBuildTotalSteps(&g.baseMesh);
            if (g.buildStep < total) {
                g.buildStep++;
            }
        }
    }

    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

static void reshape(int w, int h) {
    /* Enforce minimum window size of 1100x700 */
    if (w < 1100 || h < 700) {
        int newW = w < 1100 ? 1100 : w;
        int newH = h < 700 ? 700 : h;
        glutReshapeWindow(newW, newH);
        return;
    }
    gGlutW = w;
    gGlutH = h;
    syncWindowSize();
    glViewport(0, 0, gWinW, gWinH);
    glutPostRedisplay();
}

static void toggleBuildMode() {
    g.buildMode = !g.buildMode;
    g.buildStep = 0;
    g.buildPaused = false;
    g.buildTimer = 0;
    g.buildFaceText[0] = '\0';

    if (g.objectType == OBJ_SPHERE) {
        meshBuild(OBJ_SPHERE, &g.baseMesh, g.buildMode);
    }

    std::snprintf(g.statusMsg, sizeof(g.statusMsg),
                  g.buildMode ? "Mesh Join Demo ON. Enter=Pause/Play, ,/.=Step" : "Mesh Join Demo OFF.");
}

static void pickShearForAxis(AxisChoice ax) {
    if (ax == AXIS_X) g.shearKind = 0;
    else if (ax == AXIS_Y) g.shearKind = 2;
    else g.shearKind = 4;
}

static void pickReflectForAxis(AxisChoice ax) {
    if (ax == AXIS_X) g.reflect = REFLECT_YZ;
    else if (ax == AXIS_Y) g.reflect = REFLECT_XZ;
    else g.reflect = REFLECT_XY;
}

static void keyboard(unsigned char key, int, int) {
    switch (key) {
        case 27:
            if (g.showHelp) {
                g.showHelp = false;
            } else if (g.galleryOpen) {
                g.galleryOpen = false;
            } else if (g.buildMode) {
                toggleBuildMode();
            } else {
                exit(0);
            }
            break;
        case 13:
            if (g.buildMode) {
                g.buildPaused = !g.buildPaused;
                std::snprintf(g.statusMsg, sizeof(g.statusMsg),
                              g.buildPaused ? "Mesh Demo PAUSED" : "Mesh Demo PLAYING");
            }
            break;
        case '.': case '>':
            if (g.buildMode) {
                g.buildStep++;
                int total = meshBuildTotalSteps(&g.baseMesh);
                if (g.buildStep > total) g.buildStep = total;
            }
            break;
        case ',': case '<':
            if (g.buildMode) {
                if (g.buildStep > 0) g.buildStep--;
            }
            break;
        case 'b': case 'B':
            toggleBuildMode();
            break;
        case 'e': case 'E':
            g.explodeOn = !g.explodeOn;
            std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Exploded View %s", g.explodeOn ? "ON" : "OFF");
            break;
        case '[':
            g.explodeDist -= 0.1;
            if (g.explodeDist < 0.0) g.explodeDist = 0.0;
            std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Explode distance: %.2f", g.explodeDist);
            break;
        case ']':
            g.explodeDist += 0.1;
            if (g.explodeDist > 3.0) g.explodeDist = 3.0;
            std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Explode distance: %.2f", g.explodeDist);
            break;
        case 'n': case 'N':
            g.showNormals = !g.showNormals;
            std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Face Normals %s", g.showNormals ? "ON" : "OFF");
            break;
        case 'l': case 'L':
            g.showVertexLabels = !g.showVertexLabels;
            std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Vertex Labels %s", g.showVertexLabels ? "ON" : "OFF");
            break;
        case 'p':
            cycleProjection(-1);
            break;
        case 'P':
            cycleProjection(1);
            break;
        case 'k': case 'K':
            g.galleryOpen = !g.galleryOpen;
            std::snprintf(g.statusMsg, sizeof(g.statusMsg), g.galleryOpen ? "Projection Gallery OPEN" : "Projection Gallery CLOSED");
            break;
        case '1': setObject(OBJ_CUBE); break;
        case '2': setObject(OBJ_PYRAMID); break;
        case '3': setObject(OBJ_SPHERE); break;
        case '4': setObject(OBJ_HUMAN); break;
        case '5': setObject(OBJ_CYLINDER); break;
        case 'w': case 'W':
            g.wireframeOn = !g.wireframeOn;
            g.wireLearnMode = g.wireframeOn;
            if (!g.wireframeOn && !g.solidOn) g.solidOn = true;
            std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Wireframe %s", g.wireframeOn ? "ON" : "OFF");
            break;
        case 's': case 'S':
            g.solidOn = !g.solidOn;
            if (!g.wireframeOn && !g.solidOn) g.wireframeOn = true;
            std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Solid shading %s", g.solidOn ? "ON" : "OFF");
            break;
        case 'o': case 'O':
            g.showBoth = false;
            std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Showing original mesh only");
            break;
        case 't': case 'T':
            g.showBoth = true;
            std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Showing original + transformed");
            break;
        case 'x': case 'X':
            g.axis = AXIS_X;
            if (g.mode == MODE_REFLECT) pickReflectForAxis(AXIS_X);
            if (g.mode == MODE_SHEAR) pickShearForAxis(AXIS_X);
            std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Active axis: X");
            break;
        case 'y': case 'Y':
            g.axis = AXIS_Y;
            if (g.mode == MODE_REFLECT) pickReflectForAxis(AXIS_Y);
            if (g.mode == MODE_SHEAR) pickShearForAxis(AXIS_Y);
            std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Active axis: Y");
            break;
        case 'z': case 'Z':
            g.axis = AXIS_Z;
            if (g.mode == MODE_REFLECT) pickReflectForAxis(AXIS_Z);
            if (g.mode == MODE_SHEAR) pickShearForAxis(AXIS_Z);
            std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Active axis: Z");
            break;
        case 'r': case 'R':
            setTransformMode(MODE_ROTATE, "Rotation mode (R). +/- adjust angle.");
            break;
        case 'g': case 'G':
            setTransformMode(MODE_TRANSLATE, "Translation mode (G). +/- move along axis.");
            break;
        case 'c': case 'C':
            setTransformMode(MODE_SCALE, "Scaling mode (C). +/- scale along axis.");
            break;
        case 'f': case 'F':
            setTransformMode(MODE_REFLECT, "Reflection mode (F). X/Y/Z picks mirror plane; +/- cycles plane.");
            break;
        case 'h': case 'H':
            setTransformMode(MODE_SHEAR, "Shearing mode (H). Tab cycles component; +/- adjusts factor.");
            break;
        case 'm': case 'M':
            g.compositeMode = !g.compositeMode;
            if (g.compositeMode) {
                matIdentity(g.compositeMatrix);
                std::snprintf(g.compositeLog, sizeof(g.compositeLog), "(start)");
                std::snprintf(g.statusMsg, sizeof(g.statusMsg),
                              "Composite ON — use G/C/R/F/H then +/- to stack transforms");
            } else {
                std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Composite OFF — single transform preview");
            }
            break;
        case 'v': case 'V':
            setTransformMode(MODE_VIEW, "View mode (V). Left-drag orbits camera.");
            break;
        case '+': case '=':
            adjustActive(1.0);
            break;
        case '-': case '_':
            adjustActive(-1.0);
            break;
        case '0':
            resetAll();
            break;
        case ' ':
            g.autoSpin = !g.autoSpin;
            std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Auto-rotate %s", g.autoSpin ? "ON" : "OFF");
            break;
        case '\t':
            if (g.mode == MODE_SHEAR) {
                g.shearKind = (g.shearKind + 1) % 6;
                std::snprintf(g.statusMsg, sizeof(g.statusMsg),
                              "Shear component: %s", shearComponentName(g.shearKind));
            }
            break;
        default: break;
    }
    glutPostRedisplay();
}

static void special(int key, int, int) {
    if (key == GLUT_KEY_F1) {
        g.showHelp = !g.showHelp;
        glutPostRedisplay();
        return;
    }

    if (g.buildMode) {
        if (key == GLUT_KEY_RIGHT || key == GLUT_KEY_UP) {
            g.buildStep++;
            int total = meshBuildTotalSteps(&g.baseMesh);
            if (g.buildStep > total) g.buildStep = total;
        } else if (key == GLUT_KEY_LEFT || key == GLUT_KEY_DOWN) {
            if (g.buildStep > 0) g.buildStep--;
        }
        glutPostRedisplay();
        return;
    }

    if (modeAdjustsTransform()) {
        switch (key) {
            case GLUT_KEY_LEFT: adjustActive(-1.0); break;
            case GLUT_KEY_RIGHT: adjustActive(1.0); break;
            case GLUT_KEY_UP: adjustActive(1.0); break;
            case GLUT_KEY_DOWN: adjustActive(-1.0); break;
            default: break;
        }
    } else {
        switch (key) {
            case GLUT_KEY_LEFT: adjustCameraAzimuth(-1.0); break;
            case GLUT_KEY_RIGHT: adjustCameraAzimuth(1.0); break;
            case GLUT_KEY_UP: adjustCameraElevation(1.0); break;
            case GLUT_KEY_DOWN: adjustCameraElevation(-1.0); break;
            default: break;
        }
    }
    switch (key) {
        case GLUT_KEY_PAGE_UP:
            g.camDist -= 0.35;
            if (g.camDist < 2.5) g.camDist = 2.5;
            break;
        case GLUT_KEY_PAGE_DOWN:
            g.camDist += 0.35;
            break;
        default: break;
    }
    glutPostRedisplay();
}

static void handleButtonClick(int id) {
    switch (id) {
        case BTN_OBJ_CUBE: setObject(OBJ_CUBE); break;
        case BTN_OBJ_PYRAMID: setObject(OBJ_PYRAMID); break;
        case BTN_OBJ_SPHERE: setObject(OBJ_SPHERE); break;
        case BTN_OBJ_HUMAN: setObject(OBJ_HUMAN); break;
        case BTN_OBJ_CYLINDER: setObject(OBJ_CYLINDER); break;

        case BTN_DISP_WIRE:
            g.wireframeOn = !g.wireframeOn;
            if (!g.wireframeOn && !g.solidOn) g.solidOn = true;
            break;
        case BTN_DISP_SOLID:
            g.solidOn = !g.solidOn;
            if (!g.wireframeOn && !g.solidOn) g.wireframeOn = true;
            break;
        case BTN_DISP_ORIG: g.showBoth = false; break;
        case BTN_DISP_BOTH: g.showBoth = true; break;
        case BTN_DISP_EXPLODE: g.explodeOn = !g.explodeOn; break;
        case BTN_DISP_NORMALS: g.showNormals = !g.showNormals; break;
        case BTN_DISP_LABELS: g.showVertexLabels = !g.showVertexLabels; break;

        case BTN_DEMO_BUILD: toggleBuildMode(); break;

        case BTN_MODE_VIEW: setTransformMode(MODE_VIEW, "View Mode"); break;
        case BTN_MODE_TRANS: setTransformMode(MODE_TRANSLATE, "Translation Mode"); break;
        case BTN_MODE_SCALE: setTransformMode(MODE_SCALE, "Scaling Mode"); break;
        case BTN_MODE_ROT: setTransformMode(MODE_ROTATE, "Rotation Mode"); break;
        case BTN_MODE_REFLECT: setTransformMode(MODE_REFLECT, "Reflection Mode"); break;
        case BTN_MODE_SHEAR: setTransformMode(MODE_SHEAR, "Shearing Mode"); break;
        case BTN_MODE_COMP:
            g.compositeMode = !g.compositeMode;
            if (g.compositeMode) matIdentity(g.compositeMatrix);
            break;

        case BTN_PROJ_PREV: cycleProjection(-1); break;
        case BTN_PROJ_NEXT: cycleProjection(1); break;
        case BTN_PROJ_GALLERY: g.galleryOpen = !g.galleryOpen; break;

        case BTN_HELP: g.showHelp = !g.showHelp; break;
        case BTN_RESET: resetAll(); break;

        /* Interactive Transformation Controls */
        case BTN_XFORM_AXIS_X:
            g.axis = AXIS_X;
            g.uniformScale = false;
            std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Active Axis: X");
            break;
        case BTN_XFORM_AXIS_Y:
            g.axis = AXIS_Y;
            g.uniformScale = false;
            std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Active Axis: Y");
            break;
        case BTN_XFORM_AXIS_Z:
            g.axis = AXIS_Z;
            g.uniformScale = false;
            std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Active Axis: Z");
            break;
        case BTN_XFORM_UNIFORM:
            g.uniformScale = !g.uniformScale;
            std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Uniform Scaling: %s", g.uniformScale ? "ON" : "OFF");
            break;
        case BTN_XFORM_PLUS:
            adjustActive(1.0);
            break;
        case BTN_XFORM_MINUS:
            adjustActive(-1.0);
            break;
        case BTN_XFORM_RESET:
            if (g.mode == MODE_SCALE) { g.sx = g.sy = g.sz = 1.0; }
            else if (g.mode == MODE_SHEAR) { g.shXY = g.shXZ = g.shYX = g.shYZ = g.shZX = g.shZY = 0; }
            else if (g.mode == MODE_TRANSLATE) { g.tx = g.ty = g.tz = 0.0; }
            else if (g.mode == MODE_ROTATE) { g.rx = g.ry = g.rz = 0.0; }
            else if (g.mode == MODE_COMPOSITE) { matIdentity(g.compositeMatrix); g.compositeLog[0] = '\0'; }
            else if (g.mode == MODE_VIEW) { g.camAz = 35; g.camEl = 18; g.camDist = 8.5; g.camPanX = g.camPanY = 0; }
            g.xformAnim = false;
            std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Reset current transformation.");
            break;
        case BTN_XFORM_ANIM:
            if (g.mode == MODE_VIEW) {
                g.autoSpin = !g.autoSpin;
            } else {
                g.xformAnim = !g.xformAnim;
            }
            break;
        case BTN_XFORM_SHEAR_0: g.shearKind = 0; if (g.shXY == 0) g.shXY = 0.65; break;
        case BTN_XFORM_SHEAR_1: g.shearKind = 1; if (g.shXZ == 0) g.shXZ = 0.65; break;
        case BTN_XFORM_SHEAR_2: g.shearKind = 2; if (g.shYX == 0) g.shYX = 0.65; break;
        case BTN_XFORM_SHEAR_3: g.shearKind = 3; if (g.shYZ == 0) g.shYZ = 0.65; break;
        case BTN_XFORM_SHEAR_4: g.shearKind = 4; if (g.shZX == 0) g.shZX = 0.65; break;
        case BTN_XFORM_SHEAR_5: g.shearKind = 5; if (g.shZY == 0) g.shZY = 0.65; break;
        case BTN_XFORM_REFL_YZ: g.reflect = REFLECT_YZ; break;
        case BTN_XFORM_REFL_XZ: g.reflect = REFLECT_XZ; break;
        case BTN_XFORM_REFL_XY: g.reflect = REFLECT_XY; break;
        case BTN_XFORM_REFL_OFFSET: g.reflectOffset = !g.reflectOffset; break;
        case BTN_XFORM_VIEW_FRONT: g.camAz = 0; g.camEl = 0; break;
        case BTN_XFORM_VIEW_TOP: g.camAz = 0; g.camEl = 89; break;
        case BTN_XFORM_VIEW_SIDE: g.camAz = 90; g.camEl = 0; break;
        case BTN_XFORM_VIEW_ISO: g.camAz = 45; g.camEl = 35.264; break;
        case BTN_XFORM_COMP_TRANS:
            g.mode = MODE_TRANSLATE;
            adjustActive(1.0);
            g.mode = MODE_COMPOSITE;
            break;
        case BTN_XFORM_COMP_SCALE:
            g.mode = MODE_SCALE;
            adjustActive(1.0);
            g.mode = MODE_COMPOSITE;
            break;
        case BTN_XFORM_COMP_ROT:
            g.mode = MODE_ROTATE;
            adjustActive(1.0);
            g.mode = MODE_COMPOSITE;
            break;
        case BTN_XFORM_COMP_SHEAR:
            g.mode = MODE_SHEAR;
            adjustActive(1.0);
            g.mode = MODE_COMPOSITE;
            break;
        case BTN_XFORM_COMP_REFL:
            g.mode = MODE_REFLECT;
            adjustActive(1.0);
            g.mode = MODE_COMPOSITE;
            break;
        case BTN_XFORM_COMP_CLEAR:
            matIdentity(g.compositeMatrix);
            std::snprintf(g.compositeLog, sizeof(g.compositeLog), "(empty sequence)");
            std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Composite sequence cleared.");
            break;
        default: break;
    }
}

static void mouseButton(int button, int state, int x, int y) {
    mouseToPixels(x, y);

    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            if (g.galleryOpen) {
                int cols = 4, rows = 3;
                int marginX = 24, marginY = 50, bottomPad = 30;
                int availW = gWinW - marginX * 2;
                int availH = gWinH - marginY - bottomPad;
                int gap = 14;
                int cellW = (availW - (cols - 1) * gap) / cols;
                int cellH = (availH - (rows - 1) * gap) / rows;

                for (int i = 0; i < (int)PROJ_COUNT; ++i) {
                    int c = i % cols;
                    int r = i / cols;
                    int cx = marginX + c * (cellW + gap);
                    int cy = marginY + r * (cellH + gap);
                    if (x >= cx && x <= cx + cellW && y >= cy && y <= cy + cellH) {
                        g.projType = (ProjectionType)i;
                        g.galleryOpen = false;
                        glutPostRedisplay();
                        return;
                    }
                }
                g.galleryOpen = false;
                glutPostRedisplay();
                return;
            }

            if (g.showHelp) {
                g.showHelp = false;
                glutPostRedisplay();
                return;
            }

            for (int i = 0; i < gButtonCount; ++i) {
                if (x >= gButtons[i].x && x <= gButtons[i].x + gButtons[i].w &&
                    y >= gButtons[i].y && y <= gButtons[i].y + gButtons[i].h) {
                    handleButtonClick(gButtons[i].id);
                    glutPostRedisplay();
                    return;
                }
            }

            int panelX = gWinW - RIGHT_W;
            if (x >= panelX && x <= gWinW && y >= TOP_H && y <= gWinH - BOT_H) {
                g.dragging2D = true;
                g.lastMouseX = x;
                g.lastMouseY = y;
                return;
            }

            if (x >= LEFT_W && x <= panelX && y >= TOP_H && y <= gWinH - BOT_H) {
                g.dragging3D = true;
                g.lastMouseX = x;
                g.lastMouseY = y;
            }
        } else {
            g.dragging3D = false;
            g.dragging2D = false;
        }
    }
}

static void mouseMotion(int x, int y) {
    mouseToPixels(x, y);
    g.mouseHoverX = x;
    g.mouseHoverY = y;

    int dx = x - g.lastMouseX;
    int dy = y - g.lastMouseY;
    g.lastMouseX = x;
    g.lastMouseY = y;

    int modifiers = glutGetModifiers();

    if (g.dragging2D) {
        switch (g.projType) {
            case PROJ_OBLIQUE_CAVALIER:
            case PROJ_OBLIQUE_CABINET:
                g.projParams.obliqueAngleDeg += dx * 0.5;
                if (g.projParams.obliqueAngleDeg < 0) g.projParams.obliqueAngleDeg += 360;
                if (g.projParams.obliqueAngleDeg >= 360) g.projParams.obliqueAngleDeg -= 360;
                break;
            case PROJ_PERSP_1POINT:
            case PROJ_PERSP_2POINT:
            case PROJ_PERSP_3POINT:
                g.projParams.perspDist += (dx - dy) * 0.03;
                if (g.projParams.perspDist < 1.2) g.projParams.perspDist = 1.2;
                if (g.projParams.perspDist > 16.0) g.projParams.perspDist = 16.0;
                break;
            case PROJ_AXONO_DIMETRIC:
                g.projParams.dimetricAngleY += dx * 0.4;
                g.projParams.dimetricAngleX -= dy * 0.4;
                break;
            case PROJ_AXONO_TRIMETRIC:
                g.projParams.trimetricAngleY += dx * 0.4;
                g.projParams.trimetricAngleX -= dy * 0.4;
                break;
            default:
                break;
        }
        glutPostRedisplay();
        return;
    }

    if (g.dragging3D) {
        if (modifiers & GLUT_ACTIVE_CTRL) {
            if (std::abs(dx) > 0 && modeAdjustsTransform()) {
                adjustActive(dx * 0.15);
            }
        } else if (modifiers & GLUT_ACTIVE_SHIFT) {
            g.camPanX += dx * 0.004 * (g.camDist / 8.0);
            g.camPanY -= dy * 0.004 * (g.camDist / 8.0);
        } else {
            g.camAz += dx * 0.4;
            g.camEl += dy * 0.3;
            if (g.camEl > 89.0) g.camEl = 89.0;
            if (g.camEl < -89.0) g.camEl = -89.0;
        }
        glutPostRedisplay();
    }
}

static void mousePassive(int x, int y) {
    mouseToPixels(x, y);
    g.mouseHoverX = x;
    g.mouseHoverY = y;
    glutPostRedisplay();
}

#if defined(_WIN32) && !defined(__APPLE__)
static void mouseWheel(int wheel, int dir, int, int) {
    (void)wheel;
    g.camDist -= dir * 0.45;
    if (g.camDist < 2.0) g.camDist = 2.0;
    glutPostRedisplay();
}
#endif

static void menuPick(int id) {
    if (id >= 1 && id <= 5) {
        setObject((ObjectType)(id - 1));
    } else if (id >= 10 && id <= 15) {
        g.mode = (TransformMode)(id - 10);
    } else if (id >= 100 && id < 100 + PROJ_COUNT) {
        g.projType = (ProjectionType)(id - 100);
    } else {
        switch (id) {
            case 20: g.wireframeOn = !g.wireframeOn; break;
            case 21: g.solidOn = !g.solidOn; break;
            case 22: g.showBoth = !g.showBoth; break;
            case 23: g.explodeOn = !g.explodeOn; break;
            case 24: g.showNormals = !g.showNormals; break;
            case 25: g.showVertexLabels = !g.showVertexLabels; break;
            case 30: toggleBuildMode(); break;
            case 31: g.buildPaused = !g.buildPaused; break;
            case 32: g.buildStep++; break;
            case 33: if (g.buildStep > 0) g.buildStep--; break;
            case 40: g.galleryOpen = !g.galleryOpen; break;
            case 41: g.showHelp = !g.showHelp; break;
            case 50: resetAll(); break;
            default: break;
        }
    }
    glutPostRedisplay();
}

static int buildMenu() {
    int objMenu = glutCreateMenu(menuPick);
    glutAddMenuEntry("Cube (1)", 1);
    glutAddMenuEntry("Pyramid (2)", 2);
    glutAddMenuEntry("Sphere (3)", 3);
    glutAddMenuEntry("Human Figure (4)", 4);
    glutAddMenuEntry("Cylinder (5)", 5);

    int transMenu = glutCreateMenu(menuPick);
    glutAddMenuEntry("Translation (G)", 11);
    glutAddMenuEntry("Scaling (C)", 12);
    glutAddMenuEntry("Rotation (R)", 13);
    glutAddMenuEntry("Reflection (F)", 14);
    glutAddMenuEntry("Shearing (H)", 15);
    glutAddMenuEntry("View / Inspect (V)", 10);

    int projMenu = glutCreateMenu(menuPick);
    for (int i = 0; i < (int)PROJ_COUNT; ++i) {
        glutAddMenuEntry(projectionName((ProjectionType)i), 100 + i);
    }

    int dispMenu = glutCreateMenu(menuPick);
    glutAddMenuEntry("Toggle Wireframe (W)", 20);
    glutAddMenuEntry("Toggle Solid (S)", 21);
    glutAddMenuEntry("Original + Transformed (T)", 22);
    glutAddMenuEntry("Toggle Exploded View (E)", 23);
    glutAddMenuEntry("Toggle Face Normals (N)", 24);
    glutAddMenuEntry("Toggle Vertex Labels (L)", 25);

    int demoMenu = glutCreateMenu(menuPick);
    glutAddMenuEntry("Toggle Build-Up Demo (B)", 30);
    glutAddMenuEntry("Pause / Play (Enter)", 31);
    glutAddMenuEntry("Step Forward (.)", 32);
    glutAddMenuEntry("Step Backward (,)", 33);

    int root = glutCreateMenu(menuPick);
    glutAddSubMenu("Object", objMenu);
    glutAddSubMenu("Transformation", transMenu);
    glutAddSubMenu("Projection", projMenu);
    glutAddSubMenu("Display", dispMenu);
    glutAddSubMenu("Mesh Join Demo", demoMenu);
    glutAddMenuEntry("Projection Gallery (K)", 40);
    glutAddMenuEntry("Controls Help (F1)", 41);
    glutAddMenuEntry("Reset All (0)", 50);

    return root;
}

int main(int argc, char** argv) {
    std::memset(&g, 0, sizeof(g));
    g.objectType = OBJ_CUBE;
    g.mode = MODE_VIEW;
    g.axis = AXIS_X;
    g.wireframeOn = true;
    g.solidOn = true;
    g.showBoth = true;
    g.wireLearnMode = true;
    g.projType = PROJ_ORTHO_FRONT;
    resetAll();

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);

    int screenW = glutGet(GLUT_SCREEN_WIDTH);
    int screenH = glutGet(GLUT_SCREEN_HEIGHT);

    int startW = 1260;
    int startH = 820;
    if (screenW > 0 && screenH > 0) {
        startW = (screenW * 90) / 100;
        startH = (screenH * 90) / 100;
        if (startW < 1100) startW = 1100;
        if (startH < 700)  startH = 700;
        if (startW > screenW - 30) startW = screenW - 30;
        if (startH > screenH - 60) startH = screenH - 60;
    }

    glutInitWindowSize(startW, startH);
    glutInitWindowPosition((screenW - startW) / 2, (screenH - startH) / 2);
    glutCreateWindow("3D Polygon Mesh Viewer & Shading Simulator");
    glutIgnoreKeyRepeat(1);
    syncWindowSize();

    meshBuild(g.objectType, &g.baseMesh);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(special);
    glutMouseFunc(mouseButton);
    glutMotionFunc(mouseMotion);
    glutPassiveMotionFunc(mousePassive);
#if defined(_WIN32) && !defined(__APPLE__)
    glutMouseWheelFunc(mouseWheel);
#endif
    glutTimerFunc(16, timer, 0);

    glutSetMenu(buildMenu());
    glutAttachMenu(GLUT_RIGHT_BUTTON);

    std::snprintf(g.statusMsg, sizeof(g.statusMsg), "Ready. F1 for Controls Help | Right-click for menu.");

    glutMainLoop();
    return 0;
}
