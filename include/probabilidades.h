#ifndef PROBABILIDADES_H
#define PROBABILIDADES_H

#include "constante.h"

/* Modulo 7: motor de probabilidades, certeza y prioridad de reparacion */

/* Lee el dataset CSV y llena las frecuencias. Devuelve filas validas o -1 */
int prob_cargar_dataset(const char *ruta);

/* Cantidad de casos cargados */
int prob_total_casos(void);

/* Probabilidad a priori P(F) y condicional P(S | F) con Laplace */
float prob_apriori(int falla_id);
float prob_condicional(int falla_id, int sintoma_id);

/* Calcula probabilidad posterior normalizada para cada falla (suma = 1.0) */
int prob_calcular(const int sintomas[NUM_SINTOMAS], float prob_out[NUM_FALLAS]);

/* Combina probabilidades del dataset con certezas del sistema experto */
int prob_combinar_certeza(
    const float prob_datos[NUM_FALLAS],
    const float cert_se[NUM_FALLAS],
    float salida[NUM_FALLAS]
);

/* Estima confianza global del diagnostico (0.0 a 1.0) */
float prob_nivel_confianza(const float prob[NUM_FALLAS]);

/* Calcula prioridad (prob * peso de gravedad) y ordena indices de mayor a menor */
int prob_prioridad_reparacion(
    const float prob[NUM_FALLAS],
    const int gravedad[NUM_FALLAS],
    float prioridad[NUM_FALLAS],
    int ranking[NUM_FALLAS]
);

/* Ordena indices 0..NUM_FALLAS-1 de mayor a menor segun valores[] */
void prob_ordenar_indices(const float valores[NUM_FALLAS], int orden[NUM_FALLAS]);

#endif
