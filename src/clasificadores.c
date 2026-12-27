#include <stdio.h>
#include <string.h>
#include <math.h>

#include "clasificadores.h"

#define MAX_CASOS 2000
#define K_VECINOS 5
#define EPOCAS 100

static int X[MAX_CASOS][NUM_SINTOMAS];
static int y[MAX_CASOS];
static int total = 0;
static int n_train = 0;

/* Naive Bayes */
static float nb_prior[NUM_FALLAS];
static float nb_cond[NUM_FALLAS][NUM_SINTOMAS];

/* Perceptron multiclase */
static float W[NUM_FALLAS][NUM_SINTOMAS];
static float B[NUM_FALLAS];

static float precisiones[NUM_CLASIFICADORES];
static int entrenado = 0;

int clf_cargar_dataset(const char *ruta)
{
    FILE *f;
    char linea[512];
    int i;
    int s[NUM_SINTOMAS];
    int km, mant, falla, riesgo;
    float consumo;

    f = fopen(ruta, "r");
    if (f == NULL)
    {
        return -1;
    }

    total = 0;
    entrenado = 0;
    fgets(linea, sizeof(linea), f); /* encabezado */

    while (total < MAX_CASOS && fgets(linea, sizeof(linea), f) != NULL)
    {
        int leidos = sscanf(linea,
            "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%f,%d,%d",
            &s[0], &s[1], &s[2], &s[3], &s[4], &s[5], &s[6], &s[7], &s[8], &s[9],
            &s[10], &s[11], &s[12], &s[13], &s[14], &s[15], &s[16], &s[17], &s[18],
            &km, &mant, &consumo, &falla, &riesgo);

        if (leidos == 24 && falla >= 0 && falla < NUM_FALLAS)
        {
            for (i = 0; i < NUM_SINTOMAS; i++)
            {
                X[total][i] = s[i];
            }
            y[total] = falla;
            total++;
        }
    }
    fclose(f);

    n_train = (total * 80) / 100;
    return total;
}

static void entrenar_bayes(void)
{
    int i, j, c;
    int conteo[NUM_FALLAS];
    int presentes[NUM_FALLAS][NUM_SINTOMAS];

    memset(conteo, 0, sizeof(conteo));
    memset(presentes, 0, sizeof(presentes));

    for (i = 0; i < n_train; i++)
    {
        conteo[y[i]]++;
        for (j = 0; j < NUM_SINTOMAS; j++)
        {
            presentes[y[i]][j] += X[i][j];
        }
    }

    for (c = 0; c < NUM_FALLAS; c++)
    {
        nb_prior[c] = (conteo[c] + 1.0f) / (n_train + NUM_FALLAS);
        for (j = 0; j < NUM_SINTOMAS; j++)
        {
            nb_cond[c][j] = (presentes[c][j] + 1.0f) / (conteo[c] + 2.0f);
        }
    }
}

static int predecir_bayes(const int *s)
{
    int c, j, mejor = 0;
    float mejor_log = -1e30f;

    for (c = 0; c < NUM_FALLAS; c++)
    {
        float lg = logf(nb_prior[c]);
        for (j = 0; j < NUM_SINTOMAS; j++)
        {
            if (s[j])
            {
                lg += logf(nb_cond[c][j]);
            }
            else
            {
                lg += logf(1.0f - nb_cond[c][j]);
            }
        }
        if (lg > mejor_log)
        {
            mejor_log = lg;
            mejor = c;
        }
    }
    return mejor;
}

/* KNN con distancia de Hamming sobre el conjunto de entrenamiento */
static int predecir_knn(const int *s)
{
    int i, j, k, c;
    int dist[MAX_CASOS];
    int usado[MAX_CASOS];
    int votos[NUM_FALLAS];
    int mejor = 0;

    memset(usado, 0, sizeof(usado));
    memset(votos, 0, sizeof(votos));

    for (i = 0; i < n_train; i++)
    {
        dist[i] = 0;
        for (j = 0; j < NUM_SINTOMAS; j++)
        {
            if (X[i][j] != s[j])
            {
                dist[i]++;
            }
        }
    }

    for (k = 0; k < K_VECINOS; k++)
    {
        int menor = -1;
        for (i = 0; i < n_train; i++)
        {
            if (!usado[i] && (menor == -1 || dist[i] < dist[menor]))
            {
                menor = i;
            }
        }
        usado[menor] = 1;
        votos[y[menor]]++;
    }

    for (c = 1; c < NUM_FALLAS; c++)
    {
        if (votos[c] > votos[mejor])
        {
            mejor = c;
        }
    }
    return mejor;
}

static int predecir_perceptron(const int *s)
{
    int c, j, mejor = 0;
    float mejor_val = -1e30f;

    for (c = 0; c < NUM_FALLAS; c++)
    {
        float val = B[c];
        for (j = 0; j < NUM_SINTOMAS; j++)
        {
            val += W[c][j] * s[j];
        }
        if (val > mejor_val)
        {
            mejor_val = val;
            mejor = c;
        }
    }
    return mejor;
}

static void entrenar_perceptron(void)
{
    int e, i, j, pred;
    int errores;

    memset(W, 0, sizeof(W));
    memset(B, 0, sizeof(B));

    for (e = 0; e < EPOCAS; e++)
    {
        errores = 0;
        for (i = 0; i < n_train; i++)
        {
            pred = predecir_perceptron(X[i]);
            if (pred != y[i])
            {
                errores++;
                for (j = 0; j < NUM_SINTOMAS; j++)
                {
                    W[y[i]][j] += X[i][j];
                    W[pred][j] -= X[i][j];
                }
                B[y[i]] += 1.0f;
                B[pred] -= 1.0f;
            }
        }
        if (errores == 0)
        {
            break;
        }
    }
}

int clf_predecir(int tipo, const int sintomas[NUM_SINTOMAS])
{
    if (!entrenado || tipo < 0 || tipo >= NUM_CLASIFICADORES)
    {
        return -1;
    }
    if (tipo == CLF_NAIVE_BAYES)
    {
        return predecir_bayes(sintomas);
    }
    if (tipo == CLF_KNN)
    {
        return predecir_knn(sintomas);
    }
    return predecir_perceptron(sintomas);
}

int clf_entrenar_todos(void)
{
    int t, i, aciertos;
    int n_test = total - n_train;

    if (total < 10 || n_test <= 0)
    {
        return -1;
    }

    entrenar_bayes();
    entrenar_perceptron();
    entrenado = 1;

    for (t = 0; t < NUM_CLASIFICADORES; t++)
    {
        aciertos = 0;
        for (i = n_train; i < total; i++)
        {
            if (clf_predecir(t, X[i]) == y[i])
            {
                aciertos++;
            }
        }
        precisiones[t] = (float)aciertos / n_test;
    }
    return 0;
}

float clf_precision(int tipo)
{
    if (!entrenado || tipo < 0 || tipo >= NUM_CLASIFICADORES)
    {
        return -1.0f;
    }
    return precisiones[tipo];
}

int clf_mejor(void)
{
    int t, mejor = 0;

    if (!entrenado)
    {
        return -1;
    }
    for (t = 1; t < NUM_CLASIFICADORES; t++)
    {
        if (precisiones[t] > precisiones[mejor])
        {
            mejor = t;
        }
    }
    return mejor;
}

const char *clf_nombre(int tipo)
{
    if (tipo == CLF_NAIVE_BAYES)
    {
        return "Naive Bayes";
    }
    if (tipo == CLF_KNN)
    {
        return "KNN (k=5)";
    }
    if (tipo == CLF_PERCEPTRON)
    {
        return "Perceptron";
    }
    return "Desconocido";
}

int clf_comparar(void)
{
    int t, mejor;

    if (!entrenado)
    {
        return -1;
    }
    mejor = clf_mejor();

    printf("Comparacion de clasificadores (%d entrenamiento / %d prueba)\n",
           n_train, total - n_train);
    for (t = 0; t < NUM_CLASIFICADORES; t++)
    {
        printf("  %-12s precision: %5.1f%%\n", clf_nombre(t), precisiones[t] * 100.0f);
    }
    printf("Mejor: %s\n", clf_nombre(mejor));
    return mejor;
}
