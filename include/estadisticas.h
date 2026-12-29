#ifndef ESTADISTICAS_H
#define ESTADISTICAS_H

#include <sqlite3.h>
#include "constante.h"

/* Calcula resumen general de diagnosticos (promedios y desviaciones estandar) */
int estadisticas_resumen_general(
    sqlite3 *db,
    int *total_vehiculos_activos,
    int *total_diagnosticos,
    float *prom_prob,
    float *desv_prob,
    float *prom_gravedad,
    float *desv_gravedad,
    float *prom_costo_medio,
    float *desv_costo_medio,
    float *prom_km,
    float *desv_km,
    float *prom_consumo,
    float *desv_consumo
);

/* Frecuencias y porcentajes por falla (0..NUM_FALLAS-1) */
int estadisticas_frecuencia_fallas(
    sqlite3 *db,
    int conteo_fallas[NUM_FALLAS],
    float porcentaje_fallas[NUM_FALLAS],
    int *total_diag_out
);

/* Frecuencias y porcentajes por sintoma (0..NUM_SINTOMAS-1) */
int estadisticas_frecuencia_sintomas(
    sqlite3 *db,
    int conteo_sintomas[NUM_SINTOMAS],
    float porcentaje_sintomas[NUM_SINTOMAS],
    int *total_reportes_out
);

/* Frecuencias por nivel de gravedad (indices 0..3 => gravedad 1..4) */
int estadisticas_frecuencia_gravedad(
    sqlite3 *db,
    int conteo_grav[4],
    float porcentaje_grav[4],
    int *total_diag_out
);

/* Impresion en consola de cada bloque estadistico */
int estadisticas_mostrar_resumen(sqlite3 *db);
int estadisticas_mostrar_fallas_frecuentes(sqlite3 *db);
int estadisticas_mostrar_sintomas_mas_reportados(sqlite3 *db);
int estadisticas_mostrar_marcas_incidencias(sqlite3 *db);
int estadisticas_mostrar_tendencias_mensuales(sqlite3 *db);
int estadisticas_mostrar_componentes_afectados(sqlite3 *db);

/* Menu interactivo de consola (sin struct) */
void estadisticas_menu_gestion(sqlite3 *db);

#endif
