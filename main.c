/**
 * ============================================================================
 * ARCHIVO: main.c
 * PROYECTO: TPI Ruleta Europea - Interfaz Gráfica con Win32 API (Cygwin)
 * DESCRIPCIÓN: Controlador principal de la interfaz gráfica. Gestiona la ventana,
 *              los botones de control, eventos de juego, historial, números
 *              ganadores, pantalla dedicada de puntajes (Top 10 únicos) y ruleta.
 * ============================================================================
 */

#include <windows.h>      // API de Windows: gestión de ventanas, gráficos y eventos GUI.
#include <commctrl.h>     // Controles comunes: manejo de ListBox y componentes visuales.
#include <stdio.h>        // Entrada/Salida: formato de texto (sprintf) y archivos binarios.
#include <string.h>       // Cadenas y memoria: manipulación y comparación de nombres.
#include <stdlib.h>       // Estándar de C: memoria dinámica (malloc/free) y números aleatorios.
#include <time.h>         // Tiempo: semilla aleatoria del sistema para los giros.
#include <limits.h>       // Límites de enteros (INT_MAX): prevención de desbordamientos de saldo.
#include <ctype.h>        // Caracteres: validación de espacios y nombres de usuario.
#include <errno.h>        // Errores del SO: control de fallos al abrir o escribir archivos.
#include <math.h>         // Matemáticas: funciones trigonométricas (sin/cos) para la ruleta.
#include "puntaje.h"      // Proyecto: estructura de Jugador y persistencia binaria.
#include "apuestas.h"     // Proyecto: tipos de apuestas y motor de evaluación de premios.
#include "ruleta.h"       // Proyecto: propiedades estáticas de casillas y motor de giro.

// ============================================================================
// BLOQUE 1: IDENTIFICADORES Y VARIABLES GLOBALES DE LA GUI
// ============================================================================

#define ID_BTN_GIRAR            1
#define ID_BTN_LIMPIAR          2
#define ID_BTN_REPETIR          3
#define ID_BTN_ENTENDIDO        4  
#define ID_BTN_HISTORIAL        5
#define ID_BTN_HISTORIAL_CERRAR 6
#define ID_BTN_GANADORES        7
#define ID_BTN_GANADORES_CERRAR 8
#define ID_BTN_RETIRAR          9  
#define ID_BTN_SALIR            10 
#define ID_TIMER_GIRAR          11 
#define ID_TIMER_PARPADEO       12 

static Jugador jugador;

static HWND hStaticSaldo = NULL;
static HWND hStaticUltimoResultado = NULL;
static HWND hEditNombre = NULL;
static HWND hBtnGirar = NULL;
static HWND hBtnLimpiar = NULL;
static HWND hBtnRepetir = NULL;
static HWND hBtnEntendido = NULL;
static HWND hBtnHistorial = NULL;
static HWND hBtnGanadores = NULL;
static HWND hBtnRetirar = NULL;

// Controles para la pantalla dedicada de Puntajes Top 10 (estado_pantalla = 2)
static HWND hListRetiro = NULL;
static HWND hBtnSalirFinal = NULL;

// Control de flujo de pantallas: 
// 0 = Reglas / Login, 1 = Paño de Juego, 2 = Pantalla Final Top 10 Puntajes
static int estado_pantalla = 0; 

// Variables para la animación y dibujo de la ruleta europea
static int girando_animacion = 0;
static double angulo_actual = 0.0;
static int numero_objetivo_animacion = 0;

// Variables para el parpadeo lento (1 segundo) del último ganador en el paño
static int numero_ultimo_ganador = -1;
static int parpadeo_activo = 0;
static int estado_parpadeo_paño = 0;

// Secuencia física oficial de la rueda de la Ruleta Europea (37 casillas)
static const int RULETA_EU_SECUENCIA[37] = {
    0, 32, 15, 19, 4, 21, 2, 25, 17, 34, 6, 27, 13, 36, 11, 30, 8, 23, 
    10, 5, 24, 16, 33, 1, 20, 14, 31, 9, 22, 18, 29, 7, 28, 12, 35, 3, 26
};

// Área delimitada unificada para la ruleta gráfica
static const RECT RECT_AREA_RULETA = {20, 280, 360, 630};

// Estructuras para el manejo de apuestas en la mesa actual
static Apuesta *lista_apuestas_actuales = NULL;
static size_t cantidad_apuestas_actuales = 0;

// Estructuras para la memoria de la última ronda
static Apuesta *ultima_apuesta = NULL;
static size_t ultima_cantidad = 0;
static const CasillaRuleta *ultima_casilla = NULL;
static int *numeros_ganadores = NULL;
static size_t cantidad_numeros_ganadores = 0;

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
static int contar_apuestas_especiales_en_numero(int numero);
static void dibujar_marca_apuesta(HDC hdc, RECT zona, int cantidad);
static void dibujar_ruleta_doble_buffer(HDC hdcDestino);
static void procesar_clic_apuesta(HWND hwnd, LPARAM lParam, int agregar);
static void transicionar_a_pantalla_retiro(HWND hwnd);
static void cargar_puntajes_ordenados(HWND hLista);
LRESULT CALLBACK HistorialProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK GanadoresProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
static int registrar_numero_ganador(int numero);
static COLORREF obtener_color_ruleta_grafica(int numero);


// ============================================================================
// BLOQUE 2: PROCEDIMIENTO DE VENTANA PRINCIPAL (WNDPROC)
// ============================================================================
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {

        case WM_CREATE: {
            srand((unsigned int)time(NULL));

            hBtnEntendido = CreateWindow("BUTTON", "ENTENDIDO Y JUGAR",
                WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                425, 550, 250, 45, hwnd, (HMENU)ID_BTN_ENTENDIDO, NULL, NULL);

            hEditNombre = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "",
                WS_TABSTOP | WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL,
                390, 400, 320, 28, hwnd, NULL, NULL, NULL);
            SendMessage(hEditNombre, EM_LIMITTEXT, MAX_NOMBRE - 1, 0);

            hBtnGirar = CreateWindow("BUTTON", "GIRAR RULETA",
                WS_TABSTOP | WS_CHILD | BS_DEFPUSHBUTTON,
                30, 20, 130, 40, hwnd, (HMENU)ID_BTN_GIRAR, NULL, NULL);

            hBtnLimpiar = CreateWindow("BUTTON", "Limpiar Pano",
                WS_TABSTOP | WS_CHILD | BS_PUSHBUTTON,
                170, 20, 115, 40, hwnd, (HMENU)ID_BTN_LIMPIAR, NULL, NULL);

            hBtnRepetir = CreateWindow("BUTTON", "Repetir Apuesta",
                WS_TABSTOP | WS_CHILD | BS_PUSHBUTTON,
                295, 20, 125, 40, hwnd, (HMENU)ID_BTN_REPETIR, NULL, NULL);

            hBtnHistorial = CreateWindow("BUTTON", "Saldos anteriores",
                WS_TABSTOP | WS_CHILD | BS_PUSHBUTTON,
                760, 20, 135, 40, hwnd, (HMENU)ID_BTN_HISTORIAL, NULL, NULL);

            hBtnGanadores = CreateWindow("BUTTON", "Numeros ganadores",
                WS_TABSTOP | WS_CHILD | BS_PUSHBUTTON,
                905, 20, 155, 40, hwnd, (HMENU)ID_BTN_GANADORES, NULL, NULL);

            // Botón Retirarse estilizado como BS_OWNERDRAW (gris sobrio)
            hBtnRetirar = CreateWindow("BUTTON", "RETIRARSE",
                WS_TABSTOP | WS_CHILD | BS_OWNERDRAW,
                650, 620, 160, 40, hwnd, (HMENU)ID_BTN_RETIRAR, NULL, NULL);

            hListRetiro = CreateWindowEx(
                0, "LISTBOX", "",
                WS_CHILD | WS_VSCROLL | LBS_HASSTRINGS | LBS_NOINTEGRALHEIGHT | LBS_OWNERDRAWFIXED,
                300, 150, 500, 360, hwnd, (HMENU)200, NULL, NULL
            );

            hBtnSalirFinal = CreateWindow("BUTTON", "SALIR",
                WS_TABSTOP | WS_CHILD | BS_DEFPUSHBUTTON,
                475, 540, 150, 45, hwnd, (HMENU)ID_BTN_SALIR, NULL, NULL);

            hStaticSaldo = CreateWindow("STATIC", "",
                WS_CHILD | SS_LEFT,
                510, 30, 200, 25, hwnd, NULL, NULL, NULL);
            
            hStaticUltimoResultado = CreateWindow("STATIC", "",
                WS_CHILD | SS_LEFT,
                430, 30, 320, 25, hwnd, NULL, NULL, NULL);
            break;
        }

        case WM_ERASEBKGND: {
            return (LRESULT)1;
        }

        case WM_MEASUREITEM: {
            LPMEASUREITEMSTRUCT lpmis = (LPMEASUREITEMSTRUCT)lParam;
            if (lpmis->CtlType == ODT_LISTBOX && lpmis->CtlID == 200) {
                lpmis->itemHeight = 28;
                return TRUE;
            }
            break;
        }

        case WM_DRAWITEM: {
            LPDRAWITEMSTRUCT lpdis = (LPDRAWITEMSTRUCT)lParam;
            if (lpdis->CtlType == ODT_BUTTON) {
                if (lpdis->CtlID == ID_BTN_RETIRAR) {
                    HDC hdc = lpdis->hDC;
                    RECT rc = lpdis->rcItem;

                    HBRUSH hBr = CreateSolidBrush(RGB(65, 65, 65));
                    if (lpdis->itemState & ODS_SELECTED) {
                        DeleteObject(hBr);
                        hBr = CreateSolidBrush(RGB(40, 40, 40));
                    }
                    FillRect(hdc, &rc, hBr);
                    DeleteObject(hBr);

                    HPEN hPen = CreatePen(PS_SOLID, 1, RGB(110, 110, 110));
                    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
                    HBRUSH hNullBr = (HBRUSH)GetStockObject(NULL_BRUSH);
                    HBRUSH hOldBr = (HBRUSH)SelectObject(hdc, hNullBr);
                    Rectangle(hdc, rc.left, rc.top, rc.right, rc.bottom);
                    SelectObject(hdc, hOldPen);
                    SelectObject(hdc, hOldBr);
                    DeleteObject(hPen);

                    SetBkMode(hdc, TRANSPARENT);
                    SetTextColor(hdc, RGB(255, 255, 255));
                    char text[64];
                    GetWindowText(lpdis->hwndItem, text, sizeof(text));
                    DrawText(hdc, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                    return TRUE;
                }
            } else if (lpdis->CtlType == ODT_LISTBOX) {
                if (lpdis->CtlID == 200 && lpdis->itemID != (UINT)-1) {
                    HDC hdc = lpdis->hDC;
                    RECT rcItem = lpdis->rcItem;

                    HBRUSH hBrBg = CreateSolidBrush(RGB(20, 20, 20));
                    FillRect(hdc, &rcItem, hBrBg);
                    DeleteObject(hBrBg);

                    char buffer[512];
                    SendMessage(hListRetiro, LB_GETTEXT, lpdis->itemID, (LPARAM)buffer);

                    SetBkMode(hdc, TRANSPARENT);
                    SetTextColor(hdc, RGB(255, 255, 255));

                    HFONT hFontItem = CreateFont(
                        18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                        ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Arial"
                    );
                    HFONT hOldF = (HFONT)SelectObject(hdc, hFontItem);

                    RECT rcText = rcItem;
                    rcText.left += 10;
                    DrawText(hdc, buffer, -1, &rcText, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

                    SelectObject(hdc, hOldF);
                    DeleteObject(hFontItem);
                    return TRUE;
                }
            }
            break;
        }

        case WM_CTLCOLORLISTBOX: {
            HDC hdcList = (HDC)wParam;
            SetBkColor(hdcList, RGB(20, 20, 20));
            SetTextColor(hdcList, RGB(255, 255, 255));
            static HBRUSH hBrDark = NULL;
            if (!hBrDark) hBrDark = CreateSolidBrush(RGB(20, 20, 20));
            return (INT_PTR)hBrDark;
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
                    free(numeros_ganadores);
                    numeros_ganadores = NULL;
                    cantidad_numeros_ganadores = 0;

                    estado_pantalla = 1;
                    ShowWindow(hBtnEntendido, SW_HIDE);
                    ShowWindow(hEditNombre, SW_HIDE);
                    ShowWindow(hBtnGirar, SW_SHOW);
                    ShowWindow(hBtnLimpiar, SW_SHOW);
                    ShowWindow(hBtnRepetir, SW_SHOW);
                    ShowWindow(hBtnHistorial, SW_SHOW);
                    ShowWindow(hBtnGanadores, SW_SHOW);
                    ShowWindow(hBtnRetirar, SW_SHOW);
                    ShowWindow(hStaticUltimoResultado, SW_SHOW);

                    jugador.saldo = 1000;
                    char buffer_s[64];
                    sprintf(buffer_s, "Saldo: $%d", jugador.saldo);
                    SetWindowText(hStaticSaldo, buffer_s);
                    SetWindowText(hStaticUltimoResultado, "Ultimo Resultado: Ninguno");

                    InvalidateRect(hwnd, NULL, FALSE);
                    break;
                }

                case ID_BTN_GIRAR: {
                    if (cantidad_apuestas_actuales == 0) {
                        MessageBox(hwnd, "Debes hacer al menos una apuesta haciendo clic en el pano antes de girar.", "Aviso", MB_OK | MB_ICONINFORMATION);
                        break;
                    }
                    if (girando_animacion) break;
                    
                    if (parpadeo_activo) {
                        KillTimer(hwnd, ID_TIMER_PARPADEO);
                        parpadeo_activo = 0;
                        numero_ultimo_ganador = -1;
                    }

                    const CasillaRuleta *ganadora = girar_ruleta();
                    if (ganadora != NULL) {
                        numero_objetivo_animacion = ganadora->numero;
                        girando_animacion = 1;
                        EnableWindow(hBtnGirar, FALSE);
                        SetTimer(hwnd, ID_TIMER_GIRAR, 30, NULL);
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

                    if (parpadeo_activo) {
                        KillTimer(hwnd, ID_TIMER_PARPADEO);
                        parpadeo_activo = 0;
                        numero_ultimo_ganador = -1;
                    }

                    char buffer_s[64];
                    sprintf(buffer_s, "Saldo: $%d", jugador.saldo);
                    SetWindowText(hStaticSaldo, buffer_s);

                    RECT rcActualizar = {20, 80, 1060, 660};
                    InvalidateRect(hwnd, &rcActualizar, FALSE);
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

                        if (parpadeo_activo) {
                            KillTimer(hwnd, ID_TIMER_PARPADEO);
                            parpadeo_activo = 0;
                            numero_ultimo_ganador = -1;
                        }

                        jugador.saldo -= costo_total;
                        free(lista_apuestas_actuales);
                        lista_apuestas_actuales = malloc(ultima_cantidad * sizeof(Apuesta));
                        memcpy(lista_apuestas_actuales, ultima_apuesta, ultima_cantidad * sizeof(Apuesta));
                        cantidad_apuestas_actuales = ultima_cantidad;

                        char buffer_s[64];
                        sprintf(buffer_s, "Saldo: $%d", jugador.saldo);
                        SetWindowText(hStaticSaldo, buffer_s);

                        RECT rcActualizar = {20, 80, 1060, 660};
                        InvalidateRect(hwnd, &rcActualizar, FALSE);
                        MessageBox(hwnd, "Apuesta anterior cargada con exito.", "Informacion", MB_OK);
                    }
                    break;
                }

                case ID_BTN_HISTORIAL: {
                    RECT rectPadre;
                    GetWindowRect(hwnd, &rectPadre);
                    int ancho = 520;
                    int alto = 420;
                    int x = rectPadre.left + (rectPadre.right - rectPadre.left - ancho) / 2;
                    int y = rectPadre.top + (rectPadre.bottom - rectPadre.top - alto) / 2;

                    HWND hHistorial = CreateWindowEx(
                        WS_EX_DLGMODALFRAME,
                        "ClaseVentanaHistorialRuleta",
                        "Saldos anteriores en tiempo real",
                        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
                        x, y, ancho, alto,
                        hwnd, NULL, NULL, NULL
                    );
                    if (hHistorial != NULL) {
                        ShowWindow(hHistorial, SW_SHOW);
                        UpdateWindow(hHistorial);
                    }
                    break;
                }

                case ID_BTN_GANADORES: {
                    RECT rectPadre;
                    GetWindowRect(hwnd, &rectPadre);
                    int ancho = 360;
                    int alto = 420;
                    int x = rectPadre.left + (rectPadre.right - rectPadre.left - ancho) / 2;
                    int y = rectPadre.top + (rectPadre.bottom - rectPadre.top - alto) / 2;

                    HWND hGanadores = CreateWindowEx(
                        WS_EX_DLGMODALFRAME,
                        "ClaseVentanaGanadoresRuleta",
                        "Numeros ganadores",
                        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
                        x, y, ancho, alto,
                        hwnd, NULL, NULL, NULL
                    );
                    if (hGanadores != NULL) {
                        ShowWindow(hGanadores, SW_SHOW);
                        UpdateWindow(hGanadores);
                    }
                    break;
                }

                case ID_BTN_RETIRAR: {
                    if (cantidad_apuestas_actuales > 0) {
                        MessageBox(hwnd, "No puedes retirarte con fichas colocadas en el pano. Debes girar la ruleta o limpiar el pano primero.", "Accion no permitida", MB_OK | MB_ICONWARNING);
                        break;
                    }

                    if (jugador.nombre[0] != '\0') {
                        guardar_puntaje("puntaje.dat", jugador);
                    }
                    transicionar_a_pantalla_retiro(hwnd);
                    break;
                }

                case ID_BTN_SALIR: {
                    PostQuitMessage(0);
                    break;
                }
            }
            break;
        }

        // --- MANEJO DE TEMPORIZADORES ---
        case WM_TIMER: {
            if (wParam == ID_TIMER_GIRAR) {
                angulo_actual += 0.25; 
                if (angulo_actual >= 6.2831853) {
                    angulo_actual -= 6.2831853;
                }
                
                static int ticks = 0;
                ticks++;
                if (ticks > 30) { 
                    ticks = 0;
                    KillTimer(hwnd, ID_TIMER_GIRAR);
                    girando_animacion = 0;
                    EnableWindow(hBtnGirar, TRUE);

                    const CasillaRuleta *ganadora = obtener_propiedad_casilla(numero_objetivo_animacion);
                    if (ganadora != NULL) {
                        ultima_casilla = ganadora;
                        registrar_numero_ganador(ganadora->numero);
                        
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

                        if (jugador.nombre[0] != '\0') {
                            guardar_puntaje("puntaje.dat", jugador);
                        }

                        guardar_ultima_apuesta(lista_apuestas_actuales, cantidad_apuestas_actuales);
                        free(lista_apuestas_actuales);
                        lista_apuestas_actuales = NULL;
                        cantidad_apuestas_actuales = 0;

                        numero_ultimo_ganador = ganadora->numero;
                        parpadeo_activo = 1;
                        estado_parpadeo_paño = 1;
                        SetTimer(hwnd, ID_TIMER_PARPADEO, 1000, NULL);

                        RECT rcJuego = {20, 80, 1060, 660};
                        InvalidateRect(hwnd, &rcJuego, FALSE);

                        if (jugador.saldo <= 0) {
                            if (jugador.nombre[0] != '\0') {
                                guardar_puntaje("puntaje.dat", jugador);
                            }
                            MessageBox(hwnd, "Te has quedado sin saldo. La partida ha terminado.", "Game Over", MB_OK | MB_ICONINFORMATION);
                            transicionar_a_pantalla_retiro(hwnd);
                        }
                    }
                } else {
                    InvalidateRect(hwnd, &RECT_AREA_RULETA, FALSE);
                }
            } else if (wParam == ID_TIMER_PARPADEO) {
                estado_parpadeo_paño = !estado_parpadeo_paño;
                RECT rcPanoArea = {360, 140, 1060, 440};
                InvalidateRect(hwnd, &rcPanoArea, FALSE);
            }
            break;
        }

        // --- GESTIÓN DE CLICS EN EL PAÑO ---
        case WM_LBUTTONDOWN: {
            if (estado_pantalla == 1 && !girando_animacion) {
                if (parpadeo_activo) {
                    KillTimer(hwnd, ID_TIMER_PARPADEO);
                    parpadeo_activo = 0;
                    numero_ultimo_ganador = -1;
                }
                procesar_clic_apuesta(hwnd, lParam, 1);
            }
            return 0;
        }

        case WM_RBUTTONDOWN: {
            if (estado_pantalla == 1 && !girando_animacion) {
                if (parpadeo_activo) {
                    KillTimer(hwnd, ID_TIMER_PARPADEO);
                    parpadeo_activo = 0;
                    numero_ultimo_ganador = -1;
                }
                procesar_clic_apuesta(hwnd, lParam, 0);
            }
            return 0;
        }

        // --- RENDERIZADO GRÁFICO (GDI) ---
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            if (estado_pantalla == 0) {
                HBRUSH hBg = CreateSolidBrush(RGB(20, 20, 20));
                RECT rcBg = {0, 0, 1100, 700};
                FillRect(hdc, &rcBg, hBg);
                DeleteObject(hBg);

                SetTextColor(hdc, RGB(255, 215, 0));
                SetBkMode(hdc, TRANSPARENT);
                
                HFONT hFontRuleTitle = CreateFont(
                    26, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                    ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Arial"
                );
                HFONT hOldFR = (HFONT)SelectObject(hdc, hFontRuleTitle);
                const char *t1 = "REGLAS DE LA RULETA EUROPEA";
                TextOut(hdc, 370, 50, t1, strlen(t1));
                SelectObject(hdc, hOldFR);
                DeleteObject(hFontRuleTitle);

                SetTextColor(hdc, RGB(255, 255, 255));
                const char *r1 = "1. Saldo inicial por cortesia de la casa: $1000";
                const char *r2 = "2. Puedes apostar a plenos, docenas, columnas, color, paridad y rango.";
                const char *r3 = "3. Clic izquierdo agrega una ficha ($50); clic derecho quita una ficha.";
                const char *r4 = "4. Los premios se acreditan automaticamente despues de cada giro.";
                const char *r5 = "5. Si limpias el pano antes de girar, tus fichas se devuelven al saldo.";
                const char *r6 = "6. Puedes retirarte con el boton 'Retirarse' o terminar en bancarrota.";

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

            } else if (estado_pantalla == 2) {
                HBRUSH hBgFin = CreateSolidBrush(RGB(20, 20, 20));
                RECT rcBgFin = {0, 0, 1100, 700};
                FillRect(hdc, &rcBgFin, hBgFin);
                DeleteObject(hBgFin);

                SetTextColor(hdc, RGB(255, 215, 0));
                SetBkMode(hdc, TRANSPARENT);
                
                HFONT hFontTitle = CreateFont(
                    26, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                    ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Arial"
                );
                HFONT hOldF = (HFONT)SelectObject(hdc, hFontTitle);
                const char *t_fin = "PUNTAJES";
                TextOut(hdc, 480, 50, t_fin, strlen(t_fin));
                SelectObject(hdc, hOldF);
                DeleteObject(hFontTitle);

                SetTextColor(hdc, RGB(255, 255, 255));
                const char *t_sub = "Jugador                                                    | Saldo Final";
                TextOut(hdc, 300, 120, t_sub, strlen(t_sub));

            } else {
                if (ps.rcPaint.top < 80 || ps.rcPaint.left < 20 || ps.rcPaint.right > 1060 || ps.rcPaint.bottom > 660) {
                    HBRUSH hBgJuego = CreateSolidBrush(GetSysColor(COLOR_BTNFACE));
                    FillRect(hdc, &ps.rcPaint, hBgJuego);
                    DeleteObject(hBgJuego);
                }

                if (ps.rcPaint.left < 360 && ps.rcPaint.top < 280) {
                    HBRUSH hBrushPanelTop = CreateSolidBrush(RGB(30, 30, 30));
                    RECT rcPanelTop = {20, 80, 360, 280};
                    FillRect(hdc, &rcPanelTop, hBrushPanelTop);
                    DeleteObject(hBrushPanelTop);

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
                }

                if (ps.rcPaint.left < 360 && ps.rcPaint.bottom > 280) {
                    HBRUSH hBrushPanelBot = CreateSolidBrush(RGB(30, 30, 30));
                    RECT rcIzq = {20, 280, 20, 660};
                    RECT rcDer = {360, 280, 360, 660};
                    RECT rcInf = {20, 630, 360, 660};
                    FillRect(hdc, &rcIzq, hBrushPanelBot);
                    FillRect(hdc, &rcDer, hBrushPanelBot);
                    FillRect(hdc, &rcInf, hBrushPanelBot);
                    DeleteObject(hBrushPanelBot);

                    dibujar_ruleta_doble_buffer(hdc);
                }

                if (ps.rcPaint.right > 360) {
                    HBRUSH hBrushCloth = CreateSolidBrush(RGB(0, 100, 0));
                    RECT rcCloth = {360, 80, 1060, 660};
                    FillRect(hdc, &rcCloth, hBrushCloth);
                    DeleteObject(hBrushCloth);

                    SetTextColor(hdc, RGB(255, 255, 255));
                    SetBkMode(hdc, TRANSPARENT);
                    const char *texto_pano = "PANO DE APUESTAS (Plenos y Apuestas Exteriores)";
                    TextOut(hdc, 390, 100, texto_pano, strlen(texto_pano));

                    // 1. Casillero 0
                    HBRUSH hBrushZero = CreateSolidBrush(RGB(0, 128, 0));
                    RECT rcZero = {390, 150, 440, 330};
                    FillRect(hdc, &rcZero, hBrushZero);
                    DeleteObject(hBrushZero);

                    if (parpadeo_activo && estado_parpadeo_paño && numero_ultimo_ganador == 0) {
                        HBRUSH hBrBorde = CreateSolidBrush(RGB(255, 215, 0));
                        FrameRect(hdc, &rcZero, hBrBorde);
                        RECT rcIn = {rcZero.left+1, rcZero.top+1, rcZero.right-1, rcZero.bottom-1};
                        FrameRect(hdc, &rcIn, hBrBorde);
                        DeleteObject(hBrBorde);
                    }

                    TextOut(hdc, 410, 230, "0", 1);
                    int cantidad_cero = contar_apuestas(APUESTA_PLENO, 0) + contar_apuestas_especiales_en_numero(0);
                    if (cantidad_cero > 0) dibujar_marca_apuesta(hdc, rcZero, cantidad_cero);

                    // 2. Cuadrícula del 1 al 36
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

                        if (parpadeo_activo && estado_parpadeo_paño && numero_ultimo_ganador == num) {
                            HBRUSH hBrAmarillo = CreateSolidBrush(RGB(255, 215, 0));
                            FrameRect(hdc, &rcNum, hBrAmarillo);
                            RECT rcInNum = {rcNum.left+1, rcNum.top+1, rcNum.right-1, rcNum.bottom-1};
                            FrameRect(hdc, &rcInNum, hBrAmarillo);
                            DeleteObject(hBrAmarillo);
                        }

                        DeleteObject(hB);

                        char snum[4];
                        sprintf(snum, "%d", num);
                        TextOut(hdc, rcNum.left + 12, rcNum.top + 18, snum, strlen(snum));

                        int cantidad_numero = contar_apuestas(APUESTA_PLENO, num) + contar_apuestas_especiales_en_numero(num);
                        if (cantidad_numero > 0) dibujar_marca_apuesta(hdc, rcNum, cantidad_numero);
                    }

                    // 3. Zonas Exteriores y Especiales
                    HBRUSH hBrExt = CreateSolidBrush(RGB(0, 80, 0));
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

                    int cant_doc1 = contar_apuestas(APUESTA_DOCENA, 1);
                    int cant_doc2 = contar_apuestas(APUESTA_DOCENA, 2);
                    int cant_doc3 = contar_apuestas(APUESTA_DOCENA, 3);
                    if (cant_doc1 > 0) dibujar_marca_apuesta(hdc, rcDoc1, cant_doc1);
                    if (cant_doc2 > 0) dibujar_marca_apuesta(hdc, rcDoc2, cant_doc2);
                    if (cant_doc3 > 0) dibujar_marca_apuesta(hdc, rcDoc3, cant_doc3);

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

                    int cant_r1 = contar_apuestas(APUESTA_RANGO, 1);
                    int cant_r2 = contar_apuestas(APUESTA_RANGO, 2);
                    int cant_par = contar_apuestas(APUESTA_PARIDAD, PAR);
                    int cant_impar = contar_apuestas(APUESTA_PARIDAD, IMPAR);
                    int cant_rojo = contar_apuestas(APUESTA_COLOR, ROJO);
                    int cant_negro = contar_apuestas(APUESTA_COLOR, NEGRO);

                    if (cant_r1 > 0) dibujar_marca_apuesta(hdc, rcR1, cant_r1);
                    if (cant_r2 > 0) dibujar_marca_apuesta(hdc, rcR2, cant_r2);
                    if (cant_par > 0) dibujar_marca_apuesta(hdc, rcPar, cant_par);
                    if (cant_impar > 0) dibujar_marca_apuesta(hdc, rcImpar, cant_impar);
                    if (cant_rojo > 0) dibujar_marca_apuesta(hdc, rcRojo, cant_rojo);
                    if (cant_negro > 0) dibujar_marca_apuesta(hdc, rcNegro, cant_negro);

                    TipoApuesta tipoEspecial[7] = {
                        APUESTA_SEMIPLENO, APUESTA_CALLE, APUESTA_CUADRO,
                        APUESTA_SEISENA, APUESTA_VECINOS_CERO,
                        APUESTA_TERCIOS_CILINDRO, APUESTA_HUERFANOS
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
                        DrawText(hdc, textoEspecial[i], -1, &rcTexto, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                        int cantidad = contar_apuestas(tipoEspecial[i], valorEspecial[i]);
                        if (cantidad > 0) dibujar_marca_apuesta(hdc, ZONAS_ESPECIALES[i], cantidad);
                    }
                    DeleteObject(hBrEspecial);
                }
            }

            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DESTROY:
            free(numeros_ganadores);
            numeros_ganadores = NULL;
            cantidad_numeros_ganadores = 0;
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

// ============================================================================
// FUNCIÓN PARA TRANSICIONAR A LA PANTALLA DEDICADA DE PUNTAJES (TOP 10)
// ============================================================================
static void transicionar_a_pantalla_retiro(HWND hwnd) {
    estado_pantalla = 2; 

    ShowWindow(hBtnGirar, SW_HIDE);
    ShowWindow(hBtnLimpiar, SW_HIDE);
    ShowWindow(hBtnRepetir, SW_HIDE);
    ShowWindow(hBtnHistorial, SW_HIDE);
    ShowWindow(hBtnGanadores, SW_HIDE);
    ShowWindow(hBtnRetirar, SW_HIDE);
    ShowWindow(hStaticSaldo, SW_HIDE);
    ShowWindow(hStaticUltimoResultado, SW_HIDE);

    cargar_puntajes_ordenados(hListRetiro);

    ShowWindow(hListRetiro, SW_SHOW);
    ShowWindow(hBtnSalirFinal, SW_SHOW);

    InvalidateRect(hwnd, NULL, TRUE);
}

// ============================================================================
// CARGAR, FILTRAR (ÚLTIMO PUNTAJE POR JUGADOR) Y ORDENAR EL TOP 10 (MAYOR A MENOR)
// ============================================================================
static void cargar_puntajes_ordenados(HWND hLista) {
    SendMessage(hLista, LB_RESETCONTENT, 0, 0);
    FILE *archivo = fopen("puntaje.dat", "rb");
    if (archivo == NULL) {
        SendMessage(hLista, LB_ADDSTRING, 0, (LPARAM)"No hay registros de puntajes aun.");
        return;
    }
    
    fseek(archivo, 0, SEEK_END);
    long size = ftell(archivo);
    rewind(archivo);
    size_t count = size / sizeof(Jugador);
    if (count == 0) {
        fclose(archivo);
        SendMessage(hLista, LB_ADDSTRING, 0, (LPARAM)"No hay registros de puntajes aun.");
        return;
    }

    Jugador *todos = malloc(count * sizeof(Jugador));
    if (!todos) {
        fclose(archivo);
        return;
    }

    size_t read_count = fread(todos, sizeof(Jugador), count, archivo);
    fclose(archivo);

    // Filtrar para mantener ÚNICAMENTE el último puntaje registrado por cada nombre de jugador
    Jugador *unicos = malloc(read_count * sizeof(Jugador));
    size_t count_unicos = 0;

    for (size_t i = 0; i < read_count; i++) {
        // Buscar si ya existe este jugador en la lista de únicos
        int encontrado_idx = -1;
        for (size_t u = 0; u < count_unicos; u++) {
            if (strcmp(unicos[u].nombre, todos[i].nombre) == 0) {
                encontrado_idx = (int)u;
                break;
            }
        }

        if (encontrado_idx != -1) {
            // Actualizamos con el último valor registrado (su puntaje de retiro/fin)
            unicos[encontrado_idx].saldo = todos[i].saldo;
        } else {
            // Lo agregamos por primera vez
            unicos[count_unicos] = todos[i];
            count_unicos++;
        }
    }
    free(todos);

    // Ordenar los registros únicos de mayor a menor saldo
    for (size_t i = 0; i < count_unicos; i++) {
        for (size_t j = i + 1; j < count_unicos; j++) {
            if (unicos[j].saldo > unicos[i].saldo) {
                Jugador temp = unicos[i];
                unicos[i] = unicos[j];
                unicos[j] = temp;
            }
        }
    }

    // Mostrar el Top 10 en la lista
    size_t limite = (count_unicos < 10) ? count_unicos : 10;
    for (size_t i = 0; i < limite; i++) {
        char linea[512];
        snprintf(linea, sizeof(linea), "%-50s | $%d", unicos[i].nombre, unicos[i].saldo);
        SendMessage(hLista, LB_ADDSTRING, 0, (LPARAM)linea);
    }

    free(unicos);
}

// ============================================================================
// FUNCIÓN DE RENDERIZADO CON DOBLE BÚFER DE LA RULETA
// ============================================================================
static void dibujar_ruleta_doble_buffer(HDC hdcDestino) {
    int anchoArea = RECT_AREA_RULETA.right - RECT_AREA_RULETA.left;   
    int altoArea  = RECT_AREA_RULETA.bottom - RECT_AREA_RULETA.top;   

    HDC hdcMem = CreateCompatibleDC(hdcDestino);
    HBITMAP hbmMem = CreateCompatibleBitmap(hdcDestino, anchoArea, altoArea);
    HBITMAP hbmOld = (HBITMAP)SelectObject(hdcMem, hbmMem);

    HBRUSH hBg = CreateSolidBrush(RGB(30, 30, 30));
    RECT rcLocal = {0, 0, anchoArea, altoArea};
    FillRect(hdcMem, &rcLocal, hBg);
    DeleteObject(hBg);

    int cx = anchoArea / 2; 
    int cy = altoArea / 2;  
    int radio_externo = 148;
    int radio_interno = 80;

    HBRUSH hBrMadera = CreateSolidBrush(RGB(100, 50, 20));
    HPEN hPenGold = CreatePen(PS_SOLID, 3, RGB(255, 215, 0));
    HBRUSH hOldBr = (HBRUSH)SelectObject(hdcMem, hBrMadera);
    HPEN hOldPen = (HPEN)SelectObject(hdcMem, hPenGold);

    Ellipse(hdcMem, cx - radio_externo - 6, cy - radio_externo - 6,
                    cx + radio_externo + 6, cy + radio_externo + 6);

    HFONT hFontNum = CreateFont(
        13, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Arial"
    );
    HFONT hOldFont = (HFONT)SelectObject(hdcMem, hFontNum);
    SetBkMode(hdcMem, TRANSPARENT);
    SetTextColor(hdcMem, RGB(255, 255, 255));

    double paso = 6.28318530718 / 37.0;
    int indice_objetivo_visual = -1;

    for (int i = 0; i < 37; i++) {
        double ang1 = angulo_actual + i * paso;
        double ang2 = angulo_actual + (i + 1) * paso;
        double ang_medio = angulo_actual + (i + 0.5) * paso;
        
        int num = RULETA_EU_SECUENCIA[i];
        if (!girando_animacion && ultima_casilla != NULL && num == ultima_casilla->numero) {
            indice_objetivo_visual = i;
        }

        COLORREF col = obtener_color_ruleta_grafica(num);
        
        HBRUSH hBrSector = CreateSolidBrush(col);
        HPEN hPenSector = CreatePen(PS_SOLID, 1, RGB(210, 210, 210));
        SelectObject(hdcMem, hBrSector);
        SelectObject(hdcMem, hPenSector);
        
        POINT poly[4];
        poly[0].x = cx + (int)(radio_interno * cos(ang1));
        poly[0].y = cy + (int)(radio_interno * sin(ang1));
        poly[1].x = cx + (int)(radio_externo * cos(ang1));
        poly[1].y = cy + (int)(radio_externo * sin(ang1));
        poly[2].x = cx + (int)(radio_externo * cos(ang2));
        poly[2].y = cy + (int)(radio_externo * sin(ang2));
        poly[3].x = cx + (int)(radio_interno * cos(ang2));
        poly[3].y = cy + (int)(radio_interno * sin(ang2));
        
        Polygon(hdcMem, poly, 4);
        DeleteObject(hBrSector);
        DeleteObject(hPenSector);

        int r_texto = radio_externo - 16;
        int tx = cx + (int)(r_texto * cos(ang_medio));
        int ty = cy + (int)(r_texto * sin(ang_medio));
        RECT rcNumRuleta = {tx - 12, ty - 9, tx + 12, ty + 9};
        char bufNum[4];
        sprintf(bufNum, "%d", num);
        DrawText(hdcMem, bufNum, -1, &rcNumRuleta, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    SelectObject(hdcMem, hOldFont);
    DeleteObject(hFontNum);

    HBRUSH hBrCentro = CreateSolidBrush(RGB(139, 69, 19));
    SelectObject(hdcMem, hBrCentro);
    SelectObject(hdcMem, hPenGold);
    Ellipse(hdcMem, cx - radio_interno, cy - radio_interno, cx + radio_interno, cy + radio_interno);

    HBRUSH hBrBoton = CreateSolidBrush(RGB(218, 165, 32));
    SelectObject(hdcMem, hBrBoton);
    Ellipse(hdcMem, cx - 30, cy - 30, cx + 30, cy + 30);
    DeleteObject(hBrCentro);
    DeleteObject(hBrBoton);

    HFONT hFontCenter = CreateFont(
        24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Arial"
    );
    SelectObject(hdcMem, hFontCenter);
    SetTextColor(hdcMem, RGB(0, 0, 0));
    RECT rcCentroText = {cx - 40, cy - 15, cx + 40, cy + 15};
    if (girando_animacion) {
        DrawText(hdcMem, "...", -1, &rcCentroText, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    } else if (ultima_casilla != NULL) {
        char bres[16];
        sprintf(bres, "%d", ultima_casilla->numero);
        DrawText(hdcMem, bres, -1, &rcCentroText, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    } else {
        DrawText(hdcMem, "0", -1, &rcCentroText, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    SelectObject(hdcMem, hOldFont);
    DeleteObject(hFontCenter);

    if (!girando_animacion && indice_objetivo_visual != -1) {
        double ang_medio = angulo_actual + (indice_objetivo_visual + 0.5) * paso;
        int px_bola = cx + (int)((radio_interno + 16) * cos(ang_medio));
        int py_bola = cy + (int)((radio_interno + 16) * sin(ang_medio));

        HBRUSH hBrBola = CreateSolidBrush(RGB(255, 215, 0));
        HPEN hPenBola = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
        SelectObject(hdcMem, hBrBola);
        SelectObject(hdcMem, hPenBola);
        Ellipse(hdcMem, px_bola - 6, py_bola - 6, px_bola + 6, py_bola + 6);
        DeleteObject(hBrBola);
        DeleteObject(hPenBola);
    }

    SelectObject(hdcMem, hOldBr);
    SelectObject(hdcMem, hOldPen);
    DeleteObject(hBrMadera);
    DeleteObject(hPenGold);

    BitBlt(hdcDestino, RECT_AREA_RULETA.left, RECT_AREA_RULETA.top,
           anchoArea, altoArea, hdcMem, 0, 0, SRCCOPY);

    SelectObject(hdcMem, hbmOld);
    DeleteObject(hbmMem);
    DeleteDC(hdcMem);
}

// ============================================================================
// VENTANA MODAL DE HISTORIAL EN TIEMPO REAL ("Saldos anteriores")
// ============================================================================
LRESULT CALLBACK HistorialProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CREATE: {
            CreateWindow("STATIC", "Jugador                         | Saldo registrado",
                WS_CHILD | WS_VISIBLE | SS_LEFT,
                20, 15, 460, 20, hwnd, NULL, NULL, NULL);

            HWND hLista = CreateWindowEx(
                WS_EX_CLIENTEDGE, "LISTBOX", "",
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL |
                LBS_NOTIFY | LBS_HASSTRINGS | LBS_NOINTEGRALHEIGHT,
                20, 40, 460, 280, hwnd, (HMENU)100, NULL, NULL
            );

            CreateWindow("BUTTON", "Cerrar",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                200, 335, 100, 35, hwnd,
                (HMENU)ID_BTN_HISTORIAL_CERRAR, NULL, NULL);

            FILE *archivo = fopen("puntaje.dat", "rb");
            if (archivo == NULL) {
                if (errno == ENOENT) {
                    SendMessage(hLista, LB_ADDSTRING, 0, (LPARAM)"No hay partidas guardadas.");
                } else {
                    MessageBox(hwnd, "No se pudo abrir puntaje.dat.", "Error", MB_OK | MB_ICONERROR);
                }
            } else {
                Jugador registro;
                while (fread(&registro, sizeof(Jugador), 1, archivo) == 1) {
                    char linea[512];
                    snprintf(linea, sizeof(linea), "%-30s | $%d", registro.nombre, registro.saldo);
                    SendMessage(hLista, LB_ADDSTRING, 0, (LPARAM)linea);
                }
                fclose(archivo);
            }
            break;
        }

        case WM_COMMAND:
            if (LOWORD(wParam) == ID_BTN_HISTORIAL_CERRAR) {
                DestroyWindow(hwnd);
            }
            break;

        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

// ============================================================================
// VENTANA DE NÚMEROS GANADORES
// ============================================================================
LRESULT CALLBACK GanadoresProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CREATE: {
            CreateWindow("STATIC", "Esta partida; el mas reciente aparece primero",
                WS_CHILD | WS_VISIBLE | SS_LEFT,
                20, 15, 300, 20, hwnd, NULL, NULL, NULL);

            HWND hLista = CreateWindowEx(
                WS_EX_CLIENTEDGE, "LISTBOX", "",
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_HASSTRINGS |
                LBS_NOINTEGRALHEIGHT,
                20, 40, 300, 280, hwnd, (HMENU)101, NULL, NULL
            );

            CreateWindow("BUTTON", "Cerrar",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                120, 335, 100, 35, hwnd,
                (HMENU)ID_BTN_GANADORES_CERRAR, NULL, NULL);

            if (cantidad_numeros_ganadores == 0) {
                SendMessage(hLista, LB_ADDSTRING, 0, (LPARAM)"Todavia no hay giros en esta partida.");
            } else {
                for (size_t i = cantidad_numeros_ganadores; i > 0; i--) {
                    char linea[32];
                    snprintf(linea, sizeof(linea), "Giro %lu: %d", (unsigned long)i, numeros_ganadores[i - 1]);
                    SendMessage(hLista, LB_ADDSTRING, 0, (LPARAM)linea);
                }
            }
            break;
        }

        case WM_COMMAND:
            if (LOWORD(wParam) == ID_BTN_GANADORES_CERRAR) {
                DestroyWindow(hwnd);
            }
            break;

        case WM_CLOSE:
            DestroyWindow(hwnd);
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
    const char CLASS_HISTORIAL[] = "ClaseVentanaHistorialRuleta";
    const char CLASS_GANADORES[] = "ClaseVentanaGanadoresRuleta";

    WNDCLASS wc = {0};
    wc.lpfnWndProc   = WindowProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    RegisterClass(&wc);

    WNDCLASS wcHistorial = {0};
    wcHistorial.lpfnWndProc = HistorialProc;
    wcHistorial.hInstance = hInstance;
    wcHistorial.lpszClassName = CLASS_HISTORIAL;
    wcHistorial.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcHistorial.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    RegisterClass(&wcHistorial);

    WNDCLASS wcGanadores = {0};
    wcGanadores.lpfnWndProc = GanadoresProc;
    wcGanadores.hInstance = hInstance;
    wcGanadores.lpszClassName = CLASS_GANADORES;
    wcGanadores.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcGanadores.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    RegisterClass(&wcGanadores);

    HWND hwnd = CreateWindowEx(
        0,
        CLASS_NAME,
        "Ruleta Europea - Interfaz Grafica TPI (Cygwin)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, 
        CW_USEDEFAULT, CW_USEDEFAULT, 1100, 700,
        NULL, NULL, hInstance, NULL
    );

    if (hwnd == NULL) return 0;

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
static void procesar_clic_apuesta(HWND hwnd, LPARAM lParam, int agregar) {
    int xPos = LOWORD(lParam);
    int yPos = HIWORD(lParam);
    int tipo_apuesta_detectada = -1;
    int valor_elegido_detectado = -1;
    const int valor_ficha = 50;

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

    if (tipo_apuesta_detectada == -1 && xPos >= 390 && xPos <= 440 && yPos >= 150 && yPos <= 330) {
        tipo_apuesta_detectada = APUESTA_PLENO;
        valor_elegido_detectado = 0;
    } else if (tipo_apuesta_detectada == -1 && xPos >= 460 && xPos < 460 + (12 * 45) && yPos >= 150 && yPos < 150 + (3 * 55)) {
        int col = (xPos - 460) / 45;
        int fila = (yPos - 150) / 55;
        tipo_apuesta_detectada = APUESTA_PLENO;
        valor_elegido_detectado = (col * 3) + fila + 1;
    } else if (tipo_apuesta_detectada == -1 && yPos >= 335 && yPos <= 375) {
        if (xPos >= 460 && xPos <= 640) { tipo_apuesta_detectada = APUESTA_DOCENA; valor_elegido_detectado = 1; }
        else if (xPos > 640 && xPos <= 820) { tipo_apuesta_detectada = APUESTA_DOCENA; valor_elegido_detectado = 2; }
        else if (xPos > 820 && xPos <= 1000) { tipo_apuesta_detectada = APUESTA_DOCENA; valor_elegido_detectado = 3; }
    } else if (tipo_apuesta_detectada == -1 && yPos >= 380 && yPos <= 420) {
        if (xPos >= 460 && xPos <= 550) { tipo_apuesta_detectada = APUESTA_RANGO; valor_elegido_detectado = 1; }
        else if (xPos > 550 && xPos <= 640) { tipo_apuesta_detectada = APUESTA_PARIDAD; valor_elegido_detectado = PAR; }
        else if (xPos > 640 && xPos <= 730) { tipo_apuesta_detectada = APUESTA_COLOR; valor_elegido_detectado = ROJO; }
        else if (xPos > 730 && xPos <= 820) { tipo_apuesta_detectada = APUESTA_COLOR; valor_elegido_detectado = NEGRO; }
        else if (xPos > 820 && xPos <= 910) { tipo_apuesta_detectada = APUESTA_PARIDAD; valor_elegido_detectado = IMPAR; }
        else if (xPos > 910 && xPos <= 1000) { tipo_apuesta_detectada = APUESTA_RANGO; valor_elegido_detectado = 2; }
    } else if (tipo_apuesta_detectada == -1 && xPos >= 1005 && xPos <= 1055 && yPos >= 150 && yPos <= 330) {
        tipo_apuesta_detectada = APUESTA_COLUMNA;
        valor_elegido_detectado = (yPos - 150) / 60 + 1;
    }

    if (tipo_apuesta_detectada == -1) return;
    TipoApuesta tipo_seleccionado = (TipoApuesta)tipo_apuesta_detectada;

    if (agregar) {
        if (jugador.saldo < valor_ficha) {
            MessageBox(hwnd, "Saldo insuficiente para agregar ficha.", "Atencion", MB_OK | MB_ICONWARNING);
            return;
        }

        Apuesta *temp = realloc(lista_apuestas_actuales, (cantidad_apuestas_actuales + 1) * sizeof(Apuesta));
        if (temp == NULL) return;

        lista_apuestas_actuales = temp;
        lista_apuestas_actuales[cantidad_apuestas_actuales].tipo = tipo_seleccionado;
        lista_apuestas_actuales[cantidad_apuestas_actuales].valor_elegido = valor_elegido_detectado;
        lista_apuestas_actuales[cantidad_apuestas_actuales].monto = valor_ficha;
        cantidad_apuestas_actuales++;
        jugador.saldo -= valor_ficha;
    } else {
        size_t indice = cantidad_apuestas_actuales;
        while (indice > 0) {
            indice--;
            if (lista_apuestas_actuales[indice].tipo == tipo_seleccionado &&
                lista_apuestas_actuales[indice].valor_elegido == valor_elegido_detectado) {
                break;
            }
        }
        if (cantidad_apuestas_actuales == 0 ||
            lista_apuestas_actuales[indice].tipo != tipo_seleccionado ||
            lista_apuestas_actuales[indice].valor_elegido != valor_elegido_detectado) {
            return;
        }

        int reintegro = lista_apuestas_actuales[indice].monto;
        if (indice + 1 < cantidad_apuestas_actuales) {
            memmove(&lista_apuestas_actuales[indice], &lista_apuestas_actuales[indice + 1],
                    (cantidad_apuestas_actuales - indice - 1) * sizeof(Apuesta));
        }
        cantidad_apuestas_actuales--;
        if (cantidad_apuestas_actuales == 0) {
            free(lista_apuestas_actuales);
            lista_apuestas_actuales = NULL;
        }

        long long saldo_actualizado = (long long)jugador.saldo + reintegro;
        jugador.saldo = saldo_actualizado > INT_MAX ? INT_MAX : (int)saldo_actualizado;
    }

    char buffer_s[64];
    sprintf(buffer_s, "Saldo: $%d", jugador.saldo);
    SetWindowText(hStaticSaldo, buffer_s);

    RECT rcActualizar = {20, 80, 1060, 660};
    InvalidateRect(hwnd, &rcActualizar, FALSE);
}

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
        if (lista_apuestas_actuales[i].tipo == tipo && lista_apuestas_actuales[i].valor_elegido == valor) {
            cantidad++;
        }
    }
    return cantidad;
}

static int contar_apuestas_especiales_en_numero(int numero) {
    int cantidad = 0;
    for (size_t i = 0; i < cantidad_apuestas_actuales; i++) {
        Apuesta ap = lista_apuestas_actuales[i];
        switch (ap.tipo) {
            case APUESTA_SEMIPLENO: {
                int primero = ap.valor_elegido / 100;
                int segundo = ap.valor_elegido % 100;
                if (numero == primero || numero == segundo) cantidad++;
                break;
            }
            case APUESTA_CALLE: {
                if (ap.valor_elegido >= 1 && ap.valor_elegido <= 12) {
                    int primero = (ap.valor_elegido - 1) * 3 + 1;
                    if (numero == primero || numero == primero + 1 || numero == primero + 2) cantidad++;
                }
                break;
            }
            case APUESTA_CUADRO: {
                int primero = ap.valor_elegido;
                if (primero >= 1 && primero <= 32 && primero % 3 != 0 &&
                    (numero == primero || numero == primero + 1 || numero == primero + 3 || numero == primero + 4)) cantidad++;
                break;
            }
            case APUESTA_SEISENA: {
                int primero = ap.valor_elegido;
                if (primero >= 1 && primero <= 31 && primero % 3 != 0 && numero >= primero && numero <= primero + 5) cantidad++;
                break;
            }
            case APUESTA_VECINOS_CERO: {
                static const int numeros[] = {22, 18, 29, 7, 28, 12, 35, 3, 26, 0, 32, 15, 19, 4, 21, 2, 25};
                for (size_t n = 0; n < sizeof(numeros)/sizeof(numeros[0]); n++) {
                    if (numero == numeros[n]) { cantidad++; break; }
                }
                break;
            }
            case APUESTA_TERCIOS_CILINDRO: {
                static const int numeros[] = {27, 13, 36, 11, 30, 8, 23, 10, 5, 24, 16, 33};
                for (size_t n = 0; n < sizeof(numeros)/sizeof(numeros[0]); n++) {
                    if (numero == numeros[n]) { cantidad++; break; }
                }
                break;
            }
            case APUESTA_HUERFANOS: {
                static const int numeros[] = {17, 34, 6, 1, 20, 14, 31, 9};
                for (size_t n = 0; n < sizeof(numeros)/sizeof(numeros[0]); n++) {
                    if (numero == numeros[n]) { cantidad++; break; }
                }
                break;
            }
            default: break;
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

static int registrar_numero_ganador(int numero) {
    if (numero < 0 || numero > 36 || cantidad_numeros_ganadores >= (size_t)-1 / sizeof(*numeros_ganadores)) return 1;
    int *temp = realloc(numeros_ganadores, (cantidad_numeros_ganadores + 1) * sizeof(*numeros_ganadores));
    if (temp == NULL) return 1;
    numeros_ganadores = temp;
    numeros_ganadores[cantidad_numeros_ganadores++] = numero;
    return 0;
}

static COLORREF obtener_color_ruleta_grafica(int numero) {
    if (numero == 0) return RGB(0, 128, 0); 
    int rojos[] = {1, 3, 5, 7, 9, 12, 14, 16, 18, 19, 21, 23, 25, 27, 30, 32, 34, 36};
    for (int i = 0; i < 18; i++) {
        if (rojos[i] == numero) return RGB(180, 0, 0); 
    }
    return RGB(20, 20, 20); 
}