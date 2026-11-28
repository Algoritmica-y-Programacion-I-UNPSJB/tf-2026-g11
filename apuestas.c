#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include "apuestas.h"

// ============================================================================
// ESTRUCTURAS Y REGLAS DE PAGO (Lógica interna de resolución de apuestas)
// ============================================================================
typedef struct {
    int numerador;
    int denominador;
} Multiplicador;

// NOTA DE CONFIGURACIÓN DE PAGOS:
// [0] APUESTA_PLENO: 35 a 1 (Multiplicador 36/1)
// [1] APUESTA_COLOR: 1 a 1 (Multiplicador 2/1)
// [2] APUESTA_PARIDAD: 1 a 1 (Multiplicador 2/1)
// [3] APUESTA_RANGO: 1 a 1 (1-18 / 19-36) (Multiplicador 2/1)
// [4] APUESTA_DOCENA: 2 a 1 (Multiplicador 3/1)
// [5] APUESTA_COLUMNA: 2 a 1 (Multiplicador 3/1)
// [6] APUESTA_SEMIPLENO: 17 a 1 (Multiplicador 18/1)
// [7] APUESTA_CALLE: 11 a 1 (Multiplicador 12/1)
// [8] APUESTA_CUADRO: 8 a 1 (Multiplicador 9/1)
// [9] APUESTA_SEISENA: 5 a 1 (Multiplicador 6/1)
// [10-12] Apuestas especiales (Vecinos, Tercios, Huérfanos): Se resuelven como apuestas compuestas.
static const Multiplicador REGLAS_PAGO[TOTAL_TIPOS_APUESTA] = {
    [APUESTA_PLENO]   = { 36, 1 }, 
    [APUESTA_COLOR]   = {  2, 1 }, 
    [APUESTA_PARIDAD] = {  2, 1 }, 
    [APUESTA_RANGO]   = {  2, 1 }, 
    [APUESTA_DOCENA]  = {  3, 1 }, 
    [APUESTA_COLUMNA] = {  3, 1 }, 
    [APUESTA_SEMIPLENO] = { 18, 1 }, 
    [APUESTA_CALLE] = { 12, 1 }, 
    [APUESTA_CUADRO] = { 9, 1 }, 
    [APUESTA_SEISENA] = { 6, 1 }, 
    [APUESTA_VECINOS_CERO] = { 0, 1 }, 
    [APUESTA_TERCIOS_CILINDRO] = { 0, 1 },
    [APUESTA_HUERFANOS] = { 0, 1 }
};

static int calcular_retorno(TipoApuesta tipo, int monto) { 
    Multiplicador regla = REGLAS_PAGO[tipo];
    return (monto * regla.numerador) / regla.denominador;
}

static int numero_en_lista(int numero, const int *lista, size_t cantidad) {
    for (size_t i = 0; i < cantidad; i++) {
        if (lista[i] == numero) {
            return 1;
        }
    }
    return 0;
}

// ============================================================================
// EVALUACIÓN DE GANANCIAS (Motor matemático para la GUI)
// ============================================================================
int evaluar_ganancia(Apuesta apuesta, const CasillaRuleta *casilla_ganadora) {
    int ganancia = 0;
    
    if (casilla_ganadora == NULL || apuesta.monto <= 0) { 
        fprintf(stderr, "ERROR: Apuesta o casilla ganadora no válida.\n");
        return 0;
    }
    
    if (apuesta.tipo < 0 || apuesta.tipo >= TOTAL_TIPOS_APUESTA) {
        fprintf(stderr, "ERROR: Tipo de apuesta desconocido.\n");
        return 0;
    }
    
    Multiplicador regla = REGLAS_PAGO[apuesta.tipo];
    if ((apuesta.tipo == APUESTA_VECINOS_CERO ||
         apuesta.tipo == APUESTA_TERCIOS_CILINDRO ||
         apuesta.tipo == APUESTA_HUERFANOS) &&
        apuesta.monto > INT_MAX / 2) {
        fprintf(stderr, "ERROR: El monto es demasiado alto y provocaría desbordamiento.\n");
        return 0;
    }
    
    if (regla.numerador > 0 && apuesta.monto > INT_MAX / regla.numerador) {
        fprintf(stderr, "ERROR: El monto es demasiado alto y provocaría desbordamiento.\n");
        return 0;
    }
    
    switch (apuesta.tipo) {
        case APUESTA_PLENO:
            if (apuesta.valor_elegido < 0 || apuesta.valor_elegido > 36) {
                fprintf(stderr, "ERROR: Apuesta a pleno fuera de rango.\n");
                return 0;
            }
            if (casilla_ganadora->numero == apuesta.valor_elegido) {
                ganancia = calcular_retorno(apuesta.tipo, apuesta.monto);
            }
            break;
            
        case APUESTA_COLOR:
            if (apuesta.valor_elegido != ROJO && apuesta.valor_elegido != NEGRO) {
                fprintf(stderr, "ERROR: Color de apuesta no válido.\n");
                return 0;
            }
            if ((int)casilla_ganadora->color == apuesta.valor_elegido) {
                ganancia = calcular_retorno(apuesta.tipo, apuesta.monto);
            }
            break;
            
        case APUESTA_PARIDAD:
            if (apuesta.valor_elegido != PAR && apuesta.valor_elegido != IMPAR) {
                fprintf(stderr, "ERROR: Paridad de apuesta no válida.\n");
                return 0;
            }
            if ((int)casilla_ganadora->paridad == apuesta.valor_elegido) {
                ganancia = calcular_retorno(apuesta.tipo, apuesta.monto);
            }
            break;
            
        case APUESTA_RANGO:
            if (apuesta.valor_elegido != 1 && apuesta.valor_elegido != 2) {
                fprintf(stderr, "ERROR: Rango de apuesta no válido.\n");
                return 0;
            }
            if (casilla_ganadora->numero >= 1 && casilla_ganadora->numero <= 18 && apuesta.valor_elegido == 1) {
                ganancia = calcular_retorno(apuesta.tipo, apuesta.monto);
            } else if (casilla_ganadora->numero >= 19 && casilla_ganadora->numero <= 36 && apuesta.valor_elegido == 2) {
                ganancia = calcular_retorno(apuesta.tipo, apuesta.monto);
            }
            break;
            
        case APUESTA_DOCENA:
            if (apuesta.valor_elegido < 1 || apuesta.valor_elegido > 3) {
                fprintf(stderr, "ERROR: Docena de apuesta no válida.\n");
                return 0;
            }
            if (casilla_ganadora->docena == apuesta.valor_elegido) {
                ganancia = calcular_retorno(apuesta.tipo, apuesta.monto);
            }
            break;
            
        case APUESTA_COLUMNA:
            if (apuesta.valor_elegido < 1 || apuesta.valor_elegido > 3) {
                fprintf(stderr, "ERROR: Columna de apuesta no válida.\n");
                return 0;
            }
            if (casilla_ganadora->columna == apuesta.valor_elegido) {
                ganancia = calcular_retorno(apuesta.tipo, apuesta.monto);
            }
            break;
            
        case APUESTA_SEMIPLENO: {
            int primero = apuesta.valor_elegido / 100;
            int segundo = apuesta.valor_elegido % 100;
            if (primero < 0 || primero > 36 || segundo < 0 || segundo > 36 ||
                !((primero == 0 && (segundo == 1 || segundo == 2 || segundo == 3)) ||
                  (segundo == 0 && (primero == 1 || primero == 2 || primero == 3)) ||
                  (primero != 0 && segundo != 0 &&
                   (primero - segundo == 1 || segundo - primero == 1 ||
                    primero - segundo == 3 || segundo - primero == 3)))) {
                fprintf(stderr, "ERROR: Semipleno de apuesta no válido.\n");
                return 0;
            }
            if (casilla_ganadora->numero == primero || casilla_ganadora->numero == segundo) {
                ganancia = calcular_retorno(apuesta.tipo, apuesta.monto);
            }
            break;
        }
        
        case APUESTA_CALLE: {
            if (apuesta.valor_elegido < 1 || apuesta.valor_elegido > 12) {
                fprintf(stderr, "ERROR: Calle de apuesta no válida.\n");
                return 0;
            }
            int primero = (apuesta.valor_elegido - 1) * 3 + 1;
            if (casilla_ganadora->numero == primero ||
                casilla_ganadora->numero == primero + 1 ||
                casilla_ganadora->numero == primero + 2) {
                ganancia = calcular_retorno(apuesta.tipo, apuesta.monto);
            }
            break;
        }
        
        case APUESTA_CUADRO: {
            int primero = apuesta.valor_elegido;
            if (primero < 1 || primero > 32 || primero % 3 == 0) {
                fprintf(stderr, "ERROR: Cuadro de apuesta no válido.\n");
                return 0;
            }
            if (casilla_ganadora->numero == primero ||
                casilla_ganadora->numero == primero + 1 ||
                casilla_ganadora->numero == primero + 3 ||
                casilla_ganadora->numero == primero + 4) {
                ganancia = calcular_retorno(apuesta.tipo, apuesta.monto);
            }
            break;
        }
        
        case APUESTA_SEISENA: {
            int primero = apuesta.valor_elegido;
            if (primero < 1 || primero > 31 || primero % 3 == 0) {
                fprintf(stderr, "ERROR: Seisena de apuesta no válida.\n");
                return 0;
            }
            for (int offset = 0; offset < 6; offset++) {
                if (casilla_ganadora->numero == primero + offset) {
                    ganancia = calcular_retorno(apuesta.tipo, apuesta.monto);
                    break;
                }
            }
            break;
        }

        case APUESTA_VECINOS_CERO: {
            static const int numeros[] = {
                22, 18, 29, 7, 28, 12, 35, 3, 26, 0,
                32, 15, 19, 4, 21, 2, 25
            };
            if (numero_en_lista(casilla_ganadora->numero, numeros,
                                sizeof(numeros) / sizeof(numeros[0]))) {
                ganancia = apuesta.monto * 2;
            }
            break;
        }
        
        case APUESTA_TERCIOS_CILINDRO: {
            static const int numeros[] = {
                27, 13, 36, 11, 30, 8, 23, 10, 5, 24, 16, 33
            };
            if (numero_en_lista(casilla_ganadora->numero, numeros,
                                sizeof(numeros) / sizeof(numeros[0]))) {
                ganancia = apuesta.monto * 2;
            }
            break;
        }
        
        case APUESTA_HUERFANOS: {
            static const int numeros[] = {
                17, 34, 6, 1, 20, 14, 31, 9
            };
            if (numero_en_lista(casilla_ganadora->numero, numeros,
                                sizeof(numeros) / sizeof(numeros[0]))) {
                ganancia = apuesta.monto * 2;
            }
            break;
        }
        
        default:
            return 0;
    }
    return ganancia;
}