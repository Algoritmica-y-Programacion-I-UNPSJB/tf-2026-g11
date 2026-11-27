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

static void guardar_ultima_apuesta(const Apuesta *apuestas, size_t cantidad);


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
                    estado_pantalla = 1;
                    ShowWindow(hBtnEntendido, SW_HIDE);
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
                    if (jugador.saldo <= 0) {
                        MessageBox(hwnd, "No tienes saldo suficiente.", "Game Over", MB_OK | MB_ICONWARNING);
                        break;
                    }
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

            // 1. Mapeo del casillero 0 (Pleno)
            if (xPos >= 390 && xPos <= 440 && yPos >= 150 && yPos <= 330) {
                tipo_apuesta_detectada = APUESTA_PLENO;
                valor_elegido_detectado = 0;
            }
            // 2. Mapeo de la cuadrícula numérica del 1 al 36 (Plenos)
            else if (xPos >= 460 && xPos < 460 + (12 * 45) && yPos >= 150 && yPos < 150 + (3 * 55)) {
                int col = (xPos - 460) / 45;
                int fila = (yPos - 150) / 55;
                tipo_apuesta_detectada = APUESTA_PLENO;
                valor_elegido_detectado = (col * 3) + fila + 1;
            }
            // 3. Mapeo de Docenas (Fila inferior a la cuadrícula: y entre 335 y 375)
            else if (yPos >= 335 && yPos <= 375) {
                if (xPos >= 460 && xPos <= 640) { tipo_apuesta_detectada = APUESTA_DOCENA; valor_elegido_detectado = 1; }      // 1ª Docena
                else if (xPos > 640 && xPos <= 820) { tipo_apuesta_detectada = APUESTA_DOCENA; valor_elegido_detectado = 2; } // 2ª Docena
                else if (xPos > 820 && xPos <= 1000) { tipo_apuesta_detectada = APUESTA_DOCENA; valor_elegido_detectado = 3; }// 3ª Docena
            }
            // 4. Mapeo de Apuestas Sencillas (Rango, Paridad, Color) (y entre 380 y 420)
            else if (yPos >= 380 && yPos <= 420) {
                if (xPos >= 460 && xPos <= 550) { tipo_apuesta_detectada = APUESTA_RANGO; valor_elegido_detectado = 1; }       // 1-18
                else if (xPos > 550 && xPos <= 640) { tipo_apuesta_detectada = APUESTA_PARIDAD; valor_elegido_detectado = PAR; } // Par
                else if (xPos > 640 && xPos <= 730) { tipo_apuesta_detectada = APUESTA_COLOR; valor_elegido_detectado = ROJO; }   // Rojo
                else if (xPos > 730 && xPos <= 820) { tipo_apuesta_detectada = APUESTA_COLOR; valor_elegido_detectado = NEGRO; } // Negro
                else if (xPos > 820 && xPos <= 910) { tipo_apuesta_detectada = APUESTA_PARIDAD; valor_elegido_detectado = IMPAR; } // Impar
                else if (xPos > 910 && xPos <= 1000) { tipo_apuesta_detectada = APUESTA_RANGO; valor_elegido_detectado = 2; }      // 19-36
            }
            // 5. Mapeo de Columnas (A la derecha de la cuadrícula: x entre 1005 y 1055)
            else if (xPos >= 1005 && xPos <= 1055 && yPos >= 150 && yPos <= 330) {
                tipo_apuesta_detectada = APUESTA_COLUMNA;
                int fila_columna = (yPos - 150) / 60; // 0, 1 o 2
                valor_elegido_detectado = fila_columna + 1;
            }

            // Registrar apuesta si se hizo clic en una zona válida
            if (tipo_apuesta_detectada != -1) {
                jugador.saldo -= valor_ficha;

                Apuesta nueva;
                nueva.tipo = tipo_apuesta_detectada;
                nueva.valor_elegido = valor_elegido_detectado;
                nueva.monto = valor_ficha;

                Apuesta *temp = realloc(lista_apuestas_actuales, (cantidad_apuestas_actuales + 1) * sizeof(Apuesta));
                if (temp != NULL) {
                    lista_apuestas_actuales = temp;
                    lista_apuestas_actuales[cantidad_apuestas_actuales++] = nueva;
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

                SetTextColor(hdc, RGB(0, 255, 127));
                const char *msg_inf = "Presiona el boton inferior para aceptar y entrar a jugar.";
                TextOut(hdc, 330, 420, msg_inf, strlen(msg_inf));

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

                // Ficha en el 0 (Corregida la posición vertical para que no se salga)
                for (size_t a = 0; a < cantidad_apuestas_actuales; a++) {
                    if (lista_apuestas_actuales[a].tipo == APUESTA_PLENO && lista_apuestas_actuales[a].valor_elegido == 0) {
                        HBRUSH hFicha0 = CreateSolidBrush(RGB(255, 215, 0));
                        RECT rcFicha0 = {rcZero.left + 8, rcZero.top + 80, rcZero.right - 8, rcZero.bottom - 80};
                        FillRect(hdc, &rcFicha0, hFicha0);
                        DeleteObject(hFicha0);
                        SetTextColor(hdc, RGB(0, 0, 0));
                        TextOut(hdc, rcZero.left + 18, rcZero.top + 128, "$", 1);
                        SetTextColor(hdc, RGB(255, 255, 255));
                    }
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

                    for (size_t a = 0; a < cantidad_apuestas_actuales; a++) {
                        if (lista_apuestas_actuales[a].tipo == APUESTA_PLENO && lista_apuestas_actuales[a].valor_elegido == num) {
                            HBRUSH hFicha = CreateSolidBrush(RGB(255, 215, 0));
                            RECT rcFicha = {rcNum.left + 8, rcNum.top + 8, rcNum.right - 8, rcNum.bottom - 8};
                            FillRect(hdc, &rcFicha, hFicha);
                            DeleteObject(hFicha);
                            SetTextColor(hdc, RGB(0, 0, 0));
                            TextOut(hdc, rcNum.left + 14, rcNum.top + 20, "$", 1);
                            SetTextColor(hdc, RGB(255, 255, 255));
                        }
                    }
                }

                // 3. Dibujar Zonas de Apuestas Exteriores (Docenas, Columnas, Colores, Paridad, Rangos)
                HBRUSH hBrExt = CreateSolidBrush(RGB(0, 80, 0));

                // Docenas (1ª, 2ª, 3ª)
                RECT rcDoc1 = {460, 335, 640, 375};
                RECT rcDoc2 = {641, 335, 820, 375};
                RECT rcDoc3 = {821, 335, 1000, 375};
                FillRect(hdc, &rcDoc1, hBrExt); FillRect(hdc, &rcDoc2, hBrExt); FillRect(hdc, &rcDoc3, hBrExt);
                TextOut(hdc, 510, 345, "1ra DOCENA", 10);
                TextOut(hdc, 690, 345, "2da DOCENA", 10);
                TextOut(hdc, 870, 345, "3ra DOCENA", 10);

                // Columnas (1ª, 2ª, 3ª)
                RECT rcCol1 = {1005, 150, 1055, 210};
                RECT rcCol2 = {1005, 211, 1055, 270};
                RECT rcCol3 = {1005, 271, 1055, 330};
                FillRect(hdc, &rcCol1, hBrExt); FillRect(hdc, &rcCol2, hBrExt); FillRect(hdc, &rcCol3, hBrExt);
                TextOut(hdc, 1015, 170, "COL 1", 5);
                TextOut(hdc, 1015, 230, "COL 2", 5);
                TextOut(hdc, 1015, 290, "COL 3", 5);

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

                TextOut(hdc, 485, 392, "1-18", 4);
                TextOut(hdc, 580, 392, "PAR", 3);
                TextOut(hdc, 665, 392, "ROJO", 4);
                TextOut(hdc, 750, 392, "NEGRO", 5);
                TextOut(hdc, 845, 392, "IMPAR", 5);
                TextOut(hdc, 935, 392, "19-36", 5);

                // Renderizar fichas en apuestas exteriores si están activas
                for (size_t a = 0; a < cantidad_apuestas_actuales; a++) {
                    Apuesta ap = lista_apuestas_actuales[a];
                    RECT rcZona = {0};
                    if (ap.tipo == APUESTA_DOCENA) {
                        if (ap.valor_elegido == 1) rcZona = rcDoc1;
                        else if (ap.valor_elegido == 2) rcZona = rcDoc2;
                        else if (ap.valor_elegido == 3) rcZona = rcDoc3;
                    } else if (ap.tipo == APUESTA_COLUMNA) {
                        if (ap.valor_elegido == 1) rcZona = rcCol1;
                        else if (ap.valor_elegido == 2) rcZona = rcCol2;
                        else if (ap.valor_elegido == 3) rcZona = rcCol3;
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
                        HBRUSH hFichaExt = CreateSolidBrush(RGB(255, 215, 0));
                        RECT rcFExt = {rcZona.left + 15, rcZona.top + 8, rcZona.right - 15, rcZona.bottom - 8};
                        FillRect(hdc, &rcFExt, hFichaExt);
                        DeleteObject(hFichaExt);
                        SetTextColor(hdc, RGB(0, 0, 0));
                        TextOut(hdc, rcZona.left + 32, rcZona.top + 12, "$", 1);
                        SetTextColor(hdc, RGB(255, 255, 255));
                    }
                }
            }

            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DESTROY:
            guardar_puntaje("puntaje.dat", jugador);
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

    strcpy(jugador.nombre, "Estudiante TPI");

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