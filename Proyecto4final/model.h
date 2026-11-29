#ifndef MODEL_H
#define MODEL_H

#include "math_ops.h"

#ifdef __cplusplus
extern "C" {
#endif

//Punto en el espacio 3D del modelo con coordenadas Q16.16
typedef struct {
    num_t x;
    num_t y;
    num_t z;
} Vertex3D;

//Arista definida por los indices de los dos vertices que conecta
typedef struct {
    int v0;
    int v1;
} Edge;

//Estructura de malla alambrica (wireframe) usando punteros constantes a Flash
typedef struct {
    const Vertex3D *vertices;
    int vertex_count;
    const Edge *edges;
    int edge_count;
} Model;

Model model_get_hardcoded_cube(void);

#ifdef __cplusplus
}
#endif

#endif
