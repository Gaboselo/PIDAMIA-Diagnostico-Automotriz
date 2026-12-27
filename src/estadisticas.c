#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "estadisticas.h"
#include "bd.h"
#include "sintomas.h"
#include "validaciones.h"

/* Calcula promedio y desviacion estandar poblacional sobre un arreglo float */
static void calcular_media_desv(const float *vals, int n, float *media_out, float *desv_out) {
    double suma = 0.0, suma_cuad = 0.0, media = 0.0, diff;
    int i;

    if (vals == NULL || n <= 0) {
        if (media_out != NULL) *media_out = 0.0f;
        if (desv_out != NULL)  *desv_out = 0.0f;
        return;
    }

    for (i = 0; i < n; i++) {
        suma += (double)vals[i];
    }
    media = suma / (double)n;

    for (i = 0; i < n; i++) {
        diff = (double)vals[i] - media;
        suma_cuad += diff * diff;
    }

    if (media_out != NULL) *media_out = (float)media;
    if (desv_out != NULL)  *desv_out = (float)sqrt(suma_cuad / (double)n);
}

static int consultar_entero_unico(sqlite3 *db, const char *sql, int *out) {
    sqlite3_stmt *stmt = NULL;
    int rc;

    rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        *out = sqlite3_column_int(stmt, 0);
        sqlite3_finalize(stmt);
        return BD_OK;
    }
    sqlite3_finalize(stmt);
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
    static const char *SQL_COUNT_VEH = "SELECT COUNT(*) FROM vehiculos WHERE activo = 1;";
    static const char *SQL_COUNT_DIAG = "SELECT COUNT(*) FROM diagnosticos;";
    static const char *SQL_DIAG_VALS =
        "SELECT prob_principal, CAST(gravedad_final AS REAL), "
        "       (costo_min_est + costo_max_est) * 0.5 "
        "FROM diagnosticos;";
    static const char *SQL_VEH_VALS =
        "SELECT kilometraje, consumo FROM vehiculos WHERE activo = 1;";

    sqlite3_stmt *stmt = NULL;
    int n_veh = 0, n_diag = 0, i = 0, rc;
    float *probs = NULL, *gravs = NULL, *costos = NULL;
    float *kms = NULL, *conss = NULL;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    if (consultar_entero_unico(db, SQL_COUNT_VEH, &n_veh) != BD_OK ||
        consultar_entero_unico(db, SQL_COUNT_DIAG, &n_diag) != BD_OK) {
        return BD_ERR_SQL;
    }

    if (total_vehiculos_activos != NULL) *total_vehiculos_activos = n_veh;
    if (total_diagnosticos != NULL)      *total_diagnosticos = n_diag;

    /* Estadisticas de vehiculos activos */
    if (n_veh > 0) {
        kms = (float *)malloc((size_t)n_veh * sizeof(float));
        conss = (float *)malloc((size_t)n_veh * sizeof(float));
        if (kms == NULL || conss == NULL) {
            free(kms);
            free(conss);
            return BD_ERR_MEMORIA;
        }
        rc = sqlite3_prepare_v2(db, SQL_VEH_VALS, -1, &stmt, NULL);
        if (rc != SQLITE_OK) {
            free(kms);
            free(conss);
            return BD_ERR_SQL;
        }
        i = 0;
        while (i < n_veh && sqlite3_step(stmt) == SQLITE_ROW) {
            kms[i] = (float)sqlite3_column_double(stmt, 0);
            conss[i] = (float)sqlite3_column_double(stmt, 1);
            i++;
        }
        sqlite3_finalize(stmt);
        calcular_media_desv(kms, i, prom_km, desv_km);
        calcular_media_desv(conss, i, prom_consumo, desv_consumo);
        free(kms);
        free(conss);
    } else {
        calcular_media_desv(NULL, 0, prom_km, desv_km);
        calcular_media_desv(NULL, 0, prom_consumo, desv_consumo);
    }

    /* Estadisticas de diagnosticos */
    if (n_diag > 0) {
        probs = (float *)malloc((size_t)n_diag * sizeof(float));
        gravs = (float *)malloc((size_t)n_diag * sizeof(float));
        costos = (float *)malloc((size_t)n_diag * sizeof(float));
        if (probs == NULL || gravs == NULL || costos == NULL) {
            free(probs);
            free(gravs);
            free(costos);
            return BD_ERR_MEMORIA;
        }
        rc = sqlite3_prepare_v2(db, SQL_DIAG_VALS, -1, &stmt, NULL);
        if (rc != SQLITE_OK) {
            free(probs);
            free(gravs);
            free(costos);
            return BD_ERR_SQL;
        }
        i = 0;
        while (i < n_diag && sqlite3_step(stmt) == SQLITE_ROW) {
            probs[i] = (float)sqlite3_column_double(stmt, 0);
            gravs[i] = (float)sqlite3_column_double(stmt, 1);
            costos[i] = (float)sqlite3_column_double(stmt, 2);
            i++;
        }
        sqlite3_finalize(stmt);
        calcular_media_desv(probs, i, prom_prob, desv_prob);
        calcular_media_desv(gravs, i, prom_gravedad, desv_gravedad);
        calcular_media_desv(costos, i, prom_costo_medio, desv_costo_medio);
        free(probs);
        free(gravs);
        free(costos);
    } else {
        calcular_media_desv(NULL, 0, prom_prob, desv_prob);
        calcular_media_desv(NULL, 0, prom_gravedad, desv_gravedad);
        calcular_media_desv(NULL, 0, prom_costo_medio, desv_costo_medio);
    }

    return BD_OK;
}

int estadisticas_frecuencia_fallas(
    sqlite3 *db,
    int conteo_fallas[NUM_FALLAS],
    float porcentaje_fallas[NUM_FALLAS],
    int *total_diag_out
) {
    static const char *SQL_FREQ =
        "SELECT id_falla_principal, COUNT(*) FROM diagnosticos GROUP BY id_falla_principal;";
    sqlite3_stmt *stmt = NULL;
    int i, id, c, total = 0, rc;

    if (db == NULL || conteo_fallas == NULL || porcentaje_fallas == NULL) {
        return BD_ERR_PARAM;
    }

    for (i = 0; i < NUM_FALLAS; i++) {
        conteo_fallas[i] = 0;
        porcentaje_fallas[i] = 0.0f;
    }

    rc = sqlite3_prepare_v2(db, SQL_FREQ, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        id = sqlite3_column_int(stmt, 0);
        c = sqlite3_column_int(stmt, 1);
        if (id >= 0 && id < NUM_FALLAS) {
            conteo_fallas[id] = c;
            total += c;
        }
    }
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        return BD_ERR_SQL;
    }

    if (total > 0) {
        for (i = 0; i < NUM_FALLAS; i++) {
            porcentaje_fallas[i] = ((float)conteo_fallas[i] * 100.0f) / (float)total;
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
    static const char *SQL_FREQ =
        "SELECT id_sintoma, COUNT(*) FROM diagnostico_sintomas GROUP BY id_sintoma;";
    sqlite3_stmt *stmt = NULL;
    int i, id, c, total = 0, rc;

    if (db == NULL || conteo_sintomas == NULL || porcentaje_sintomas == NULL) {
        return BD_ERR_PARAM;
    }

    for (i = 0; i < NUM_SINTOMAS; i++) {
        conteo_sintomas[i] = 0;
        porcentaje_sintomas[i] = 0.0f;
    }

    rc = sqlite3_prepare_v2(db, SQL_FREQ, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        id = sqlite3_column_int(stmt, 0);
        c = sqlite3_column_int(stmt, 1);
        if (id >= 0 && id < NUM_SINTOMAS) {
            conteo_sintomas[id] = c;
            total += c;
        }
    }
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        return BD_ERR_SQL;
    }

    if (total > 0) {
        for (i = 0; i < NUM_SINTOMAS; i++) {
            porcentaje_sintomas[i] = ((float)conteo_sintomas[i] * 100.0f) / (float)total;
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
    static const char *SQL_FREQ =
        "SELECT gravedad_final, COUNT(*) FROM diagnosticos GROUP BY gravedad_final;";
    sqlite3_stmt *stmt = NULL;
    int i, g, c, total = 0, rc;

    if (db == NULL || conteo_grav == NULL || porcentaje_grav == NULL) {
        return BD_ERR_PARAM;
    }

    for (i = 0; i < 4; i++) {
        conteo_grav[i] = 0;
        porcentaje_grav[i] = 0.0f;
    }

    rc = sqlite3_prepare_v2(db, SQL_FREQ, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        g = sqlite3_column_int(stmt, 0);
        c = sqlite3_column_int(stmt, 1);
        if (g >= GRAVEDAD_BAJA && g <= GRAVEDAD_CRITICA) {
            conteo_grav[g - 1] = c;
            total += c;
        }
    }
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        return BD_ERR_SQL;
    }

    if (total > 0) {
        for (i = 0; i < 4; i++) {
            porcentaje_grav[i] = ((float)conteo_grav[i] * 100.0f) / (float)total;
        }
    }
    if (total_diag_out != NULL) {
        *total_diag_out = total;
    }
    return BD_OK;
}

int estadisticas_mostrar_resumen(sqlite3 *db) {
    int n_veh = 0, n_diag = 0, conteo_grav[4], total_g = 0, i, rc;
    float p_prob = 0, d_prob = 0, p_grav = 0, d_grav = 0;
    float p_costo = 0, d_costo = 0, p_km = 0, d_km = 0, p_cons = 0, d_cons = 0;
    float porc_grav[4];

    rc = estadisticas_resumen_general(
        db, &n_veh, &n_diag,
        &p_prob, &d_prob,
        &p_grav, &d_grav,
        &p_costo, &d_costo,
        &p_km, &d_km,
        &p_cons, &d_cons
    );
    if (rc != BD_OK) {
        return rc;
    }

    printf("\n=== RESUMEN ESTADISTICO GENERAL ===\n");
    printf("Vehiculos activos:          %d\n", n_veh);
    printf("Diagnosticos registrados:   %d\n", n_diag);
    printf("Kilometraje promedio:       %.1f km  (DE: %.1f)\n", p_km, d_km);
    printf("Consumo promedio:           %.2f km/L (DE: %.2f)\n", p_cons, d_cons);
    printf("Probabilidad promedio:      %.2f%%    (DE: %.2f%%)\n", p_prob * 100.0f, d_prob * 100.0f);
    printf("Gravedad promedio (1..4):   %.2f     (DE: %.2f)\n", p_grav, d_grav);
    printf("Costo medio estimado (USD): $%.2f  (DE: $%.2f)\n", p_costo, d_costo);

    if (estadisticas_frecuencia_gravedad(db, conteo_grav, porc_grav, &total_g) == BD_OK && total_g > 0) {
        printf("\nDistribucion por gravedad:\n");
        for (i = 0; i < 4; i++) {
            printf("  %-10s : %3d (%5.1f%%)\n",
                   sintomas_texto_gravedad(i + 1), conteo_grav[i], porc_grav[i]);
        }
    }
    return BD_OK;
}

int estadisticas_mostrar_fallas_frecuentes(sqlite3 *db) {
    static const char *SQL_TOP =
        "SELECT f.id_falla, f.nombre, COUNT(d.id_diagnostico) AS total "
        "FROM diagnosticos d "
        "INNER JOIN fallas f ON f.id_falla = d.id_falla_principal "
        "GROUP BY f.id_falla, f.nombre "
        "ORDER BY total DESC, f.id_falla ASC;";
    sqlite3_stmt *stmt = NULL;
    int total_diag = 0, rc, filas = 0, c;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }
    if (consultar_entero_unico(db, "SELECT COUNT(*) FROM diagnosticos;", &total_diag) != BD_OK) {
        return BD_ERR_SQL;
    }
    if (total_diag == 0) {
        printf("\n  No hay diagnosticos registrados para analizar fallas.\n");
        return 0;
    }

    rc = sqlite3_prepare_v2(db, SQL_TOP, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    printf("\n=== FALLAS MAS FRECUENTES ===\n");
    printf("%-3s | %-30s | %-10s | %s\n", "ID", "Falla", "Frecuencia", "Porcentaje");
    printf("-------------------------------------------------------------\n");
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        c = sqlite3_column_int(stmt, 2);
        printf("%-3d | %-30s | %-10d | %6.2f%%\n",
               sqlite3_column_int(stmt, 0),
               (const char *)sqlite3_column_text(stmt, 1),
               c,
               ((double)c * 100.0) / (double)total_diag);
        filas++;
    }
    sqlite3_finalize(stmt);

    return (rc == SQLITE_DONE) ? filas : BD_ERR_SQL;
}

int estadisticas_mostrar_sintomas_mas_reportados(sqlite3 *db) {
    static const char *SQL_TOP =
        "SELECT s.id_sintoma, s.nombre, s.categoria, COUNT(ds.id_diagnostico) AS total "
        "FROM diagnostico_sintomas ds "
        "INNER JOIN sintomas s ON s.id_sintoma = ds.id_sintoma "
        "GROUP BY s.id_sintoma, s.nombre, s.categoria "
        "ORDER BY total DESC, s.id_sintoma ASC;";
    sqlite3_stmt *stmt = NULL;
    int total_rep = 0, rc, filas = 0, c;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }
    if (consultar_entero_unico(db, "SELECT COUNT(*) FROM diagnostico_sintomas;", &total_rep) != BD_OK) {
        return BD_ERR_SQL;
    }
    if (total_rep == 0) {
        printf("\n  No hay sintomas reportados en diagnosticos.\n");
        return 0;
    }

    rc = sqlite3_prepare_v2(db, SQL_TOP, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    printf("\n=== SINTOMAS MAS REPORTADOS ===\n");
    printf("%-3s | %-32s | %-24s | %-6s | %s\n", "ID", "Sintoma", "Categoria", "Veces", "Porc.");
    printf("------------------------------------------------------------------------------------\n");
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        c = sqlite3_column_int(stmt, 3);
        printf("%-3d | %-32s | %-24s | %-6d | %5.1f%%\n",
               sqlite3_column_int(stmt, 0),
               (const char *)sqlite3_column_text(stmt, 1),
               (const char *)sqlite3_column_text(stmt, 2),
               c,
               ((double)c * 100.0) / (double)total_rep);
        filas++;
    }
    sqlite3_finalize(stmt);

    return (rc == SQLITE_DONE) ? filas : BD_ERR_SQL;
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
    sqlite3_stmt *stmt = NULL;
    int total_diag = 0, rc, filas = 0, c;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }
    if (consultar_entero_unico(db, "SELECT COUNT(*) FROM diagnosticos;", &total_diag) != BD_OK) {
        return BD_ERR_SQL;
    }
    if (total_diag == 0) {
        printf("\n  No hay incidencias registradas por marca.\n");
        return 0;
    }

    rc = sqlite3_prepare_v2(db, SQL_MARCAS, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    printf("\n=== MARCAS CON MAS INCIDENCIAS ===\n");
    printf("%-18s | %-10s | %-8s | %-10s | %s\n",
           "Marca", "Incid.", "Porc.", "Grav.Prom", "Costo Prom. USD");
    printf("------------------------------------------------------------------------\n");
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        c = sqlite3_column_int(stmt, 1);
        printf("%-18s | %-10d | %6.2f%%  | %9.2f  | $%.2f\n",
               (const char *)sqlite3_column_text(stmt, 0),
               c,
               ((double)c * 100.0) / (double)total_diag,
               sqlite3_column_double(stmt, 2),
               sqlite3_column_double(stmt, 3));
        filas++;
    }
    sqlite3_finalize(stmt);

    return (rc == SQLITE_DONE) ? filas : BD_ERR_SQL;
}

int estadisticas_mostrar_tendencias_mensuales(sqlite3 *db) {
    static const char *SQL_TEND =
        "SELECT substr(fecha, 1, 7) AS mes, COUNT(*) AS total, "
        "       AVG((costo_min_est + costo_max_est) * 0.5) AS costo_prom, "
        "       AVG(CAST(gravedad_final AS REAL)) AS grav_prom "
        "FROM diagnosticos "
        "GROUP BY mes "
        "ORDER BY mes ASC;";
    sqlite3_stmt *stmt = NULL;
    int rc, filas = 0;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    rc = sqlite3_prepare_v2(db, SQL_TEND, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        if (filas == 0) {
            printf("\n=== TENDENCIAS HISTORICAS (POR MES) ===\n");
            printf("%-10s | %-12s | %-16s | %s\n",
                   "Mes", "Diagnosticos", "Costo Prom. USD", "Gravedad Prom.");
            printf("-------------------------------------------------------------\n");
        }
        printf("%-10s | %-12d | $%-15.2f | %.2f\n",
               (const char *)sqlite3_column_text(stmt, 0),
               sqlite3_column_int(stmt, 1),
               sqlite3_column_double(stmt, 2),
               sqlite3_column_double(stmt, 3));
        filas++;
    }
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        return BD_ERR_SQL;
    }
    if (filas == 0) {
        printf("\n  No hay datos historicos suficientes.\n");
    }
    return filas;
}

void estadisticas_menu_gestion(sqlite3 *db) {
    int opcion;

    if (db == NULL) {
        printf("  [Error] Base de datos no inicializada.\n");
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
        printf("0. Volver\n");
        opcion = leer_entero_rango("Seleccione una opcion: ", 0, 5);

        switch (opcion) {
            case 1: estadisticas_mostrar_resumen(db); break;
            case 2: estadisticas_mostrar_fallas_frecuentes(db); break;
            case 3: estadisticas_mostrar_sintomas_mas_reportados(db); break;
            case 4: estadisticas_mostrar_marcas_incidencias(db); break;
            case 5: estadisticas_mostrar_tendencias_mensuales(db); break;
            case 0: break;
        }
    } while (opcion != 0);
}
