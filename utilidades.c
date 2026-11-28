#include <stdio.h>
#include <string.h>
#include "utilidades.h"

// Limpia el búfer estándar de entrada (mantenido por compatibilidad).
void limpiar_buffer_entrada(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}

// Procesa, limpia espacios y valida la integridad del nombre ingresado desde el control EDIT de la GUI.
int pedir_verificar_nombre(Jugador *jugador) {
    if (jugador == NULL) return 1;

    int largo_nombre = strcspn(jugador->nombre, "\n");
    if (jugador->nombre[largo_nombre] == '\n') {  
        jugador->nombre[largo_nombre] = '\0';
    }

    largo_nombre = strlen(jugador->nombre) - 1; 
    while (largo_nombre >= 0 && jugador->nombre[largo_nombre] == ' ') {
        jugador->nombre[largo_nombre] = '\0';
        largo_nombre--;
    }

    int inicio = 0; 
    while (jugador->nombre[inicio] == ' ') {
        inicio++;
    }
    if (inicio > 0) {
        int k = 0;
        while (jugador->nombre[inicio] != '\0') {
            jugador->nombre[k++] = jugador->nombre[inicio++];
        }
        jugador->nombre[k] = '\0';
    }

    if (jugador->nombre[0] == '\0') { 
        return 1; // Nombre vacío o con espacios inválidos
    }

    return 0;
}