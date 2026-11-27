# Trabajo Integrador Final 2026 — Grupo 11

**Juego aprobado:** Ruleta  
**Modalidad prevista:** Gráfica (GUI interactiva), 1 jugador contra la banca  
**Estado actual:** Versión gráfica funcional con Win32 API. Se encuentran implementadas las apuestas internas, exteriores y especiales de ruleta europea.

## Integrantes y aportes
- Ramiro Gigena (@Ramiruchiz)
- Rodrigo Román Cabezas Barrios (@RodrigoRoman47)

## Reglas y alcance

El programa permite jugar a la ruleta europea con un saldo inicial de $1000. En cada ronda se pueden cargar una o varias apuestas, se realiza un único giro y todas las apuestas se resuelven contra el mismo número. El jugador puede continuar jugando, repetir la última apuesta o retirarse. El saldo final se guarda en el historial al salir; si llega a cero, la partida termina automáticamente y también se guarda, mostrando la lista de puntajes en ambos casos.

La versión actual permite apostar a:

- **Pleno:** un número del 0 al 36. El premio total es 36 veces el monto apostado (incluye la apuesta).
- **Color:** rojo o negro. El premio total es 2 veces el monto apostado (incluye la apuesta).
- **Paridad:** par o impar. El premio total es 2 veces el monto apostado (incluye la apuesta).
- **Rango:** falta o pasa (1-18 / 19-36). El premio total es 2 veces el monto apostado (incluye la apuesta).
- **Docena:** 1ra, 2da o 3ra. El premio total es 3 veces el monto apostado (incluye la apuesta).
- **Columna:** 1ra, 2da o 3ra. El premio total es 3 veces el monto apostado (incluye la apuesta).
- **Semipleno/Caballo:** dos números adyacentes. El premio total es 18 veces el monto apostado.
- **Calle/Transversal:** tres números de una fila. El premio total es 12 veces el monto apostado.
- **Cuadro/Esquina:** cuatro números. El premio total es 9 veces el monto apostado.
- **Seisena/Línea:** seis números de dos filas consecutivas. El premio total es 6 veces el monto apostado.
- **Vecinos del cero:** conjunto europeo de 17 números alrededor del cero.
- **Tercios del cilindro:** conjunto europeo de 12 números opuestos al cero.
- **Huérfanos:** conjunto europeo de 8 números restantes.

El cero es verde y no pertenece a ninguna paridad ni a los colores rojo o negro.

## Requisitos

- GCC u otro compilador compatible con C99.
- No se requieren bibliotecas externas; se utilizan la biblioteca estándar de C.

## Compilación y ejecución

Desde la carpeta del proyecto:

```sh
gcc -std=c99 -Wall -Wextra -pedantic main.c puntaje.c apuestas.c ruleta.c utilidades.c -o ruleta.exe -mwindows
./ruleta.exe
```

El historial de partidas (nombre y saldo final) se almacena en `puntaje.dat`, creado en la carpeta desde la que se ejecuta el programa.

## Flujo de la interfaz

Al iniciar, la pantalla de bienvenida solicita el nombre del jugador antes de entrar al paño. Luego se puede girar, limpiar las apuestas pendientes o repetir la última apuesta.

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

La GUI utiliza Win32 API y permite colocar fichas de $50 haciendo clic en el paño: el clic izquierdo agrega una ficha a la zona y el clic derecho quita una ficha de esa misma zona, devolviendo su valor al saldo. El saldo actual se muestra en el panel de control; el boton **Saldos anteriores**, a la derecha del ultimo resultado, abre los saldos finales guardados de otras partidas. El boton **Numeros ganadores** muestra los resultados de la partida actual, empezando por el giro mas reciente; esta lista se reinicia al comenzar una nueva partida y no se conserva al cerrar el programa. Tambien se puede girar, limpiar el paño y repetir la ultima apuesta.
Las apuestas especiales muestran un borde amarillo al estar seleccionadas, marcan las fichas sobre todos los numeros incluidos en el conjunto y las apuestas repetidas muestran un contador `xN`.
