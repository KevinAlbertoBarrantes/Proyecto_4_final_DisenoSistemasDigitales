#include "math_ops.h"

//Constantes angulares en Q16.16 (valor * 65536)
#define PI_Q16        ((num_t)205887)   //3.14159265 * 65536
#define TWO_PI_Q16    ((num_t)411775)   //6.28318531 * 65536
#define HALF_PI_Q16   ((num_t)102944)   //1.57079633 * 65536
#define DEG180_Q16    ((num_t)11796480) //180 * 65536

//Inversos de factoriales precalculados en Q16.16: round((1 / k!) * 65536)
//Multiplicar por el inverso evita calcular factoriales grandes (7! = 5040)
//y reduce las divisiones de 64 bits dentro del polinomio de Taylor
#define INV_2_FACT    ((num_t)32768)    //1/2! = 0.5
#define INV_3_FACT    ((num_t)10923)    //1/3! = 0.16667
#define INV_4_FACT    ((num_t)2731)     //1/4! = 0.04167
#define INV_5_FACT    ((num_t)546)      //1/5! = 0.00833
#define INV_6_FACT    ((num_t)91)       //1/6! = 0.00139
#define INV_7_FACT    ((num_t)13)       //1/7! = 0.00020
#define INV_8_FACT    ((num_t)2)        //1/8! = 0.000025

num_t negate_val(num_t a) {
    return sub((num_t)0, a);
}

num_t num_from_int(int32_t val) {
    return (num_t)(val << Q16_SHIFT);
}

//Redondeo al entero mas cercano sumando 0.5 (32768) antes de truncar los 16 bits bajos
int32_t num_to_int_round(num_t val) {
    if (val >= 0) {
        return (val + Q16_HALF) >> Q16_SHIFT;
    } else {
        return -((-val + Q16_HALF) >> Q16_SHIFT);
    }
}

num_t deg_to_rad(num_t deg) {
    return divide(mult(deg, PI_Q16), DEG180_Q16);
}

num_t approx_sin(num_t rad) {
    //1. Llevamos el angulo al rango [-PI, PI]
    while (rad > PI_Q16) {
        rad = sub(rad, TWO_PI_Q16);
    }
    while (rad < -PI_Q16) {
        rad = add(rad, TWO_PI_Q16);
    }

    //2. Por simetria del seno reducimos a [-PI/2, PI/2] para que |x| <= 1.57
    //Con |x| pequeno la serie de Taylor converge rapido y las potencias x^7 no desbordan
    if (rad > HALF_PI_Q16) {
        rad = sub(PI_Q16, rad);
    } else if (rad < -HALF_PI_Q16) {
        rad = sub(negate_val(PI_Q16), rad);
    }

    //3. Polinomio de Taylor hasta grado 7: sin(x) ~ x - x^3/3! + x^5/5! - x^7/7!
    num_t x2 = mult(rad, rad);
    num_t x3 = mult(rad, x2);
    num_t x5 = mult(x3, x2);
    num_t x7 = mult(x5, x2);

    num_t t1 = mult(x3, INV_3_FACT);
    num_t t2 = mult(x5, INV_5_FACT);
    num_t t3 = mult(x7, INV_7_FACT);

    num_t res = sub(rad, t1);
    res = add(res, t2);
    res = sub(res, t3);

    return res;
}

num_t approx_cos(num_t rad) {
    //1. Llevamos el angulo al rango [-PI, PI]
    while (rad > PI_Q16) {
        rad = sub(rad, TWO_PI_Q16);
    }
    while (rad < -PI_Q16) {
        rad = add(rad, TWO_PI_Q16);
    }

    //2. Al reflejar el coseno fuera de [-PI/2, PI/2] cambia de signo: cos(PI - x) = -cos(x)
    num_t sign = Q16_ONE;
    if (rad > HALF_PI_Q16) {
        rad = sub(PI_Q16, rad);
        sign = -Q16_ONE;
    } else if (rad < -HALF_PI_Q16) {
        rad = sub(negate_val(PI_Q16), rad);
        sign = -Q16_ONE;
    }

    //3. Polinomio de Taylor hasta grado 8: cos(x) ~ 1 - x^2/2! + x^4/4! - x^6/6! + x^8/8!
    num_t x2 = mult(rad, rad);
    num_t x4 = mult(x2, x2);
    num_t x6 = mult(x4, x2);
    num_t x8 = mult(x6, x2);

    num_t t1 = mult(x2, INV_2_FACT);
    num_t t2 = mult(x4, INV_4_FACT);
    num_t t3 = mult(x6, INV_6_FACT);
    num_t t4 = mult(x8, INV_8_FACT);

    num_t res = sub(Q16_ONE, t1);
    res = add(res, t2);
    res = sub(res, t3);
    res = add(res, t4);

    return mult(sign, res);
}

num_t approx_sin_deg(num_t deg) {
    return approx_sin(deg_to_rad(deg));
}

num_t approx_cos_deg(num_t deg) {
    return approx_cos(deg_to_rad(deg));
}
