#include <stdio.h>
#include <string.h>
#include "reportes.h"
#include "bd.h"
#include "vehiculos.h"
#include "sintomas.h"
#include "estadisticas.h"
#include "config.h"
#include "validaciones.h"

static void escribir_csv_texto(FILE *archivo, const unsigned char *origen) {
    const char *texto = (origen != NULL) ? (const char *)origen : "";
    fputc('"', archivo);
    while (*texto != '\0') {
        if (*texto == '"') {
            fputc('"', archivo);
        }
        fputc(*texto, archivo);
        texto++;
    }
    fputc('"', archivo);
}

static int abrir_archivo_salida(const char *ruta, FILE **archivo_out) {
    *archivo_out = fopen(ruta, "w");
    if (*archivo_out == NULL) {
        return BD_ERR_ABRIR;
    }
    return BD_OK;
}

int reporte_tecnico_txt(sqlite3 *db, int id_diagnostico, const char *ruta_salida) {
    static const char *SQL_DIAGNOSTICO =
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
    static const char *SQL_SINTOMAS =
        "SELECT s.id_sintoma, s.nombre, s.categoria "
        "FROM diagnostico_sintomas ds "
        "INNER JOIN sintomas s ON s.id_sintoma = ds.id_sintoma "
        "WHERE ds.id_diagnostico = ? ORDER BY s.id_sintoma ASC;";

    sqlite3_stmt *consulta = NULL;
    FILE *archivo = NULL;
    int resultado, total_sintomas = 0;

    if (db == NULL || id_diagnostico <= 0 || !texto_valido(ruta_salida, TIPO_TEXTO)) {
        return BD_ERR_PARAM;
    }

    resultado = sqlite3_prepare_v2(db, SQL_DIAGNOSTICO, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }
    sqlite3_bind_int(consulta, 1, id_diagnostico);

    resultado = sqlite3_step(consulta);
    if (resultado != SQLITE_ROW) {
        sqlite3_finalize(consulta);
        return (resultado == SQLITE_DONE) ? BD_ERR_NO_ENC : BD_ERR_SQL;
    }

    resultado = abrir_archivo_salida(ruta_salida, &archivo);
    if (resultado != BD_OK) {
        sqlite3_finalize(consulta);
        return resultado;
    }

    fprintf(archivo, "============================================================\n");
    fprintf(archivo, "           PIDAMIA - REPORTE TECNICO DE DIAGNOSTICO\n");
    fprintf(archivo, "============================================================\n");
    fprintf(archivo, "Diagnostico ID:      %d\n", sqlite3_column_int(consulta, 0));
    fprintf(archivo, "Fecha:               %s\n\n", (const char *)sqlite3_column_text(consulta, 1));

    fprintf(archivo, "--- DATOS DEL VEHICULO ---\n");
    fprintf(archivo, "ID Vehiculo:         %d\n", sqlite3_column_int(consulta, 2));
    fprintf(archivo, "Marca / Modelo:      %s %s (%d)\n",
            (const char *)sqlite3_column_text(consulta, 3),
            (const char *)sqlite3_column_text(consulta, 4),
            sqlite3_column_int(consulta, 5));
    fprintf(archivo, "Kilometraje:         %.1f km\n", sqlite3_column_double(consulta, 6));
    fprintf(archivo, "Combustible:         %s\n", vehiculo_texto_combustible(sqlite3_column_int(consulta, 7)));
    fprintf(archivo, "Transmision:         %s\n", vehiculo_texto_transmision(sqlite3_column_int(consulta, 8)));
    fprintf(archivo, "Estado general:      %s\n", vehiculo_texto_estado(sqlite3_column_int(consulta, 9)));
    fprintf(archivo, "Consumo promedio:    %.2f km/L\n", sqlite3_column_double(consulta, 10));
    fprintf(archivo, "Mantenimiento dia:   %s\n\n", sqlite3_column_int(consulta, 11) ? "Si" : "No");

    fprintf(archivo, "--- RESULTADO DEL DIAGNOSTICO ---\n");
    fprintf(archivo, "Falla principal:     [%d] %s\n",
            sqlite3_column_int(consulta, 12),
            (const char *)sqlite3_column_text(consulta, 13));
    fprintf(archivo, "Probabilidad:        %.2f%%\n", sqlite3_column_double(consulta, 16) * 100.0);
    fprintf(archivo, "Gravedad final:      %s (%d)\n",
            sintomas_texto_gravedad(sqlite3_column_int(consulta, 17)),
            sqlite3_column_int(consulta, 17));
    fprintf(archivo, "Costo estimado:      $%.2f - $%.2f USD\n",
            sqlite3_column_double(consulta, 18),
            sqlite3_column_double(consulta, 19));
    fprintf(archivo, "Causas probables:    %s\n", (const char *)sqlite3_column_text(consulta, 14));
    fprintf(archivo, "Soluciones sug.:     %s\n", (const char *)sqlite3_column_text(consulta, 15));
    fprintf(archivo, "Recomendacion IA:    %s\n\n", (const char *)sqlite3_column_text(consulta, 20));
    sqlite3_finalize(consulta);

    fprintf(archivo, "--- SINTOMAS REPORTADOS ---\n");
    resultado = sqlite3_prepare_v2(db, SQL_SINTOMAS, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        fclose(archivo);
        return BD_ERR_SQL;
    }
    sqlite3_bind_int(consulta, 1, id_diagnostico);
    while ((resultado = sqlite3_step(consulta)) == SQLITE_ROW) {
        fprintf(archivo, "  - [%d] %s (%s)\n",
                sqlite3_column_int(consulta, 0),
                (const char *)sqlite3_column_text(consulta, 1),
                (const char *)sqlite3_column_text(consulta, 2));
        total_sintomas++;
    }
    sqlite3_finalize(consulta);

    if (total_sintomas == 0) {
        fprintf(archivo, "  (Sin sintomas asociados)\n");
    }
    fprintf(archivo, "============================================================\n");
    fclose(archivo);
    return (resultado == SQLITE_DONE) ? BD_OK : BD_ERR_SQL;
}

int reporte_tecnico_csv(sqlite3 *db, int id_diagnostico, const char *ruta_salida) {
    static const char *SQL_DIAGNOSTICO =
        "SELECT d.id_diagnostico, d.fecha, v.id_vehiculo, v.marca, v.modelo, v.anio, "
        "       v.kilometraje, v.consumo, v.mantenimiento_al_dia, "
        "       f.id_falla, f.nombre, d.prob_principal, d.gravedad_final, "
        "       d.costo_min_est, d.costo_max_est, d.recomendacion "
        "FROM diagnosticos d "
        "INNER JOIN vehiculos v ON v.id_vehiculo = d.id_vehiculo "
        "INNER JOIN fallas f ON f.id_falla = d.id_falla_principal "
        "WHERE d.id_diagnostico = ?;";
    static const char *SQL_SINTOMAS =
        "SELECT s.id_sintoma, s.nombre "
        "FROM diagnostico_sintomas ds "
        "INNER JOIN sintomas s ON s.id_sintoma = ds.id_sintoma "
        "WHERE ds.id_diagnostico = ? ORDER BY s.id_sintoma ASC;";

    sqlite3_stmt *consulta = NULL;
    FILE *archivo = NULL;
    int resultado, es_primero = 1;

    if (db == NULL || id_diagnostico <= 0 || !texto_valido(ruta_salida, TIPO_TEXTO)) {
        return BD_ERR_PARAM;
    }

    resultado = sqlite3_prepare_v2(db, SQL_DIAGNOSTICO, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }
    sqlite3_bind_int(consulta, 1, id_diagnostico);

    resultado = sqlite3_step(consulta);
    if (resultado != SQLITE_ROW) {
        sqlite3_finalize(consulta);
        return (resultado == SQLITE_DONE) ? BD_ERR_NO_ENC : BD_ERR_SQL;
    }

    resultado = abrir_archivo_salida(ruta_salida, &archivo);
    if (resultado != BD_OK) {
        sqlite3_finalize(consulta);
        return resultado;
    }

    fprintf(archivo, "id_diagnostico,fecha,id_vehiculo,marca,modelo,anio,kilometraje,consumo_kml,mantenimiento_al_dia,id_falla,falla,probabilidad,gravedad,costo_min_usd,costo_max_usd,recomendacion,sintomas\n");
    fprintf(archivo, "%d,", sqlite3_column_int(consulta, 0));
    escribir_csv_texto(archivo, sqlite3_column_text(consulta, 1));
    fprintf(archivo, ",%d,", sqlite3_column_int(consulta, 2));
    escribir_csv_texto(archivo, sqlite3_column_text(consulta, 3));
    fputc(',', archivo);
    escribir_csv_texto(archivo, sqlite3_column_text(consulta, 4));
    fprintf(archivo, ",%d,%.2f,%.2f,%d,%d,",
            sqlite3_column_int(consulta, 5),
            sqlite3_column_double(consulta, 6),
            sqlite3_column_double(consulta, 7),
            sqlite3_column_int(consulta, 8),
            sqlite3_column_int(consulta, 9));
    escribir_csv_texto(archivo, sqlite3_column_text(consulta, 10));
    fprintf(archivo, ",%.4f,%d,%.2f,%.2f,",
            sqlite3_column_double(consulta, 11),
            sqlite3_column_int(consulta, 12),
            sqlite3_column_double(consulta, 13),
            sqlite3_column_double(consulta, 14));
    escribir_csv_texto(archivo, sqlite3_column_text(consulta, 15));
    sqlite3_finalize(consulta);

    fputs(",\"", archivo);
    resultado = sqlite3_prepare_v2(db, SQL_SINTOMAS, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        fclose(archivo);
        return BD_ERR_SQL;
    }
    sqlite3_bind_int(consulta, 1, id_diagnostico);
    while ((resultado = sqlite3_step(consulta)) == SQLITE_ROW) {
        if (!es_primero) {
            fputs("; ", archivo);
        }
        fprintf(archivo, "%d:%s",
                sqlite3_column_int(consulta, 0),
                (const char *)sqlite3_column_text(consulta, 1));
        es_primero = 0;
    }
    sqlite3_finalize(consulta);
    fputs("\"\n", archivo);
    fclose(archivo);

    return (resultado == SQLITE_DONE) ? BD_OK : BD_ERR_SQL;
}

int reporte_estadistico_txt(sqlite3 *db, const char *ruta_salida) {
    FILE *archivo = NULL;
    sqlite3_stmt *consulta = NULL;
    int total_vehiculos = 0, total_diagnosticos = 0;
    int conteo_gravedad[4], total_gravedad = 0, indice, resultado;
    float promedio_probabilidad = 0, desviacion_probabilidad = 0;
    float promedio_gravedad = 0, desviacion_gravedad = 0;
    float promedio_costo = 0, desviacion_costo = 0;
    float promedio_kilometraje = 0, desviacion_kilometraje = 0;
    float promedio_consumo = 0, desviacion_consumo = 0;
    float porcentaje_gravedad[4];

    if (db == NULL || !texto_valido(ruta_salida, TIPO_TEXTO)) {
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

    resultado = abrir_archivo_salida(ruta_salida, &archivo);
    if (resultado != BD_OK) {
        return resultado;
    }

    fprintf(archivo, "============================================================\n");
    fprintf(archivo, "           PIDAMIA - REPORTE ESTADISTICO GENERAL\n");
    fprintf(archivo, "============================================================\n");
    fprintf(archivo, "Vehiculos activos:          %d\n", total_vehiculos);
    fprintf(archivo, "Diagnosticos registrados:   %d\n", total_diagnosticos);
    fprintf(archivo, "Kilometraje promedio:       %.1f km (DE: %.1f)\n", promedio_kilometraje, desviacion_kilometraje);
    fprintf(archivo, "Consumo promedio:           %.2f km/L (DE: %.2f)\n", promedio_consumo, desviacion_consumo);
    fprintf(archivo, "Probabilidad promedio:      %.2f%% (DE: %.2f%%)\n", promedio_probabilidad * 100.0f, desviacion_probabilidad * 100.0f);
    fprintf(archivo, "Gravedad promedio (1..4):   %.2f (DE: %.2f)\n", promedio_gravedad, desviacion_gravedad);
    fprintf(archivo, "Costo medio estimado (USD): $%.2f (DE: $%.2f)\n\n", promedio_costo, desviacion_costo);

    if (estadisticas_frecuencia_gravedad(db, conteo_gravedad, porcentaje_gravedad, &total_gravedad) == BD_OK && total_gravedad > 0) {
        fprintf(archivo, "--- DISTRIBUCION POR GRAVEDAD ---\n");
        for (indice = 0; indice < 4; indice++) {
            fprintf(archivo, "  %-10s: %d (%.1f%%)\n",
                    sintomas_texto_gravedad(indice + 1), conteo_gravedad[indice], porcentaje_gravedad[indice]);
        }
        fputc('\n', archivo);
    }

    fprintf(archivo, "--- FALLAS MAS FRECUENTES ---\n");
    if (sqlite3_prepare_v2(
            db,
            "SELECT f.id_falla, f.nombre, COUNT(*) AS cantidad "
            "FROM diagnosticos d INNER JOIN fallas f ON f.id_falla = d.id_falla_principal "
            "GROUP BY f.id_falla, f.nombre ORDER BY cantidad DESC, f.id_falla ASC;",
            -1, &consulta, NULL) == SQLITE_OK) {
        while (sqlite3_step(consulta) == SQLITE_ROW) {
            int cantidad = sqlite3_column_int(consulta, 2);
            fprintf(archivo, "  [%d] %-30s : %d (%.2f%%)\n",
                    sqlite3_column_int(consulta, 0),
                    (const char *)sqlite3_column_text(consulta, 1),
                    cantidad,
                    (total_diagnosticos > 0) ? ((double)cantidad * 100.0 / (double)total_diagnosticos) : 0.0);
        }
        sqlite3_finalize(consulta);
    }

    fprintf(archivo, "\n--- SINTOMAS MAS REPORTADOS ---\n");
    if (sqlite3_prepare_v2(
            db,
            "SELECT s.id_sintoma, s.nombre, COUNT(*) AS cantidad "
            "FROM diagnostico_sintomas ds INNER JOIN sintomas s ON s.id_sintoma = ds.id_sintoma "
            "GROUP BY s.id_sintoma, s.nombre ORDER BY cantidad DESC, s.id_sintoma ASC;",
            -1, &consulta, NULL) == SQLITE_OK) {
        while (sqlite3_step(consulta) == SQLITE_ROW) {
            fprintf(archivo, "  [%d] %-32s : %d\n",
                    sqlite3_column_int(consulta, 0),
                    (const char *)sqlite3_column_text(consulta, 1),
                    sqlite3_column_int(consulta, 2));
        }
        sqlite3_finalize(consulta);
    }

    fprintf(archivo, "\n--- MARCAS CON MAS INCIDENCIAS ---\n");
    if (sqlite3_prepare_v2(
            db,
            "SELECT v.marca, COUNT(*) AS cantidad, AVG((d.costo_min_est + d.costo_max_est) * 0.5) "
            "FROM diagnosticos d INNER JOIN vehiculos v ON v.id_vehiculo = d.id_vehiculo "
            "GROUP BY v.marca ORDER BY cantidad DESC, v.marca ASC;",
            -1, &consulta, NULL) == SQLITE_OK) {
        while (sqlite3_step(consulta) == SQLITE_ROW) {
            fprintf(archivo, "  %-18s : %d incidencias | costo prom. $%.2f USD\n",
                    (const char *)sqlite3_column_text(consulta, 0),
                    sqlite3_column_int(consulta, 1),
                    sqlite3_column_double(consulta, 2));
        }
        sqlite3_finalize(consulta);
    }

    fprintf(archivo, "\n--- COMPONENTES / SISTEMAS MAS AFECTADOS ---\n");
    if (sqlite3_prepare_v2(
            db,
            "SELECT s.categoria, COUNT(*) AS reportes, AVG((d.costo_min_est + d.costo_max_est) * 0.5) "
            "FROM diagnostico_sintomas ds "
            "INNER JOIN sintomas s ON s.id_sintoma = ds.id_sintoma "
            "INNER JOIN diagnosticos d ON d.id_diagnostico = ds.id_diagnostico "
            "GROUP BY s.categoria ORDER BY reportes DESC, s.categoria ASC;",
            -1, &consulta, NULL) == SQLITE_OK) {
        while (sqlite3_step(consulta) == SQLITE_ROW) {
            fprintf(archivo, "  %-28s : %d reportes | costo prom. $%.2f USD\n",
                    (const char *)sqlite3_column_text(consulta, 0),
                    sqlite3_column_int(consulta, 1),
                    sqlite3_column_double(consulta, 2));
        }
        sqlite3_finalize(consulta);
    }

    fprintf(archivo, "\n--- TENDENCIAS MENSUALES ---\n");
    if (sqlite3_prepare_v2(
            db,
            "SELECT substr(fecha, 1, 7) AS mes, COUNT(*), "
            "       AVG((costo_min_est + costo_max_est) * 0.5), "
            "       AVG(CAST(gravedad_final AS REAL)) "
            "FROM diagnosticos GROUP BY mes ORDER BY mes ASC;",
            -1, &consulta, NULL) == SQLITE_OK) {
        while (sqlite3_step(consulta) == SQLITE_ROW) {
            fprintf(archivo, "  %s : %d diag. | costo prom. $%.2f USD | grav. prom. %.2f\n",
                    (const char *)sqlite3_column_text(consulta, 0),
                    sqlite3_column_int(consulta, 1),
                    sqlite3_column_double(consulta, 2),
                    sqlite3_column_double(consulta, 3));
        }
        sqlite3_finalize(consulta);
    }

    fprintf(archivo, "============================================================\n");
    fclose(archivo);
    return BD_OK;
}

int reporte_estadistico_csv(sqlite3 *db, const char *ruta_salida) {
    FILE *archivo = NULL;
    sqlite3_stmt *consulta = NULL;
    int total_vehiculos = 0, total_diagnosticos = 0, resultado;
    float promedio_probabilidad = 0, desviacion_probabilidad = 0;
    float promedio_gravedad = 0, desviacion_gravedad = 0;
    float promedio_costo = 0, desviacion_costo = 0;
    float promedio_kilometraje = 0, desviacion_kilometraje = 0;
    float promedio_consumo = 0, desviacion_consumo = 0;

    if (db == NULL || !texto_valido(ruta_salida, TIPO_TEXTO)) {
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

    resultado = abrir_archivo_salida(ruta_salida, &archivo);
    if (resultado != BD_OK) {
        return resultado;
    }

    fprintf(archivo, "seccion,clave,cantidad,porcentaje,promedio,desviacion_estandar\n");
    fprintf(archivo, "resumen,vehiculos_activos,%d,0.00,0.00,0.00\n", total_vehiculos);
    fprintf(archivo, "resumen,diagnosticos_totales,%d,0.00,0.00,0.00\n", total_diagnosticos);
    fprintf(archivo, "resumen,kilometraje_km,%d,0.00,%.2f,%.2f\n", total_vehiculos, promedio_kilometraje, desviacion_kilometraje);
    fprintf(archivo, "resumen,consumo_kml,%d,0.00,%.2f,%.2f\n", total_vehiculos, promedio_consumo, desviacion_consumo);
    fprintf(archivo, "resumen,probabilidad_pct,%d,0.00,%.2f,%.2f\n", total_diagnosticos, promedio_probabilidad * 100.0f, desviacion_probabilidad * 100.0f);
    fprintf(archivo, "resumen,gravedad_1_a_4,%d,0.00,%.2f,%.2f\n", total_diagnosticos, promedio_gravedad, desviacion_gravedad);
    fprintf(archivo, "resumen,costo_medio_usd,%d,0.00,%.2f,%.2f\n", total_diagnosticos, promedio_costo, desviacion_costo);

    if (sqlite3_prepare_v2(
            db,
            "SELECT f.nombre, COUNT(*) AS cantidad "
            "FROM diagnosticos d INNER JOIN fallas f ON f.id_falla = d.id_falla_principal "
            "GROUP BY f.id_falla, f.nombre ORDER BY cantidad DESC, f.id_falla ASC;",
            -1, &consulta, NULL) == SQLITE_OK) {
        while (sqlite3_step(consulta) == SQLITE_ROW) {
            int cantidad = sqlite3_column_int(consulta, 1);
            fputs("falla_frecuente,", archivo);
            escribir_csv_texto(archivo, sqlite3_column_text(consulta, 0));
            fprintf(archivo, ",%d,%.2f,0.00,0.00\n",
                    cantidad, (total_diagnosticos > 0) ? ((double)cantidad * 100.0 / (double)total_diagnosticos) : 0.0);
        }
        sqlite3_finalize(consulta);
    }

    if (sqlite3_prepare_v2(
            db,
            "SELECT s.nombre, COUNT(*) AS cantidad "
            "FROM diagnostico_sintomas ds INNER JOIN sintomas s ON s.id_sintoma = ds.id_sintoma "
            "GROUP BY s.id_sintoma, s.nombre ORDER BY cantidad DESC, s.id_sintoma ASC;",
            -1, &consulta, NULL) == SQLITE_OK) {
        while (sqlite3_step(consulta) == SQLITE_ROW) {
            fputs("sintoma_reportado,", archivo);
            escribir_csv_texto(archivo, sqlite3_column_text(consulta, 0));
            fprintf(archivo, ",%d,0.00,0.00,0.00\n", sqlite3_column_int(consulta, 1));
        }
        sqlite3_finalize(consulta);
    }

    if (sqlite3_prepare_v2(
            db,
            "SELECT v.marca, COUNT(*) AS cantidad, AVG((d.costo_min_est + d.costo_max_est) * 0.5) "
            "FROM diagnosticos d INNER JOIN vehiculos v ON v.id_vehiculo = d.id_vehiculo "
            "GROUP BY v.marca ORDER BY cantidad DESC, v.marca ASC;",
            -1, &consulta, NULL) == SQLITE_OK) {
        while (sqlite3_step(consulta) == SQLITE_ROW) {
            int cantidad = sqlite3_column_int(consulta, 1);
            fputs("marca_incidencia,", archivo);
            escribir_csv_texto(archivo, sqlite3_column_text(consulta, 0));
            fprintf(archivo, ",%d,%.2f,%.2f,0.00\n",
                    cantidad,
                    (total_diagnosticos > 0) ? ((double)cantidad * 100.0 / (double)total_diagnosticos) : 0.0,
                    sqlite3_column_double(consulta, 2));
        }
        sqlite3_finalize(consulta);
    }

    if (sqlite3_prepare_v2(
            db,
            "SELECT s.categoria, COUNT(*) AS reportes, AVG((d.costo_min_est + d.costo_max_est) * 0.5) "
            "FROM diagnostico_sintomas ds "
            "INNER JOIN sintomas s ON s.id_sintoma = ds.id_sintoma "
            "INNER JOIN diagnosticos d ON d.id_diagnostico = ds.id_diagnostico "
            "GROUP BY s.categoria ORDER BY reportes DESC, s.categoria ASC;",
            -1, &consulta, NULL) == SQLITE_OK) {
        int total_rep_cat = 0;
        sqlite3_stmt *consulta_total = NULL;
        if (sqlite3_prepare_v2(db, "SELECT COUNT(*) FROM diagnostico_sintomas;", -1, &consulta_total, NULL) == SQLITE_OK) {
            if (sqlite3_step(consulta_total) == SQLITE_ROW) {
                total_rep_cat = sqlite3_column_int(consulta_total, 0);
            }
            sqlite3_finalize(consulta_total);
        }
        while (sqlite3_step(consulta) == SQLITE_ROW) {
            int cantidad = sqlite3_column_int(consulta, 1);
            fputs("componente_afectado,", archivo);
            escribir_csv_texto(archivo, sqlite3_column_text(consulta, 0));
            fprintf(archivo, ",%d,%.2f,%.2f,0.00\n",
                    cantidad,
                    (total_rep_cat > 0) ? ((double)cantidad * 100.0 / (double)total_rep_cat) : 0.0,
                    sqlite3_column_double(consulta, 2));
        }
        sqlite3_finalize(consulta);
    }

    if (sqlite3_prepare_v2(
            db,
            "SELECT substr(fecha, 1, 7) AS mes, COUNT(*), "
            "       AVG((costo_min_est + costo_max_est) * 0.5) "
            "FROM diagnosticos GROUP BY mes ORDER BY mes ASC;",
            -1, &consulta, NULL) == SQLITE_OK) {
        while (sqlite3_step(consulta) == SQLITE_ROW) {
            fputs("tendencia_mensual,", archivo);
            escribir_csv_texto(archivo, sqlite3_column_text(consulta, 0));
            fprintf(archivo, ",%d,0.00,%.2f,0.00\n",
                    sqlite3_column_int(consulta, 1),
                    sqlite3_column_double(consulta, 2));
        }
        sqlite3_finalize(consulta);
    }

    fclose(archivo);
    return BD_OK;
}

void reportes_menu_gestion(sqlite3 *db) {
    int opcion, id_diagnostico, resultado;
    char ruta[MAX_DESC];

    if (db == NULL) {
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

        if (opcion == 1) {
            id_diagnostico = leer_entero_rango("ID de diagnostico: ", 1, 1000000);
            leer_cadena_segura("Ruta de salida (ej. reporte_tecnico.txt): ", ruta, MAX_DESC);
            resultado = reporte_tecnico_txt(db, id_diagnostico, ruta);
            if (resultado == BD_OK) {
                printf("  [OK] Exportado a %s\n", ruta);
            } else {
                printf("  [Error] No se pudo exportar (codigo %d)\n", resultado);
            }
        }
        if (opcion == 2) {
            id_diagnostico = leer_entero_rango("ID de diagnostico: ", 1, 1000000);
            leer_cadena_segura("Ruta de salida (ej. reporte_tecnico.csv): ", ruta, MAX_DESC);
            resultado = reporte_tecnico_csv(db, id_diagnostico, ruta);
            if (resultado == BD_OK) {
                printf("  [OK] Exportado a %s\n", ruta);
            } else {
                printf("  [Error] No se pudo exportar (codigo %d)\n", resultado);
            }
        }
        if (opcion == 3) {
            leer_cadena_segura("Ruta de salida (ej. reporte_estadistico.txt): ", ruta, MAX_DESC);
            resultado = reporte_estadistico_txt(db, ruta);
            if (resultado == BD_OK) {
                printf("  [OK] Exportado a %s\n", ruta);
            } else {
                printf("  [Error] No se pudo exportar (codigo %d)\n", resultado);
            }
        }
        if (opcion == 4) {
            leer_cadena_segura("Ruta de salida (ej. reporte_estadistico.csv): ", ruta, MAX_DESC);
            resultado = reporte_estadistico_csv(db, ruta);
            if (resultado == BD_OK) {
                printf("  [OK] Exportado a %s\n", ruta);
            } else {
                printf("  [Error] No se pudo exportar (codigo %d)\n", resultado);
            }
        }
    } while (opcion != 0);
}
