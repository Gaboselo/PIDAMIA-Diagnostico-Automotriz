#ifndef CLASIFICADORES_H
#define CLASIFICADORES_H

#include "constante.h"

/* Modulo 9: clasificadores (Naive Bayes, KNN, Perceptron) y comparador */

#define CLF_NAIVE_BAYES 0
#define CLF_KNN 1
#define CLF_PERCEPTRON 2
#define NUM_CLASIFICADORES 3

/* Carga el dataset y lo divide 80% entrenamiento / 20% prueba. Devuelve casos o -1 */
int clf_cargar_dataset(const char *ruta);

/* Entrena los tres clasificadores con el 80% */
int clf_entrenar_todos(void);

/* Precision (0.0 a 1.0) de un clasificador sobre el 20% de prueba */
float clf_precision(int tipo);

/* Imprime la tabla comparativa y devuelve el indice del mejor */
int clf_comparar(void);

/* Mejor clasificador segun precision */
int clf_mejor(void);

/* Predice la falla mas probable (0..NUM_FALLAS-1) o -1 si hay error */
int clf_predecir(int tipo, const int sintomas[NUM_SINTOMAS]);

/* Nombre legible del clasificador */
const char *clf_nombre(int tipo);

#endif
