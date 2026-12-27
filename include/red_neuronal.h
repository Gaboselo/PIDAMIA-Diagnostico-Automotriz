#ifndef RED_NEURONAL_H
#define RED_NEURONAL_H

#include "constante.h"

/* Modulo 8: red neuronal multicapa (MLP) hecha desde cero
 * Entradas: 19 sintomas + kilometraje + mantenimiento + consumo (km/L)
 * Salidas:  probabilidad de cada falla + nivel de riesgo (1..4) */

#define RN_ENTRADAS (NUM_SINTOMAS + 3)
#define RN_OCULTAS 20
#define RN_NIVELES_RIESGO 4
#define RN_SALIDAS (NUM_FALLAS + RN_NIVELES_RIESGO)

/* Valores elegidos probando varias combinaciones (ver pruebas) */
#define RN_EPOCAS 60
#define RN_TASA 0.03f

/* Carga el dataset y separa 80% entrenamiento / 20% prueba. Devuelve casos o -1 */
int rn_cargar_dataset(const char *ruta);

/* Inicializa pesos aleatorios y entrena con backpropagation. Devuelve 0 o -1 */
int rn_entrenar(int epocas, float tasa);

/* Precision sobre el 20% de prueba (0.0 a 1.0) */
float rn_precision_fallas(void);
float rn_precision_riesgo(void);

/* Diagnostico con la red. Devuelve la falla mas probable o -1 si hay error */
int rn_predecir(const int sintomas[NUM_SINTOMAS], float km, int mant, float consumo,
                float prob_fallas[NUM_FALLAS], int *riesgo);

/* Guarda / carga los pesos en archivo binario. Devuelven 0 o -1 */
int rn_guardar_pesos(const char *ruta);
int rn_cargar_pesos(const char *ruta);

/* 1 si la red ya tiene pesos (entrenada o cargada) */
int rn_lista(void);

#endif
