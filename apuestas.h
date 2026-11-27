#ifndef APUESTAS_H
#define APUESTAS_H

#include <stddef.h>
#include "puntaje.h"
#include "ruleta.h"

// Tipos de apuestas permitidas en el juego
typedef enum {
    APUESTA_PLENO,    // 0: Número individual (0 a 36) -> Pago 35:1 (x36)
    APUESTA_COLOR,    // 1: Rojo / Negro -> Pago 1:1 (x2)
    APUESTA_PARIDAD,  // 2: Par / Impar -> Pago 1:1 (x2)
    APUESTA_RANGO,    // 3: Falta / Pasa (1-18 / 19-36) -> Pago 1:1 (x2)
    APUESTA_DOCENA,   // 4: Docenas (1ª, 2ª, 3ª) -> Pago 2:1 (x3)
    APUESTA_COLUMNA,  // 5: Columnas (1ª, 2ª, 3ª) -> Pago 2:1 (x3)
    TOTAL_TIPOS_APUESTA
} TipoApuesta;

// Estructura que almacena una apuesta de la jugada actual
typedef struct {
    TipoApuesta tipo;
    int valor_elegido; // El número, color o paridad que eligió el usuario
    int monto;         // Dinero que arriesga en esta jugada
} Apuesta;

// Reúne todas las apuestas antes de que el llamador realice un único giro.
int realizar_apuestas(Jugador *jugador, Apuesta **apuestas, size_t *cantidad);
int evaluar_ganancia(Apuesta apuesta, const CasillaRuleta *casilla_ganadora);

#endif