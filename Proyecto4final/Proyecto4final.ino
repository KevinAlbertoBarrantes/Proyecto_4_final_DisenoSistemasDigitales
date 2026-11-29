#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "math_ops.h"
#include "model.h"
#include "renderer.h"

//Pines y configuracion I2C para la OLED 128x64 en el ESP32-S3 SuperMini
#define SCREEN_W     128
#define SCREEN_H     64
#define OLED_SDA_PIN 8
#define OLED_SCL_PIN 9
#define OLED_ADDR    0x3C
#define OLED_RESET   -1

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, OLED_RESET);

static Model cube_model;
static RenderConfig render_cfg;

//Angulos de Euler actuales en punto fijo Q16.16 (1.0 = 65536)
static num_t rot_x = 0;
static num_t rot_y = 0;
static num_t rot_z = 0;

//Pasos angulares por cuadro en Q16.16 (evitamos usar float en tiempo de ejecucion)
//2 grados = 131072, 3 grados = 196608, 1 grado = 65536, 360 grados = 23592960
static const num_t STEP_X  = 131072;
static const num_t STEP_Y  = 196608;
static const num_t STEP_Z  = 65536;
static const num_t DEG_360 = 23592960;

//Callback que conecta nuestro motor grafico en C con el framebuffer de Adafruit
void oled_set_pixel(int x, int y) {
  display.drawPixel(x, y, SSD1306_WHITE);
}

void setup() {
  Serial.begin(115200);

  //Levantamos el bus I2C en los pines fisicos SDA=8 y SCL=9
  Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("Error: no se detecta la OLED en 0x3C, revisar SDA=8 y SCL=9");
    while (true) {
      delay(1000);
    }
  }

  display.clearDisplay();
  display.display();

  //Cargamos el cubo hard-codeado en Flash (sin malloc ni lectura de archivos)
  cube_model = model_get_hardcoded_cube();

  //Parametros de camara estenopeica (pinhole) ajustados para 128x64
  //camera_dist = 3.5 -> 3.5 * 65536 = 229376
  render_cfg.width            = SCREEN_W;
  render_cfg.height           = SCREEN_H;
  render_cfg.angle_x_deg      = rot_x;
  render_cfg.angle_y_deg      = rot_y;
  render_cfg.angle_z_deg      = rot_z;
  render_cfg.camera_dist      = 229376;
  render_cfg.focal_scale      = num_from_int(48);
  render_cfg.draw_vertex_dots = 1;
  render_cfg.set_pixel        = oled_set_pixel;

  Serial.println("Renderizador 3D Q16.16 iniciado en OLED");
}

void loop() {
  //Limpiamos el buffer local antes de dibujar el siguiente cuadro
  display.clearDisplay();

  //Actualizamos Pitch, Yaw y Roll usando nuestras rutinas en ensamblador
  //Hacemos wrap-around en 360 grados para que el angulo nunca desborde int32_t
  rot_x = add(rot_x, STEP_X);
  if (rot_x >= DEG_360) rot_x = sub(rot_x, DEG_360);

  rot_y = add(rot_y, STEP_Y);
  if (rot_y >= DEG_360) rot_y = sub(rot_y, DEG_360);

  rot_z = add(rot_z, STEP_Z);
  if (rot_z >= DEG_360) rot_z = sub(rot_z, DEG_360);

  render_cfg.angle_x_deg = rot_x;
  render_cfg.angle_y_deg = rot_y;
  render_cfg.angle_z_deg = rot_z;

  //Ejecutamos todo el pipeline 3D -> 2D en punto fijo
  render_wireframe(&cube_model, &render_cfg, NULL);

  //Mandamos el framebuffer completo a la OLED por I2C
  display.display();

  //Pausa corta para mantener la animacion fluida (~30 FPS)
  delay(20);
}
