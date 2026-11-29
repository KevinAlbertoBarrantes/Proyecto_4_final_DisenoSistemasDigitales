# Proyecto 4 Final Diseño de Sistemas Digitales

**Curso:** EL 3310 — Diseño de Sistemas Digitales  
**Institución:** Escuela de Ingeniería Electrónica, Tecnológico de Costa Rica (TEC)  
**Plataforma:** ESP32-S3 SuperMini (Arquitectura Xtensa LX7) + Pantalla OLED I2C $128 \times 64$ (SSD1306)

---

## 1. Descripción General

Este proyecto implementa un motor gráfico tridimensional de malla de alambre (*wireframe*) en tiempo real sobre un microcontrolador embebido **ESP32-S3 SuperMini**, proyectando la escena sobre una pantalla OLED monocromática de $128 \times 64$ píxeles.

El motor prescinde por completo de unidades de punto flotante (FPU), variables `float`/`double` en tiempo de ejecución, biblioteca matemática estándar (`<math.h>`), asignación dinámica de memoria (`malloc`) y lectura de archivos (`fopen`). Todas las transformaciones espaciales, aproximaciones trigonométricas y proyecciones en perspectiva se ejecutan mediante **aritmética entera de punto fijo con signo Q16.16** (`int32_t`, donde $1.0 = 2^{16} = 65536$), respaldada por primitivas aritméticas escritas en ensamblador nativo.

### Nota de Arquitectura (Xtensa LX7 vs. RISC-V)
Aunque el enunciado base plantea el desarrollo para microcontroladores RISC-V, el hardware utilizado en esta implementación es el **ESP32-S3 SuperMini**, basado en el núcleo **Xtensa LX7** de 32 bits (a diferencia de los modelos ESP32-C3/C6 que emplean RISC-V). En consecuencia, las rutinas de bajo nivel (`fixed_math_xtensa.S`) fueron diseñadas respetando la ABI de ventana de registros de Xtensa (`entry` / `retw.n`), el registro especial `SAR` y las instrucciones de multiplicación de 64 bits de dicha arquitectura.

---

## 2. Arquitectura del Proyecto

```text
Proyecto4final/
├── Makefile                # Automatización de compilación, flasheo y monitor serie (arduino-cli)
├── Proyecto4final.ino      # Programa principal, inicialización I2C y bucle de animación 3D
├── fixed_math_xtensa.S     # Primitivas Q16.16 (add, sub, mult, divide) en ensamblador Xtensa LX7
├── math_ops.h              # Definición de num_t (Q16.16) y prototipos matemáticos
├── math_ops.c              # Reducción de cuadrante y series de Taylor para sin/cos en punto fijo
├── model.h                 # Estructuras geométricas Vertex3D, Edge y Model
├── model.c                 # Geometría estática del cubo unitario almacenada en Flash
├── renderer.h              # Configuración de cámara, proyección y prototipos de rasterización
├── renderer.c              # Pipeline 3D (rotación Euler, proyección pinhole y líneas de Bresenham)
└── README.md               # Documentación técnica del proyecto
```

---

## 3. Funcionamiento de las Rutinas en Ensamblador (`fixed_math_xtensa.S`)

En formato **Q16.16**, cada número real $x$ se representa como un entero con signo de 32 bits $X = \text{round}(x \cdot 2^{16})$.

* **Convención de llamadas (ABI Xtensa):** Todas las funciones están alineadas a 4 bytes (`.align 4`), reservan su ventana de registros con `entry a1, 32` y retornan mediante `retw.n`. Los parámetros ingresan en `a2` y `a3`, y el resultado se devuelve en `a2`.
* **`add(a, b)` y `sub(a, b)`:** Al compartir ambos operandos el factor de escala $2^{16}$, la suma y la resta se realizan directamente mediante `add.n a2, a2, a3` y `sub a2, a2, a3`.
* **`mult(a, b)`:** El producto de dos enteros Q16.16 genera un valor intermedio Q32.32 de 64 bits ($A \cdot B = a \cdot b \cdot 2^{32}$). Para reescalar a Q16.16 sin desbordar 32 bits, se obtienen los bits bajos `[31:0]` con `mull`, los bits altos con signo `[63:32]` con `mulsh`, se fija el desplazamiento en 16 bits (`ssai 16`) y se extraen los bits centrales `[47:16]` mediante `src` (*Shift Right Combined*).
* **`divide(a, b)`:** Incluye guarda contra división por cero (`beqz a3, .Ldiv_zero`, retornando `0`). Si $b \neq 0$, extiende el signo del dividendo a 64 bits (`srai`), lo desplaza 16 bits a la izquierda (`(int64_t)a << 16`) usando `src` y `slli` para conservar la precisión fraccionaria, y ejecuta la división entera de 64 bits con signo invocando `__divdi3` mediante `call8`.

---

## 4. Pipeline Matemático y Gráfico (`math_ops` y `renderer`)

1. **Aproximación Trigonométrica (`math_ops.c`):**
   * Los ángulos en grados se convierten a radianes Q16.16 y se reducen al intervalo $[-\pi, \pi]$ y luego por simetría a $[-\pi/2, \pi/2]$ ($|x| \le 1.5708$).
   * Se evalúan los polinomios de Maclaurin/Taylor hasta grado 7 para $\sin(x)$ y grado 8 para $\cos(x)$, multiplicando por los inversos de los factoriales precalculados en Q16.16 (`INV_2_FACT` a `INV_8_FACT`) para evitar divisiones costosas y desbordamientos.
2. **Transformaciones y Proyección (`renderer.c`):**
   * En cada cuadro se precalculan $(\cos\phi, \sin\phi)$, $(\cos\theta, \sin\theta)$ y $(\cos\psi, \sin\psi)$ y se aplican las rotaciones espaciales $R_z(\psi) \cdot R_y(\theta) \cdot R_x(\phi)$ sobre los 8 vértices del cubo.
   * Se traslada cada vértice respecto a la cámara ($z_{cam} = z + d_{cam}$, con $d_{cam} = 3.5$), se aplica recorte frontal (*clipping*) para $z_{cam} \le 0.1$, se proyecta en perspectiva ($x/z_{cam}, y/z_{cam}$) y se escala al centro $(64, 32)$ de la OLED con `focal_scale = 48`.
3. **Rasterización Entera:**
   * Las 12 aristas se dibujan mediante el **algoritmo de Bresenham** y los 8 vértices se resaltan con marcadores circulares de radio 1 píxel, enviando cada coordenada válida a la pantalla mediante el *callback* `oled_set_pixel`.

---

## 5. Esquema de Conexión Física (Hardware)

La comunicación entre el **ESP32-S3 SuperMini** y la pantalla **OLED SSD1306 ($128 \times 64$)** se realiza por bus **I2C** a la dirección `0x3C`:

| Pin Pantalla OLED | Pin ESP32-S3 SuperMini | Función |
| :--- | :--- | :--- |
| **GND** | **GND** | Tierra común |
| **VCC** | **3V3** | Alimentación regulada de $3.3\text{ V}$ |
| **SDA** | **GPIO 8** | Datos seriales I2C (`OLED_SDA_PIN`) |
| **SCL** | **GPIO 9** | Reloj serial I2C (`OLED_SCL_PIN`) |

```text
+-----------------------+              +---------------------------+
|  ESP32-S3 SuperMini   |              |  OLED 128x64 (SSD1306)    |
|                       |              |  Dirección I2C: 0x3C      |
|                  3V3  |------------->|  VCC                      |
|                  GND  |------------->|  GND                      |
|               GPIO 8  |<------------>|  SDA                      |
|               GPIO 9  |------------->|  SCL                      |
+-----------------------+              +---------------------------+
```

---

## 6. Instalación de Dependencias (Ubuntu Linux)

Todo el flujo de compilación y carga se realiza desde la terminal utilizando **`arduino-cli`** y `make`:

```bash
# 1. Instalar herramientas del sistema y soporte serie en Python
sudo apt update
sudo apt install -y build-essential curl python3-serial

# 2. Instalar arduino-cli en /usr/local/bin
curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | sudo BINDIR=/usr/local/bin sh

# 3. Configurar e instalar el core de ESP32 y las librerías de la pantalla OLED
arduino-cli config init
arduino-cli config set board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index
arduino-cli core install esp32:esp32
arduino-cli lib install "Adafruit GFX Library" "Adafruit SSD1306"
```

*(Nota en Linux: si `esptool` reporta que `/dev/ttyACM0` está ocupado al conectar la placa por USB CDC, detén el servicio `ModemManager` con `sudo systemctl stop ModemManager` o verifica el puerto asignado con `arduino-cli board list`).*

---

## 7. Compilación y Ejecución (`Makefile`)

Desde el directorio `Proyecto4final/`, ejecuta:

* **Compilar el proyecto (`make`):**
  ```bash
  make
  ```
  Compila el código C/C++, ensambla `fixed_math_xtensa.S` y genera los binarios en `./build/`.

* **Compilar, cargar en la placa y abrir el monitor serie (`make run`):**
  ```bash
  make run
  ```
  Flashea el ESP32-S3 en `/dev/ttyACM0` e inicia el monitor serie a `115200` baudios (salir con `Ctrl+C`). Si el sistema asignó otro puerto, indícalo como variable:
  ```bash
  make run PORT=/dev/ttyACM1
  ```

* **Limpiar archivos generados (`make clean`):**
  ```bash
  make clean
  ```

---

## 8. Evidencia de Funcionamiento

> **Nota para entrega:** Colocar en esta sección o en una carpeta `docs/` las fotografías y/o enlace al video del cubo 3D rotando en tiempo real sobre la pantalla OLED física de $128 \times 64$ píxeles.

```markdown
![Renderizado 3D Wireframe en OLED 128x64](docs/evidencia_oled.jpg)
```
