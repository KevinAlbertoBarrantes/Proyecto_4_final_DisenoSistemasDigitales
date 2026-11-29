#include "renderer.h"

//Plano cercano de recorte (clipping): 0.1 * 65536 = 6554
//Evita divisiones por cero o inversiones si un vertice queda detras de la camara
#define NEAR_PLANE_Q16 ((num_t)6554)

static inline int iabs(int v) {
    return (v < 0) ? -v : v;
}

//Verifica bordes de pantalla (0..127, 0..63) antes de escribir en el framebuffer
static inline void plot_safe(DrawPixelFn set_pixel, int w, int h, int x, int y) {
    if (set_pixel && x >= 0 && x < w && y >= 0 && y < h) {
        set_pixel(x, y);
    }
}

//Algoritmo de Bresenham: traza segmentos usando solo sumas, restas y desplazamientos enteros
void draw_line(DrawPixelFn set_pixel, int w, int h, int x0, int y0, int x1, int y1) {
    int dx = iabs(x1 - x0);
    int sx = (x0 < x1) ? 1 : -1;
    int dy = -iabs(y1 - y0);
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;

    while (1) {
        plot_safe(set_pixel, w, h, x0, y0);
        if (x0 == x1 && y0 == y1) break;

        int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

//Dibuja un pequeno disco de radio 'radius' alrededor de cada vertice proyectado
void draw_vertex_marker(DrawPixelFn set_pixel, int w, int h, int cx, int cy, int radius) {
    for (int dy = -radius; dy <= radius; dy++) {
        for (int dx = -radius; dx <= radius; dx++) {
            if (dx * dx + dy * dy <= radius * radius) {
                plot_safe(set_pixel, w, h, cx + dx, cy + dy);
            }
        }
    }
}

//Matriz de rotacion Rx(phi) alrededor del eje X (Pitch)
Vertex3D vertex_rotate_x(Vertex3D v, num_t cos_a, num_t sin_a) {
    Vertex3D out;
    out.x = v.x;
    out.y = sub(mult(v.y, cos_a), mult(v.z, sin_a));
    out.z = add(mult(v.y, sin_a), mult(v.z, cos_a));
    return out;
}

//Matriz de rotacion Ry(theta) alrededor del eje Y (Yaw)
Vertex3D vertex_rotate_y(Vertex3D v, num_t cos_a, num_t sin_a) {
    Vertex3D out;
    out.x = add(mult(v.x, cos_a), mult(v.z, sin_a));
    out.y = v.y;
    out.z = sub(mult(v.z, cos_a), mult(v.x, sin_a));
    return out;
}

//Matriz de rotacion Rz(psi) alrededor del eje Z (Roll)
Vertex3D vertex_rotate_z(Vertex3D v, num_t cos_a, num_t sin_a) {
    Vertex3D out;
    out.x = sub(mult(v.x, cos_a), mult(v.y, sin_a));
    out.y = add(mult(v.x, sin_a), mult(v.y, cos_a));
    out.z = v.z;
    return out;
}

//Proyeccion en perspectiva (camara pinhole) y mapeo al viewport de la OLED
Point2D project_vertex(Vertex3D v, int screen_w, int screen_h, num_t cam_dist, num_t focal_scale) {
    Point2D pt;

    //1. Trasladamos el objeto frente a la camara: z_cam = z + d_cam
    num_t z_cam = add(v.z, cam_dist);

    if (z_cam <= NEAR_PLANE_Q16) {
        pt.valid = 0;
        pt.x = 0;
        pt.y = 0;
        return pt;
    }

    //2. Division de perspectiva: los puntos mas lejanos se acercan al centro
    num_t x_norm = divide(v.x, z_cam);
    num_t y_norm = divide(v.y, z_cam);

    //3. Escalamiento por la distancia focal
    num_t x_scaled = mult(x_norm, focal_scale);
    num_t y_scaled = mult(y_norm, focal_scale);

    //4. Centro de la pantalla (64, 32) convertido a Q16.16
    num_t cx = (num_t)((screen_w / 2) << Q16_SHIFT);
    num_t cy = (num_t)((screen_h / 2) << Q16_SHIFT);

    //5. En pantallas OLED/LCD el origen (0,0) esta arriba a la izquierda y +Y baja,
    //por eso restamos y_scaled en lugar de sumarlo
    num_t screen_x = add(cx, x_scaled);
    num_t screen_y = sub(cy, y_scaled);

    pt.x = num_to_int_round(screen_x);
    pt.y = num_to_int_round(screen_y);
    pt.valid = 1;
    return pt;
}

//Pipeline completo por cuadro: trigonometria -> rotacion 3D -> proyeccion -> rasterizacion
void render_wireframe(const Model *model, const RenderConfig *cfg, Point2D *out_projected) {
    if (!model || !cfg || model->vertex_count > MAX_RENDER_VERTICES) return;

    //Paso 1: Precalculamos senos y cosenos una sola vez por cuadro (no por vertice)
    num_t cos_x = approx_cos_deg(cfg->angle_x_deg);
    num_t sin_x = approx_sin_deg(cfg->angle_x_deg);

    num_t cos_y = approx_cos_deg(cfg->angle_y_deg);
    num_t sin_y = approx_sin_deg(cfg->angle_y_deg);

    num_t cos_z = approx_cos_deg(cfg->angle_z_deg);
    num_t sin_z = approx_sin_deg(cfg->angle_z_deg);

    Point2D projected[MAX_RENDER_VERTICES];

    //Pasos 2 y 3: Rotamos en orden X -> Y -> Z y proyectamos cada vertice a 2D
    for (int i = 0; i < model->vertex_count; i++) {
        Vertex3D v = model->vertices[i];
        v = vertex_rotate_x(v, cos_x, sin_x);
        v = vertex_rotate_y(v, cos_y, sin_y);
        v = vertex_rotate_z(v, cos_z, sin_z);

        projected[i] = project_vertex(v, cfg->width, cfg->height, cfg->camera_dist, cfg->focal_scale);
        if (out_projected) {
            out_projected[i] = projected[i];
        }
    }

    //Pasos 4 y 5: Trazamos las 12 aristas y opcionalmente resaltamos los 8 vertices
    if (cfg->set_pixel) {
        for (int i = 0; i < model->edge_count; i++) {
            int v0 = model->edges[i].v0;
            int v1 = model->edges[i].v1;

            if (v0 >= 0 && v0 < model->vertex_count &&
                v1 >= 0 && v1 < model->vertex_count &&
                projected[v0].valid && projected[v1].valid) {
                draw_line(cfg->set_pixel, cfg->width, cfg->height,
                          projected[v0].x, projected[v0].y,
                          projected[v1].x, projected[v1].y);
            }
        }

        if (cfg->draw_vertex_dots) {
            for (int i = 0; i < model->vertex_count; i++) {
                if (projected[i].valid) {
                    draw_vertex_marker(cfg->set_pixel, cfg->width, cfg->height,
                                       projected[i].x, projected[i].y, 1);
                }
            }
        }
    }
}
