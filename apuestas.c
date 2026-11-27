#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include "apuestas.h"
#include "utilidades.h"

static const char *nombre_color(ColorRuleta color) {
    switch (color) {
        case VERDE:
            return "Verde";
        case ROJO:
            return "Rojo";
        case NEGRO:
            return "Negro";
        default:
            return "Desconocido";
    }
}

static const char *nombre_paridad(ParidadRuleta paridad) {
    switch (paridad) {
        case NINGUNA_PARIDAD:
            return "Sin paridad";
        case PAR:
            return "Par";
        case IMPAR:
            return "Impar";
        default:
            return "Desconocida";
    }
}

typedef struct {
    int numerador;
    int denominador;
} Multiplicador;

static const Multiplicador REGLAS_PAGO[TOTAL_TIPOS_APUESTA] = {
    [APUESTA_PLENO]   = { 36, 1 }, // 35 a 1
    [APUESTA_COLOR]   = {  2, 1 }, // 1 a 1
    [APUESTA_PARIDAD] = {  2, 1 }, // 1 a 1
    [APUESTA_RANGO]   = {  2, 1 }, // 1 a 1 (1-18 / 19-36)
    [APUESTA_DOCENA]  = {  3, 1 }, // 2 a 1
    [APUESTA_COLUMNA] = {  3, 1 }, // 2 a 1
    [APUESTA_SEMIPLENO] = { 18, 1 }, // 17 a 1
    [APUESTA_CALLE] = { 12, 1 }, // 11 a 1
    [APUESTA_CUADRO] = { 9, 1 }, // 8 a 1
    [APUESTA_SEISENA] = { 6, 1 }, // 5 a 1
    [APUESTA_VECINOS_CERO] = { 0, 1 }, // Se resuelve como apuestas compuestas
    [APUESTA_TERCIOS_CILINDRO] = { 0, 1 },
    [APUESTA_HUERFANOS] = { 0, 1 }
};

static int mostrar_datos_ruleta(void) {
    printf("\n================ NUMEROS DE LA RULETA ================\n");
    printf("%-8s %-10s %-10s\n", "Numero", "Color", "Paridad");
    printf("------------------------------------------------------\n");

    for (int numero = 0; numero < MAX_NUM_RULETA; numero++) {
        const CasillaRuleta *casilla = obtener_propiedad_casilla(numero);
        if (casilla == NULL) {
            return 0;
        }

        printf("%-8d %-10s %s\n", casilla->numero, nombre_color(casilla->color), nombre_paridad(casilla->paridad));
    }

    return 1;
}

static int leer_entero(const char *mensaje, int *valor) {
    printf("%s", mensaje);
    if (scanf("%d", valor) != 1) {
        limpiar_buffer_entrada();
        return 0;
    }
    limpiar_buffer_entrada();
    return 1;
}

int realizar_apuestas(Jugador *jugador, Apuesta **apuestas, size_t *cantidad) {
    Apuesta *lista_apuestas = NULL;
    size_t cantidad_apuestas = 0;
    int saldo_restante;
    int continuar = 1;

    if (jugador == NULL || apuestas == NULL || cantidad == NULL) {
        printf("ERROR: Los datos del jugador o de las apuestas no son válidos.\n");
        return 0;
    }

    *apuestas = NULL;
    *cantidad = 0;

    printf("\n=================================================\n");
    printf("  SECCION DE APUESTAS\n");
    printf("=================================================\n");
    printf("Tu saldo actual es: $%d\n", jugador->saldo);

    if (jugador->saldo <= 0) {
        printf("ERROR: No tienes saldo suficiente para realizar apuestas.\n");
        return 0;
    }

    if (!mostrar_datos_ruleta()) {
        return 0;
    }

    printf("\nCarga una o varias apuestas antes de realizar el giro.\n");
    printf("Cuando termines, el programa resolvera todas juntas.\n");
    saldo_restante = jugador->saldo;

    while (continuar) {
        Apuesta nueva_apuesta;
        int opcion_tipo;

        printf("\nSaldo disponible para apostar: $%d\n", saldo_restante);
        if (!leer_entero("Ingrese el monto de esta apuesta: ", &nueva_apuesta.monto)) {
            printf("ERROR: Monto inválido.\n");
            free(lista_apuestas);
            return 0;
        }
        if (nueva_apuesta.monto <= 0 || nueva_apuesta.monto > saldo_restante) {
            printf("ERROR: El monto debe ser positivo y no superar el saldo disponible.\n");
            free(lista_apuestas);
            return 0;
        }

        printf("\nSeleccione el tipo de apuesta:\n");
        printf("0. Pleno (número individual del 0 al 36)\n");
        printf("1. Color (1: Rojo, 2: Negro)\n");
        printf("2. Paridad (1: Par, 2: Impar)\n");
        printf("3. Falta / Pasa (1: 1-18, 2: 19-36)\n");
        printf("4. Docena (1: 1ª [1-12], 2: 2ª [13-24], 3: 3ª [25-36])\n");
        printf("5. Columna (1: 1ª columna, 2: 2ª columna, 3: 3ª columna)\n");
        printf("6. Semipleno / Caballo (dos números adyacentes)\n");
        printf("7. Calle / Transversal (tres números de una fila)\n");
        printf("8. Cuadro / Esquina (cuatro números)\n");
        printf("9. Seisena / Línea (seis números)\n");
        printf("10. Vecinos del cero\n");
        printf("11. Tercios del cilindro\n");
        printf("12. Huérfanos\n");
        
        if (!leer_entero("Opción: ", &opcion_tipo)) {
            printf("ERROR: Tipo de apuesta inválido.\n");
            free(lista_apuestas);
            return 0;
        }

        switch (opcion_tipo) {
            case 0:
                nueva_apuesta.tipo = APUESTA_PLENO;
                if (!leer_entero("Ingrese el número (0 a 36): ",
                                 &nueva_apuesta.valor_elegido) ||
                    nueva_apuesta.valor_elegido < 0 ||
                    nueva_apuesta.valor_elegido > 36) {
                    printf("ERROR: Número de ruleta inválido; debe estar entre 0 y 36.\n");
                    free(lista_apuestas);
                    return 0;
                }
                break;

            case 1:
                nueva_apuesta.tipo = APUESTA_COLOR;
                if (!leer_entero("Elija color (1: Rojo, 2: Negro): ",&nueva_apuesta.valor_elegido) ||
                    (nueva_apuesta.valor_elegido != ROJO && nueva_apuesta.valor_elegido != NEGRO)) {
                    printf("ERROR: El color debe ser 1 (rojo) o 2 (negro).\n");
                    free(lista_apuestas);
                    return 0;
                }
                break;

            case 2:
                nueva_apuesta.tipo = APUESTA_PARIDAD;
                if (!leer_entero("Elija paridad (1: Par, 2: Impar): ",&nueva_apuesta.valor_elegido) ||
                    (nueva_apuesta.valor_elegido != PAR && nueva_apuesta.valor_elegido != IMPAR)) {
                    printf("ERROR: La paridad debe ser 1 (par) o 2 (impar).\n");
                    free(lista_apuestas);
                    return 0;
                }
                break;

            case 3:
                nueva_apuesta.tipo = APUESTA_RANGO;
                if (!leer_entero("Elija rango (1: 1-18, 2: 19-36): ", &nueva_apuesta.valor_elegido) ||
                    (nueva_apuesta.valor_elegido != 1 && nueva_apuesta.valor_elegido != 2)) {
                    printf("ERROR: El rango debe ser 1 (1-18) o 2 (19-36).\n");
                    free(lista_apuestas);
                    return 0;
                }
                break;

            case 4:
                nueva_apuesta.tipo = APUESTA_DOCENA;
                if (!leer_entero("Elija docena (1: 1ª [1-12], 2: 2ª [13-24], 3: 3ª [25-36]): ",&nueva_apuesta.valor_elegido) ||
                    (nueva_apuesta.valor_elegido < 1 || nueva_apuesta.valor_elegido > 3)) {
                    printf("ERROR: La docena debe ser 1, 2 o 3.\n");
                    free(lista_apuestas);
                    return 0;
                }
                break;

            case 5:
                nueva_apuesta.tipo = APUESTA_COLUMNA;
                if (!leer_entero("Elija columna (1: 1ª columna, 2: 2ª columna, 3: 3ª columna): ",&nueva_apuesta.valor_elegido) ||
                    (nueva_apuesta.valor_elegido < 1 || nueva_apuesta.valor_elegido > 3)) {
                    printf("ERROR: La columna debe ser 1, 2 o 3.\n");
                    free(lista_apuestas);
                    return 0;
                }
                break;

            case 6: {
                int primero;
                int segundo;
                nueva_apuesta.tipo = APUESTA_SEMIPLENO;
                if (!leer_entero("Ingrese el primer número (0 a 36): ", &primero) ||
                    primero < 0 || primero > 36 ||
                    !leer_entero("Ingrese el segundo número adyacente (0 a 36): ", &segundo) ||
                    segundo < 0 || segundo > 36 ||
                    !((primero == 0 && (segundo == 1 || segundo == 2 || segundo == 3)) ||
                      (segundo == 0 && (primero == 1 || primero == 2 || primero == 3)) ||
                      (primero != 0 && segundo != 0 &&
                       (primero - segundo == 1 || segundo - primero == 1 ||
                        primero - segundo == 3 || segundo - primero == 3)))) {
                    printf("ERROR: El semipleno debe usar dos números adyacentes.\n");
                    free(lista_apuestas);
                    return 0;
                }
                nueva_apuesta.valor_elegido = (primero < segundo)
                    ? primero * 100 + segundo
                    : segundo * 100 + primero;
                break;
            }

            case 7:
                nueva_apuesta.tipo = APUESTA_CALLE;
                if (!leer_entero("Elija calle/fila (1 a 12): ", &nueva_apuesta.valor_elegido) ||
                    nueva_apuesta.valor_elegido < 1 || nueva_apuesta.valor_elegido > 12) {
                    printf("ERROR: La calle debe estar entre 1 y 12.\n");
                    free(lista_apuestas);
                    return 0;
                }
                break;

            case 8:
                nueva_apuesta.tipo = APUESTA_CUADRO;
                if (!leer_entero("Ingrese el número superior izquierdo del cuadro (1 a 32): ",
                                 &nueva_apuesta.valor_elegido) ||
                    nueva_apuesta.valor_elegido < 1 || nueva_apuesta.valor_elegido > 32 ||
                    nueva_apuesta.valor_elegido % 3 == 0) {
                    printf("ERROR: El cuadro debe ser válido dentro de la cuadrícula 1-36.\n");
                    free(lista_apuestas);
                    return 0;
                }
                break;

            case 9:
                nueva_apuesta.tipo = APUESTA_SEISENA;
                if (!leer_entero("Elija seisena/fila inicial (1 a 31): ", &nueva_apuesta.valor_elegido) ||
                    nueva_apuesta.valor_elegido < 1 || nueva_apuesta.valor_elegido > 31 ||
                    nueva_apuesta.valor_elegido % 3 == 0) {
                    printf("ERROR: La seisena debe estar entre 1 y 31 y ser válida.\n");
                    free(lista_apuestas);
                    return 0;
                }
                break;

            case 10:
                nueva_apuesta.tipo = APUESTA_VECINOS_CERO;
                nueva_apuesta.valor_elegido = 1;
                break;

            case 11:
                nueva_apuesta.tipo = APUESTA_TERCIOS_CILINDRO;
                nueva_apuesta.valor_elegido = 1;
                break;

            case 12:
                nueva_apuesta.tipo = APUESTA_HUERFANOS;
                nueva_apuesta.valor_elegido = 1;
                break;

            default:
                printf("ERROR: Tipo de apuesta desconocido.\n");
                free(lista_apuestas);
                return 0;
        }

        Multiplicador regla = REGLAS_PAGO[nueva_apuesta.tipo];
        if (nueva_apuesta.monto > INT_MAX / regla.numerador) {
            printf("ERROR: El monto es demasiado alto para calcular el premio.\n");
            free(lista_apuestas);
            return 0;
        }

        if (cantidad_apuestas >= (size_t)-1 / sizeof(*lista_apuestas)) {
            fprintf(stderr, "ERROR: Se alcanzó el límite de apuestas.\n");
            free(lista_apuestas);
            return 0;
        }

        Apuesta *nueva_lista = realloc(lista_apuestas, (cantidad_apuestas + 1) * sizeof(*lista_apuestas));
        if (nueva_lista == NULL) {
            fprintf(stderr, "ERROR: No hay memoria para guardar otra apuesta.\n");
            free(lista_apuestas);
            return 0;
        }
        lista_apuestas = nueva_lista;
        lista_apuestas[cantidad_apuestas++] = nueva_apuesta;
        saldo_restante -= nueva_apuesta.monto;

        if (saldo_restante == 0) {
            printf("Ya no quedan fichas disponibles para agregar apuestas.\n");
            break;
        }

        do {
            if (!leer_entero("¿Queres agregar otra apuesta antes del giro? (1: Sí, 0: No): ", &continuar)) {
                printf("ERROR: Respuesta inválida.\n");
                free(lista_apuestas);
                return 0;
            }
            if (continuar != 0 && continuar != 1) {
                printf("Ingresa 1 para agregar otra apuesta o 0 para terminar.\n");
            }
        } while (continuar != 0 && continuar != 1);
    }

    jugador->saldo = saldo_restante;
    *apuestas = lista_apuestas;
    *cantidad = cantidad_apuestas;
    printf("\nSe cargaron %lu apuesta(s). Ahora se puede realizar un único giro.\n", (unsigned long)cantidad_apuestas);
    return 1;
}

static int calcular_retorno(TipoApuesta tipo, int monto) { //Calcular monto según apuesta y su multiplicador.
    Multiplicador regla = REGLAS_PAGO[tipo];
    return (monto * regla.numerador) / regla.denominador;
}

static int numero_en_lista(int numero, const int *lista, size_t cantidad) {
    for (size_t i = 0; i < cantidad; i++) {
        if (lista[i] == numero) {
            return 1;
        }
    }
    return 0;
}

int evaluar_ganancia(Apuesta apuesta, const CasillaRuleta *casilla_ganadora) {
    int ganancia = 0;

    //Validación nulidad y montos positivos
    if (casilla_ganadora == NULL || apuesta.monto <= 0) { 
        fprintf(stderr, "ERROR: Apuesta o casilla ganadora no válida.\n");
        return 0;
    }

    //Validación del tipo de apuesta
    if (apuesta.tipo < 0 || apuesta.tipo >= TOTAL_TIPOS_APUESTA) {
        fprintf(stderr, "ERROR: Tipo de apuesta desconocido.\n");
        return 0;
    }

    //Validación monto
    Multiplicador regla = REGLAS_PAGO[apuesta.tipo];
    if ((apuesta.tipo == APUESTA_VECINOS_CERO ||
         apuesta.tipo == APUESTA_TERCIOS_CILINDRO ||
         apuesta.tipo == APUESTA_HUERFANOS) &&
        apuesta.monto > INT_MAX / 2) {
        fprintf(stderr, "ERROR: El monto es demasiado alto y provocaría desbordamiento.\n");
        return 0;
    }
    if (regla.numerador > 0 && apuesta.monto > INT_MAX / regla.numerador) {
        fprintf(stderr, "ERROR: El monto es demasiado alto y provocaría desbordamiento.\n");
        return 0;
    }

    switch (apuesta.tipo) {
        case APUESTA_PLENO:
            if (apuesta.valor_elegido < 0 || apuesta.valor_elegido > 36) {
                fprintf(stderr, "ERROR: Apuesta a pleno fuera de rango.\n");
                return 0;
            }
            if (casilla_ganadora->numero == apuesta.valor_elegido) {
                ganancia = calcular_retorno(apuesta.tipo, apuesta.monto); // Pago 35 a 1 + recupera lo apostado
            }
            break;

        case APUESTA_COLOR:
            if (apuesta.valor_elegido != ROJO && apuesta.valor_elegido != NEGRO) {
                fprintf(stderr, "ERROR: Color de apuesta no válido.\n");
                return 0;
            }
            // En ruleta.h: VERDE = 0, ROJO = 1, NEGRO = 2
            if ((int)casilla_ganadora->color == apuesta.valor_elegido) {
                ganancia = calcular_retorno(apuesta.tipo, apuesta.monto); // Pago 1 a 1 + recupera
            }
            break;

        case APUESTA_PARIDAD:
            if (apuesta.valor_elegido != PAR && apuesta.valor_elegido != IMPAR) {
                fprintf(stderr, "ERROR: Paridad de apuesta no válida.\n");
                return 0;
            }
            // En ruleta.h: NINGUNA = 0, PAR = 1, IMPAR = 2
            if ((int)casilla_ganadora->paridad == apuesta.valor_elegido) {
                ganancia = calcular_retorno(apuesta.tipo, apuesta.monto); // Pago 1 a 1 + recupera
            }
            break;

        case APUESTA_RANGO:
            if (apuesta.valor_elegido != 1 && apuesta.valor_elegido != 2) {
                fprintf(stderr, "ERROR: Rango de apuesta no válido.\n");
                return 0;
            }
            // 1: 1 a 18, 2: 19 a 36
            if (casilla_ganadora->numero >= 1 && casilla_ganadora->numero <= 18 && apuesta.valor_elegido == 1) {
                ganancia = calcular_retorno(apuesta.tipo, apuesta.monto);
            } else if (casilla_ganadora->numero >= 19 && casilla_ganadora->numero <= 36 && apuesta.valor_elegido == 2) {
                ganancia = calcular_retorno(apuesta.tipo, apuesta.monto);
            }
            break;

        case APUESTA_DOCENA:
            if (apuesta.valor_elegido < 1 || apuesta.valor_elegido > 3) {
                fprintf(stderr, "ERROR: Docena de apuesta no válida.\n");
                return 0;
            }
            if (casilla_ganadora->docena == apuesta.valor_elegido) {
                ganancia = calcular_retorno(apuesta.tipo, apuesta.monto); // Pago 2 a 1 + recupera
            }
            break;

        case APUESTA_COLUMNA:
            if (apuesta.valor_elegido < 1 || apuesta.valor_elegido > 3) {
                fprintf(stderr, "ERROR: Columna de apuesta no válida.\n");
                return 0;
            }
            if (casilla_ganadora->columna == apuesta.valor_elegido) {
                ganancia = calcular_retorno(apuesta.tipo, apuesta.monto); // Pago 2 a 1 + recupera 
            }
            break;

        case APUESTA_SEMIPLENO: {
            int primero = apuesta.valor_elegido / 100;
            int segundo = apuesta.valor_elegido % 100;
            if (primero < 0 || primero > 36 || segundo < 0 || segundo > 36 ||
                !((primero == 0 && (segundo == 1 || segundo == 2 || segundo == 3)) ||
                  (segundo == 0 && (primero == 1 || primero == 2 || primero == 3)) ||
                  (primero != 0 && segundo != 0 &&
                   (primero - segundo == 1 || segundo - primero == 1 ||
                    primero - segundo == 3 || segundo - primero == 3)))) {
                fprintf(stderr, "ERROR: Semipleno de apuesta no válido.\n");
                return 0;
            }
            if (casilla_ganadora->numero == primero || casilla_ganadora->numero == segundo) {
                ganancia = calcular_retorno(apuesta.tipo, apuesta.monto);
            }
            break;
        }

        case APUESTA_CALLE: {
            if (apuesta.valor_elegido < 1 || apuesta.valor_elegido > 12) {
                fprintf(stderr, "ERROR: Calle de apuesta no válida.\n");
                return 0;
            }
            int primero = (apuesta.valor_elegido - 1) * 3 + 1;
            if (casilla_ganadora->numero == primero ||
                casilla_ganadora->numero == primero + 1 ||
                casilla_ganadora->numero == primero + 2) {
                ganancia = calcular_retorno(apuesta.tipo, apuesta.monto);
            }
            break;
        }

        case APUESTA_CUADRO: {
            int primero = apuesta.valor_elegido;
            if (primero < 1 || primero > 32 || primero % 3 == 0) {
                fprintf(stderr, "ERROR: Cuadro de apuesta no válido.\n");
                return 0;
            }
            if (casilla_ganadora->numero == primero ||
                casilla_ganadora->numero == primero + 1 ||
                casilla_ganadora->numero == primero + 3 ||
                casilla_ganadora->numero == primero + 4) {
                ganancia = calcular_retorno(apuesta.tipo, apuesta.monto);
            }
            break;
        }

        case APUESTA_SEISENA: {
            int primero = apuesta.valor_elegido;
            if (primero < 1 || primero > 31 || primero % 3 == 0) {
                fprintf(stderr, "ERROR: Seisena de apuesta no válida.\n");
                return 0;
            }
            for (int offset = 0; offset < 6; offset++) {
                if (casilla_ganadora->numero == primero + offset) {
                    ganancia = calcular_retorno(apuesta.tipo, apuesta.monto);
                    break;
                }
            }
            break;
        }

        case APUESTA_VECINOS_CERO: {
            static const int numeros[] = {
                22, 18, 29, 7, 28, 12, 35, 3, 26, 0,
                32, 15, 19, 4, 21, 2, 25
            };
            if (numero_en_lista(casilla_ganadora->numero, numeros,
                                sizeof(numeros) / sizeof(numeros[0]))) {
                ganancia = apuesta.monto * 2;
            }
            break;
        }

        case APUESTA_TERCIOS_CILINDRO: {
            static const int numeros[] = {
                27, 13, 36, 11, 30, 8, 23, 10, 5, 24, 16, 33
            };
            if (numero_en_lista(casilla_ganadora->numero, numeros,
                                sizeof(numeros) / sizeof(numeros[0]))) {
                ganancia = apuesta.monto * 2;
            }
            break;
        }

        case APUESTA_HUERFANOS: {
            static const int numeros[] = {
                17, 34, 6, 1, 20, 14, 31, 9
            };
            if (numero_en_lista(casilla_ganadora->numero, numeros,
                                sizeof(numeros) / sizeof(numeros[0]))) {
                ganancia = apuesta.monto * 2;
            }
            break;
        }

        default:
            return 0;
    }

    return ganancia;
}