#ifndef PUNTAJE_H
#define PUNTAJE_H
#define MAX_NOMBRE 51

typedef struct {
    char nombre[MAX_NOMBRE];
    int saldo; 
} Jugador;

// Prototipos de gestión de persistencia binaria.
int guardar_puntaje(const char *nombre_archivo, Jugador j);

#endif