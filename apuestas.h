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
    APUESTA_SEMIPLENO, // 6: Dos números adyacentes -> Pago 17:1 (x18)
    APUESTA_CALLE,     // 7: Tres números de una fila -> Pago 11:1 (x12)
    APUESTA_CUADRO,    // 8: Cuatro números -> Pago 8:1 (x9)
    APUESTA_SEISENA,   // 9: Dos filas de tres -> Pago 5:1 (x6)
    APUESTA_VECINOS_CERO, // 10: Voisins du zéro
    APUESTA_TERCIOS_CILINDRO, // 11: Tiers du cylindre
    APUESTA_HUERFANOS, // 12: Orphelins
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