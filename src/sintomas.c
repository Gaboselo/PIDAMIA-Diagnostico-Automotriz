#include <stdio.h>
#include <string.h>
#include "sintomas.h"
#include "bd.h"
#include "config.h"
#include "validaciones.h"

const char *sintomas_texto_gravedad(int gravedad) {
    switch (gravedad) {
        case GRAVEDAD_BAJA:    return "Baja";
        case GRAVEDAD_MEDIA:   return "Media";
        case GRAVEDAD_ALTA:    return "Alta";
        case GRAVEDAD_CRITICA: return "Critica";
        default:               return "Desconocida";
    }
}

static void imprimir_fila_sintoma(
    int id,
    const unsigned char *nombre,
    const unsigned char *categoria,
    const unsigned char *desc
) {
    printf("%-3d | %-32s | %-26s | %s\n",
           id,
           nombre ? (const char *)nombre : "",
           categoria ? (const char *)categoria : "",
           desc ? (const char *)desc : "");
}

int sintomas_listar_todos(sqlite3 *db) {
    static const char *SQL_SELECT =
        "SELECT id_sintoma, nombre, categoria, descripcion "
        "FROM sintomas ORDER BY id_sintoma ASC;";
    sqlite3_stmt *stmt = NULL;
    int rc, total = 0;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    rc = sqlite3_prepare_v2(db, SQL_SELECT, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    printf("\n%-3s | %-32s | %-26s | %s\n", "ID", "Nombre", "Categoria", "Descripcion");
    printf("------------------------------------------------------------------------------------------------------------\n");
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        imprimir_fila_sintoma(
            sqlite3_column_int(stmt, 0),
            sqlite3_column_text(stmt, 1),
            sqlite3_column_text(stmt, 2),
            sqlite3_column_text(stmt, 3)
        );
        total++;
    }
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        return BD_ERR_SQL;
    }
    printf("Total de sintomas: %d\n", total);
    return total;
}

int sintomas_listar_categorias(sqlite3 *db) {
    static const char *SQL_CAT =
        "SELECT categoria, COUNT(*) FROM sintomas "
        "GROUP BY categoria ORDER BY categoria ASC;";
    sqlite3_stmt *stmt = NULL;
    int rc, total = 0;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    rc = sqlite3_prepare_v2(db, SQL_CAT, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    printf("\n%-30s | %s\n", "Categoria", "Cantidad");
    printf("------------------------------------------\n");
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        printf("%-30s | %d\n",
               (const char *)sqlite3_column_text(stmt, 0),
               sqlite3_column_int(stmt, 1));
        total++;
    }
    sqlite3_finalize(stmt);

    return (rc == SQLITE_DONE) ? total : BD_ERR_SQL;
}

int sintomas_listar_por_categoria(sqlite3 *db, const char *categoria) {
    static const char *SQL_SELECT =
        "SELECT id_sintoma, nombre, categoria, descripcion "
        "FROM sintomas WHERE categoria LIKE ? ORDER BY id_sintoma ASC;";
    sqlite3_stmt *stmt = NULL;
    char patron[MAX_TEXTO_CORTO + 3];
    int rc, total = 0;

    if (db == NULL || categoria == NULL || categoria[0] == '\0') {
        return BD_ERR_PARAM;
    }

    snprintf(patron, sizeof(patron), "%%%s%%", categoria);
    rc = sqlite3_prepare_v2(db, SQL_SELECT, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_text(stmt, 1, patron, -1, SQLITE_TRANSIENT);
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        if (total == 0) {
            printf("\n%-3s | %-32s | %-26s | %s\n", "ID", "Nombre", "Categoria", "Descripcion");
            printf("------------------------------------------------------------------------------------------------------------\n");
        }
        imprimir_fila_sintoma(
            sqlite3_column_int(stmt, 0),
            sqlite3_column_text(stmt, 1),
            sqlite3_column_text(stmt, 2),
            sqlite3_column_text(stmt, 3)
        );
        total++;
    }
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        return BD_ERR_SQL;
    }
    if (total == 0) {
        printf("\n  No se encontraron sintomas para la categoria '%s'.\n", categoria);
    }
    return total;
}

int sintomas_buscar(sqlite3 *db, const char *texto) {
    static const char *SQL_SELECT =
        "SELECT id_sintoma, nombre, categoria, descripcion "
        "FROM sintomas "
        "WHERE nombre LIKE ? OR categoria LIKE ? OR descripcion LIKE ? "
        "ORDER BY id_sintoma ASC;";
    sqlite3_stmt *stmt = NULL;
    char patron[MAX_DESC + 3];
    int rc, total = 0;

    if (db == NULL || texto == NULL || texto[0] == '\0') {
        return BD_ERR_PARAM;
    }

    snprintf(patron, sizeof(patron), "%%%s%%", texto);
    rc = sqlite3_prepare_v2(db, SQL_SELECT, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_text(stmt, 1, patron, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, patron, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, patron, -1, SQLITE_TRANSIENT);

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        if (total == 0) {
            printf("\n%-3s | %-32s | %-26s | %s\n", "ID", "Nombre", "Categoria", "Descripcion");
            printf("------------------------------------------------------------------------------------------------------------\n");
        }
        imprimir_fila_sintoma(
            sqlite3_column_int(stmt, 0),
            sqlite3_column_text(stmt, 1),
            sqlite3_column_text(stmt, 2),
            sqlite3_column_text(stmt, 3)
        );
        total++;
    }
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        return BD_ERR_SQL;
    }
    if (total == 0) {
        printf("\n  No se encontraron sintomas que coincidan con '%s'.\n", texto);
    }
    return total;
}

int sintomas_capturar_vector(sqlite3 *db, int sintomas[NUM_SINTOMAS]) {
    int i, id, activos = 0;

    if (db == NULL || sintomas == NULL) {
        return BD_ERR_PARAM;
    }

    for (i = 0; i < NUM_SINTOMAS; i++) {
        sintomas[i] = 0;
    }

    if (sintomas_listar_todos(db) < 0) {
        return BD_ERR_SQL;
    }

    printf("\nIngrese los ID de sintomas presentes (0 a %d). Ingrese -1 para finalizar:\n",
           NUM_SINTOMAS - 1);
    while (1) {
        id = leer_entero_rango("ID sintoma (-1 para terminar): ", -1, NUM_SINTOMAS - 1);
        if (id == -1) {
            break;
        }
        if (sintomas[id] == 0) {
            sintomas[id] = 1;
            activos++;
            printf("  [OK] Sintoma %d marcado como presente (%d seleccionados).\n", id, activos);
        } else {
            sintomas[id] = 0;
            activos--;
            printf("  [Info] Sintoma %d desmarcado (%d seleccionados).\n", id, activos);
        }
    }

    return activos;
}

int sintomas_historial_vehiculo(sqlite3 *db, int id_vehiculo) {
    static const char *SQL_SELECT =
        "SELECT d.id_diagnostico, d.fecha, v.marca, v.modelo, f.nombre, "
        "       d.prob_principal, d.gravedad_final, d.costo_min_est, d.costo_max_est "
        "FROM diagnosticos d "
        "INNER JOIN vehiculos v ON v.id_vehiculo = d.id_vehiculo "
        "INNER JOIN fallas f ON f.id_falla = d.id_falla_principal "
        "WHERE (? = 0 OR d.id_vehiculo = ?) "
        "ORDER BY d.fecha DESC, d.id_diagnostico DESC;";
    sqlite3_stmt *stmt = NULL;
    int rc, total = 0;

    if (db == NULL || id_vehiculo < 0) {
        return BD_ERR_PARAM;
    }

    rc = sqlite3_prepare_v2(db, SQL_SELECT, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_int(stmt, 1, id_vehiculo);
    sqlite3_bind_int(stmt, 2, id_vehiculo);

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        if (total == 0) {
            printf("\n%-4s | %-19s | %-20s | %-28s | %-6s | %-8s | %s\n",
                   "ID", "Fecha", "Vehiculo", "Falla Principal", "Prob", "Gravedad", "Costo USD");
            printf("------------------------------------------------------------------------------------------------------------\n");
        }
        printf("%-4d | %-19s | %-9s %-10s | %-28s | %5.1f%% | %-8s | $%.2f-$%.2f\n",
               sqlite3_column_int(stmt, 0),
               (const char *)sqlite3_column_text(stmt, 1),
               (const char *)sqlite3_column_text(stmt, 2),
               (const char *)sqlite3_column_text(stmt, 3),
               (const char *)sqlite3_column_text(stmt, 4),
               sqlite3_column_double(stmt, 5) * 100.0,
               sintomas_texto_gravedad(sqlite3_column_int(stmt, 6)),
               sqlite3_column_double(stmt, 7),
               sqlite3_column_double(stmt, 8));
        total++;
    }
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        return BD_ERR_SQL;
    }
    if (total == 0) {
        printf("\n  No hay diagnosticos registrados para el filtro indicado.\n");
    }
    return total;
}

int sintomas_historial_por_sintoma(sqlite3 *db, int id_sintoma) {
    static const char *SQL_SELECT =
        "SELECT d.id_diagnostico, d.fecha, v.marca, v.modelo, f.nombre, d.gravedad_final "
        "FROM diagnostico_sintomas ds "
        "INNER JOIN diagnosticos d ON d.id_diagnostico = ds.id_diagnostico "
        "INNER JOIN vehiculos v ON v.id_vehiculo = d.id_vehiculo "
        "INNER JOIN fallas f ON f.id_falla = d.id_falla_principal "
        "WHERE ds.id_sintoma = ? "
        "ORDER BY d.fecha DESC, d.id_diagnostico DESC;";
    sqlite3_stmt *stmt = NULL;
    int rc, total = 0;

    if (db == NULL || id_sintoma < 0 || id_sintoma >= NUM_SINTOMAS) {
        return BD_ERR_PARAM;
    }

    rc = sqlite3_prepare_v2(db, SQL_SELECT, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_int(stmt, 1, id_sintoma);
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        if (total == 0) {
            printf("\nDiagnosticos con sintoma #%d:\n", id_sintoma);
            printf("%-4s | %-19s | %-22s | %-28s | %s\n",
                   "ID", "Fecha", "Vehiculo", "Falla Principal", "Gravedad");
            printf("--------------------------------------------------------------------------------------------\n");
        }
        printf("%-4d | %-19s | %-10s %-11s | %-28s | %s\n",
               sqlite3_column_int(stmt, 0),
               (const char *)sqlite3_column_text(stmt, 1),
               (const char *)sqlite3_column_text(stmt, 2),
               (const char *)sqlite3_column_text(stmt, 3),
               (const char *)sqlite3_column_text(stmt, 4),
               sintomas_texto_gravedad(sqlite3_column_int(stmt, 5)));
        total++;
    }
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        return BD_ERR_SQL;
    }
    if (total == 0) {
        printf("\n  No se encontraron diagnosticos con el sintoma #%d.\n", id_sintoma);
    }
    return total;
}

int sintomas_mostrar_detalle_diagnostico(sqlite3 *db, int id_diagnostico) {
    static const char *SQL_DIAG =
        "SELECT d.id_diagnostico, d.fecha, v.id_vehiculo, v.marca, v.modelo, v.anio, "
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

    printf("\n=== DETALLE DE DIAGNOSTICO #%d ===\n", sqlite3_column_int(stmt, 0));
    printf("Fecha:           %s\n", (const char *)sqlite3_column_text(stmt, 1));
    printf("Vehiculo:        [ID %d] %s %s (%d)\n",
           sqlite3_column_int(stmt, 2),
           (const char *)sqlite3_column_text(stmt, 3),
           (const char *)sqlite3_column_text(stmt, 4),
           sqlite3_column_int(stmt, 5));
    printf("Falla principal: [%d] %s\n",
           sqlite3_column_int(stmt, 6),
           (const char *)sqlite3_column_text(stmt, 7));
    printf("Probabilidad:    %.2f%%\n", sqlite3_column_double(stmt, 10) * 100.0);
    printf("Gravedad:        %s (%d)\n",
           sintomas_texto_gravedad(sqlite3_column_int(stmt, 11)),
           sqlite3_column_int(stmt, 11));
    printf("Costo estimado:  $%.2f - $%.2f USD\n",
           sqlite3_column_double(stmt, 12),
           sqlite3_column_double(stmt, 13));
    printf("Causas:          %s\n", (const char *)sqlite3_column_text(stmt, 8));
    printf("Soluciones:      %s\n", (const char *)sqlite3_column_text(stmt, 9));
    printf("Recomendacion:   %s\n", (const char *)sqlite3_column_text(stmt, 14));
    sqlite3_finalize(stmt);

    rc = sqlite3_prepare_v2(db, SQL_SINT, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }
    sqlite3_bind_int(stmt, 1, id_diagnostico);
    printf("Sintomas reportados:\n");
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        printf("  - [%d] %s (%s)\n",
               sqlite3_column_int(stmt, 0),
               (const char *)sqlite3_column_text(stmt, 1),
               (const char *)sqlite3_column_text(stmt, 2));
        count_sint++;
    }
    sqlite3_finalize(stmt);

    if (count_sint == 0) {
        printf("  (Ninguno registrado)\n");
    }
    return (rc == SQLITE_DONE) ? BD_OK : BD_ERR_SQL;
}

int fallas_listar_catalogo(sqlite3 *db) {
    static const char *SQL_SELECT =
        "SELECT id_falla, nombre, costo_min_usd, costo_max_usd, gravedad_base "
        "FROM fallas ORDER BY id_falla ASC;";
    sqlite3_stmt *stmt = NULL;
    int rc, total = 0;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    rc = sqlite3_prepare_v2(db, SQL_SELECT, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    printf("\n%-3s | %-30s | %-18s | %s\n", "ID", "Falla", "Costo aprox. USD", "Gravedad base");
    printf("--------------------------------------------------------------------------\n");
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        printf("%-3d | %-30s | $%6.2f - $%7.2f | %s\n",
               sqlite3_column_int(stmt, 0),
               (const char *)sqlite3_column_text(stmt, 1),
               sqlite3_column_double(stmt, 2),
               sqlite3_column_double(stmt, 3),
               sintomas_texto_gravedad(sqlite3_column_int(stmt, 4)));
        total++;
    }
    sqlite3_finalize(stmt);

    return (rc == SQLITE_DONE) ? total : BD_ERR_SQL;
}

int fallas_mostrar_detalle(sqlite3 *db, int id_falla) {
    char nombre[MAX_TEXTO_CORTO], causas[256], soluciones[256];
    float cmin = 0.0f, cmax = 0.0f;
    int grav = 0, rc;

    rc = bd_obtener_falla(db, id_falla,
                          nombre, sizeof(nombre),
                          causas, sizeof(causas),
                          soluciones, sizeof(soluciones),
                          &cmin, &cmax, &grav);
    if (rc != BD_OK) {
        return rc;
    }

    printf("\n=== BASE DE CONOCIMIENTO: FALLA #%d ===\n", id_falla);
    printf("Nombre:          %s\n", nombre);
    printf("Gravedad base:   %s (%d)\n", sintomas_texto_gravedad(grav), grav);
    printf("Costo estimado:  $%.2f - $%.2f USD\n", cmin, cmax);
    printf("Causas:          %s\n", causas);
    printf("Soluciones:      %s\n", soluciones);
    return BD_OK;
}

void sintomas_menu_gestion(sqlite3 *db) {
    int opcion, id;
    char texto[MAX_STR];

    if (db == NULL) {
        printf("  [Error] Base de datos no inicializada.\n");
        return;
    }

    do {
        printf("\n========================================\n");
        printf("  SINTOMAS, CONOCIMIENTO E HISTORIAL\n");
        printf("========================================\n");
        printf("1. Listar todos los sintomas (0..18)\n");
        printf("2. Listar categorias de sintomas\n");
        printf("3. Filtrar sintomas por categoria\n");
        printf("4. Buscar sintoma por texto\n");
        printf("5. Ver base de conocimiento de fallas (0..14)\n");
        printf("6. Ver detalle de una falla\n");
        printf("7. Ver historial de diagnosticos (por vehiculo o todos)\n");
        printf("8. Buscar diagnosticos por sintoma\n");
        printf("9. Ver detalle de un diagnostico\n");
        printf("0. Volver\n");
        opcion = leer_entero_rango("Seleccione una opcion: ", 0, 9);

        switch (opcion) {
            case 1:
                sintomas_listar_todos(db);
                break;
            case 2:
                sintomas_listar_categorias(db);
                break;
            case 3:
                sintomas_listar_categorias(db);
                leer_cadena_segura("Categoria (o parte del nombre): ", texto, MAX_STR);
                sintomas_listar_por_categoria(db, texto);
                break;
            case 4:
                leer_cadena_segura("Texto a buscar: ", texto, MAX_STR);
                sintomas_buscar(db, texto);
                break;
            case 5:
                fallas_listar_catalogo(db);
                break;
            case 6:
                id = leer_entero_rango("ID de falla (0..14): ", 0, NUM_FALLAS - 1);
                if (fallas_mostrar_detalle(db, id) != BD_OK) {
                    printf("  [Error] No se encontro la falla %d.\n", id);
                }
                break;
            case 7:
                id = leer_entero_rango("ID de vehiculo (0 para todos): ", 0, 1000000);
                sintomas_historial_vehiculo(db, id);
                break;
            case 8:
                id = leer_entero_rango("ID de sintoma (0..18): ", 0, NUM_SINTOMAS - 1);
                sintomas_historial_por_sintoma(db, id);
                break;
            case 9:
                id = leer_entero_rango("ID de diagnostico: ", 1, 1000000);
                if (sintomas_mostrar_detalle_diagnostico(db, id) != BD_OK) {
                    printf("  [Error] No se encontro el diagnostico %d.\n", id);
                }
                break;
            case 0:
                break;
        }
    } while (opcion != 0);
}
