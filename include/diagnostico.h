#ifndef DIAGNOSTICO_H
#define DIAGNOSTICO_H

#include "constante.h"

/* Codigos de retorno */
#define IA_OK 0
#define IA_ERR_PARAMETRO -1
#define IA_ERR_ARCHIVO -2
#define IA_ERR_NO_INICIALIZADO -3

/* =========================================================
 * CONTRATO PUBLICO DEL MOTOR DE IA (ESTUDIANTE 2)
 * Sin struct ni dependencias de sqlite3.h
 * ========================================================= */

/* 1) Inicializa el motor de IA (reglas, dataset, pesos y chatbot).
 *    Llamar una sola vez al iniciar el programa.
 *    ruta_data: carpeta con los archivos de datos (ej. "data"). */
int ia_inicializar(const char *ruta_data);

/* 2) Funcion principal de diagnostico.
 *
 * ENTRADAS (provistas por Estudiante 1 desde consola/SQLite):
 *   sintomas[NUM_SINTOMAS]   -> 1 = presente, 0 = ausente
 *   kilometraje              -> km actuales del vehiculo (>= 0)
 *   mantenimiento_al_dia     -> 1 = si, 0 = no
 *   consumo                  -> consumo promedio (unidad acordada en CONTRATO_IA.md)
 *
 * SALIDAS (escritas por el motor de IA):
 *   prob_fallas[NUM_FALLAS]    -> probabilidad por falla (0.0 a 1.0)
 *   ranking_fallas[NUM_FALLAS] -> indices de fallas ordenados de mayor a menor prob
 *   gravedad_final             -> GRAVEDAD_BAJA..GRAVEDAD_CRITICA (1..4)
 *   costo_min_est              -> costo minimo estimado de la falla principal
 *   costo_max_est              -> costo maximo estimado de la falla principal
 *   recomendacion              -> texto de recomendacion principal
 */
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
    char recomendacion[MAX_RECOMENDACION]
);

/* 3) Funciones para el modo chatbot interactivo.
 *    Detecta sintomas en texto libre y enciende sintomas[i] = 1.
 *    Retorna la cantidad de sintomas nuevos detectados (o codigo < 0 si error). */
int ia_chatbot_detectar_sintomas(
    const char *texto_usuario,
    int sintomas[NUM_SINTOMAS]
);

/* Sugiere el indice (0..NUM_SINTOMAS-1) del siguiente sintoma util para
 * desempatar las fallas candidatas. Retorna -1 si ya no hace falta preguntar. */
int ia_chatbot_siguiente_sintoma(
    const int sintomas[NUM_SINTOMAS],
    const int ya_preguntado[NUM_SINTOMAS],
    const float prob_fallas[NUM_FALLAS]
);

/* 4) Libera memoria dinamica interna del motor de IA al cerrar el programa. */
void ia_liberar(void);

#endif
