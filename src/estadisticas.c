#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "estadisticas.h"
#include "bd.h"
#include "sintomas.h"
#include "validaciones.h"

/* Calcula promedio y desviacion estandar poblacional sobre un arreglo float */
static void calcular_media_desviacion(const float *valores, int cantidad, float *media_out, float *desviacion_out) {
    double suma = 0.0, suma_cuadrados = 0.0, media = 0.0, diferencia;
    int indice;

    if (valores == NULL || cantidad <= 0) {
        if (media_out != NULL) *media_out = 0.0f;
        if (desviacion_out != NULL) *desviacion_out = 0.0f;
        return;
    }

    for (indice = 0; indice < cantidad; indice++) {
        suma += (double)valores[indice];
    }
    media = suma / (double)cantidad;

    for (indice = 0; indice < cantidad; indice++) {
        diferencia = (double)valores[indice] - media;
        suma_cuadrados += diferencia * diferencia;
    }

    if (media_out != NULL) *media_out = (float)media;
    if (desviacion_out != NULL) *desviacion_out = (float)sqrt(suma_cuadrados / (double)cantidad);
}

static int consultar_entero_unico(sqlite3 *db, const char *sql, int *valor_out) {
    sqlite3_stmt *consulta = NULL;
    int resultado = sqlite3_prepare_v2(db, sql, -1, &consulta, NULL);

    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }
    if (sqlite3_step(consulta) == SQLITE_ROW) {
        *valor_out = sqlite3_column_int(consulta, 0);
        sqlite3_finalize(consulta);
        return BD_OK;
    }
    sqlite3_finalize(consulta);
    return BD_ERR_SQL;
}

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
) {
    static const char *SQL_CONTAR_VEHICULOS = "SELECT COUNT(*) FROM vehiculos WHERE activo = 1;";
    static const char *SQL_CONTAR_DIAGNOSTICOS = "SELECT COUNT(*) FROM diagnosticos;";
    static const char *SQL_VALORES_DIAGNOSTICOS =
        "SELECT prob_principal, CAST(gravedad_final AS REAL), "
        "       (costo_min_est + costo_max_est) * 0.5 "
        "FROM diagnosticos;";
    static const char *SQL_VALORES_VEHICULOS =
        "SELECT kilometraje, consumo FROM vehiculos WHERE activo = 1;";

    sqlite3_stmt *consulta = NULL;
    int cantidad_vehiculos = 0, cantidad_diagnosticos = 0, indice = 0, resultado;
    float *probabilidades = NULL, *gravedades = NULL, *costos = NULL;
    float *kilometrajes = NULL, *consumos = NULL;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    if (consultar_entero_unico(db, SQL_CONTAR_VEHICULOS, &cantidad_vehiculos) != BD_OK ||
        consultar_entero_unico(db, SQL_CONTAR_DIAGNOSTICOS, &cantidad_diagnosticos) != BD_OK) {
        return BD_ERR_SQL;
    }

    if (total_vehiculos_activos != NULL) *total_vehiculos_activos = cantidad_vehiculos;
    if (total_diagnosticos != NULL) *total_diagnosticos = cantidad_diagnosticos;

    if (cantidad_vehiculos > 0) {
        kilometrajes = (float *)malloc((size_t)cantidad_vehiculos * sizeof(float));
        consumos = (float *)malloc((size_t)cantidad_vehiculos * sizeof(float));
        if (kilometrajes == NULL || consumos == NULL) {
            free(kilometrajes);
            free(consumos);
            return BD_ERR_MEMORIA;
        }
        resultado = sqlite3_prepare_v2(db, SQL_VALORES_VEHICULOS, -1, &consulta, NULL);
        if (resultado != SQLITE_OK) {
            free(kilometrajes);
            free(consumos);
            return BD_ERR_SQL;
        }
        indice = 0;
        while (indice < cantidad_vehiculos && sqlite3_step(consulta) == SQLITE_ROW) {
            kilometrajes[indice] = (float)sqlite3_column_double(consulta, 0);
            consumos[indice] = (float)sqlite3_column_double(consulta, 1);
            indice++;
        }
        sqlite3_finalize(consulta);
        calcular_media_desviacion(kilometrajes, indice, prom_km, desv_km);
        calcular_media_desviacion(consumos, indice, prom_consumo, desv_consumo);
        free(kilometrajes);
        free(consumos);
    } else {
        calcular_media_desviacion(NULL, 0, prom_km, desv_km);
        calcular_media_desviacion(NULL, 0, prom_consumo, desv_consumo);
    }

    if (cantidad_diagnosticos > 0) {
        probabilidades = (float *)malloc((size_t)cantidad_diagnosticos * sizeof(float));
        gravedades = (float *)malloc((size_t)cantidad_diagnosticos * sizeof(float));
        costos = (float *)malloc((size_t)cantidad_diagnosticos * sizeof(float));
        if (probabilidades == NULL || gravedades == NULL || costos == NULL) {
            free(probabilidades);
            free(gravedades);
            free(costos);
            return BD_ERR_MEMORIA;
        }
        resultado = sqlite3_prepare_v2(db, SQL_VALORES_DIAGNOSTICOS, -1, &consulta, NULL);
        if (resultado != SQLITE_OK) {
            free(probabilidades);
            free(gravedades);
            free(costos);
            return BD_ERR_SQL;
        }
        indice = 0;
        while (indice < cantidad_diagnosticos && sqlite3_step(consulta) == SQLITE_ROW) {
            probabilidades[indice] = (float)sqlite3_column_double(consulta, 0);
            gravedades[indice] = (float)sqlite3_column_double(consulta, 1);
            costos[indice] = (float)sqlite3_column_double(consulta, 2);
            indice++;
        }
        sqlite3_finalize(consulta);
        calcular_media_desviacion(probabilidades, indice, prom_prob, desv_prob);
        calcular_media_desviacion(gravedades, indice, prom_gravedad, desv_gravedad);
        calcular_media_desviacion(costos, indice, prom_costo_medio, desv_costo_medio);
        free(probabilidades);
        free(gravedades);
        free(costos);
    } else {
        calcular_media_desviacion(NULL, 0, prom_prob, desv_prob);
        calcular_media_desviacion(NULL, 0, prom_gravedad, desv_gravedad);
        calcular_media_desviacion(NULL, 0, prom_costo_medio, desv_costo_medio);
    }

    return BD_OK;
}

int estadisticas_frecuencia_fallas(
    sqlite3 *db,
    int conteo_fallas[NUM_FALLAS],
    float porcentaje_fallas[NUM_FALLAS],
    int *total_diag_out
) {
    static const char *SQL_FRECUENCIA =
        "SELECT id_falla_principal, COUNT(*) FROM diagnosticos GROUP BY id_falla_principal;";
    sqlite3_stmt *consulta = NULL;
    int indice, id_falla, cantidad, total = 0, resultado;

    if (db == NULL || conteo_fallas == NULL || porcentaje_fallas == NULL) {
        return BD_ERR_PARAM;
    }

    for (indice = 0; indice < NUM_FALLAS; indice++) {
        conteo_fallas[indice] = 0;
        porcentaje_fallas[indice] = 0.0f;
    }

    resultado = sqlite3_prepare_v2(db, SQL_FRECUENCIA, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    while ((resultado = sqlite3_step(consulta)) == SQLITE_ROW) {
        id_falla = sqlite3_column_int(consulta, 0);
        cantidad = sqlite3_column_int(consulta, 1);
        if (id_falla >= 0 && id_falla < NUM_FALLAS) {
            conteo_fallas[id_falla] = cantidad;
            total += cantidad;
        }
    }
    sqlite3_finalize(consulta);

    if (resultado != SQLITE_DONE) {
        return BD_ERR_SQL;
    }

    if (total > 0) {
        for (indice = 0; indice < NUM_FALLAS; indice++) {
            porcentaje_fallas[indice] = ((float)conteo_fallas[indice] * 100.0f) / (float)total;
        }
    }
    if (total_diag_out != NULL) {
        *total_diag_out = total;
    }
    return BD_OK;
}

int estadisticas_frecuencia_sintomas(
    sqlite3 *db,
    int conteo_sintomas[NUM_SINTOMAS],
    float porcentaje_sintomas[NUM_SINTOMAS],
    int *total_reportes_out
) {
    static const char *SQL_FRECUENCIA =
        "SELECT id_sintoma, COUNT(*) FROM diagnostico_sintomas GROUP BY id_sintoma;";
    sqlite3_stmt *consulta = NULL;
    int indice, id_sintoma, cantidad, total = 0, resultado;

    if (db == NULL || conteo_sintomas == NULL || porcentaje_sintomas == NULL) {
        return BD_ERR_PARAM;
    }

    for (indice = 0; indice < NUM_SINTOMAS; indice++) {
        conteo_sintomas[indice] = 0;
        porcentaje_sintomas[indice] = 0.0f;
    }

    resultado = sqlite3_prepare_v2(db, SQL_FRECUENCIA, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    while ((resultado = sqlite3_step(consulta)) == SQLITE_ROW) {
        id_sintoma = sqlite3_column_int(consulta, 0);
        cantidad = sqlite3_column_int(consulta, 1);
        if (id_sintoma >= 0 && id_sintoma < NUM_SINTOMAS) {
            conteo_sintomas[id_sintoma] = cantidad;
            total += cantidad;
        }
    }
    sqlite3_finalize(consulta);

    if (resultado != SQLITE_DONE) {
        return BD_ERR_SQL;
    }

    if (total > 0) {
        for (indice = 0; indice < NUM_SINTOMAS; indice++) {
            porcentaje_sintomas[indice] = ((float)conteo_sintomas[indice] * 100.0f) / (float)total;
        }
    }
    if (total_reportes_out != NULL) {
        *total_reportes_out = total;
    }
    return BD_OK;
}

int estadisticas_frecuencia_gravedad(
    sqlite3 *db,
    int conteo_grav[4],
    float porcentaje_grav[4],
    int *total_diag_out
) {
    static const char *SQL_FRECUENCIA =
        "SELECT gravedad_final, COUNT(*) FROM diagnosticos GROUP BY gravedad_final;";
    sqlite3_stmt *consulta = NULL;
    int indice, gravedad, cantidad, total = 0, resultado;

    if (db == NULL || conteo_grav == NULL || porcentaje_grav == NULL) {
        return BD_ERR_PARAM;
    }

    for (indice = 0; indice < 4; indice++) {
        conteo_grav[indice] = 0;
        porcentaje_grav[indice] = 0.0f;
    }

    resultado = sqlite3_prepare_v2(db, SQL_FRECUENCIA, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    while ((resultado = sqlite3_step(consulta)) == SQLITE_ROW) {
        gravedad = sqlite3_column_int(consulta, 0);
        cantidad = sqlite3_column_int(consulta, 1);
        if (gravedad >= GRAVEDAD_BAJA && gravedad <= GRAVEDAD_CRITICA) {
            conteo_grav[gravedad - 1] = cantidad;
            total += cantidad;
        }
    }
    sqlite3_finalize(consulta);

    if (resultado != SQLITE_DONE) {
        return BD_ERR_SQL;
    }

    if (total > 0) {
        for (indice = 0; indice < 4; indice++) {
            porcentaje_grav[indice] = ((float)conteo_grav[indice] * 100.0f) / (float)total;
        }
    }
    if (total_diag_out != NULL) {
        *total_diag_out = total;
    }
    return BD_OK;
}

int estadisticas_mostrar_resumen(sqlite3 *db) {
    int total_vehiculos = 0, total_diagnosticos = 0;
    int conteo_gravedad[4], total_gravedad = 0, indice, resultado;
    float promedio_probabilidad = 0, desviacion_probabilidad = 0;
    float promedio_gravedad = 0, desviacion_gravedad = 0;
    float promedio_costo = 0, desviacion_costo = 0;
    float promedio_kilometraje = 0, desviacion_kilometraje = 0;
    float promedio_consumo = 0, desviacion_consumo = 0;
    float porcentaje_gravedad[4];

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    resultado = estadisticas_resumen_general(
        db, &total_vehiculos, &total_diagnosticos,
        &promedio_probabilidad, &desviacion_probabilidad,
        &promedio_gravedad, &desviacion_gravedad,
        &promedio_costo, &desviacion_costo,
        &promedio_kilometraje, &desviacion_kilometraje,
        &promedio_consumo, &desviacion_consumo
    );
    if (resultado != BD_OK) {
        return resultado;
    }

    printf("\n=== RESUMEN ESTADISTICO GENERAL ===\n");
    printf("Vehiculos activos:          %d\n", total_vehiculos);
    printf("Diagnosticos registrados:   %d\n", total_diagnosticos);
    printf("Kilometraje promedio:       %.1f km  (DE: %.1f)\n", promedio_kilometraje, desviacion_kilometraje);
    printf("Consumo promedio:           %.2f km/L (DE: %.2f)\n", promedio_consumo, desviacion_consumo);
    printf("Probabilidad promedio:      %.2f%%    (DE: %.2f%%)\n", promedio_probabilidad * 100.0f, desviacion_probabilidad * 100.0f);
    printf("Gravedad promedio (1..4):   %.2f     (DE: %.2f)\n", promedio_gravedad, desviacion_gravedad);
    printf("Costo medio estimado (USD): $%.2f  (DE: $%.2f)\n", promedio_costo, desviacion_costo);

    if (estadisticas_frecuencia_gravedad(db, conteo_gravedad, porcentaje_gravedad, &total_gravedad) == BD_OK && total_gravedad > 0) {
        printf("\nDistribucion por gravedad:\n");
        for (indice = 0; indice < 4; indice++) {
            printf("  %-10s : %3d (%5.1f%%)\n",
                   sintomas_texto_gravedad(indice + 1), conteo_gravedad[indice], porcentaje_gravedad[indice]);
        }
    }
    return BD_OK;
}

int estadisticas_mostrar_fallas_frecuentes(sqlite3 *db) {
    static const char *SQL_FALLAS =
        "SELECT f.id_falla, f.nombre, COUNT(d.id_diagnostico) AS total "
        "FROM diagnosticos d "
        "INNER JOIN fallas f ON f.id_falla = d.id_falla_principal "
        "GROUP BY f.id_falla, f.nombre "
        "ORDER BY total DESC, f.id_falla ASC;";
    sqlite3_stmt *consulta = NULL;
    int total_diagnosticos = 0, resultado, filas = 0, cantidad;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    if (consultar_entero_unico(db, "SELECT COUNT(*) FROM diagnosticos;", &total_diagnosticos) != BD_OK) {
        return BD_ERR_SQL;
    }
    if (total_diagnosticos == 0) {
        printf("\n  No hay diagnosticos registrados para analizar fallas.\n");
        return 0;
    }

    resultado = sqlite3_prepare_v2(db, SQL_FALLAS, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    printf("\n=== FALLAS MAS FRECUENTES ===\n");
    printf("%-3s | %-30s | %-10s | %s\n", "ID", "Falla", "Frecuencia", "Porcentaje");
    printf("-------------------------------------------------------------\n");
    while ((resultado = sqlite3_step(consulta)) == SQLITE_ROW) {
        cantidad = sqlite3_column_int(consulta, 2);
        printf("%-3d | %-30s | %-10d | %6.2f%%\n",
               sqlite3_column_int(consulta, 0),
               (const char *)sqlite3_column_text(consulta, 1),
               cantidad,
               ((double)cantidad * 100.0) / (double)total_diagnosticos);
        filas++;
    }
    sqlite3_finalize(consulta);

    return (resultado == SQLITE_DONE) ? filas : BD_ERR_SQL;
}

int estadisticas_mostrar_sintomas_mas_reportados(sqlite3 *db) {
    static const char *SQL_SINTOMAS =
        "SELECT s.id_sintoma, s.nombre, s.categoria, COUNT(ds.id_diagnostico) AS total "
        "FROM diagnostico_sintomas ds "
        "INNER JOIN sintomas s ON s.id_sintoma = ds.id_sintoma "
        "GROUP BY s.id_sintoma, s.nombre, s.categoria "
        "ORDER BY total DESC, s.id_sintoma ASC;";
    sqlite3_stmt *consulta = NULL;
    int total_reportes = 0, resultado, filas = 0, cantidad;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    if (consultar_entero_unico(db, "SELECT COUNT(*) FROM diagnostico_sintomas;", &total_reportes) != BD_OK) {
        return BD_ERR_SQL;
    }
    if (total_reportes == 0) {
        printf("\n  No hay sintomas reportados en diagnosticos.\n");
        return 0;
    }

    resultado = sqlite3_prepare_v2(db, SQL_SINTOMAS, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    printf("\n=== SINTOMAS MAS REPORTADOS ===\n");
    printf("%-3s | %-32s | %-24s | %-6s | %s\n", "ID", "Sintoma", "Categoria", "Veces", "Porc.");
    printf("------------------------------------------------------------------------------------\n");
    while ((resultado = sqlite3_step(consulta)) == SQLITE_ROW) {
        cantidad = sqlite3_column_int(consulta, 3);
        printf("%-3d | %-32s | %-24s | %-6d | %5.1f%%\n",
               sqlite3_column_int(consulta, 0),
               (const char *)sqlite3_column_text(consulta, 1),
               (const char *)sqlite3_column_text(consulta, 2),
               cantidad,
               ((double)cantidad * 100.0) / (double)total_reportes);
        filas++;
    }
    sqlite3_finalize(consulta);

    return (resultado == SQLITE_DONE) ? filas : BD_ERR_SQL;
}

int estadisticas_mostrar_marcas_incidencias(sqlite3 *db) {
    static const char *SQL_MARCAS =
        "SELECT v.marca, COUNT(d.id_diagnostico) AS total, "
        "       AVG(CAST(d.gravedad_final AS REAL)) AS grav_prom, "
        "       AVG((d.costo_min_est + d.costo_max_est) * 0.5) AS costo_prom "
        "FROM diagnosticos d "
        "INNER JOIN vehiculos v ON v.id_vehiculo = d.id_vehiculo "
        "GROUP BY v.marca "
        "ORDER BY total DESC, v.marca ASC;";
    sqlite3_stmt *consulta = NULL;
    int total_diagnosticos = 0, resultado, filas = 0, cantidad;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    if (consultar_entero_unico(db, "SELECT COUNT(*) FROM diagnosticos;", &total_diagnosticos) != BD_OK) {
        return BD_ERR_SQL;
    }
    if (total_diagnosticos == 0) {
        printf("\n  No hay incidencias registradas por marca.\n");
        return 0;
    }

    resultado = sqlite3_prepare_v2(db, SQL_MARCAS, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    printf("\n=== MARCAS CON MAS INCIDENCIAS ===\n");
    printf("%-18s | %-10s | %-8s | %-10s | %s\n",
           "Marca", "Incid.", "Porc.", "Grav.Prom", "Costo Prom. USD");
    printf("------------------------------------------------------------------------\n");
    while ((resultado = sqlite3_step(consulta)) == SQLITE_ROW) {
        cantidad = sqlite3_column_int(consulta, 1);
        printf("%-18s | %-10d | %6.2f%%  | %9.2f  | $%.2f\n",
               (const char *)sqlite3_column_text(consulta, 0),
               cantidad,
               ((double)cantidad * 100.0) / (double)total_diagnosticos,
               sqlite3_column_double(consulta, 2),
               sqlite3_column_double(consulta, 3));
        filas++;
    }
    sqlite3_finalize(consulta);

    return (resultado == SQLITE_DONE) ? filas : BD_ERR_SQL;
}

int estadisticas_mostrar_tendencias_mensuales(sqlite3 *db) {
    static const char *SQL_TENDENCIAS =
        "SELECT substr(fecha, 1, 7) AS mes, COUNT(*) AS total, "
        "       AVG((costo_min_est + costo_max_est) * 0.5) AS costo_prom, "
        "       AVG(CAST(gravedad_final AS REAL)) AS grav_prom "
        "FROM diagnosticos "
        "GROUP BY mes "
        "ORDER BY mes ASC;";
    sqlite3_stmt *consulta = NULL;
    int resultado, filas = 0;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    resultado = sqlite3_prepare_v2(db, SQL_TENDENCIAS, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    while ((resultado = sqlite3_step(consulta)) == SQLITE_ROW) {
        if (filas == 0) {
            printf("\n=== TENDENCIAS HISTORICAS (POR MES) ===\n");
            printf("%-10s | %-12s | %-16s | %s\n",
                   "Mes", "Diagnosticos", "Costo Prom. USD", "Gravedad Prom.");
            printf("-------------------------------------------------------------\n");
        }
        printf("%-10s | %-12d | $%-15.2f | %.2f\n",
               (const char *)sqlite3_column_text(consulta, 0),
               sqlite3_column_int(consulta, 1),
               sqlite3_column_double(consulta, 2),
               sqlite3_column_double(consulta, 3));
        filas++;
    }
    sqlite3_finalize(consulta);

    if (resultado != SQLITE_DONE) {
        return BD_ERR_SQL;
    }
    if (filas == 0) {
        printf("\n  No hay datos historicos suficientes.\n");
    }
    return filas;
}

int estadisticas_mostrar_componentes_afectados(sqlite3 *db) {
    static const char *SQL_COMPONENTES =
        "SELECT s.categoria, COUNT(*) AS reportes, "
        "       AVG(CAST(d.gravedad_final AS REAL)) AS grav_prom, "
        "       AVG((d.costo_min_est + d.costo_max_est) * 0.5) AS costo_prom "
        "FROM diagnostico_sintomas ds "
        "INNER JOIN sintomas s ON s.id_sintoma = ds.id_sintoma "
        "INNER JOIN diagnosticos d ON d.id_diagnostico = ds.id_diagnostico "
        "GROUP BY s.categoria "
        "ORDER BY reportes DESC, s.categoria ASC;";
    sqlite3_stmt *consulta = NULL;
    int total_reportes = 0, resultado, filas = 0, cantidad;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    if (consultar_entero_unico(db, "SELECT COUNT(*) FROM diagnostico_sintomas;", &total_reportes) != BD_OK) {
        return BD_ERR_SQL;
    }
    if (total_reportes == 0) {
        printf("\n  No hay reportes de sintomas para analizar componentes afectados.\n");
        return 0;
    }

    resultado = sqlite3_prepare_v2(db, SQL_COMPONENTES, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    printf("\n=== COMPONENTES / SISTEMAS MAS AFECTADOS ===\n");
    printf("%-28s | %-8s | %-7s | %-9s | %s\n",
           "Sistema / Componente", "Reportes", "Porc.", "Grav.Prom", "Costo Prom. USD");
    printf("------------------------------------------------------------------------------------\n");
    while ((resultado = sqlite3_step(consulta)) == SQLITE_ROW) {
        cantidad = sqlite3_column_int(consulta, 1);
        printf("%-28s | %-8d | %5.1f%%  | %9.2f | $%.2f\n",
               (const char *)sqlite3_column_text(consulta, 0),
               cantidad,
               ((double)cantidad * 100.0) / (double)total_reportes,
               sqlite3_column_double(consulta, 2),
               sqlite3_column_double(consulta, 3));
        filas++;
    }
    sqlite3_finalize(consulta);

    return (resultado == SQLITE_DONE) ? filas : BD_ERR_SQL;
}

void estadisticas_menu_gestion(sqlite3 *db) {
    int opcion;

    if (db == NULL) {
        return;
    }

    do {
        printf("\n========================================\n");
        printf("       ESTADISTICAS Y TENDENCIAS\n");
        printf("========================================\n");
        printf("1. Resumen general (promedios y desviaciones estandar)\n");
        printf("2. Fallas mas frecuentes\n");
        printf("3. Sintomas mas reportados\n");
        printf("4. Marcas con mas incidencias\n");
        printf("5. Tendencias historicas mensuales\n");
        printf("6. Componentes / sistemas mas afectados\n");
        printf("0. Volver\n");
        opcion = leer_entero_rango("Seleccione una opcion: ", 0, 6);

        if (opcion == 1) estadisticas_mostrar_resumen(db);
        if (opcion == 2) estadisticas_mostrar_fallas_frecuentes(db);
        if (opcion == 3) estadisticas_mostrar_sintomas_mas_reportados(db);
        if (opcion == 4) estadisticas_mostrar_marcas_incidencias(db);
        if (opcion == 5) estadisticas_mostrar_tendencias_mensuales(db);
        if (opcion == 6) estadisticas_mostrar_componentes_afectados(db);
    } while (opcion != 0);
}
