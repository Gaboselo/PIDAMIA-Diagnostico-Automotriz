#include "probabilidades.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* Matriz de frecuencias: cuantas veces aparece el sintoma s en la falla f */
static int conteo[NUM_FALLAS][NUM_SINTOMAS];
static int total_falla[NUM_FALLAS];
static int total_casos = 0;

/* Peso de la matriz de decision por nivel de gravedad (indices 1..4) */
static const float peso_gravedad[5] = {1.0f, 1.0f, 1.5f, 2.2f, 3.0f};

static void limpiar_tablas(void)
{
    int f, s;
    for (f = 0; f < NUM_FALLAS; f++)
    {
        total_falla[f] = 0;
        for (s = 0; s < NUM_SINTOMAS; s++)
        {
            conteo[f][s] = 0;
        }
    }
    total_casos = 0;
}

static int leer_fila_csv(const char *linea, int sint[NUM_SINTOMAS], int *falla)
{
    const char *p = linea;
    char *fin;
    int s, mant, f_id, riesgo;
    double km, cons;

    for (s = 0; s < NUM_SINTOMAS; s++)
    {
        long v = strtol(p, &fin, 10);
        if (fin == p || *fin != ',')
        {
            return 0;
        }
        sint[s] = v != 0 ? 1 : 0;
        p = fin + 1;
    }

    km = strtod(p, &fin);
    (void)km;
    if (fin == p || *fin != ',')
    {
        return 0;
    }
    p = fin + 1;

    mant = (int)strtol(p, &fin, 10);
    (void)mant;
    if (fin == p || *fin != ',')
    {
        return 0;
    }
    p = fin + 1;

    cons = strtod(p, &fin);
    (void)cons;
    if (fin == p || *fin != ',')
    {
        return 0;
    }
    p = fin + 1;

    f_id = (int)strtol(p, &fin, 10);
    if (fin == p || *fin != ',')
    {
        return 0;
    }
    p = fin + 1;

    riesgo = (int)strtol(p, &fin, 10);
    (void)riesgo;
    if (fin == p)
    {
        return 0;
    }

    if (f_id < 0 || f_id >= NUM_FALLAS)
    {
        return 0;
    }

    *falla = f_id;
    return 1;
}

int prob_cargar_dataset(const char *ruta)
{
    FILE *f;
    char linea[512];
    int sint[NUM_SINTOMAS];
    int falla, s;

    if (ruta == NULL)
    {
        return -1;
    }

    f = fopen(ruta, "r");
    if (f == NULL)
    {
        return -1;
    }

    limpiar_tablas();

    while (fgets(linea, sizeof(linea), f) != NULL)
    {
        if (linea[0] == 's' || linea[0] == '#' || linea[0] == '\n' || linea[0] == '\r')
        {
            continue;
        }
        if (!leer_fila_csv(linea, sint, &falla))
        {
            continue;
        }

        total_falla[falla]++;
        for (s = 0; s < NUM_SINTOMAS; s++)
        {
            if (sint[s] != 0)
            {
                conteo[falla][s]++;
            }
        }
        total_casos++;
    }

    fclose(f);
    return total_casos;
}

int prob_total_casos(void)
{
    return total_casos;
}

float prob_apriori(int falla_id)
{

    if (falla_id < 0 || falla_id >= NUM_FALLAS || total_casos == 0)
    {
        return 0.0f;
    }
    return (float)(total_falla[falla_id] + 1) / (float)(total_casos + NUM_FALLAS);
}

float prob_condicional(int falla_id, int sintoma_id)
{
    if (falla_id < 0 || falla_id >= NUM_FALLAS)
    {
        return 0.0f;
    }
    if (sintoma_id < 0 || sintoma_id >= NUM_SINTOMAS || total_casos == 0)
    {
        return 0.0f;
    }
    /* Suavizado de Laplace para evitar probabilidades en cero */
    return (float)(conteo[falla_id][sintoma_id] + 1) / (float)(total_falla[falla_id] + 2);
}

int prob_calcular(const int sintomas[NUM_SINTOMAS], float prob_out[NUM_FALLAS])
{
    double log_p[NUM_FALLAS];
    double max_log = -1e30;
    double suma = 0.0;
    int f, s;

    if (sintomas == NULL || prob_out == NULL || total_casos == 0)
    {
        return -1;
    }

    for (f = 0; f < NUM_FALLAS; f++)
    {
        double lp = log((double)prob_apriori(f));
        for (s = 0; s < NUM_SINTOMAS; s++)
        {
            double ps = (double)prob_condicional(f, s);
            if (sintomas[s] != 0)
            {
                lp += log(ps);
            }
            else
            {
                lp += log(1.0 - ps);
            }
        }
        log_p[f] = lp;
        if (lp > max_log)
        {
            max_log = lp;
        }
    }

    for (f = 0; f < NUM_FALLAS; f++)
    {
        double val = exp(log_p[f] - max_log);
        prob_out[f] = (float)val;
        suma += val;
    }

    if (suma > 0.0)
    {
        for (f = 0; f < NUM_FALLAS; f++)
        {
            prob_out[f] = (float)((double)prob_out[f] / suma);
        }
    }

    return 0;
}

int prob_combinar_certeza(
    const float prob_datos[NUM_FALLAS],
    const float cert_se[NUM_FALLAS],
    float salida[NUM_FALLAS])
{
    float suma_se = 0.0f;
    float suma_tot = 0.0f;
    int f;

    if (prob_datos == NULL || cert_se == NULL || salida == NULL)
    {
        return -1;
    }

    for (f = 0; f < NUM_FALLAS; f++)
    {
        if (cert_se[f] > 0.0f)
        {
            suma_se += cert_se[f];
        }
    }

    for (f = 0; f < NUM_FALLAS; f++)
    {
        float p_se = 0.0f;
        if (suma_se > 0.0f && cert_se[f] > 0.0f)
        {
            p_se = cert_se[f] / suma_se;
        }
        if (suma_se > 0.0f)
        {
            /* 55% evidencia de datos + 45% reglas del sistema experto */
            salida[f] = 0.55f * prob_datos[f] + 0.45f * p_se;
        }
        else
        {
            salida[f] = prob_datos[f];
        }
        suma_tot += salida[f];
    }

    if (suma_tot > 0.0f)
    {
        for (f = 0; f < NUM_FALLAS; f++)
        {
            salida[f] /= suma_tot;
        }
    }

    return 0;
}

float prob_nivel_confianza(const float prob[NUM_FALLAS])
{
    float max1 = 0.0f;
    float max2 = 0.0f;
    float conf;
    int f;

    if (prob == NULL)
    {
        return 0.0f;
    }

    for (f = 0; f < NUM_FALLAS; f++)
    {
        if (prob[f] > max1)
        {
            max2 = max1;
            max1 = prob[f];
        }
        else
        {
            if (prob[f] > max2)
            {
                max2 = prob[f];
            }
        }
    }

    /* Sube cuando la falla principal domina claramente sobre la segunda */
    conf = 0.65f * max1 + 0.35f * (max1 - max2);
    if (conf < 0.0f)
    {
        conf = 0.0f;
    }
    if (conf > 1.0f)
    {
        conf = 1.0f;
    }
    return conf;
}

void prob_ordenar_indices(const float valores[NUM_FALLAS], int orden[NUM_FALLAS])
{
    int i, j, tmp;

    for (i = 0; i < NUM_FALLAS; i++)
    {
        orden[i] = i;
    }

    for (i = 0; i < NUM_FALLAS - 1; i++)
    {
        for (j = i + 1; j < NUM_FALLAS; j++)
        {
            if (valores[orden[j]] > valores[orden[i]])
            {
                tmp = orden[i];
                orden[i] = orden[j];
                orden[j] = tmp;
            }
        }
    }
}

int prob_prioridad_reparacion(

    const float prob[NUM_FALLAS],
    const int gravedad[NUM_FALLAS],
    float prioridad[NUM_FALLAS],
    int ranking[NUM_FALLAS]

)
{
    int f;

    if (prob == NULL || gravedad == NULL || prioridad == NULL || ranking == NULL)
    {
        return -1;
    }

    for (f = 0; f < NUM_FALLAS; f++)
    {
        int g = gravedad[f];
        if (g < GRAVEDAD_BAJA || g > GRAVEDAD_CRITICA)
        {
            g = GRAVEDAD_BAJA;
        }
        prioridad[f] = prob[f] * peso_gravedad[g];
    }

    prob_ordenar_indices(prioridad, ranking);
    return 0;
}
