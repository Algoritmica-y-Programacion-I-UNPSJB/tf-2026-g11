#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <limits.h>
#include "puntaje.h"
#include "utilidades.h" // Aquí mudamos las funciones de validación
#include "apuestas.h"
#include "ruleta.h"
#include "main.h"

// Guarda una copia de las apuestas realizadas en la ultima ronda.
// Permite limpiar el paño o repetir exactamente la misma apuesta.
static Apuesta *ultima_apuesta = NULL;
static size_t ultima_cantidad = 0;

static void mostrar_titulo(const char *titulo) {
    printf("\n=================================================\n");
    printf("  %s\n", titulo);
    printf("=================================================\n");
}

static void mostrar_separador(void) {
    printf("-------------------------------------------------\n");
}

static void guardar_ultima_apuesta(const Apuesta *apuestas, size_t cantidad) {
    Apuesta *copia; //Struct  (enum) TIPO / (int) VALOR / (int) MONTO

    free(ultima_apuesta);
    ultima_apuesta = NULL;
    ultima_cantidad = 0;

    if (apuestas == NULL || cantidad == 0) {
        return;
    }

    copia = malloc(cantidad * sizeof(*copia));
    if (copia == NULL) {
        printf("ERROR: No se pudo guardar la apuesta para repetir.\n");
        return;
    }

    memcpy(copia, apuestas, cantidad * sizeof(*copia));
    ultima_apuesta = copia;
    ultima_cantidad = cantidad;
}

static int descontar_apuestas(Jugador *jugador, const Apuesta *apuestas, size_t cantidad) {
    long long total = 0;
    size_t i;

    if (jugador == NULL || apuestas == NULL || cantidad == 0) {
        return 0;
    }

    for (i = 0; i < cantidad; i++) {
        total += apuestas[i].monto;
        if (total > jugador->saldo) {
            printf("ERROR: La repeticion supera el saldo disponible.\n");
            return 0;
        }
    }

    jugador->saldo -= (int)total;
    return 1;
}

static void resolver_ronda(Jugador *jugador, const Apuesta *apuestas, size_t cantidad) {
    const CasillaRuleta *ganadora;
    long long saldo_actualizado;
    size_t i;
    
    // El jugador ya puede haber perdido la apuesta al repetirla o al cargarla.
    // Ahora se realiza un solo giro para resolver todas las apuestas juntas.
    ganadora = girar_ruleta();
    if (ganadora == NULL) {
        printf("ERROR: No se pudo obtener el resultado del giro.\n");
        return;
    }
    const char *NOMBRES_COLORES[] = { "VERDE", "ROJO", "NEGRO" };
    const char *NOMBRES_PARIDAD[] = { "NINGUNA", "PAR", "IMPAR" };

    printf("\n=========================================\n");
    printf(" NUMERO GANADOR: %d\n", ganadora->numero);
    printf("-----------------------------------------\n");
    printf(" Color   : %s\n", NOMBRES_COLORES[ganadora->color]);
    printf(" Paridad : %s\n", NOMBRES_PARIDAD[ganadora->paridad]);
    printf(" Docena  : %d\n", ganadora->docena);
    printf(" Columna : %d\n", ganadora->columna);
    printf("=========================================\n");

    saldo_actualizado = (long long)jugador->saldo;
    for (i = 0; i < cantidad; i++) {
        int premio = evaluar_ganancia(apuestas[i], ganadora);
        if (premio > 0) {
            saldo_actualizado += premio;
            printf("Apuesta %lu ganadora: premio $%d\n",
                   (unsigned long)(i + 1), premio);
        } else {
            printf("Apuesta %lu no ganadora\n",
                   (unsigned long)(i + 1));
        }
    }

    if (saldo_actualizado > INT_MAX) {
        printf("ERROR: El premio excede el saldo admitido por el programa.\n");
    } else {
        jugador->saldo = (int)saldo_actualizado;
    }

    printf("Saldo actualizado: $%d\n", jugador->saldo);

}

int main() {
    Jugador jugador;
    const char *archivo_bin = "puntaje.dat";
    int opcion; 

    // Inicializa la secuencia aleatoria una sola vez al comenzar el programa.
    srand((unsigned int)time(NULL));

    mostrar_titulo("BIENVENIDO A LA RULETA DE CASINO");

    // Bucle para pedir y verificar el nombre hasta que sea válido
    do {
        // pedir_verificar_nombre() valida el nombre y solicita uno nuevo si corresponde.
    } while (pedir_verificar_nombre(&jugador) == 1);

    printf("\nHola, %s. Bienvenido a la mesa.\n", jugador.nombre);
    jugador.saldo = 1000; 
    imprimir_reglas(&jugador);

    // Menú principal del juego
    do {
        mostrar_menu(&jugador);
        opcion = obtener_opcion_valida(); // También vive en utilidades.c

        switch (opcion) {
            case 1:
                // La salida y el guardado se procesan una sola vez al terminar el bucle.
                break;
            case 2:
                // Ejecuta una ronda: carga apuestas, gira una vez y resuelve los resultados.
                girar(&jugador);
                break;
            case 3:
                limpiar_pano(&jugador);
                break;
            case 4:
                repetir_apuesta(&jugador);
                break;
            default:
                printf("ERROR: Opcion no valida. Intente de nuevo.\n");
        }
    } while (opcion != 1 && jugador.saldo > 0);

    if (jugador.saldo <= 0) {
        mostrar_titulo("FIN DE LA PARTIDA");
        printf("Apostaste al rojo, apostaste al negro, pero al final te quedaste en blanco.\n");
        printf("                 \nGAME OVER\n");
    } else {
        mostrar_titulo("CIERRE DE SESION");
        printf("Te retiras con $%d. Puntaje guardado en el historial.\n",
               jugador.saldo);
    }

    if (guardar_puntaje(archivo_bin, jugador) != 0) {
        printf("ADVERTENCIA: No se pudo respaldar tu puntaje actual.\n");
    }
    mostrar_puntajes(archivo_bin);

    return 0;
}

void imprimir_reglas(Jugador *jugador) {
    mostrar_titulo("REGLAS DEL JUEGO");
    printf("1. Saldo inicial: $%d.\n", jugador->saldo);
    printf("2. Puedes apostar a pleno, color, paridad, falta/pasa, docenas o columnas.\n");
    printf("3. Las apuestas validas se descuentan antes del giro.\n");
    printf("4. Los premios se acreditan despues de cada tirada.\n");
    printf("5. Si el saldo llega a $0, la partida termina.\n");
    printf("6. Al salir se guarda el saldo en el historial.\n");
    mostrar_separador();
}

void mostrar_menu(Jugador *jugador) {
    mostrar_titulo("MENU PRINCIPAL");
    printf("Jugador: %s\n", jugador->nombre);
    printf("Saldo disponible: $%d\n", jugador->saldo);
    mostrar_separador();
    printf("[1] Salir y guardar\n");
    printf("[2] Girar la ruleta\n");
    printf("[3] Limpiar pano\n");
    printf("[4] Repetir ultima apuesta\n");
    mostrar_separador();
}

void girar(Jugador *jugador) {
    // Variables necesarias para guardar todas las apuestas de la ronda.
    Apuesta *apuestas = NULL;
    size_t cantidad = 0;

    if (jugador == NULL) {
        printf("ERROR: No hay un jugador valido.\n");
        return;
    }

    // La carga de apuestas no realiza giros ni muestra el resultado.
    if (!realizar_apuestas(jugador, &apuestas, &cantidad)) {
        free(apuestas);
        return;
    }

    // Se guarda una copia para permitir repetir la apuesta en la siguiente ronda.
    guardar_ultima_apuesta(apuestas, cantidad);

    // Todas las apuestas se resuelven contra un unico resultado de giro.
    resolver_ronda(jugador, apuestas, cantidad);
    free(apuestas);

}

void limpiar_pano(Jugador *jugador) {
    (void)jugador;

    // Libera las apuestas guardadas y deja el paño sin una apuesta para repetir.
    free(ultima_apuesta);
    ultima_apuesta = NULL;
    ultima_cantidad = 0;
    printf("El pano se limpio. Ya no hay una apuesta guardada para repetir.\n");
}

void repetir_apuesta(Jugador *jugador) {
    if (jugador == NULL) {
        printf("ERROR: No hay un jugador valido.\n");
        return;
    }

    if (ultima_apuesta == NULL || ultima_cantidad == 0) {
        printf("ERROR: No hay una apuesta anterior para repetir.\n");
        return;
    }

    if (jugador->saldo <= 0) {
        printf("ERROR: No tienes saldo suficiente para repetir la apuesta.\n");
        return;
    }

    // Primero se descuentan las fichas de todas las apuestas repetidas.
    if (!descontar_apuestas(jugador, ultima_apuesta, ultima_cantidad)) {
        return;
    }

    // Se conserva la apuesta anterior y se resuelve un nuevo giro.
    resolver_ronda(jugador, ultima_apuesta, ultima_cantidad);
}