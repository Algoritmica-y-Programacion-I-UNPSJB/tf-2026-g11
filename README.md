# Trabajo Integrador Final 2026 — Grupo 11

**Juego aprobado:** Ruleta  
**Modalidad prevista:** Gráfica (GUI interactiva), 1 jugador contra la banca  
**Estado actual:** Versión gráfica funcional con Win32 API. Se encuentran implementadas las apuestas internas, exteriores y especiales de ruleta europea.

## a. Integrantes y aportes

| Integrante | Aportes principales | Tiempo aproximado |
|---|---|---:|
| Ramiro Gigena (@Ramiruchiz) | Creó `apuestas.c` y `apuestas.h`, además de `utilidades.c` y `utilidades.h`. Aportó al desarrollo de la interfaz gráfica, realizó pruebas como beta tester y se encargó de detectar y corregir errores de funcionamiento, fallos visuales y problemas de texto. | ~38 horas |
| Rodrigo Román Cabezas Barrios (@RodrigoRoman47) | Tuvo un aporte mayor en la interfaz gráfica y creó `puntaje.c` y `puntaje.h`, además de la implementación y las cabeceras de ruleta. También realizó aportes generales al resto del programa y tuvo un gran aporte en `main.c`, actualizando y completando el funcionamiento general del juego. | ~41 horas |

## b. Reglas y alcance

El programa permite jugar a la ruleta europea con un saldo inicial de $1000. En cada ronda se pueden cargar una o varias fichas de $50, se realiza un único giro y todas las apuestas se resuelven contra el mismo número. El jugador puede continuar jugando, repetir la última apuesta o retirarse.

- Las apuestas pendientes deben girarse o limpiarse antes de retirarse.
- Al limpiar el paño, las fichas pendientes vuelven al saldo.
- Al girar, los premios se suman al saldo y el paño se libera.
- La partida termina al quedarse sin saldo. El saldo final se guarda al retirarse o al llegar a $0.
- El juego contempla una sola persona contra la banca; no hay apuestas entre jugadores.
- El cero es verde y no gana apuestas de color, paridad ni rango.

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

Los premios indicados incluyen la ficha original. Las apuestas de conjunto Vecinos del cero, Tercios del cilindro y Huérfanos pagan $2 por cada ficha ganadora.

## c. Compilación, ejecución y controles

### Requisitos

- Windows.
- GCC compatible con C99 y con soporte para Win32 (`mingw32-gcc` o el entorno Cygwin usado por el proyecto).
- Biblioteca estándar de C y bibliotecas Win32 incluidas en el compilador.

### Compilar

Desde `tf-2026-g11`, en una consola configurada para MinGW/Cygwin:

```sh
gcc -std=c99 -Wall -Wextra -pedantic main.c puntaje.c apuestas.c ruleta.c utilidades.c -o ruleta_gui.exe -mwindows
```

También puede ejecutarse directamente el ejecutable incluido `ruleta_gui.exe`.

### Ejecutar

```sh
./ruleta_gui.exe
```

El archivo binario `puntaje.dat` se crea o actualiza en la carpeta desde la que se ejecuta el programa.

### Controles

- Escribir el nombre y pulsar **ENTENDIDO Y JUGAR** para comenzar.
- Clic izquierdo en una zona del paño: agrega una ficha de $50.
- Clic derecho en una zona ya apostada: elimina una ficha y devuelve $50 al saldo.
- **Girar ruleta:** inicia el giro cuando hay al menos una apuesta.
- **Limpiar pano:** devuelve al saldo todas las fichas pendientes.
- **Repetir apuesta:** vuelve a cargar las apuestas de la ronda anterior si alcanza el saldo.
- **Saldos anteriores:** abre el historial guardado de jugadores y saldos.
- **Numeros ganadores:** abre la lista de resultados de la partida actual.
- **Retirarse:** guarda el saldo final y muestra los puntajes cuando no quedan apuestas pendientes.
- **SALIR:** termina el programa desde la pantalla final.

Las apuestas especiales muestran un borde amarillo cuando están seleccionadas y las fichas repetidas muestran un contador `xN`.

## d. Organización general de datos y funciones

- `main.c` / `main.h`: menú, flujo de la partida, saldo, resolución de rondas y gestión de la última apuesta.
- `apuestas.c` / `apuestas.h`: tipos de apuesta disponibles, carga de apuestas y cálculo de premios.
- `ruleta.c` / `ruleta.h`: propiedades de las casillas y generación del número ganador entre 0 y 36.
- `puntaje.c` / `puntaje.h`: estructura del jugador y lectura/escritura del historial binario.
- `utilidades.c` / `utilidades.h`: validación del nombre y lectura de opciones y datos.

### Estructuras principales

- `Jugador`: nombre (`MAX_NOMBRE`) y saldo actual.
- `Apuesta`: tipo, valor elegido y monto.
- `CasillaRuleta`: número, color, paridad, docena y columna.
- `Multiplicador`: reglas internas de pago usadas por el evaluador.

El programa guarda registros binarios de `Jugador` mediante escritura secuencial en `puntaje.dat`. El historial se lee al abrir las ventanas de saldos y de la pantalla final.

## e. Interfaz gráfica y conexión con la lógica

La GUI utiliza Win32 API y GDI. `WinMain` crea la ventana principal y registra las ventanas de historial y números ganadores. `WindowProc` gestiona los mensajes de botones, temporizadores y clics.

Principales conexiones interfaz-lógica:

- `procesar_clic_apuesta` traduce las coordenadas de clic del paño en `Apuesta`.
- Los comandos `WM_LBUTTONDOWN` y `WM_RBUTTONDOWN` agregan o quitan fichas y actualizan `Jugador.saldo`.
- `girar_ruleta` y `obtener_propiedad_casilla` obtienen el número ganador y sus propiedades.
- `evaluar_ganancia` calcula el premio de cada `Apuesta` contra la casilla ganadora.
- `guardar_ultima_apuesta` y `ID_BTN_REPETIR` conservan y cargan la apuesta de la ronda anterior.
- `guardar_puntaje`, `HistorialProc` y `cargar_puntajes_ordenados` conectan la GUI con `puntaje.dat`.
- `dibujar_ruleta_doble_buffer`, `WM_PAINT` y `dibujar_marca_apuesta` generan y actualizan los elementos visuales.

### Uso de herramientas de IA en la interfaz gráfica

Se utilizó ayuda de inteligencia artificial para desarrollar toda la parte de la interfaz gráfica: la ventana principal, el paño, la ruleta, las fichas, los botones y las demás pantallas se implementaron con Win32 API y GDI en `main.c`. Los integrantes del grupo revisaron, adaptaron y probaron el código generado.
