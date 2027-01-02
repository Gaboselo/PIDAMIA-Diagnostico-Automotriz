#include <stdio.h>

#include "diagnostico.h"
#include "recomendaciones.h"
#include "sistema_experto.h"
#include "probabilidades.h"
#include "clasificadores.h"
#include "red_neuronal.h"

static int inicializado = 0;

int ia_inicializar(const char *ruta_data)
{
    char ruta_reglas[256];
    char ruta_dataset[256];
    char ruta_pesos[256];

    if (ruta_data == NULL || ruta_data[0] == '\0')
    {
        return IA_ERR_PARAMETRO;
    }

    snprintf(ruta_reglas, sizeof(ruta_reglas), "%s/reglas.txt", ruta_data);
    snprintf(ruta_dataset, sizeof(ruta_dataset), "%s/dataset.csv", ruta_data);
    snprintf(ruta_pesos, sizeof(ruta_pesos), "%s/pesos_rn.bin", ruta_data);

    if (se_cargar_reglas(ruta_reglas) <= 0)
    {
        inicializado = 0;
        return IA_ERR_ARCHIVO;
    }

    if (prob_cargar_dataset(ruta_dataset) <= 0)
    {
        se_liberar();
        inicializado = 0;
        return IA_ERR_ARCHIVO;
    }

    if (clf_cargar_dataset(ruta_dataset) <= 0)
    {
        se_liberar();
        inicializado = 0;
        return IA_ERR_ARCHIVO;
    }

    if (clf_entrenar_todos() != 0)
    {
        se_liberar();
        inicializado = 0;
        return IA_ERR_ARCHIVO;
    }

    if (rn_cargar_dataset(ruta_dataset) <= 0)
    {
        se_liberar();
        inicializado = 0;
        return IA_ERR_ARCHIVO;
    }

    /* si ya existen pesos guardados se cargan, si no se entrena y se guardan */
    if (rn_cargar_pesos(ruta_pesos) != 0)
    {
        if (rn_entrenar(RN_EPOCAS, RN_TASA) != 0)
        {
            se_liberar();
            inicializado = 0;
            return IA_ERR_ARCHIVO;
        }
        rn_guardar_pesos(ruta_pesos);
    }

    inicializado = 1;
    return IA_OK;
}

int ia_diagnosticar(
    const int sintomas[NUM_SINTOMAS],
    float kilometraje,
    int mantenimiento_al_dia,
    float consumo,
    float prob_fallas[NUM_FALLAS],
    int ranking_fallas[NUM_FALLAS],
    int *gravedad_final,
    float *costo_min_est,
    float *costo_max_est,
    char recomendacion[MAX_RECOMENDACION])
{
    float cert_se[NUM_FALLAS];
    int gmin_se[NUM_FALLAS];
    float p_datos[NUM_FALLAS];
    float p_comb[NUM_FALLAS];
    float p_rn[NUM_FALLAS];
    int riesgo_rn = GRAVEDAD_BAJA;
    int voto_clf = -1;
    float suma = 0.0f;
    int i, f, top, g;

    if (!inicializado)
    {
        return IA_ERR_NO_INICIALIZADO;
    }

    if (sintomas == NULL || prob_fallas == NULL || ranking_fallas == NULL)
    {
        return IA_ERR_PARAMETRO;
    }

    if (gravedad_final == NULL || costo_min_est == NULL || costo_max_est == NULL || recomendacion == NULL)
    {
        return IA_ERR_PARAMETRO;
    }

    if (kilometraje < 0.0f || consumo < 0.0f)
    {
        return IA_ERR_PARAMETRO;
    }

    if (mantenimiento_al_dia != 0 && mantenimiento_al_dia != 1)
    {
        return IA_ERR_PARAMETRO;
    }

    for (i = 0; i < NUM_SINTOMAS; i++)
    {
        if (sintomas[i] != 0 && sintomas[i] != 1)
        {
            return IA_ERR_PARAMETRO;
        }
    }

    /* ejecutar los motores individuales */
    se_inferir(sintomas, cert_se, gmin_se);
    prob_calcular(sintomas, p_datos);
    prob_combinar_certeza(p_datos, cert_se, p_comb);
    rn_predecir(sintomas, kilometraje, mantenimiento_al_dia, consumo, p_rn, &riesgo_rn);
    voto_clf = clf_predecir(clf_mejor(), sintomas);

    /* mezcla final: 55% probabilidades+reglas, 35% red neuronal, 10% voto clasificador */
    for (f = 0; f < NUM_FALLAS; f++)
    {
        float v = 0.55f * p_comb[f] + 0.35f * p_rn[f];
        if (f == voto_clf)
        {
            v += 0.10f;
        }
        prob_fallas[f] = v;
        suma += v;
    }

    if (suma > 0.0f)
    {
        for (f = 0; f < NUM_FALLAS; f++)
        {
            prob_fallas[f] /= suma;
        }
    }
    else
    {
        for (f = 0; f < NUM_FALLAS; f++)
        {
            prob_fallas[f] = 1.0f / (float)NUM_FALLAS;
        }
    }

    prob_ordenar_indices(prob_fallas, ranking_fallas);
    top = ranking_fallas[0];

    /* gravedad: la mayor entre evaluacion base, reglas del sistema experto y red neuronal */
    g = rec_evaluar_gravedad(top, prob_fallas[top], kilometraje, mantenimiento_al_dia);
    if (gmin_se[top] > g)
    {
        g = gmin_se[top];
    }
    if (riesgo_rn > g)
    {
        g = riesgo_rn;
    }
    if (g < GRAVEDAD_BAJA)
    {
        g = GRAVEDAD_BAJA;
    }
    if (g > GRAVEDAD_CRITICA)
    {
        g = GRAVEDAD_CRITICA;
    }

    *gravedad_final = g;
    *costo_min_est = rec_costo_min_usd(top);
    *costo_max_est = rec_costo_max_usd(top);
    rec_generar_mensaje(top, g, prob_fallas[top], recomendacion);

    return IA_OK;
}

int ia_chatbot_detectar_sintomas(
    const char *texto_usuario,
    int sintomas[NUM_SINTOMAS])
{
    if (!inicializado)
    {
        return IA_ERR_NO_INICIALIZADO;
    }
    if (texto_usuario == NULL || sintomas == NULL)
    {
        return IA_ERR_PARAMETRO;
    }
    /* se implementa en el modulo de chatbot */
    return 0;
}

int ia_chatbot_siguiente_sintoma(
    const int sintomas[NUM_SINTOMAS],
    const int ya_preguntado[NUM_SINTOMAS],
    const float prob_fallas[NUM_FALLAS])
{
    if (!inicializado)
    {
        return IA_ERR_NO_INICIALIZADO;
    }
    if (sintomas == NULL || ya_preguntado == NULL || prob_fallas == NULL)
    {
        return IA_ERR_PARAMETRO;
    }
    /* se implementa en el modulo de chatbot */
    return -1;
}

void ia_liberar(void)
{
    se_liberar();
    inicializado = 0;
}
