#ifndef RENDERER_H
#define RENDERER_H

#include "math_ops.h"
#include "model.h"

#ifdef __cplusplus
extern "C" {
#endif

//Limite estatico en stack para evitar memoria dinamica (malloc) en el micro
#define MAX_RENDER_VERTICES 32

//Coordenada 2D ya proyectada en pixeles de pantalla
typedef struct {
    int x;
    int y;
    int valid; //1 si esta frente al plano cercano de la camara, 0 si se descarta
} Point2D;

//Puntero a funcion para desacoplar el motor grafico del driver de pantalla
typedef void (*DrawPixelFn)(int x, int y);

typedef struct {
    int width;
    int height;
    num_t angle_x_deg;   //Pitch (rotacion en eje X) en Q16.16
    num_t angle_y_deg;   //Yaw (rotacion en eje Y) en Q16.16
    num_t angle_z_deg;   //Roll (rotacion en eje Z) en Q16.16
    num_t camera_dist;   //Distancia de camara d_cam en Q16.16
    num_t focal_scale;   //Factor focal f_scale en Q16.16
    int draw_vertex_dots;
    DrawPixelFn set_pixel;
} RenderConfig;

//Etapas de transformacion y proyeccion 3D
Vertex3D vertex_rotate_x(Vertex3D v, num_t cos_a, num_t sin_a);
Vertex3D vertex_rotate_y(Vertex3D v, num_t cos_a, num_t sin_a);
Vertex3D vertex_rotate_z(Vertex3D v, num_t cos_a, num_t sin_a);
Point2D project_vertex(Vertex3D v, int screen_w, int screen_h, num_t cam_dist, num_t focal_scale);

//Rasterizacion 2D entera (algoritmo de Bresenham)
void draw_line(DrawPixelFn set_pixel, int w, int h, int x0, int y0, int x1, int y1);
void draw_vertex_marker(DrawPixelFn set_pixel, int w, int h, int cx, int cy, int radius);

//Pipeline completo ejecutado en cada cuadro
void render_wireframe(const Model *model, const RenderConfig *cfg, Point2D *out_projected);

#ifdef __cplusplus
}
#endif

#endif
