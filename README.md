# Trabajo Integrador Final 2026 — Grupo 11

**Juego aprobado:** Ruleta  
**Modalidad prevista:** Gráfica (GUI interactiva), 1 jugador contra la banca  
**Estado actual:** Versión de consola; la interfaz gráfica todavía está pendiente.

## Integrantes y aportes
- Ramiro Gigena (@Ramiruchiz)
- Rodrigo Román Cabezas Barrios (@RodrigoRoman47)

## Reglas y alcance

El programa permite jugar a la ruleta europea con un saldo inicial de $1000. En cada ronda se pueden cargar una o varias apuestas, se realiza un único giro y todas las apuestas se resuelven contra el mismo número. El jugador puede continuar jugando, repetir la última apuesta o retirarse. El saldo final se guarda en el historial al salir; si llega a cero, la partida termina automáticamente y también se guarda.

La versión actual permite apostar a:

- **Pleno:** un número del 0 al 36. El premio total es 36 veces el monto apostado (incluye la apuesta).
- **Color:** rojo o negro. El premio total es 2 veces el monto apostado (incluye la apuesta).
- **Paridad:** par o impar. El premio total es 2 veces el monto apostado (incluye la apuesta).
- **Rango:** falta o pasa (1-18 / 19-36). El premio total es 2 veces el monto apostado (incluye la apuesta).
- **Docena:** 1ra, 2da o 3ra. El premio total es 3 veces el monto apostado (incluye la apuesta).
- **Columna:** 1ra, 2da o 3ra. El premio total es 3 veces el monto apostado (incluye la apuesta).

El cero es verde y no pertenece a ninguna paridad ni a los colores rojo o negro.

## Requisitos

- GCC u otro compilador compatible con C99.
- No se requieren bibliotecas externas; se utilizan la biblioteca estándar de C.

## Compilación y ejecución

Desde la carpeta del proyecto:

```sh
gcc -std=c99 -Wall -Wextra -pedantic main.c puntaje.c apuestas.c ruleta.c utilidades.c -o ruleta
./ruleta
```

En Windows, se puede generar y ejecutar `ruleta.exe`:

```sh
gcc -std=c99 -Wall -Wextra -pedantic main.c puntaje.c apuestas.c ruleta.c utilidades.c -o ruleta.exe
.\ruleta.exe
```

El historial se almacena en `puntaje.dat`, creado en la carpeta desde la que se ejecuta el programa.

## Menú actual

1. **Salir y guardar:** guarda el saldo final y muestra el historial.
2. **Girar la ruleta:** carga las apuestas y realiza una ronda.
3. **Limpiar paño:** borra las apuestas guardadas para repetir.
4. **Repetir última apuesta:** vuelve a cargar los mismos montos y selecciones y realiza un nuevo giro, si hay saldo suficiente.

## Organización de datos y funciones

- `main.c` / `main.h`: menú, flujo de la partida, saldo, resolución de rondas y gestión de la última apuesta.
- `apuestas.c` / `apuestas.h`: tipos de apuesta disponibles, carga de apuestas y cálculo de premios.
- `ruleta.c` / `ruleta.h`: propiedades de las casillas y generación del número ganador entre 0 y 36.
- `puntaje.c` / `puntaje.h`: estructura del jugador y lectura/escritura del historial binario.
- `utilidades.c` / `utilidades.h`: validación del nombre y lectura de opciones y datos.

### Estructuras principales

- `Jugador`: nombre y saldo actual.
- `Apuesta`: tipo de apuesta, selección y monto.
- `CasillaRuleta`: número, color, paridad, docena y columna de una casilla.

## Interfaz gráfica

La GUI interactiva con paño completo y selección de fichas por denominación es parte del alcance previsto, pero aún no está implementada. Por ahora, toda la interacción se realiza mediante texto en la consola.

También están pendientes las apuestas **Semipleno/Caballo**, **Calle**, **Cuadro/Esquina**, **Seisena/Línea**, **Vecinos del cero**, **Tercios del cilindro** y **Huérfanos**.
