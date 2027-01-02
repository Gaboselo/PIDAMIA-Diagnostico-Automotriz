#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifdef _WIN32
#include <conio.h>
#endif
#include "validaciones.h"

void limpiar_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}

void pausar_consola(void) {
    printf("\nPresione ENTER para continuar...");
    getchar();
}

void limpiar_pantalla(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void recortar_espacios(char *texto) {
    int ini = 0, fin, k = 0;

    if (texto == NULL) {
        return;
    }

    while (texto[ini] == ' ' || texto[ini] == '\t' || texto[ini] == '\r' || texto[ini] == '\n') {
        ini++;
    }

    fin = (int)strlen(texto) - 1;
    while (fin >= ini && (texto[fin] == ' ' || texto[fin] == '\t' || texto[fin] == '\r' || texto[fin] == '\n')) {
        fin--;
    }

    while (ini <= fin) {
        texto[k] = texto[ini];
        k++;
        ini++;
    }
    texto[k] = '\0';
}

/* Reglas ASCII por modo (cero else if) */
static int tecla_valida(int tecla, int tipo, int k, int tiene_punto) {
    int es_digito = (tecla >= 48 && tecla <= 57);
    int es_mayus  = (tecla >= 65 && tecla <= 90);
    int es_minus  = (tecla >= 97 && tecla <= 122);
    int es_letra  = (es_mayus || es_minus);
    int es_esp    = (tecla == 32);

    if (tipo == TIPO_ENTERO) {
        if (es_digito) {
            return 1;
        }
        if (tecla == 45 && k == 0) {
            return 1;
        }
        return 0;
    }

    if (tipo == TIPO_LETRAS) {
        if (es_letra) {
            return 1;
        }
        if ((es_esp || tecla == 45 || tecla == 46) && k > 0) {
            return 1;
        }
        return 0;
    }

    if (tipo == TIPO_SN) {
        if (k == 0 && (tecla == 78 || tecla == 83 || tecla == 110 || tecla == 115)) {
            return 1;
        }
        return 0;
    }

    if (tipo == TIPO_DECIMAL) {
        if (es_digito) {
            return 1;
        }
        if (tecla == 46 && !tiene_punto && k > 0) {
            return 1;
        }
        return 0;
    }

    if (tipo == TIPO_ALFANUM) {
        if (es_letra || es_digito) {
            return 1;
        }
        if ((es_esp || tecla == 45 || tecla == 46) && k > 0) {
            return 1;
        }
        return 0;
    }

    if (tipo == TIPO_TEXTO) {
        if (tecla < 32 || tecla > 126) {
            return 0;
        }
        if (tecla == '|' || tecla == '<' || tecla == '>' || tecla == ':' ||
            tecla == '"' || tecla == '?' || tecla == '*') {
            return 0;
        }
        if (es_esp && k == 0) {
            return 0;
        }
        return 1;
    }

    return 0;
}

int texto_valido(const char *texto, int tipo) {
    int k = 0;
    int tiene_punto = 0;
    int tiene_visible = 0;
    int c;

    if (texto == NULL || texto[0] == '\0') {
        return 0;
    }

    while (texto[k] != '\0') {
        c = (unsigned char)texto[k];
        if (!tecla_valida(c, tipo, k, tiene_punto)) {
            return 0;
        }
        if (c == '.') {
            tiene_punto = 1;
        }
        if (c != ' ') {
            tiene_visible = 1;
        }
        k++;
    }

    if (!tiene_visible) {
        return 0;
    }
    if (tipo == TIPO_ENTERO && k == 1 && texto[0] == '-') {
        return 0;
    }
    if (tipo == TIPO_DECIMAL && texto[k - 1] == '.') {
        return 0;
    }
    return 1;
}

void leer(char destino[], int max, int tipo, const char *mensaje) {
    if (destino == NULL || max <= 0) {
        return;
    }

#ifdef _WIN32
    {
        int k = 0;
        int tiene_punto = 0;
        int tecla;
        int valida;

        printf("%s", mensaje);

        while (1) {
            tecla = getch();

            /* Teclas especiales (flechas, F1..F12) devuelven 0 o 224 y un segundo codigo */
            if (tecla == 0 || tecla == 224) {
                getch();
                continue;
            }

            if (tecla == 8) { /* backspace */
                if (k > 0) {
                    --k;
                    if (destino[k] == '.') {
                        tiene_punto = 0;
                    }
                    printf("\b \b");
                }
                continue;
            }

            if (tecla == 13) { /* enter */
                if (k == 0) {
                    printf("\n  [Error] Debe escribir el dato antes de presionar Enter.\n%s", mensaje);
                    continue;
                }
                if (tipo == TIPO_ENTERO && k == 1 && destino[0] == '-') {
                    printf("\n  [Error] Complete el numero entero.\n%s", mensaje);
                    k = 0;
                    continue;
                }
                destino[k] = '\0';
                recortar_espacios(destino);
                if (destino[0] == '\0') {
                    printf("\n  [Error] El campo no puede quedar vacio.\n%s", mensaje);
                    k = 0;
                    tiene_punto = 0;
                    continue;
                }
                printf("\n");
                break;
            }

            if (k < max) {
                valida = tecla_valida(tecla, tipo, k, tiene_punto);
                if (valida != 0) {
                    destino[k] = (char)tecla;
                    if (tecla == '.') {
                        tiene_punto = 1;
                    }
                    printf("%c", tecla);
                    ++k;
                }
            }
        }
    }
#else
    {
        char linea[256];
        int limite = max;
        if (limite > 255) {
            limite = 255;
        }

        while (1) {
            printf("%s", mensaje);
            if (fgets(linea, sizeof(linea), stdin) == NULL) {
                destino[0] = '\0';
                return;
            }
            if (strchr(linea, '\n') == NULL) {
                limpiar_buffer();
            }
            recortar_espacios(linea);

            if ((int)strlen(linea) > limite) {
                linea[limite] = '\0';
            }

            if (texto_valido(linea, tipo)) {
                strcpy(destino, linea);
                return;
            }
            printf("  [Error] Formato invalido. Intente de nuevo.\n");
        }
    }
#endif
}

int leer_entero_rango(const char *mensaje, int min, int max) {
    char texto[32];
    char *fin;
    long valor;

    while (1) {
        leer(texto, 12, TIPO_ENTERO, mensaje);
        valor = strtol(texto, &fin, 10);

        if (*fin != '\0') {
            printf("  [Error] Ingrese solo numeros enteros.\n");
            continue;
        }
        if (valor < min || valor > max) {
            printf("  [Error] El valor debe estar entre %d y %d.\n", min, max);
            continue;
        }
        return (int)valor;
    }
}

float leer_flotante_rango(const char *mensaje, float min, float max) {
    char texto[32];
    char *fin;
    float valor;

    while (1) {
        leer(texto, 16, TIPO_DECIMAL, mensaje);
        valor = strtof(texto, &fin);

        if (*fin != '\0' || isnan(valor) || isinf(valor)) {
            printf("  [Error] Ingrese un decimal valido (use punto).\n");
            continue;
        }
        if (valor < min || valor > max) {
            printf("  [Error] El valor debe estar entre %.2f y %.2f.\n", min, max);
            continue;
        }
        return valor;
    }
}

void leer_texto_tipo(const char *mensaje, char *destino, int tam_max, int tipo) {
    if (destino == NULL || tam_max <= 1) {
        return;
    }
    leer(destino, tam_max - 1, tipo, mensaje);
}

void leer_cadena_segura(const char *mensaje, char *destino, int tam_max) {
    leer_texto_tipo(mensaje, destino, tam_max, TIPO_TEXTO);
}

int leer_confirmacion(const char *mensaje) {
    char texto[4];
    char pregunta[200];

    snprintf(pregunta, sizeof(pregunta), "%s (S/N): ", mensaje);
    leer(texto, 1, TIPO_SN, pregunta);

    if (texto[0] == 'S' || texto[0] == 's') {
        return 1;
    }
    return 0;
}