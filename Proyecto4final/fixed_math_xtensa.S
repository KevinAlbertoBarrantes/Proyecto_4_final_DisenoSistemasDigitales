//Primitivas aritmeticas Q16.16 en ensamblador nativo Xtensa LX7 (ESP32-S3)
//El ESP32-S3 usa arquitectura Xtensa con ventana de registros (no RISC-V),
//por eso todas las funciones abren marco con entry y retornan con retw.n.
//Los primeros argumentos llegan en a2 y a3, y el resultado siempre vuelve en a2.

    .text

//num_t add(num_t a, num_t b)
//En punto fijo con mismo factor de escala (2^16), la suma es directa
    .align  4
    .global add
    .type   add, @function
add:
    entry   a1, 32
    add.n   a2, a2, a3      //a2 = a + b
    retw.n
    .size   add, . - add


//num_t sub(num_t a, num_t b)
//Resta directa en complemento a dos
    .align  4
    .global sub
    .type   sub, @function
sub:
    entry   a1, 32
    sub     a2, a2, a3      //a2 = a - b
    retw.n
    .size   sub, . - sub


//num_t mult(num_t a, num_t b)
//Al multiplicar dos Q16.16 obtenemos un Q32.32 de 64 bits (a*2^16 * b*2^16 = a*b*2^32).
//Para volver a Q16.16 hay que dividir entre 2^16 (desplazar 16 bits a la derecha)
//y quedarnos con los bits centrales [47:16], evitando asi el overflow de 32 bits.
    .align  4
    .global mult
    .type   mult, @function
mult:
    entry   a1, 32
    mull    a4, a2, a3      //Parte baja [31:0] del producto 32x32
    mulsh   a5, a2, a3      //Parte alta [63:32] con signo del producto 32x32
    ssai    16              //Cargamos 16 en el registro especial SAR (Shift Amount)
    src     a2, a5, a4      //Shift Right Combined: extrae bits [47:16] de (a5:a4)
    retw.n
    .size   mult, . - mult


//num_t divide(num_t a, num_t b)
//Para dividir en Q16.16 primero escalamos el dividendo 16 bits a la izquierda
//en un entero de 64 bits ((int64_t)a << 16) antes de dividir entre b, para no perder
//la parte fraccionaria. Usamos call8 para invocar la rutina de 64 bits __divdi3
//colocando los argumentos en a10..a13 segun la ABI de ventana de Xtensa.
    .align  4
    .global divide
    .type   divide, @function
divide:
    entry   a1, 32
    beqz    a3, .Ldiv_zero  //Proteccion contra division por cero

    srai    a4, a2, 31      //Extension de signo de 'a' para formar los 64 bits
    ssai    16              //SAR = 16 (32 - 16 = 16 bits altos)
    src     a11, a4, a2     //Bits altos [63:32] del dividendo escalado
    slli    a10, a2, 16     //Bits bajos [31:0] del dividendo escalado (a << 16)

    mov.n   a12, a3         //Bits bajos [31:0] del divisor b
    srai    a13, a3, 31     //Bits altos [63:32] del divisor b (extension de signo)

    call8   __divdi3        //Division entera de 64 bits con signo: (a11:a10) / (a13:a12)
    mov.n   a2, a10         //Copiamos los 32 bits bajos del cociente a a2 para retornar
    retw.n

.Ldiv_zero:
    movi.n  a2, 0           //Si b == 0 devolvemos 0 sin colgar el procesador
    retw.n
    .size   divide, . - divide
