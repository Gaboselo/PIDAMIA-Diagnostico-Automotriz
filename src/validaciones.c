#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "validaciones.h"

void limpiar_buffer(void) {
    int caracter;
    while ((caracter = getchar()) != '\n' && caracter != EOF) {
        /* descartar caracteres residuales */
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

int leer_entero_rango(const char *mensaje, int min, int max) {
    char texto[100];
    char *fin;
    long valor;

    while (1) {
        printf("%s", mensaje);
        if (fgets(texto, sizeof(texto), stdin) == NULL) {
            continue;
        }

        texto[strcspn(texto, "\n")] = '\0';

        if (texto[0] == '\0') {
            printf("  [Error] No puede dejar el campo vacio.\n");
            continue;
        }

        valor = strtol(texto, &fin, 10);

        if (*fin != '\0') {
            printf("  [Error] Ingrese solo numeros enteros validos.\n");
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
    char texto[100];
    char *fin;
    float valor;

    while (1) {
        printf("%s", mensaje);
        if (fgets(texto, sizeof(texto), stdin) == NULL) {
            continue;
        }

        texto[strcspn(texto, "\n")] = '\0';

        if (texto[0] == '\0') {
            printf("  [Error] No puede dejar el campo vacio.\n");
            continue;
        }

        valor = strtof(texto, &fin);

        if (*fin != '\0') {
            printf("  [Error] Ingrese un numero decimal valido (use punto).\n");
            continue;
        }
        if (valor < min || valor > max) {
            printf("  [Error] El valor debe estar entre %.2f y %.2f.\n", min, max);
            continue;
        }
        return valor;
    }
}

void leer_cadena_segura(const char *mensaje, char *destino, int tam_max) {
    int i, solo_espacios, tiene_pipe;

    while (1) {
        printf("%s", mensaje);
        if (fgets(destino, tam_max, stdin) == NULL) {
            continue;
        }

        if (strchr(destino, '\n') == NULL) {
            limpiar_buffer();
        } else {
            destino[strcspn(destino, "\n")] = '\0';
        }

        solo_espacios = 1;
        tiene_pipe = 0;

        for (i = 0; destino[i] != '\0'; i++) {
            if (!isspace((unsigned char)destino[i])) {
                solo_espacios = 0;
            }
            if (destino[i] == '|') {
                tiene_pipe = 1;
            }
        }

        if (solo_espacios) {
            printf("  [Error] El campo no puede estar vacio.\n");
            continue;
        }
        if (tiene_pipe) {
            printf("  [Error] El caracter '|' no esta permitido.\n");
            continue;
        }
        return;
    }
}

int leer_confirmacion(const char *mensaje) {
    char texto[20];
    char respuesta;

    while (1) {
        printf("%s (S/N): ", mensaje);
        if (fgets(texto, sizeof(texto), stdin) == NULL) {
            continue;
        }

        respuesta = (char)toupper((unsigned char)texto[0]);
        if ((respuesta == 'S' || respuesta == 'N') && (texto[1] == '\n' || texto[1] == '\0')) {
            return (respuesta == 'S') ? 1 : 0;
        }

        printf("  [Error] Responda unicamente con S o N.\n");
    }
}