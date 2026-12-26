#include "sistema_experto.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Reglas en arreglos paralelos (el indice r es la regla) */
static int *r_falla = NULL;
static float *r_peso = NULL;
static int *r_grav = NULL;
static int *r_cant = NULL;
static int *r_sint = NULL; /* r_sint[r * SE_MAX_SINT_REGLA + k] */
static int total = 0;
static int capacidad = 0;

static int hacer_espacio(void) {
    int nueva;
    int *a;
    float *b;
    int *c;
    int *d;
    int *e;

    if (total < capacidad) {
        return 0;
    }

    nueva = capacidad == 0 ? 32 : capacidad * 2;

    a = realloc(r_falla, nueva * sizeof(int));
    if (a == NULL) {
        return -1;
    }
    r_falla = a;

    b = realloc(r_peso, nueva * sizeof(float));
    if (b == NULL) {
        return -1;
    }
    r_peso = b;

    c = realloc(r_grav, nueva * sizeof(int));
    if (c == NULL) {
        return -1;
    }
    r_grav = c;

    d = realloc(r_cant, nueva * sizeof(int));
    if (d == NULL) {
        return -1;
    }
    r_cant = d;

    e = realloc(r_sint, nueva * SE_MAX_SINT_REGLA * sizeof(int));
    if (e == NULL) {
        return -1;
    }
    r_sint = e;

    capacidad = nueva;
    return 0;
}

/* Lee una linea de regla. Devuelve 1 si es valida, 0 si no */
static int leer_regla(const char *linea, int *falla, float *peso, int *grav, int *cant, int sint[SE_MAX_SINT_REGLA]) {
    int pos = 0;
    int usados = 0;
    int k;

    if (sscanf(linea, "%d %f %d %d%n", falla, peso, grav, cant, &usados) != 4) {
        return 0;
    }
    if (*falla < 0 || *falla >= NUM_FALLAS) {
        return 0;
    }
    if (*peso <= 0.0f || *peso > 1.0f) {
        return 0;
    }
    if (*grav < GRAVEDAD_BAJA || *grav > GRAVEDAD_CRITICA) {
        return 0;
    }
    if (*cant < 1 || *cant > SE_MAX_SINT_REGLA) {
        return 0;
    }

    pos = usados;
    for (k = 0; k < *cant; k++) {
        if (sscanf(linea + pos, "%d%n", &sint[k], &usados) != 1) {
            return 0;
        }
        if (sint[k] < 0 || sint[k] >= NUM_SINTOMAS) {
            return 0;
        }
        pos += usados;
    }
    return 1;
}

int se_cargar_reglas(const char *ruta) {
    FILE *f;
    char linea[256];
    int falla, grav, cant, k;
    float peso;
    int sint[SE_MAX_SINT_REGLA];

    if (ruta == NULL) {
        return -1;
    }

    f = fopen(ruta, "r");
    if (f == NULL) {
        return -1;
    }

    se_liberar();

    while (fgets(linea, sizeof(linea), f) != NULL) {
        if (linea[0] == '#' || linea[0] == '\n' || linea[0] == '\r') {
            continue;
        }
        if (!leer_regla(linea, &falla, &peso, &grav, &cant, sint)) {
            continue;
        }
        if (hacer_espacio() != 0) {
            fclose(f);
            se_liberar();
            return -1;
        }

        r_falla[total] = falla;
        r_peso[total] = peso;
        r_grav[total] = grav;
        r_cant[total] = cant;
        for (k = 0; k < SE_MAX_SINT_REGLA; k++) {
            r_sint[total * SE_MAX_SINT_REGLA + k] = k < cant ? sint[k] : -1;
        }
        total++;
    }

    fclose(f);
    return total;
}

int se_num_reglas(void) {
    return total;
}

int se_inferir(const int sintomas[NUM_SINTOMAS], float certeza[NUM_FALLAS], int gravedad_min[NUM_FALLAS]) {
    int r, k, f;
    int cumple;
    int activadas = 0;

    if (sintomas == NULL || certeza == NULL || gravedad_min == NULL || total == 0) {
        return -1;
    }

    for (f = 0; f < NUM_FALLAS; f++) {
        certeza[f] = 0.0f;
        gravedad_min[f] = 0;
    }

    for (r = 0; r < total; r++) {
        cumple = 1;
        for (k = 0; k < r_cant[r]; k++) {
            if (sintomas[r_sint[r * SE_MAX_SINT_REGLA + k]] == 0) {
                cumple = 0;
            }
        }
        if (cumple == 0) {
            continue;
        }

        f = r_falla[r];
        /* combinacion de certezas: c = c + p * (1 - c) */
        certeza[f] = certeza[f] + r_peso[r] * (1.0f - certeza[f]);
        if (r_grav[r] > gravedad_min[f]) {
            gravedad_min[f] = r_grav[r];
        }
        activadas++;
    }

    return activadas;
}

void se_liberar(void) {
    free(r_falla);
    free(r_peso);
    free(r_grav);
    free(r_cant);
    free(r_sint);
    r_falla = NULL;
    r_peso = NULL;
    r_grav = NULL;
    r_cant = NULL;
    r_sint = NULL;
    total = 0;
    capacidad = 0;
}
