#include <stdio.h>
#include "puntaje.h"
#include <errno.h>

// Guarda los datos del jugador (nombre y saldo) al archivo.
int guardar_puntaje(const char *nombre_archivo, Jugador j) {
    if (nombre_archivo == NULL) {
        fprintf(stderr, "ERROR: El nombre del archivo es nulo.\n");
        return 1;
    }

    FILE *archivo = fopen(nombre_archivo, "ab");
    if (archivo == NULL) {
        return 1;
    }

    if (fwrite(&j, sizeof(Jugador), 1, archivo) != 1) {
        if (errno == ENOSPC) {
            // Disco lleno
        }
        fclose(archivo);
        return 1;
    }

    if (fclose(archivo) != 0) {
        return 1;
    }

    return 0;
}