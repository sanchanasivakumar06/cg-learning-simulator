#ifndef OBJECTS_H
#define OBJECTS_H

typedef struct {
    double x, y, z;
} Vertex3;

typedef struct {
    int v0, v1, v2;
} Triangle;

typedef struct {
    int a, b;
} Edge;

typedef struct {
    Vertex3* vertices;
    int vertexCount;
    Triangle* triangles;
    int triangleCount;
    Edge* edges;
    int edgeCount;
    const char* name;
} Mesh;

typedef enum {
    OBJ_CUBE = 0,
    OBJ_PYRAMID,
    OBJ_SPHERE,
    OBJ_HUMAN,
    OBJ_CYLINDER,
    OBJ_COUNT
} ObjectType;

void meshFree(Mesh* mesh);
void meshBuild(ObjectType type, Mesh* mesh, bool coarse = false);

void meshDrawWireframe(const Mesh* mesh, float r, float g, float b, int showVertices);
void meshDrawSolid(const Mesh* mesh, float r, float g, float b);

/* Exploded view: triangles pushed outward along centroid vector */
void meshDrawExploded(const Mesh* mesh, double explodeDist,
                      float solidR, float solidG, float solidB,
                      float wireR, float wireG, float wireB);

/* Draw face normals as short lines with arrows */
void meshDrawNormals(const Mesh* mesh, double length, float r, float g, float b);

/* Draw vertex labels v0, v1, ... in 3D */
void meshDrawVertexLabels(const Mesh* mesh, float r, float g, float b, int maxVerticesToLabel = 80);

/* Step-by-step mesh build-up drawing. Returns current active phase (1..4) */
int meshDrawBuildStep(const Mesh* mesh, int step,
                      int* outPhase, int* outSubStep, int* outSubTotal,
                      char* outFaceText, int faceTextSize);

/* Total animation steps for build-up mode */
int meshBuildTotalSteps(const Mesh* mesh);

void meshCopyTransformed(const Mesh* src, Mesh* dst, const double matrix[16]);

const char* objectName(ObjectType type);

#endif /* OBJECTS_H */
