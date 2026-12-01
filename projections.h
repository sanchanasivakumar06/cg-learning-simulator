#ifndef PROJECTIONS_H
#define PROJECTIONS_H

#include "transformations.h"
#include "objects.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef enum {
    /* Orthographic */
    PROJ_ORTHO_FRONT = 0,
    PROJ_ORTHO_TOP,
    PROJ_ORTHO_SIDE,
    /* Axonometric */
    PROJ_AXONO_ISOMETRIC,
    PROJ_AXONO_DIMETRIC,
    PROJ_AXONO_TRIMETRIC,
    /* Oblique */
    PROJ_OBLIQUE_CAVALIER,
    PROJ_OBLIQUE_CABINET,
    /* Perspective */
    PROJ_PERSP_1POINT,
    PROJ_PERSP_2POINT,
    PROJ_PERSP_3POINT,

    PROJ_COUNT
} ProjectionType;

struct ProjectionParams {
    /* Oblique parameters */
    double obliqueAngleDeg;  /* e.g. 45 deg for Cavalier, 63.4 deg for Cabinet */
    double obliqueFactor;    /* 1.0 for Cavalier, 0.5 for Cabinet */

    /* Perspective parameters */
    double perspDist;        /* distance d of center of projection from projection plane */

    /* Axonometric angles (degrees) */
    double dimetricAngleY;   /* rotation about Y */
    double dimetricAngleX;   /* rotation about X */

    double trimetricAngleY;
    double trimetricAngleX;

    /* Perspective angles (degrees) */
    double persp2AngleY;
    double persp3AngleY;
    double persp3AngleX;
};

void initProjectionParams(ProjectionParams* p);

/* Compute the 4x4 column-major projection matrix on CPU */
void computeProjectionMatrix(ProjectionType type, const ProjectionParams* p, Mat4 outM);

/* Project a 3D point (x,y,z) to 2D (px, py) using matrix m */
void projectPoint2D(const Mat4 m, double x, double y, double z, double* px, double* py);

const char* projectionName(ProjectionType type);
const char* projectionCategory(ProjectionType type);
const char* projectionDescription(ProjectionType type);
const char* projectionFormula(ProjectionType type);

/* Draw 2D projection panel inside a screen-space rectangle */
void draw2DProjectionView(int panelX, int panelY, int panelW, int panelH,
                          ProjectionType type, const ProjectionParams* params,
                          const Mesh* origMesh, const Mesh* transMesh,
                          bool showBoth, const Mat4 transformMat,
                          bool isHovered, bool isDragging);

/* Draw the full-window projection gallery grid */
void drawProjectionGallery(int winW, int winH,
                           const ProjectionParams* params,
                           const Mesh* origMesh, const Mesh* transMesh,
                           bool showBoth, ProjectionType currentSelected);

#endif /* PROJECTIONS_H */
