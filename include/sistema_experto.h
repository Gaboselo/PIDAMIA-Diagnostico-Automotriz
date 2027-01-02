#ifndef SISTEMA_EXPERTO_H
#define SISTEMA_EXPERTO_H

#include "constante.h"

#define SE_MAX_SINT_REGLA 4

/* Modulo 6: sistema experto con reglas cargadas desde archivo */

/* Carga las reglas de un archivo de texto. Devuelve cuantas cargo, o -1 si falla */
int se_cargar_reglas(const char *ruta);

/* Cantidad de reglas en memoria */
int se_num_reglas(void);

/* Aplica las reglas al vector de sintomas.
 * certeza[f]      -> certeza acumulada de la falla f (0.0 a 1.0)
 * gravedad_min[f] -> gravedad minima pedida por las reglas activadas (0 si ninguna)
 * Devuelve cuantas reglas se activaron, o -1 si hay error */
int se_inferir(const int sintomas[NUM_SINTOMAS], float certeza[NUM_FALLAS], int gravedad_min[NUM_FALLAS]);

/* Libera la memoria de las reglas */
void se_liberar(void);

#endif
