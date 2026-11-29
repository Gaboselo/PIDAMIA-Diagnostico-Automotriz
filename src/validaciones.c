#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "validaciones.h"

void limpiar_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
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
    char buffer[100];
    char *fin;
    long valor;

    while (1) {
        printf("%s", mensaje);
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
            continue;
        }

        /* Eliminar salto de linea */
        buffer[strcspn(buffer, "\n")] = '\0';

        if (buffer[0] == '\0') {
            printf("  [Error] No puede dejar el campo vacio.\n");
            continue;
        }

        valor = strtol(buffer, &fin, 10);

        /* Verificar que toda la entrada sea numerica y este en rango */
        if (*fin != '\0') {
            printf("  [Error] Ingrese solo numeros enteros validos.\n");
        } else if (valor < min || valor > max) {
            printf("  [Error] El valor debe estar entre %d y %d.\n", min, max);
        } else {
            return (int)valor;
        }
    }
}

float leer_flotante_rango(const char *mensaje, float min, float max) {
    char buffer[100];
    char *fin;
    float valor;

    while (1) {
        printf("%s", mensaje);
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
            continue;
        }

        buffer[strcspn(buffer, "\n")] = '\0';

        if (buffer[0] == '\0') {
            printf("  [Error] No puede dejar el campo vacio.\n");
            continue;
        }

        valor = strtof(buffer, &fin);

        if (*fin != '\0') {
            printf("  [Error] Ingrese un numero decimal valido (use punto).\n");
        } else if (valor < min || valor > max) {
            printf("  [Error] El valor debe estar entre %.2f y %.2f.\n", min, max);
        } else {
            return valor;
        }
    }
}

void leer_cadena_segura(const char *mensaje, char *destino, int tam_max) {
    int i, solo_espacios, tiene_pipe;

    while (1) {
        printf("%s", mensaje);
        if (fgets(destino, tam_max, stdin) == NULL) {
            continue;
        }

        /* Si no hubo salto de linea, la entrada excedio el limite: limpiar buffer */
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
        } else if (tiene_pipe) {
            printf("  [Error] El caracter '|' no esta permitido.\n");
        } else {
            return;
        }
    }
}

int leer_confirmacion(const char *mensaje) {
    char buffer[20];
    char c;

    while (1) {
        printf("%s (S/N): ", mensaje);
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
            continue;
        }

        c = (char)toupper((unsigned char)buffer[0]);
        if ((c == 'S' || c == 'N') && (buffer[1] == '\n' || buffer[1] == '\0')) {
            return (c == 'S') ? 1 : 0;
        }

        printf("  [Error] Responda unicamente con S o N.\n");
    }
}