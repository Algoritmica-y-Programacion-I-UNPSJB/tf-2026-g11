/**
 * ============================================================================
 * ARCHIVO: main.c
 * PROYECTO: TPI Ruleta Europea - Interfaz Gráfica con Win32 API (Cygwin)
 * DESCRIPCIÓN: Controlador principal de la interfaz gráfica. Gestiona la ventana,
 *              los botones de control, los eventos del mouse (clics en el paño
 *              para plenos y apuestas exteriores), el flujo de pantallas y 
 *              conecta la interfaz con el backend lógico.
 * ============================================================================
 */

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <limits.h>
#include <ctype.h>
#include "puntaje.h"
#include "utilidades.h"
#include "apuestas.h"
#include "ruleta.h"
#include "main.h"

// ============================================================================
// BLOQUE 1: IDENTIFICADORES Y VARIABLES GLOBALES DE LA GUI
// ============================================================================

#define ID_BTN_GIRAR        1
#define ID_BTN_LIMPIAR      2
#define ID_BTN_REPETIR      3
#define ID_BTN_ENTENDIDO    4  // Botón para aceptar las reglas de bienvenida

static Jugador jugador;

static HWND hStaticSaldo = NULL;
static HWND hStaticUltimoResultado = NULL;
static HWND hEditNombre = NULL;
static HWND hBtnGirar = NULL;
static HWND hBtnLimpiar = NULL;
static HWND hBtnRepetir = NULL;
static HWND hBtnEntendido = NULL;

// Control de flujo de pantallas (0 = Reglas, 1 = Paño de Juego)
static int estado_pantalla = 0; 

// Estructuras para el manejo de apuestas en la mesa actual
static Apuesta *lista_apuestas_actuales = NULL;
static size_t cantidad_apuestas_actuales = 0;

// Estructuras para la memoria de la última ronda
static Apuesta *ultima_apuesta = NULL;
static size_t ultima_cantidad = 0;
static const CasillaRuleta *ultima_casilla = NULL;

static const RECT ZONAS_ESPECIALES[7] = {
    {460, 438, 532, 486},
    {538, 438, 610, 486},
    {616, 438, 688, 486},
    {694, 438, 766, 486},
    {772, 438, 844, 486},
    {850, 438, 922, 486},
    {928, 438, 1000, 486}
};

static void guardar_ultima_apuesta(const Apuesta *apuestas, size_t cantidad);
static int contar_apuestas(TipoApuesta tipo, int valor);
static void dibujar_marca_apuesta(HDC hdc, RECT zona, int cantidad);


// ============================================================================
// BLOQUE 2: PROCEDIMIENTO DE VENTANA PRINCIPAL (WNDPROC)
// ============================================================================
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {

        case WM_CREATE: {
            srand((unsigned int)time(NULL));

            // Botón de reglas inicial
            hBtnEntendido = CreateWindow("BUTTON", "ENTENDIDO Y JUGAR",
                WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                425, 550, 250, 45, hwnd, (HMENU)ID_BTN_ENTENDIDO, NULL, NULL);

            hEditNombre = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "",
                WS_TABSTOP | WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL,
                390, 400, 320, 28, hwnd, NULL, NULL, NULL);
            SendMessage(hEditNombre, EM_LIMITTEXT, MAX_NOMBRE - 1, 0);

            // Botones de control de juego (ocultos al inicio)
            hBtnGirar = CreateWindow("BUTTON", "GIRAR RULETA",
                WS_TABSTOP | WS_CHILD | BS_DEFPUSHBUTTON,
                40, 20, 150, 40, hwnd, (HMENU)ID_BTN_GIRAR, NULL, NULL);

            hBtnLimpiar = CreateWindow("BUTTON", "Limpiar Pano",
                WS_TABSTOP | WS_CHILD | BS_PUSHBUTTON,
                210, 20, 130, 40, hwnd, (HMENU)ID_BTN_LIMPIAR, NULL, NULL);

            hBtnRepetir = CreateWindow("BUTTON", "Repetir Apuesta",
                WS_TABSTOP | WS_CHILD | BS_PUSHBUTTON,
                350, 20, 140, 40, hwnd, (HMENU)ID_BTN_REPETIR, NULL, NULL);

            // Etiquetas de texto estáticas superiores
            hStaticSaldo = CreateWindow("STATIC", "",
                WS_CHILD | SS_LEFT,
                510, 30, 200, 25, hwnd, NULL, NULL, NULL);
            
            hStaticUltimoResultado = CreateWindow("STATIC", "",
                WS_CHILD | SS_LEFT,
                720, 30, 350, 25, hwnd, NULL, NULL, NULL);
            break;
        }

        case WM_COMMAND: {
            int wmId = LOWORD(wParam);
            switch (wmId) {
                case ID_BTN_ENTENDIDO: {
                    char nombre[MAX_NOMBRE];
                    GetWindowText(hEditNombre, nombre, MAX_NOMBRE);

                    char *inicio = nombre;
                    while (*inicio != '\0' && isspace((unsigned char)*inicio)) {
                        inicio++;
                    }
                    char *fin = inicio + strlen(inicio);
                    while (fin > inicio && isspace((unsigned char)fin[-1])) {
                        *--fin = '\0';
                    }
                    if (inicio[0] == '\0') {
                        MessageBox(hwnd, "Ingresa tu nombre para comenzar.", "Nombre requerido",
                                   MB_OK | MB_ICONWARNING);
                        SetFocus(hEditNombre);
                        break;
                    }
                    memmove(jugador.nombre, inicio, strlen(inicio) + 1);

                    estado_pantalla = 1;
                    ShowWindow(hBtnEntendido, SW_HIDE);
                    ShowWindow(hEditNombre, SW_HIDE);
                    ShowWindow(hBtnGirar, SW_SHOW);
                    ShowWindow(hBtnLimpiar, SW_SHOW);
                    ShowWindow(hBtnRepetir, SW_SHOW);
                    ShowWindow(hStaticSaldo, SW_SHOW);
                    ShowWindow(hStaticUltimoResultado, SW_SHOW);

                    jugador.saldo = 1000;
                    char buffer_s[64];
                    sprintf(buffer_s, "Saldo: $%d", jugador.saldo);
                    SetWindowText(hStaticSaldo, buffer_s);
                    SetWindowText(hStaticUltimoResultado, "Ultimo Resultado: Ninguno");

                    InvalidateRect(hwnd, NULL, TRUE);
                    break;
                }

                case ID_BTN_GIRAR: {
                    if (cantidad_apuestas_actuales == 0) {
                        MessageBox(hwnd, "Debes hacer al menos una apuesta haciendo clic en el paño antes de girar.", "Aviso", MB_OK | MB_ICONINFORMATION);
                        break;
                    }
                    
                    const CasillaRuleta *ganadora = girar_ruleta();
                    if (ganadora != NULL) {
                        ultima_casilla = ganadora;
                        long long saldo_actualizado = (long long)jugador.saldo;
                        int total_ganado = 0;

                        for (size_t i = 0; i < cantidad_apuestas_actuales; i++) {
                            int premio = evaluar_ganancia(lista_apuestas_actuales[i], ganadora);
                            if (premio > 0) {
                                total_ganado += premio;
                                saldo_actualizado += premio;
                            }
                        }

                        if (saldo_actualizado > INT_MAX) {
                            jugador.saldo = INT_MAX;
                        } else {
                            jugador.saldo = (int)saldo_actualizado;
                        }

                        char buffer[128];
                        sprintf(buffer, "Ganador: %d | Premios: $%d", ganadora->numero, total_ganado);
                        SetWindowText(hStaticUltimoResultado, buffer);

                        char buffer_s[64];
                        sprintf(buffer_s, "Saldo: $%d", jugador.saldo);
                        SetWindowText(hStaticSaldo, buffer_s);

                        guardar_ultima_apuesta(lista_apuestas_actuales, cantidad_apuestas_actuales);
                        free(lista_apuestas_actuales);
                        lista_apuestas_actuales = NULL;
                        cantidad_apuestas_actuales = 0;

                        InvalidateRect(hwnd, NULL, TRUE);

                        if (jugador.saldo <= 0) {
                            MessageBox(hwnd, "No te quedan fichas. La partida termino.", "Game Over", MB_OK | MB_ICONINFORMATION);
                        }
                    }
                    break;
                }

                case ID_BTN_LIMPIAR: {
                    if (lista_apuestas_actuales != NULL && cantidad_apuestas_actuales > 0) {
                        int total_reintegro = 0;
                        for (size_t i = 0; i < cantidad_apuestas_actuales; i++) {
                            total_reintegro += lista_apuestas_actuales[i].monto;
                        }
                        jugador.saldo += total_reintegro;
                    }

                    free(lista_apuestas_actuales);
                    lista_apuestas_actuales = NULL;
                    cantidad_apuestas_actuales = 0;

                    char buffer_s[64];
                    sprintf(buffer_s, "Saldo: $%d", jugador.saldo);
                    SetWindowText(hStaticSaldo, buffer_s);

                    InvalidateRect(hwnd, NULL, TRUE);
                    break;
                }

                case ID_BTN_REPETIR: {
                    if (ultima_apuesta == NULL || ultima_cantidad == 0) {
                        MessageBox(hwnd, "No hay apuestas anteriores para repetir.", "Error", MB_OK | MB_ICONERROR);
                    } else {
                        int costo_total = 0;
                        for(size_t i=0; i<ultima_cantidad; i++) costo_total += ultima_apuesta[i].monto;

                        if (jugador.saldo < costo_total) {
                            MessageBox(hwnd, "Saldo insuficiente para repetir la ultima apuesta.", "Error", MB_OK | MB_ICONWARNING);
                            break;
                        }

                        jugador.saldo -= costo_total;
                        free(lista_apuestas_actuales);
                        lista_apuestas_actuales = malloc(ultima_cantidad * sizeof(Apuesta));
                        memcpy(lista_apuestas_actuales, ultima_apuesta, ultima_cantidad * sizeof(Apuesta));
                        cantidad_apuestas_actuales = ultima_cantidad;

                        char buffer_s[64];
                        sprintf(buffer_s, "Saldo: $%d", jugador.saldo);
                        SetWindowText(hStaticSaldo, buffer_s);

                        InvalidateRect(hwnd, NULL, TRUE);
                        MessageBox(hwnd, "Apuesta anterior cargada con exito.", "Informacion", MB_OK);
                    }
                    break;
                }
            }
            break;
        }

        // --- GESTIÓN DE CLICS EN EL PAÑO (Plenos y Apuestas Exteriores) ---
        case WM_LBUTTONDOWN: {
            if (estado_pantalla == 0) break;

            int xPos = LOWORD(lParam);
            int yPos = HIWORD(lParam);
            int valor_ficha = 50;

            if (jugador.saldo < valor_ficha) {
                MessageBox(hwnd, "Saldo insuficiente para agregar ficha.", "Atencion", MB_OK | MB_ICONWARNING);
                return 0;
            }

            int tipo_apuesta_detectada = -1;
            int valor_elegido_detectado = -1;

            // Apuestas especiales en una fila separada debajo de las exteriores
            for (int i = 0; i < 7; i++) {
                if (xPos >= ZONAS_ESPECIALES[i].left &&
                    xPos < ZONAS_ESPECIALES[i].right &&
                    yPos >= ZONAS_ESPECIALES[i].top &&
                    yPos < ZONAS_ESPECIALES[i].bottom) {
                    static const TipoApuesta tipos[] = {
                        APUESTA_SEMIPLENO, APUESTA_CALLE, APUESTA_CUADRO,
                        APUESTA_SEISENA, APUESTA_VECINOS_CERO,
                        APUESTA_TERCIOS_CILINDRO, APUESTA_HUERFANOS
                    };
                    tipo_apuesta_detectada = tipos[i];
                    valor_elegido_detectado = (i == 0) ? 102 : 1;
                    break;
                }
            }
            // 1. Mapeo del casillero 0 (Pleno)
            if (tipo_apuesta_detectada == -1 &&
                xPos >= 390 && xPos <= 440 && yPos >= 150 && yPos <= 330) {
                tipo_apuesta_detectada = APUESTA_PLENO;
                valor_elegido_detectado = 0;
            }
            // 2. Mapeo de la cuadrícula numérica del 1 al 36 (Plenos)
            else if (tipo_apuesta_detectada == -1 &&
                     xPos >= 460 && xPos < 460 + (12 * 45) && yPos >= 150 && yPos < 150 + (3 * 55)) {
                int col = (xPos - 460) / 45;
                int fila = (yPos - 150) / 55;
                tipo_apuesta_detectada = APUESTA_PLENO;
                valor_elegido_detectado = (col * 3) + fila + 1;
            }
            // 3. Mapeo de Docenas (Fila inferior a la cuadrícula: y entre 335 y 375)
            else if (tipo_apuesta_detectada == -1 && yPos >= 335 && yPos <= 375) {
                if (xPos >= 460 && xPos <= 640) { tipo_apuesta_detectada = APUESTA_DOCENA; valor_elegido_detectado = 1; }      // 1ª Docena
                else if (xPos > 640 && xPos <= 820) { tipo_apuesta_detectada = APUESTA_DOCENA; valor_elegido_detectado = 2; } // 2ª Docena
                else if (xPos > 820 && xPos <= 1000) { tipo_apuesta_detectada = APUESTA_DOCENA; valor_elegido_detectado = 3; }// 3ª Docena
            }
            // 4. Mapeo de Apuestas Sencillas (Rango, Paridad, Color) (y entre 380 y 420)
            else if (tipo_apuesta_detectada == -1 && yPos >= 380 && yPos <= 420) {
                if (xPos >= 460 && xPos <= 550) { tipo_apuesta_detectada = APUESTA_RANGO; valor_elegido_detectado = 1; }       // 1-18
                else if (xPos > 550 && xPos <= 640) { tipo_apuesta_detectada = APUESTA_PARIDAD; valor_elegido_detectado = PAR; } // Par
                else if (xPos > 640 && xPos <= 730) { tipo_apuesta_detectada = APUESTA_COLOR; valor_elegido_detectado = ROJO; }   // Rojo
                else if (xPos > 730 && xPos <= 820) { tipo_apuesta_detectada = APUESTA_COLOR; valor_elegido_detectado = NEGRO; } // Negro
                else if (xPos > 820 && xPos <= 910) { tipo_apuesta_detectada = APUESTA_PARIDAD; valor_elegido_detectado = IMPAR; } // Impar
                else if (xPos > 910 && xPos <= 1000) { tipo_apuesta_detectada = APUESTA_RANGO; valor_elegido_detectado = 2; }      // 19-36
            }
            // 5. Mapeo de Columnas (A la derecha de la cuadrícula: x entre 1005 y 1055)
            else if (tipo_apuesta_detectada == -1 &&
                     xPos >= 1005 && xPos <= 1055 && yPos >= 150 && yPos <= 330) {
                tipo_apuesta_detectada = APUESTA_COLUMNA;
                int fila_columna = (yPos - 150) / 60; // 0, 1 o 2
                valor_elegido_detectado = fila_columna + 1;
            }

            // Registrar apuesta si se hizo clic en una zona válida
            if (tipo_apuesta_detectada != -1) {
                Apuesta nueva;
                nueva.tipo = tipo_apuesta_detectada;
                nueva.valor_elegido = valor_elegido_detectado;
                nueva.monto = valor_ficha;

                Apuesta *temp = realloc(lista_apuestas_actuales, (cantidad_apuestas_actuales + 1) * sizeof(Apuesta));
                if (temp != NULL) {
                    lista_apuestas_actuales = temp;
                    lista_apuestas_actuales[cantidad_apuestas_actuales++] = nueva;
                    jugador.saldo -= valor_ficha;
                }

                char buffer_s[64];
                sprintf(buffer_s, "Saldo: $%d", jugador.saldo);
                SetWindowText(hStaticSaldo, buffer_s);

                InvalidateRect(hwnd, NULL, TRUE);
            }
            break;
        }

        // --- RENDERIZADO GRÁFICO (GDI) ---
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            if (estado_pantalla == 0) {
                // Pantalla de Reglas
                HBRUSH hBg = CreateSolidBrush(RGB(20, 20, 20));
                RECT rcBg = {0, 0, 1100, 700};
                FillRect(hdc, &rcBg, hBg);
                DeleteObject(hBg);

                SetTextColor(hdc, RGB(255, 215, 0));
                SetBkMode(hdc, TRANSPARENT);
                const char *t1 = "REGLAS DE LA RULETA EUROPEA";
                TextOut(hdc, 380, 50, t1, strlen(t1));

                SetTextColor(hdc, RGB(255, 255, 255));
                const char *r1 = "1. Saldo inicial por cortesia de la casa: $1000";
                const char *r2 = "2. Puedes apostar a plenos, docenas, columnas, color, paridad y rango.";
                const char *r3 = "3. Cada clic en un casillero arriesga una ficha de $50.";
                const char *r4 = "4. Los premios se acreditan automaticamente despues de cada giro.";
                const char *r5 = "5. Si limpias el pano antes de girar, tus fichas se devuelven al saldo.";
                const char *r6 = "6. La partida termina si te quedas sin saldo o si decides cerrar.";

                TextOut(hdc, 80, 120, r1, strlen(r1));
                TextOut(hdc, 80, 160, r2, strlen(r2));
                TextOut(hdc, 80, 200, r3, strlen(r3));
                TextOut(hdc, 80, 240, r4, strlen(r4));
                TextOut(hdc, 80, 280, r5, strlen(r5));
                TextOut(hdc, 80, 320, r6, strlen(r6));

                SetTextColor(hdc, RGB(255, 255, 255));
                TextOut(hdc, 390, 370, "Nombre del jugador:", strlen("Nombre del jugador:"));

                SetTextColor(hdc, RGB(0, 255, 127));
                const char *msg_inf = "Presiona el boton inferior para aceptar y entrar a jugar.";
                TextOut(hdc, 330, 460, msg_inf, strlen(msg_inf));

            } else {
                // Paño de Juego y Panel Izquierdo
                HBRUSH hBrushPanel = CreateSolidBrush(RGB(30, 30, 30));
                RECT rcPanel = {20, 80, 340, 660};
                FillRect(hdc, &rcPanel, hBrushPanel);
                DeleteObject(hBrushPanel);

                SetTextColor(hdc, RGB(255, 255, 255));
                SetBkMode(hdc, TRANSPARENT);
                
                const char *lbl_control = "PANEL DE CONTROL";
                TextOut(hdc, 40, 100, lbl_control, strlen(lbl_control));

                char buffer_info[64];
                sprintf(buffer_info, "Jugador: %s", jugador.nombre);
                TextOut(hdc, 40, 140, buffer_info, strlen(buffer_info));

                sprintf(buffer_info, "Saldo Actual: $%d", jugador.saldo);
                TextOut(hdc, 40, 170, buffer_info, strlen(buffer_info));

                char buffer_ap[64];
                sprintf(buffer_ap, "Fichas en el pano: %lu", (unsigned long)cantidad_apuestas_actuales);
                TextOut(hdc, 40, 210, buffer_ap, strlen(buffer_ap));

                // Paño Verde de Casino
                HBRUSH hBrushCloth = CreateSolidBrush(RGB(0, 100, 0));
                RECT rcCloth = {360, 80, 1060, 660};
                FillRect(hdc, &rcCloth, hBrushCloth);
                DeleteObject(hBrushCloth);

                SetTextColor(hdc, RGB(255, 255, 255));
                const char *texto_pano = "PANO DE APUESTAS (Plenos y Apuestas Exteriores)";
                TextOut(hdc, 390, 100, texto_pano, strlen(texto_pano));

                // 1. Dibujar Casillero 0 (Verde) corregido y centrado
                HBRUSH hBrushZero = CreateSolidBrush(RGB(0, 128, 0));
                RECT rcZero = {390, 150, 440, 330};
                FillRect(hdc, &rcZero, hBrushZero);
                DeleteObject(hBrushZero);
                TextOut(hdc, 410, 230, "0", 1);

                // Mantener visible el cero y mostrar aparte el contador de fichas.
                int cantidad_cero = contar_apuestas(APUESTA_PLENO, 0);
                if (cantidad_cero > 0) {
                    dibujar_marca_apuesta(hdc, rcZero, cantidad_cero);
                }

                // 2. Cuadrícula numérica del 1 al 36
                int x_ini = 460;
                int y_ini = 150;
                int ancho = 45;
                int alto = 55;

                for (int num = 1; num <= 36; num++) {
                    const CasillaRuleta *c = obtener_propiedad_casilla(num);
                    COLORREF color_casilla = (c && c->color == ROJO) ? RGB(180, 0, 0) : RGB(20, 20, 20);
                    
                    HBRUSH hB = CreateSolidBrush(color_casilla);
                    int col = (num - 1) / 3; 
                    int fila = (num - 1) % 3; 
                    
                    RECT rcNum = {
                        x_ini + (col * ancho),
                        y_ini + (fila * alto),
                        x_ini + (col * ancho) + ancho,
                        y_ini + (fila * alto) + alto
                    };
                    
                    FillRect(hdc, &rcNum, hB);
                    DeleteObject(hB);

                    char snum[4];
                    sprintf(snum, "%d", num);
                    TextOut(hdc, rcNum.left + 12, rcNum.top + 18, snum, strlen(snum));

                    int cantidad_numero = contar_apuestas(APUESTA_PLENO, num);
                    if (cantidad_numero > 0) {
                        dibujar_marca_apuesta(hdc, rcNum, cantidad_numero);
                    }
                }

                // 3. Dibujar Zonas de Apuestas Exteriores (Docenas, Columnas, Colores, Paridad, Rangos)
                HBRUSH hBrExt = CreateSolidBrush(RGB(0, 80, 0));

                // Docenas (1ª, 2ª, 3ª)
                RECT rcDoc1 = {460, 335, 640, 375};
                RECT rcDoc2 = {641, 335, 820, 375};
                RECT rcDoc3 = {821, 335, 1000, 375};
                FillRect(hdc, &rcDoc1, hBrExt); FillRect(hdc, &rcDoc2, hBrExt); FillRect(hdc, &rcDoc3, hBrExt);
                RECT rcTextoDoc1 = {rcDoc1.left, rcDoc1.top + 1, rcDoc1.right, rcDoc1.bottom - 19};
                RECT rcTextoDoc2 = {rcDoc2.left, rcDoc2.top + 1, rcDoc2.right, rcDoc2.bottom - 19};
                RECT rcTextoDoc3 = {rcDoc3.left, rcDoc3.top + 1, rcDoc3.right, rcDoc3.bottom - 19};
                DrawText(hdc, "1ra DOCENA", -1, &rcTextoDoc1, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                DrawText(hdc, "2da DOCENA", -1, &rcTextoDoc2, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                DrawText(hdc, "3ra DOCENA", -1, &rcTextoDoc3, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

                // Columnas (1ª, 2ª, 3ª)
                RECT rcCol1 = {1005, 150, 1055, 210};
                RECT rcCol2 = {1005, 211, 1055, 270};
                RECT rcCol3 = {1005, 271, 1055, 330};
                FillRect(hdc, &rcCol1, hBrExt); FillRect(hdc, &rcCol2, hBrExt); FillRect(hdc, &rcCol3, hBrExt);
                RECT rcTextoCol1 = {rcCol1.left, rcCol1.top + 10, rcCol1.right, rcCol1.top + 35};
                RECT rcTextoCol2 = {rcCol2.left, rcCol2.top + 10, rcCol2.right, rcCol2.top + 35};
                RECT rcTextoCol3 = {rcCol3.left, rcCol3.top + 10, rcCol3.right, rcCol3.top + 35};
                DrawText(hdc, "COL 1", -1, &rcTextoCol1, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                DrawText(hdc, "COL 2", -1, &rcTextoCol2, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                DrawText(hdc, "COL 3", -1, &rcTextoCol3, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                int cantidad_col1 = contar_apuestas(APUESTA_COLUMNA, 1);
                int cantidad_col2 = contar_apuestas(APUESTA_COLUMNA, 2);
                int cantidad_col3 = contar_apuestas(APUESTA_COLUMNA, 3);
                if (cantidad_col1 > 0) dibujar_marca_apuesta(hdc, rcCol1, cantidad_col1);
                if (cantidad_col2 > 0) dibujar_marca_apuesta(hdc, rcCol2, cantidad_col2);
                if (cantidad_col3 > 0) dibujar_marca_apuesta(hdc, rcCol3, cantidad_col3);

                // Apuestas Sencillas (1-18, Par, Rojo, Negro, Impar, 19-36)
                RECT rcR1 = {460, 380, 550, 420};
                RECT rcPar = {551, 380, 640, 420};
                RECT rcRojo = {641, 380, 730, 420};
                RECT rcNegro = {731, 380, 820, 420};
                RECT rcImpar = {821, 380, 910, 420};
                RECT rcR2 = {911, 380, 1000, 420};

                HBRUSH hBrRed = CreateSolidBrush(RGB(180, 0, 0));
                HBRUSH hBrBlack = CreateSolidBrush(RGB(20, 20, 20));

                FillRect(hdc, &rcR1, hBrExt); FillRect(hdc, &rcPar, hBrExt);
                FillRect(hdc, &rcRojo, hBrRed); FillRect(hdc, &rcNegro, hBrBlack);
                FillRect(hdc, &rcImpar, hBrExt); FillRect(hdc, &rcR2, hBrExt);

                DeleteObject(hBrExt); DeleteObject(hBrRed); DeleteObject(hBrBlack);

                RECT rcTextoR1 = {rcR1.left, rcR1.top + 1, rcR1.right, rcR1.bottom - 19};
                RECT rcTextoPar = {rcPar.left, rcPar.top + 1, rcPar.right, rcPar.bottom - 19};
                RECT rcTextoRojo = {rcRojo.left, rcRojo.top + 1, rcRojo.right, rcRojo.bottom - 19};
                RECT rcTextoNegro = {rcNegro.left, rcNegro.top + 1, rcNegro.right, rcNegro.bottom - 19};
                RECT rcTextoImpar = {rcImpar.left, rcImpar.top + 1, rcImpar.right, rcImpar.bottom - 19};
                RECT rcTextoR2 = {rcR2.left, rcR2.top + 1, rcR2.right, rcR2.bottom - 19};
                DrawText(hdc, "1-18", -1, &rcTextoR1, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                DrawText(hdc, "PAR", -1, &rcTextoPar, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                DrawText(hdc, "ROJO", -1, &rcTextoRojo, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                DrawText(hdc, "NEGRO", -1, &rcTextoNegro, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                DrawText(hdc, "IMPAR", -1, &rcTextoImpar, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                DrawText(hdc, "19-36", -1, &rcTextoR2, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

                // Apuestas especiales: fila verde debajo de las apuestas exteriores
                TipoApuesta tipoEspecial[7] = {
                    APUESTA_SEMIPLENO,
                    APUESTA_CALLE,
                    APUESTA_CUADRO,
                    APUESTA_SEISENA,
                    APUESTA_VECINOS_CERO,
                    APUESTA_TERCIOS_CILINDRO,
                    APUESTA_HUERFANOS
                };
                int valorEspecial[7] = {102, 1, 1, 1, 1, 1, 1};
                const char *textoEspecial[7] = {
                    "Semipleno", "Calle", "Cuadro", "Seisena",
                    "Vecinos", "Tercios", "Huerfanos"
                };

                HBRUSH hBrEspecial = CreateSolidBrush(RGB(0, 80, 0));
                for (int i = 0; i < 7; i++) {
                    FillRect(hdc, &ZONAS_ESPECIALES[i], hBrEspecial);
                    RECT rcTexto = {
                        ZONAS_ESPECIALES[i].left + 2,
                        ZONAS_ESPECIALES[i].top + 3,
                        ZONAS_ESPECIALES[i].right - 2,
                        ZONAS_ESPECIALES[i].bottom - 20
                    };
                    DrawText(hdc, textoEspecial[i], -1, &rcTexto,
                             DT_CENTER | DT_VCENTER | DT_SINGLELINE);

                    int cantidad = contar_apuestas(tipoEspecial[i], valorEspecial[i]);
                    if (cantidad > 0) {
                        dibujar_marca_apuesta(hdc, ZONAS_ESPECIALES[i], cantidad);
                    }
                }
                DeleteObject(hBrEspecial);

                // Renderizar fichas en apuestas exteriores si están activas
                for (size_t a = 0; a < cantidad_apuestas_actuales; a++) {
                    Apuesta ap = lista_apuestas_actuales[a];
                    int es_primer_repetida = 1;
                    for (size_t anterior = 0; anterior < a; anterior++) {
                        if (lista_apuestas_actuales[anterior].tipo == ap.tipo &&
                            lista_apuestas_actuales[anterior].valor_elegido == ap.valor_elegido) {
                            es_primer_repetida = 0;
                            break;
                        }
                    }
                    if (!es_primer_repetida) {
                        continue;
                    }
                    RECT rcZona = {0};
                    if (ap.tipo == APUESTA_DOCENA) {
                        if (ap.valor_elegido == 1) rcZona = rcDoc1;
                        else if (ap.valor_elegido == 2) rcZona = rcDoc2;
                        else if (ap.valor_elegido == 3) rcZona = rcDoc3;
                    } else if (ap.tipo == APUESTA_RANGO) {
                        if (ap.valor_elegido == 1) rcZona = rcR1;
                        else if (ap.valor_elegido == 2) rcZona = rcR2;
                    } else if (ap.tipo == APUESTA_PARIDAD) {
                        if (ap.valor_elegido == PAR) rcZona = rcPar;
                        else if (ap.valor_elegido == IMPAR) rcZona = rcImpar;
                    } else if (ap.tipo == APUESTA_COLOR) {
                        if (ap.valor_elegido == ROJO) rcZona = rcRojo;
                        else if (ap.valor_elegido == NEGRO) rcZona = rcNegro;
                    }

                    if (rcZona.right > 0) {
                        int cantidad = contar_apuestas(ap.tipo, ap.valor_elegido);
                        dibujar_marca_apuesta(hdc, rcZona, cantidad);
                    }
                }
            }

            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DESTROY:
            if (jugador.nombre[0] != '\0') {
                guardar_puntaje("puntaje.dat", jugador);
            }
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

// ============================================================================
// BLOQUE 3: PUNTO DE ENTRADA PRINCIPAL DE WINDOWS (WINMAIN)
// ============================================================================
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    (void)hPrevInstance; (void)lpCmdLine;

    const char CLASS_NAME[] = "ClaseVentanaRuletaTPI";

    WNDCLASS wc = {0};
    wc.lpfnWndProc   = WindowProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);

    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(
        0,
        CLASS_NAME,
        "Ruleta Europea - Interfaz Grafica TPI (Cygwin)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, 
        CW_USEDEFAULT, CW_USEDEFAULT, 1100, 700,
        NULL, NULL, hInstance, NULL
    );

    if (hwnd == NULL) {
        return 0;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);
    SetFocus(hEditNombre);

    MSG msg = {0};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}

// ============================================================================
// BLOQUE 4: FUNCIONES AUXILIARES DE SOPORTE LÓGICO
// ============================================================================
static void guardar_ultima_apuesta(const Apuesta *apuestas, size_t cantidad) {
    free(ultima_apuesta);
    if (apuestas == NULL || cantidad == 0) {
        ultima_apuesta = NULL;
        ultima_cantidad = 0;
        return;
    }
    ultima_apuesta = malloc(cantidad * sizeof(Apuesta));
    if (ultima_apuesta) {
        memcpy(ultima_apuesta, apuestas, cantidad * sizeof(Apuesta));
        ultima_cantidad = cantidad;
    }
}

static int contar_apuestas(TipoApuesta tipo, int valor) {
    int cantidad = 0;
    for (size_t i = 0; i < cantidad_apuestas_actuales; i++) {
        if (lista_apuestas_actuales[i].tipo == tipo &&
            lista_apuestas_actuales[i].valor_elegido == valor) {
            cantidad++;
        }
    }
    return cantidad;
}

static void dibujar_marca_apuesta(HDC hdc, RECT zona, int cantidad) {
    HBRUSH amarillo = CreateSolidBrush(RGB(255, 215, 0));
    FrameRect(hdc, &zona, amarillo);

    int ancho = zona.right - zona.left;
    int ancho_placa = (ancho < 46) ? ancho - 6 : 40;
    int alto_placa = 17;
    RECT placa = {
        zona.left + (ancho - ancho_placa) / 2,
        zona.bottom - alto_placa - 3,
        zona.left + (ancho + ancho_placa) / 2,
        zona.bottom - 3
    };
    FillRect(hdc, &placa, amarillo);
    DeleteObject(amarillo);

    char texto[16];
    sprintf(texto, "x%d", cantidad);
    SetTextColor(hdc, RGB(0, 0, 0));
    DrawText(hdc, texto, -1, &placa, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SetTextColor(hdc, RGB(255, 255, 255));
}