#ifndef MATH_OPS_H
#define MATH_OPS_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

//Tipo base del motor: entero de 32 bits con signo en formato Q16.16
//16 bits para parte entera con signo (-32768 a 32767) y 16 bits fraccionarios (paso 1/65536)
typedef int32_t num_t;

#define Q16_SHIFT 16
#define Q16_ONE   ((num_t)65536)
#define Q16_HALF  ((num_t)32768)

#define NUM_TYPE_NAME "int32_t Q16.16 (Xtensa LX7 Assembly)"

//Primitivas enlazadas desde fixed_math_xtensa.S
num_t add(num_t a, num_t b);
num_t sub(num_t a, num_t b);
num_t mult(num_t a, num_t b);
num_t divide(num_t a, num_t b);

//Conversiones y utilidades enteras
num_t negate_val(num_t a);
num_t num_from_int(int32_t val);
int32_t num_to_int_round(num_t val);

//Trigonometria sin <math.h> usando series de Taylor en Q16.16
num_t deg_to_rad(num_t deg);
num_t approx_sin(num_t rad);
num_t approx_cos(num_t rad);
num_t approx_sin_deg(num_t deg);
num_t approx_cos_deg(num_t deg);

#ifdef __cplusplus
}
#endif

#endif
