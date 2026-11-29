#include "model.h"

#define CUBE_VERTEX_COUNT 8
#define CUBE_EDGE_COUNT   12

//Vertices del cubo unitario [-1, +1] guardados en memoria Flash (static const)
//Q16_ONE = 65536 representa 1.0 en punto fijo Q16.16
static const Vertex3D CUBE_VERTICES[CUBE_VERTEX_COUNT] = {
    //Cara frontal (Z = +1.0)
    { -Q16_ONE, -Q16_ONE,  Q16_ONE }, //0: abajo-izquierda-frente
    {  Q16_ONE, -Q16_ONE,  Q16_ONE }, //1: abajo-derecha-frente
    {  Q16_ONE,  Q16_ONE,  Q16_ONE }, //2: arriba-derecha-frente
    { -Q16_ONE,  Q16_ONE,  Q16_ONE }, //3: arriba-izquierda-frente
    //Cara trasera (Z = -1.0)
    { -Q16_ONE, -Q16_ONE, -Q16_ONE }, //4: abajo-izquierda-atras
    {  Q16_ONE, -Q16_ONE, -Q16_ONE }, //5: abajo-derecha-atras
    {  Q16_ONE,  Q16_ONE, -Q16_ONE }, //6: arriba-derecha-atras
    { -Q16_ONE,  Q16_ONE, -Q16_ONE }  //7: arriba-izquierda-atras
};

//Topologia de las 12 aristas del cubo (4 frontales, 4 traseras y 4 laterales)
static const Edge CUBE_EDGES[CUBE_EDGE_COUNT] = {
    { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 }, //Cara frontal
    { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 4 }, //Cara trasera
    { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 }  //Uniones entre caras
};

Model model_get_hardcoded_cube(void) {
    Model m;
    m.vertices     = CUBE_VERTICES;
    m.vertex_count = CUBE_VERTEX_COUNT;
    m.edges        = CUBE_EDGES;
    m.edge_count   = CUBE_EDGE_COUNT;
    return m;
}
