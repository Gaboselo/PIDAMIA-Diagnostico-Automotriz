#include <stdio.h>
#include <string.h>
#include "reportes.h"
#include "bd.h"
#include "vehiculos.h"
#include "sintomas.h"
#include "estadisticas.h"
#include "config.h"
#include "validaciones.h"

static void escribir_csv_texto(FILE *fp, const unsigned char *src) {
    const char *s = (src != NULL) ? (const char *)src : "";
    fputc('"', fp);
    while (*s != '\0') {
        if (*s == '"') {
            fputc('"', fp);
        }
        fputc(*s, fp);
        s++;
    }
    fputc('"', fp);
}

static int abrir_archivo_salida(const char *ruta, FILE **fp_out) {
    if (ruta == NULL || ruta[0] == '\0' || fp_out == NULL) {
        return BD_ERR_PARAM;
    }
    *fp_out = fopen(ruta, "w");
    if (*fp_out == NULL) {
        return BD_ERR_ABRIR;
    }
    return BD_OK;
}

int reporte_tecnico_txt(sqlite3 *db, int id_diagnostico, const char *ruta_salida) {
    static const char *SQL_DIAG =
        "SELECT d.id_diagnostico, d.fecha, v.id_vehiculo, v.marca, v.modelo, v.anio, "
        "       v.kilometraje, v.tipo_combustible, v.tipo_transmision, v.estado_general, "
        "       v.consumo, v.mantenimiento_al_dia, "
        "       f.id_falla, f.nombre, f.causas, f.soluciones, "
        "       d.prob_principal, d.gravedad_final, d.costo_min_est, d.costo_max_est, "
        "       d.recomendacion "
        "FROM diagnosticos d "
        "INNER JOIN vehiculos v ON v.id_vehiculo = d.id_vehiculo "
        "INNER JOIN fallas f ON f.id_falla = d.id_falla_principal "
        "WHERE d.id_diagnostico = ?;";
    static const char *SQL_SINT =
        "SELECT s.id_sintoma, s.nombre, s.categoria "
        "FROM diagnostico_sintomas ds "
        "INNER JOIN sintomas s ON s.id_sintoma = ds.id_sintoma "
        "WHERE ds.id_diagnostico = ? ORDER BY s.id_sintoma ASC;";

    sqlite3_stmt *stmt = NULL;
    FILE *fp = NULL;
    int rc, count_sint = 0;

    if (db == NULL || id_diagnostico <= 0) {
        return BD_ERR_PARAM;
    }

    rc = sqlite3_prepare_v2(db, SQL_DIAG, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }
    sqlite3_bind_int(stmt, 1, id_diagnostico);

    rc = sqlite3_step(stmt);
    if (rc != SQLITE_ROW) {
        sqlite3_finalize(stmt);
        return (rc == SQLITE_DONE) ? BD_ERR_NO_ENC : BD_ERR_SQL;
    }

    rc = abrir_archivo_salida(ruta_salida, &fp);
    if (rc != BD_OK) {
        sqlite3_finalize(stmt);
        return rc;
    }

    fprintf(fp, "============================================================\n");
    fprintf(fp, "           PIDAMIA - REPORTE TECNICO DE DIAGNOSTICO\n");
    fprintf(fp, "============================================================\n");
    fprintf(fp, "Diagnostico ID:      %d\n", sqlite3_column_int(stmt, 0));
    fprintf(fp, "Fecha:               %s\n\n", (const char *)sqlite3_column_text(stmt, 1));

    fprintf(fp, "--- DATOS DEL VEHICULO ---\n");
    fprintf(fp, "ID Vehiculo:         %d\n", sqlite3_column_int(stmt, 2));
    fprintf(fp, "Marca / Modelo:      %s %s (%d)\n",
            (const char *)sqlite3_column_text(stmt, 3),
            (const char *)sqlite3_column_text(stmt, 4),
            sqlite3_column_int(stmt, 5));
    fprintf(fp, "Kilometraje:         %.1f km\n", sqlite3_column_double(stmt, 6));
    fprintf(fp, "Combustible:         %s\n", vehiculo_texto_combustible(sqlite3_column_int(stmt, 7)));
    fprintf(fp, "Transmision:         %s\n", vehiculo_texto_transmision(sqlite3_column_int(stmt, 8)));
    fprintf(fp, "Estado general:      %s\n", vehiculo_texto_estado(sqlite3_column_int(stmt, 9)));
    fprintf(fp, "Consumo promedio:    %.2f km/L\n", sqlite3_column_double(stmt, 10));
    fprintf(fp, "Mantenimiento dia:   %s\n\n", sqlite3_column_int(stmt, 11) ? "Si" : "No");

    fprintf(fp, "--- RESULTADO DEL DIAGNOSTICO ---\n");
    fprintf(fp, "Falla principal:     [%d] %s\n",
            sqlite3_column_int(stmt, 12),
            (const char *)sqlite3_column_text(stmt, 13));
    fprintf(fp, "Probabilidad:        %.2f%%\n", sqlite3_column_double(stmt, 16) * 100.0);
    fprintf(fp, "Gravedad final:      %s (%d)\n",
            sintomas_texto_gravedad(sqlite3_column_int(stmt, 17)),
            sqlite3_column_int(stmt, 17));
    fprintf(fp, "Costo estimado:      $%.2f - $%.2f USD\n",
            sqlite3_column_double(stmt, 18),
            sqlite3_column_double(stmt, 19));
    fprintf(fp, "Causas probables:    %s\n", (const char *)sqlite3_column_text(stmt, 14));
    fprintf(fp, "Soluciones sug.:     %s\n", (const char *)sqlite3_column_text(stmt, 15));
    fprintf(fp, "Recomendacion IA:    %s\n\n", (const char *)sqlite3_column_text(stmt, 20));
    sqlite3_finalize(stmt);

    fprintf(fp, "--- SINTOMAS REPORTADOS ---\n");
    rc = sqlite3_prepare_v2(db, SQL_SINT, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fclose(fp);
        return BD_ERR_SQL;
    }
    sqlite3_bind_int(stmt, 1, id_diagnostico);
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        fprintf(fp, "  - [%d] %s (%s)\n",
                sqlite3_column_int(stmt, 0),
                (const char *)sqlite3_column_text(stmt, 1),
                (const char *)sqlite3_column_text(stmt, 2));
        count_sint++;
    }
    sqlite3_finalize(stmt);

    if (count_sint == 0) {
        fprintf(fp, "  (Sin sintomas asociados)\n");
    }
    fprintf(fp, "============================================================\n");
    fclose(fp);
    return (rc == SQLITE_DONE) ? BD_OK : BD_ERR_SQL;
}

int reporte_tecnico_csv(sqlite3 *db, int id_diagnostico, const char *ruta_salida) {
    static const char *SQL_DIAG =
        "SELECT d.id_diagnostico, d.fecha, v.id_vehiculo, v.marca, v.modelo, v.anio, "
        "       v.kilometraje, v.consumo, v.mantenimiento_al_dia, "
        "       f.id_falla, f.nombre, d.prob_principal, d.gravedad_final, "
        "       d.costo_min_est, d.costo_max_est, d.recomendacion "
        "FROM diagnosticos d "
        "INNER JOIN vehiculos v ON v.id_vehiculo = d.id_vehiculo "
        "INNER JOIN fallas f ON f.id_falla = d.id_falla_principal "
        "WHERE d.id_diagnostico = ?;";
    static const char *SQL_SINT =
        "SELECT s.id_sintoma, s.nombre "
        "FROM diagnostico_sintomas ds "
        "INNER JOIN sintomas s ON s.id_sintoma = ds.id_sintoma "
        "WHERE ds.id_diagnostico = ? ORDER BY s.id_sintoma ASC;";

    sqlite3_stmt *stmt = NULL;
    FILE *fp = NULL;
    int rc, first = 1;

    if (db == NULL || id_diagnostico <= 0) {
        return BD_ERR_PARAM;
    }

    rc = sqlite3_prepare_v2(db, SQL_DIAG, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }
    sqlite3_bind_int(stmt, 1, id_diagnostico);

    rc = sqlite3_step(stmt);
    if (rc != SQLITE_ROW) {
        sqlite3_finalize(stmt);
        return (rc == SQLITE_DONE) ? BD_ERR_NO_ENC : BD_ERR_SQL;
    }

    rc = abrir_archivo_salida(ruta_salida, &fp);
    if (rc != BD_OK) {
        sqlite3_finalize(stmt);
        return rc;
    }

    fprintf(fp, "id_diagnostico,fecha,id_vehiculo,marca,modelo,anio,kilometraje,consumo_kml,mantenimiento_al_dia,id_falla,falla,probabilidad,gravedad,costo_min_usd,costo_max_usd,recomendacion,sintomas\n");
    fprintf(fp, "%d,", sqlite3_column_int(stmt, 0));
    escribir_csv_texto(fp, sqlite3_column_text(stmt, 1));
    fprintf(fp, ",%d,", sqlite3_column_int(stmt, 2));
    escribir_csv_texto(fp, sqlite3_column_text(stmt, 3));
    fputc(',', fp);
    escribir_csv_texto(fp, sqlite3_column_text(stmt, 4));
    fprintf(fp, ",%d,%.2f,%.2f,%d,%d,",
            sqlite3_column_int(stmt, 5),
            sqlite3_column_double(stmt, 6),
            sqlite3_column_double(stmt, 7),
            sqlite3_column_int(stmt, 8),
            sqlite3_column_int(stmt, 9));
    escribir_csv_texto(fp, sqlite3_column_text(stmt, 10));
    fprintf(fp, ",%.4f,%d,%.2f,%.2f,",
            sqlite3_column_double(stmt, 11),
            sqlite3_column_int(stmt, 12),
            sqlite3_column_double(stmt, 13),
            sqlite3_column_double(stmt, 14));
    escribir_csv_texto(fp, sqlite3_column_text(stmt, 15));
    sqlite3_finalize(stmt);

    fputs(",\"", fp);
    rc = sqlite3_prepare_v2(db, SQL_SINT, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fclose(fp);
        return BD_ERR_SQL;
    }
    sqlite3_bind_int(stmt, 1, id_diagnostico);
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        if (!first) {
            fputs("; ", fp);
        }
        fprintf(fp, "%d:%s",
                sqlite3_column_int(stmt, 0),
                (const char *)sqlite3_column_text(stmt, 1));
        first = 0;
    }
    sqlite3_finalize(stmt);
    fputs("\"\n", fp);
    fclose(fp);

    return (rc == SQLITE_DONE) ? BD_OK : BD_ERR_SQL;
}

int reporte_estadistico_txt(sqlite3 *db, const char *ruta_salida) {
    FILE *fp = NULL;
    sqlite3_stmt *stmt = NULL;
    int n_veh = 0, n_diag = 0, conteo_grav[4], total_g = 0, i, rc;
    float p_prob = 0, d_prob = 0, p_grav = 0, d_grav = 0;
    float p_costo = 0, d_costo = 0, p_km = 0, d_km = 0, p_cons = 0, d_cons = 0;
    float porc_grav[4];

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    rc = estadisticas_resumen_general(
        db, &n_veh, &n_diag,
        &p_prob, &d_prob, &p_grav, &d_grav,
        &p_costo, &d_costo, &p_km, &d_km,
        &p_cons, &d_cons
    );
    if (rc != BD_OK) {
        return rc;
    }

    rc = abrir_archivo_salida(ruta_salida, &fp);
    if (rc != BD_OK) {
        return rc;
    }

    fprintf(fp, "============================================================\n");
    fprintf(fp, "           PIDAMIA - REPORTE ESTADISTICO GENERAL\n");
    fprintf(fp, "============================================================\n");
    fprintf(fp, "Vehiculos activos:          %d\n", n_veh);
    fprintf(fp, "Diagnosticos registrados:   %d\n", n_diag);
    fprintf(fp, "Kilometraje promedio:       %.1f km (DE: %.1f)\n", p_km, d_km);
    fprintf(fp, "Consumo promedio:           %.2f km/L (DE: %.2f)\n", p_cons, d_cons);
    fprintf(fp, "Probabilidad promedio:      %.2f%% (DE: %.2f%%)\n", p_prob * 100.0f, d_prob * 100.0f);
    fprintf(fp, "Gravedad promedio (1..4):   %.2f (DE: %.2f)\n", p_grav, d_grav);
    fprintf(fp, "Costo medio estimado (USD): $%.2f (DE: $%.2f)\n\n", p_costo, d_costo);

    if (estadisticas_frecuencia_gravedad(db, conteo_grav, porc_grav, &total_g) == BD_OK && total_g > 0) {
        fprintf(fp, "--- DISTRIBUCION POR GRAVEDAD ---\n");
        for (i = 0; i < 4; i++) {
            fprintf(fp, "  %-10s: %d (%.1f%%)\n",
                    sintomas_texto_gravedad(i + 1), conteo_grav[i], porc_grav[i]);
        }
        fputc('\n', fp);
    }

    fprintf(fp, "--- FALLAS MAS FRECUENTES ---\n");
    if (sqlite3_prepare_v2(
            db,
            "SELECT f.id_falla, f.nombre, COUNT(*) AS c "
            "FROM diagnosticos d INNER JOIN fallas f ON f.id_falla = d.id_falla_principal "
            "GROUP BY f.id_falla, f.nombre ORDER BY c DESC, f.id_falla ASC;",
            -1, &stmt, NULL) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            int c = sqlite3_column_int(stmt, 2);
            fprintf(fp, "  [%d] %-30s : %d (%.2f%%)\n",
                    sqlite3_column_int(stmt, 0),
                    (const char *)sqlite3_column_text(stmt, 1),
                    c,
                    (n_diag > 0) ? ((double)c * 100.0 / (double)n_diag) : 0.0);
        }
        sqlite3_finalize(stmt);
    }

    fprintf(fp, "\n--- SINTOMAS MAS REPORTADOS ---\n");
    if (sqlite3_prepare_v2(
            db,
            "SELECT s.id_sintoma, s.nombre, COUNT(*) AS c "
            "FROM diagnostico_sintomas ds INNER JOIN sintomas s ON s.id_sintoma = ds.id_sintoma "
            "GROUP BY s.id_sintoma, s.nombre ORDER BY c DESC, s.id_sintoma ASC;",
            -1, &stmt, NULL) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            fprintf(fp, "  [%d] %-32s : %d\n",
                    sqlite3_column_int(stmt, 0),
                    (const char *)sqlite3_column_text(stmt, 1),
                    sqlite3_column_int(stmt, 2));
        }
        sqlite3_finalize(stmt);
    }

    fprintf(fp, "\n--- MARCAS CON MAS INCIDENCIAS ---\n");
    if (sqlite3_prepare_v2(
            db,
            "SELECT v.marca, COUNT(*) AS c, AVG((d.costo_min_est + d.costo_max_est) * 0.5) "
            "FROM diagnosticos d INNER JOIN vehiculos v ON v.id_vehiculo = d.id_vehiculo "
            "GROUP BY v.marca ORDER BY c DESC, v.marca ASC;",
            -1, &stmt, NULL) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            fprintf(fp, "  %-18s : %d incidencias | costo prom. $%.2f USD\n",
                    (const char *)sqlite3_column_text(stmt, 0),
                    sqlite3_column_int(stmt, 1),
                    sqlite3_column_double(stmt, 2));
        }
        sqlite3_finalize(stmt);
    }

    fprintf(fp, "\n--- TENDENCIAS MENSUALES ---\n");
    if (sqlite3_prepare_v2(
            db,
            "SELECT substr(fecha, 1, 7) AS mes, COUNT(*), "
            "       AVG((costo_min_est + costo_max_est) * 0.5), "
            "       AVG(CAST(gravedad_final AS REAL)) "
            "FROM diagnosticos GROUP BY mes ORDER BY mes ASC;",
            -1, &stmt, NULL) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            fprintf(fp, "  %s : %d diag. | costo prom. $%.2f USD | grav. prom. %.2f\n",
                    (const char *)sqlite3_column_text(stmt, 0),
                    sqlite3_column_int(stmt, 1),
                    sqlite3_column_double(stmt, 2),
                    sqlite3_column_double(stmt, 3));
        }
        sqlite3_finalize(stmt);
    }

    fprintf(fp, "============================================================\n");
    fclose(fp);
    return BD_OK;
}

int reporte_estadistico_csv(sqlite3 *db, const char *ruta_salida) {
    FILE *fp = NULL;
    sqlite3_stmt *stmt = NULL;
    int n_veh = 0, n_diag = 0, rc;
    float p_prob = 0, d_prob = 0, p_grav = 0, d_grav = 0;
    float p_costo = 0, d_costo = 0, p_km = 0, d_km = 0, p_cons = 0, d_cons = 0;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    rc = estadisticas_resumen_general(
        db, &n_veh, &n_diag,
        &p_prob, &d_prob, &p_grav, &d_grav,
        &p_costo, &d_costo, &p_km, &d_km,
        &p_cons, &d_cons
    );
    if (rc != BD_OK) {
        return rc;
    }

    rc = abrir_archivo_salida(ruta_salida, &fp);
    if (rc != BD_OK) {
        return rc;
    }

    fprintf(fp, "seccion,clave,cantidad,porcentaje,promedio,desviacion_estandar\n");
    fprintf(fp, "resumen,vehiculos_activos,%d,0.00,0.00,0.00\n", n_veh);
    fprintf(fp, "resumen,diagnosticos_totales,%d,0.00,0.00,0.00\n", n_diag);
    fprintf(fp, "resumen,kilometraje_km,%d,0.00,%.2f,%.2f\n", n_veh, p_km, d_km);
    fprintf(fp, "resumen,consumo_kml,%d,0.00,%.2f,%.2f\n", n_veh, p_cons, d_cons);
    fprintf(fp, "resumen,probabilidad_pct,%d,0.00,%.2f,%.2f\n", n_diag, p_prob * 100.0f, d_prob * 100.0f);
    fprintf(fp, "resumen,gravedad_1_a_4,%d,0.00,%.2f,%.2f\n", n_diag, p_grav, d_grav);
    fprintf(fp, "resumen,costo_medio_usd,%d,0.00,%.2f,%.2f\n", n_diag, p_costo, d_costo);

    if (sqlite3_prepare_v2(
            db,
            "SELECT f.nombre, COUNT(*) AS c "
            "FROM diagnosticos d INNER JOIN fallas f ON f.id_falla = d.id_falla_principal "
            "GROUP BY f.id_falla, f.nombre ORDER BY c DESC, f.id_falla ASC;",
            -1, &stmt, NULL) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            int c = sqlite3_column_int(stmt, 1);
            fputs("falla_frecuente,", fp);
            escribir_csv_texto(fp, sqlite3_column_text(stmt, 0));
            fprintf(fp, ",%d,%.2f,0.00,0.00\n",
                    c, (n_diag > 0) ? ((double)c * 100.0 / (double)n_diag) : 0.0);
        }
        sqlite3_finalize(stmt);
    }

    if (sqlite3_prepare_v2(
            db,
            "SELECT s.nombre, COUNT(*) AS c "
            "FROM diagnostico_sintomas ds INNER JOIN sintomas s ON s.id_sintoma = ds.id_sintoma "
            "GROUP BY s.id_sintoma, s.nombre ORDER BY c DESC, s.id_sintoma ASC;",
            -1, &stmt, NULL) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            fputs("sintoma_reportado,", fp);
            escribir_csv_texto(fp, sqlite3_column_text(stmt, 0));
            fprintf(fp, ",%d,0.00,0.00,0.00\n", sqlite3_column_int(stmt, 1));
        }
        sqlite3_finalize(stmt);
    }

    if (sqlite3_prepare_v2(
            db,
            "SELECT v.marca, COUNT(*) AS c, AVG((d.costo_min_est + d.costo_max_est) * 0.5) "
            "FROM diagnosticos d INNER JOIN vehiculos v ON v.id_vehiculo = d.id_vehiculo "
            "GROUP BY v.marca ORDER BY c DESC, v.marca ASC;",
            -1, &stmt, NULL) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            int c = sqlite3_column_int(stmt, 1);
            fputs("marca_incidencia,", fp);
            escribir_csv_texto(fp, sqlite3_column_text(stmt, 0));
            fprintf(fp, ",%d,%.2f,%.2f,0.00\n",
                    c,
                    (n_diag > 0) ? ((double)c * 100.0 / (double)n_diag) : 0.0,
                    sqlite3_column_double(stmt, 2));
        }
        sqlite3_finalize(stmt);
    }

    if (sqlite3_prepare_v2(
            db,
            "SELECT substr(fecha, 1, 7) AS mes, COUNT(*), "
            "       AVG((costo_min_est + costo_max_est) * 0.5) "
            "FROM diagnosticos GROUP BY mes ORDER BY mes ASC;",
            -1, &stmt, NULL) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            fputs("tendencia_mensual,", fp);
            escribir_csv_texto(fp, sqlite3_column_text(stmt, 0));
            fprintf(fp, ",%d,0.00,%.2f,0.00\n",
                    sqlite3_column_int(stmt, 1),
                    sqlite3_column_double(stmt, 2));
        }
        sqlite3_finalize(stmt);
    }

    fclose(fp);
    return BD_OK;
}

void reportes_menu_gestion(sqlite3 *db) {
    int opcion, id, rc;
    char ruta[MAX_DESC];

    if (db == NULL) {
        printf("  [Error] Base de datos no inicializada.\n");
        return;
    }

    do {
        printf("\n========================================\n");
        printf("        EXPORTACION DE REPORTES\n");
        printf("========================================\n");
        printf("1. Reporte tecnico (.txt)\n");
        printf("2. Reporte tecnico (.csv)\n");
        printf("3. Reporte estadistico general (.txt)\n");
        printf("4. Reporte estadistico general (.csv)\n");
        printf("0. Volver\n");
        opcion = leer_entero_rango("Seleccione una opcion: ", 0, 4);

        switch (opcion) {
            case 1:
                id = leer_entero_rango("ID de diagnostico: ", 1, 1000000);
                leer_cadena_segura("Ruta de salida (ej. reporte_tecnico.txt): ", ruta, MAX_DESC);
                rc = reporte_tecnico_txt(db, id, ruta);
                if (rc == BD_OK) {
                    printf("  [OK] Exportado a %s\n", ruta);
                } else {
                    printf("  [Error] No se pudo exportar (codigo %d)\n", rc);
                }
                break;
            case 2:
                id = leer_entero_rango("ID de diagnostico: ", 1, 1000000);
                leer_cadena_segura("Ruta de salida (ej. reporte_tecnico.csv): ", ruta, MAX_DESC);
                rc = reporte_tecnico_csv(db, id, ruta);
                if (rc == BD_OK) {
                    printf("  [OK] Exportado a %s\n", ruta);
                } else {
                    printf("  [Error] No se pudo exportar (codigo %d)\n", rc);
                }
                break;
            case 3:
                leer_cadena_segura("Ruta de salida (ej. reporte_estadistico.txt): ", ruta, MAX_DESC);
                rc = reporte_estadistico_txt(db, ruta);
                if (rc == BD_OK) {
                    printf("  [OK] Exportado a %s\n", ruta);
                } else {
                    printf("  [Error] No se pudo exportar (codigo %d)\n", rc);
                }
                break;
            case 4:
                leer_cadena_segura("Ruta de salida (ej. reporte_estadistico.csv): ", ruta, MAX_DESC);
                rc = reporte_estadistico_csv(db, ruta);
                if (rc == BD_OK) {
                    printf("  [OK] Exportado a %s\n", ruta);
                } else {
                    printf("  [Error] No se pudo exportar (codigo %d)\n", rc);
                }
                break;
            case 0:
                break;
        }
    } while (opcion != 0);
}
