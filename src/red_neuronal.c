#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "red_neuronal.h"

#define MAX_CASOS 2000
#define KM_MAX 300000.0f
#define CONSUMO_MAX 20.0f

/* Dataset ya normalizado */
static float entradas[MAX_CASOS][RN_ENTRADAS];
static int fallas[MAX_CASOS];
static int riesgos[MAX_CASOS]; /* 0..3 */
static int total = 0;
static int n_train = 0;

/* Pesos de la red */
static float w1[RN_OCULTAS][RN_ENTRADAS];
static float b1[RN_OCULTAS];
static float w2[RN_SALIDAS][RN_OCULTAS];
static float b2[RN_SALIDAS];
static int lista = 0;

/* Valores de la ultima pasada hacia adelante */
static float oculta[RN_OCULTAS];
static float salida[RN_SALIDAS];

static float sigmoide(float x)
{
    return 1.0f / (1.0f + expf(-x));
}

static float aleatorio(float lim)
{
    return ((float)rand() / RAND_MAX) * 2.0f * lim - lim;
}

static void normalizar(const int *sint, float km, int mant, float consumo, float *x)
{
    int i;

    for (i = 0; i < NUM_SINTOMAS; i++)
    {
        x[i] = (float)sint[i];
    }
    if (km < 0.0f)
    {
        km = 0.0f;
    }
    if (km > KM_MAX)
    {
        km = KM_MAX;
    }
    if (consumo < 0.0f)
    {
        consumo = 0.0f;
    }
    if (consumo > CONSUMO_MAX)
    {
        consumo = CONSUMO_MAX;
    }
    x[NUM_SINTOMAS] = km / KM_MAX;
    x[NUM_SINTOMAS + 1] = (mant != 0) ? 1.0f : 0.0f;
    x[NUM_SINTOMAS + 2] = consumo / CONSUMO_MAX;
}

/* Softmax sobre salida[ini .. ini+n-1] */
static void softmax(int ini, int n)
{
    int k;
    float maximo = salida[ini];
    float suma = 0.0f;

    for (k = 1; k < n; k++)
    {
        if (salida[ini + k] > maximo)
        {
            maximo = salida[ini + k];
        }
    }
    for (k = 0; k < n; k++)
    {
        salida[ini + k] = expf(salida[ini + k] - maximo);
        suma += salida[ini + k];
    }
    for (k = 0; k < n; k++)
    {
        salida[ini + k] /= suma;
    }
}

static void propagar(const float *x)
{
    int h, j, k;

    for (h = 0; h < RN_OCULTAS; h++)
    {
        float z = b1[h];
        for (j = 0; j < RN_ENTRADAS; j++)
        {
            z += w1[h][j] * x[j];
        }
        oculta[h] = sigmoide(z);
    }
    for (k = 0; k < RN_SALIDAS; k++)
    {
        float z = b2[k];
        for (h = 0; h < RN_OCULTAS; h++)
        {
            z += w2[k][h] * oculta[h];
        }
        salida[k] = z;
    }
    /* dos grupos de salida: fallas y nivel de riesgo */
    softmax(0, NUM_FALLAS);
    softmax(NUM_FALLAS, RN_NIVELES_RIESGO);
}

static int mayor_indice(int ini, int n)
{
    int k, mejor = 0;

    for (k = 1; k < n; k++)
    {
        if (salida[ini + k] > salida[ini + mejor])
        {
            mejor = k;
        }
    }
    return mejor;
}

int rn_cargar_dataset(const char *ruta)
{
    FILE *f;
    char linea[512];
    int s[NUM_SINTOMAS];
    int km, mant, falla, riesgo;
    float consumo;

    f = fopen(ruta, "r");
    if (f == NULL)
    {
        return -1;
    }

    total = 0;
    fgets(linea, sizeof(linea), f); /* encabezado */

    while (total < MAX_CASOS && fgets(linea, sizeof(linea), f) != NULL)
    {
        int leidos = sscanf(linea,
            "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%f,%d,%d",
            &s[0], &s[1], &s[2], &s[3], &s[4], &s[5], &s[6], &s[7], &s[8], &s[9],
            &s[10], &s[11], &s[12], &s[13], &s[14], &s[15], &s[16], &s[17], &s[18],
            &km, &mant, &consumo, &falla, &riesgo);

        if (leidos == 24 && falla >= 0 && falla < NUM_FALLAS && riesgo >= 1 && riesgo <= RN_NIVELES_RIESGO)
        {
            normalizar(s, (float)km, mant, consumo, entradas[total]);
            fallas[total] = falla;
            riesgos[total] = riesgo - 1;
            total++;
        }
    }
    fclose(f);

    n_train = (total * 80) / 100;
    return total;
}

int rn_entrenar(int epocas, float tasa)
{
    int e, i, p, h, j, k, tmp;
    int orden[MAX_CASOS];
    float d_sal[RN_SALIDAS];
    float d_oc[RN_OCULTAS];

    if (n_train <= 0 || epocas <= 0 || tasa <= 0.0f)
    {
        return -1;
    }

    srand(7); /* semilla fija para que el resultado sea repetible */
    for (h = 0; h < RN_OCULTAS; h++)
    {
        b1[h] = 0.0f;
        for (j = 0; j < RN_ENTRADAS; j++)
        {
            w1[h][j] = aleatorio(0.5f);
        }
    }
    for (k = 0; k < RN_SALIDAS; k++)
    {
        b2[k] = 0.0f;
        for (h = 0; h < RN_OCULTAS; h++)
        {
            w2[k][h] = aleatorio(0.5f);
        }
    }

    for (i = 0; i < n_train; i++)
    {
        orden[i] = i;
    }

    for (e = 0; e < epocas; e++)
    {
        /* barajar el orden de los casos en cada epoca */
        for (i = n_train - 1; i > 0; i--)
        {
            j = rand() % (i + 1);
            tmp = orden[i];
            orden[i] = orden[j];
            orden[j] = tmp;
        }

        for (p = 0; p < n_train; p++)
        {
            i = orden[p];
            propagar(entradas[i]);

            /* error de salida (softmax + entropia cruzada): salida - esperado */
            for (k = 0; k < RN_SALIDAS; k++)
            {
                d_sal[k] = salida[k];
            }
            d_sal[fallas[i]] -= 1.0f;
            d_sal[NUM_FALLAS + riesgos[i]] -= 1.0f;

            /* error de la capa oculta */
            for (h = 0; h < RN_OCULTAS; h++)
            {
                float suma = 0.0f;
                for (k = 0; k < RN_SALIDAS; k++)
                {
                    suma += d_sal[k] * w2[k][h];
                }
                d_oc[h] = suma * oculta[h] * (1.0f - oculta[h]);
            }

            /* actualizar pesos */
            for (k = 0; k < RN_SALIDAS; k++)
            {
                for (h = 0; h < RN_OCULTAS; h++)
                {
                    w2[k][h] -= tasa * d_sal[k] * oculta[h];
                }
                b2[k] -= tasa * d_sal[k];
            }
            for (h = 0; h < RN_OCULTAS; h++)
            {
                for (j = 0; j < RN_ENTRADAS; j++)
                {
                    w1[h][j] -= tasa * d_oc[h] * entradas[i][j];
                }
                b1[h] -= tasa * d_oc[h];
            }
        }
    }

    lista = 1;
    return 0;
}

float rn_precision_fallas(void)
{
    int i, aciertos = 0;

    if (!lista || total - n_train <= 0)
    {
        return -1.0f;
    }
    for (i = n_train; i < total; i++)
    {
        propagar(entradas[i]);
        if (mayor_indice(0, NUM_FALLAS) == fallas[i])
        {
            aciertos++;
        }
    }
    return (float)aciertos / (total - n_train);
}

float rn_precision_riesgo(void)
{
    int i, aciertos = 0;

    if (!lista || total - n_train <= 0)
    {
        return -1.0f;
    }
    for (i = n_train; i < total; i++)
    {
        propagar(entradas[i]);
        if (mayor_indice(NUM_FALLAS, RN_NIVELES_RIESGO) == riesgos[i])
        {
            aciertos++;
        }
    }
    return (float)aciertos / (total - n_train);
}

int rn_predecir(const int sintomas[NUM_SINTOMAS], float km, int mant, float consumo,
                float prob_fallas[NUM_FALLAS], int *riesgo)
{
    int k;
    float x[RN_ENTRADAS];

    if (!lista || sintomas == NULL)
    {
        return -1;
    }

    normalizar(sintomas, km, mant, consumo, x);
    propagar(x);

    if (prob_fallas != NULL)
    {
        for (k = 0; k < NUM_FALLAS; k++)
        {
            prob_fallas[k] = salida[k];
        }
    }
    if (riesgo != NULL)
    {
        *riesgo = mayor_indice(NUM_FALLAS, RN_NIVELES_RIESGO) + 1;
    }
    return mayor_indice(0, NUM_FALLAS);
}

int rn_guardar_pesos(const char *ruta)
{
    FILE *f;
    int tam[3] = {RN_ENTRADAS, RN_OCULTAS, RN_SALIDAS};

    if (!lista)
    {
        return -1;
    }
    f = fopen(ruta, "wb");
    if (f == NULL)
    {
        return -1;
    }
    fwrite(tam, sizeof(int), 3, f);
    fwrite(w1, sizeof(w1), 1, f);
    fwrite(b1, sizeof(b1), 1, f);
    fwrite(w2, sizeof(w2), 1, f);
    fwrite(b2, sizeof(b2), 1, f);
    fclose(f);
    return 0;
}

int rn_cargar_pesos(const char *ruta)
{
    FILE *f;
    int tam[3];
    int ok = 1;

    f = fopen(ruta, "rb");
    if (f == NULL)
    {
        return -1;
    }

    /* si la arquitectura no coincide, el archivo no sirve */
    if (fread(tam, sizeof(int), 3, f) != 3)
    {
        ok = 0;
    }
    if (ok && (tam[0] != RN_ENTRADAS || tam[1] != RN_OCULTAS || tam[2] != RN_SALIDAS))
    {
        ok = 0;
    }
    if (ok)
    {
        ok = fread(w1, sizeof(w1), 1, f) == 1 && fread(b1, sizeof(b1), 1, f) == 1
          && fread(w2, sizeof(w2), 1, f) == 1 && fread(b2, sizeof(b2), 1, f) == 1;
    }
    fclose(f);

    if (!ok)
    {
        lista = 0;
        return -1;
    }
    lista = 1;
    return 0;
}

int rn_lista(void)
{
    return lista;
}
