#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vehiculos.h"
#include "bd.h"
#include "config.h"
#include "validaciones.h"

static void copiar_texto_seguro(char *dest, int tam_dest, const unsigned char *src) {
    size_t len;
    if (dest == NULL || tam_dest <= 0) {
        return;
    }
    if (src == NULL) {
        dest[0] = '\0';
        return;
    }
    len = strlen((const char *)src);
    if (len >= (size_t)tam_dest) {
        len = (size_t)tam_dest - 1;
    }
    memcpy(dest, src, len);
    dest[len] = '\0';
}

static int cadena_vacia(const char *s) {
    return (s == NULL || s[0] == '\0');
}

static int validar_datos_vehiculo(
    const char *marca,
    const char *modelo,
    int anio,
    float kilometraje,
    int tipo_combustible,
    int tipo_transmision,
    int estado_general,
    float consumo,
    int mantenimiento_al_dia
) {
    if (cadena_vacia(marca) || cadena_vacia(modelo)) {
        return 0;
    }
    if (anio < ANIO_MIN || anio > ANIO_MAX) {
        return 0;
    }
    if (kilometraje < 0.0f) {
        return 0;
    }
    if (tipo_combustible < COMB_GASOLINA || tipo_combustible > COMB_ELECTRICO) {
        return 0;
    }
    if (tipo_transmision != TRANS_MANUAL && tipo_transmision != TRANS_AUTOMATICA) {
        return 0;
    }
    if (estado_general < EST_EXCELENTE || estado_general > EST_DEFICIENTE) {
        return 0;
    }
    if (consumo <= 0.0f) {
        return 0;
    }
    if (mantenimiento_al_dia != 0 && mantenimiento_al_dia != 1) {
        return 0;
    }
    return 1;
}

static char *duplicar_cadena(const char *src) {
    size_t len;
    char *copia;
    if (src == NULL) {
        src = "";
    }
    len = strlen(src);
    copia = (char *)malloc(len + 1);
    if (copia != NULL) {
        memcpy(copia, src, len + 1);
    }
    return copia;
}

const char *vehiculo_texto_combustible(int codigo) {
    switch (codigo) {
        case COMB_GASOLINA:  return "Gasolina";
        case COMB_DIESEL:    return "Diesel";
        case COMB_HIBRIDO:   return "Hibrido";
        case COMB_ELECTRICO: return "Electrico";
        default:             return "Desconocido";
    }
}

const char *vehiculo_texto_transmision(int codigo) {
    switch (codigo) {
        case TRANS_MANUAL:     return "Manual";
        case TRANS_AUTOMATICA: return "Automatica";
        default:               return "Desconocida";
    }
}

const char *vehiculo_texto_estado(int codigo) {
    switch (codigo) {
        case EST_EXCELENTE:  return "Excelente";
        case EST_BUENO:      return "Bueno";
        case EST_REGULAR:    return "Regular";
        case EST_DEFICIENTE: return "Deficiente";
        default:             return "Desconocido";
    }
}

int vehiculo_registrar(
    sqlite3 *db,
    const char *marca,
    const char *modelo,
    int anio,
    float kilometraje,
    int tipo_combustible,
    int tipo_transmision,
    int estado_general,
    float consumo,
    int mantenimiento_al_dia,
    int *id_out
) {
    static const char *SQL_INSERT =
        "INSERT INTO vehiculos "
        "(marca, modelo, anio, kilometraje, tipo_combustible, tipo_transmision, "
        " estado_general, consumo, mantenimiento_al_dia, activo) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, 1);";

    sqlite3_stmt *stmt = NULL;
    int rc;

    if (db == NULL || !validar_datos_vehiculo(
            marca, modelo, anio, kilometraje, tipo_combustible,
            tipo_transmision, estado_general, consumo, mantenimiento_al_dia)) {
        return BD_ERR_PARAM;
    }

    rc = sqlite3_prepare_v2(db, SQL_INSERT, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_text(stmt, 1, marca, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, modelo, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 3, anio);
    sqlite3_bind_double(stmt, 4, (double)kilometraje);
    sqlite3_bind_int(stmt, 5, tipo_combustible);
    sqlite3_bind_int(stmt, 6, tipo_transmision);
    sqlite3_bind_int(stmt, 7, estado_general);
    sqlite3_bind_double(stmt, 8, (double)consumo);
    sqlite3_bind_int(stmt, 9, mantenimiento_al_dia);

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        sqlite3_finalize(stmt);
        return BD_ERR_SQL;
    }

    if (id_out != NULL) {
        *id_out = (int)sqlite3_last_insert_rowid(db);
    }

    sqlite3_finalize(stmt);
    return BD_OK;
}

int vehiculo_obtener_por_id(
    sqlite3 *db,
    int id_vehiculo,
    char *marca, int tam_marca,
    char *modelo, int tam_modelo,
    int *anio,
    float *kilometraje,
    int *tipo_combustible,
    int *tipo_transmision,
    int *estado_general,
    float *consumo,
    int *mantenimiento_al_dia,
    int *activo
) {
    static const char *SQL_SELECT =
        "SELECT marca, modelo, anio, kilometraje, tipo_combustible, tipo_transmision, "
        "       estado_general, consumo, mantenimiento_al_dia, activo "
        "FROM vehiculos WHERE id_vehiculo = ?;";

    sqlite3_stmt *stmt = NULL;
    int rc;

    if (db == NULL || id_vehiculo <= 0) {
        return BD_ERR_PARAM;
    }

    rc = sqlite3_prepare_v2(db, SQL_SELECT, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_int(stmt, 1, id_vehiculo);
    rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) {
        copiar_texto_seguro(marca, tam_marca, sqlite3_column_text(stmt, 0));
        copiar_texto_seguro(modelo, tam_modelo, sqlite3_column_text(stmt, 1));
        if (anio != NULL)                 *anio = sqlite3_column_int(stmt, 2);
        if (kilometraje != NULL)          *kilometraje = (float)sqlite3_column_double(stmt, 3);
        if (tipo_combustible != NULL)     *tipo_combustible = sqlite3_column_int(stmt, 4);
        if (tipo_transmision != NULL)     *tipo_transmision = sqlite3_column_int(stmt, 5);
        if (estado_general != NULL)       *estado_general = sqlite3_column_int(stmt, 6);
        if (consumo != NULL)              *consumo = (float)sqlite3_column_double(stmt, 7);
        if (mantenimiento_al_dia != NULL) *mantenimiento_al_dia = sqlite3_column_int(stmt, 8);
        if (activo != NULL)               *activo = sqlite3_column_int(stmt, 9);
        sqlite3_finalize(stmt);
        return BD_OK;
    }

    sqlite3_finalize(stmt);
    return (rc == SQLITE_DONE) ? BD_ERR_NO_ENC : BD_ERR_SQL;
}

int vehiculo_editar(
    sqlite3 *db,
    int id_vehiculo,
    const char *marca,
    const char *modelo,
    int anio,
    float kilometraje,
    int tipo_combustible,
    int tipo_transmision,
    int estado_general,
    float consumo,
    int mantenimiento_al_dia
) {
    static const char *SQL_UPDATE =
        "UPDATE vehiculos "
        "SET marca = ?, modelo = ?, anio = ?, kilometraje = ?, tipo_combustible = ?, "
        "    tipo_transmision = ?, estado_general = ?, consumo = ?, mantenimiento_al_dia = ? "
        "WHERE id_vehiculo = ?;";

    sqlite3_stmt *stmt = NULL;
    int rc, cambios;

    if (db == NULL || id_vehiculo <= 0 || !validar_datos_vehiculo(
            marca, modelo, anio, kilometraje, tipo_combustible,
            tipo_transmision, estado_general, consumo, mantenimiento_al_dia)) {
        return BD_ERR_PARAM;
    }

    rc = sqlite3_prepare_v2(db, SQL_UPDATE, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_text(stmt, 1, marca, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, modelo, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 3, anio);
    sqlite3_bind_double(stmt, 4, (double)kilometraje);
    sqlite3_bind_int(stmt, 5, tipo_combustible);
    sqlite3_bind_int(stmt, 6, tipo_transmision);
    sqlite3_bind_int(stmt, 7, estado_general);
    sqlite3_bind_double(stmt, 8, (double)consumo);
    sqlite3_bind_int(stmt, 9, mantenimiento_al_dia);
    sqlite3_bind_int(stmt, 10, id_vehiculo);

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        sqlite3_finalize(stmt);
        return BD_ERR_SQL;
    }

    cambios = sqlite3_changes(db);
    sqlite3_finalize(stmt);
    return (cambios > 0) ? BD_OK : BD_ERR_NO_ENC;
}

static int vehiculo_cambiar_activo(sqlite3 *db, int id_vehiculo, int nuevo_estado) {
    static const char *SQL_UPDATE =
        "UPDATE vehiculos SET activo = ? WHERE id_vehiculo = ?;";

    sqlite3_stmt *stmt = NULL;
    int rc, cambios;

    if (db == NULL || id_vehiculo <= 0 || (nuevo_estado != 0 && nuevo_estado != 1)) {
        return BD_ERR_PARAM;
    }

    rc = sqlite3_prepare_v2(db, SQL_UPDATE, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_int(stmt, 1, nuevo_estado);
    sqlite3_bind_int(stmt, 2, id_vehiculo);

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        sqlite3_finalize(stmt);
        return BD_ERR_SQL;
    }

    cambios = sqlite3_changes(db);
    sqlite3_finalize(stmt);
    return (cambios > 0) ? BD_OK : BD_ERR_NO_ENC;
}

int vehiculo_eliminar_logico(sqlite3 *db, int id_vehiculo) {
    return vehiculo_cambiar_activo(db, id_vehiculo, 0);
}

int vehiculo_reactivar(sqlite3 *db, int id_vehiculo) {
    return vehiculo_cambiar_activo(db, id_vehiculo, 1);
}

static void imprimir_encabezado_tabla(void) {
    printf("\n%-4s %-14s %-14s %-6s %-10s %-10s %-10s %-10s %-8s %-5s %-8s\n",
           "ID", "Marca", "Modelo", "Anio", "Km", "Combust.",
           "Transm.", "Estado", "km/L", "Mant", "Activo");
    printf("------------------------------------------------------------------------------------------------------------\n");
}

int vehiculo_buscar(
    sqlite3 *db,
    const char *filtro_marca_modelo,
    int filtro_anio_min,
    int filtro_anio_max,
    int filtro_combustible,
    int solo_activos
) {
    static const char *SQL_BUSCAR =
        "SELECT id_vehiculo, marca, modelo, anio, kilometraje, tipo_combustible, "
        "       tipo_transmision, estado_general, consumo, mantenimiento_al_dia, activo "
        "FROM vehiculos "
        "WHERE (? = 0 OR activo = 1) "
        "  AND (? = '' OR marca LIKE ? OR modelo LIKE ?) "
        "  AND (? = 0 OR anio >= ?) "
        "  AND (? = 0 OR anio <= ?) "
        "  AND (? = 0 OR tipo_combustible = ?) "
        "ORDER BY id_vehiculo ASC;";

    sqlite3_stmt *stmt = NULL;
    char patron[MAX_STR + 3];
    const char *texto_filtro;
    int rc, encontrados = 0;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    texto_filtro = (filtro_marca_modelo != NULL) ? filtro_marca_modelo : "";
    if (texto_filtro[0] != '\0') {
        snprintf(patron, sizeof(patron), "%%%s%%", texto_filtro);
    } else {
        patron[0] = '\0';
    }

    rc = sqlite3_prepare_v2(db, SQL_BUSCAR, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_int(stmt, 1, solo_activos ? 1 : 0);
    sqlite3_bind_text(stmt, 2, texto_filtro, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, patron, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, patron, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 5, filtro_anio_min);
    sqlite3_bind_int(stmt, 6, filtro_anio_min);
    sqlite3_bind_int(stmt, 7, filtro_anio_max);
    sqlite3_bind_int(stmt, 8, filtro_anio_max);
    sqlite3_bind_int(stmt, 9, filtro_combustible);
    sqlite3_bind_int(stmt, 10, filtro_combustible);

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        if (encontrados == 0) {
            imprimir_encabezado_tabla();
        }
        printf("%-4d %-14s %-14s %-6d %-10.1f %-10s %-10s %-10s %-8.2f %-5s %-8s\n",
               sqlite3_column_int(stmt, 0),
               (const char *)sqlite3_column_text(stmt, 1),
               (const char *)sqlite3_column_text(stmt, 2),
               sqlite3_column_int(stmt, 3),
               sqlite3_column_double(stmt, 4),
               vehiculo_texto_combustible(sqlite3_column_int(stmt, 5)),
               vehiculo_texto_transmision(sqlite3_column_int(stmt, 6)),
               vehiculo_texto_estado(sqlite3_column_int(stmt, 7)),
               sqlite3_column_double(stmt, 8),
               sqlite3_column_int(stmt, 9) ? "Si" : "No",
               sqlite3_column_int(stmt, 10) ? "Activo" : "Inactivo");
        encontrados++;
    }

    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        return BD_ERR_SQL;
    }

    if (encontrados == 0) {
        printf("\n  No se encontraron vehiculos con los criterios indicados.\n");
    } else {
        printf("Total mostrados: %d\n", encontrados);
    }

    return encontrados;
}

int vehiculo_listar_activos(sqlite3 *db) {
    return vehiculo_buscar(db, NULL, 0, 0, 0, 1);
}

void vehiculo_liberar_arreglos(
    int *ids,
    char **marcas,
    char **modelos,
    int *anios,
    float *kilometrajes,
    int *combustibles,
    int *transmisiones,
    int *estados,
    float *consumos,
    int *mantenimientos,
    int cantidad
) {
    int i;
    if (marcas != NULL) {
        for (i = 0; i < cantidad; i++) {
            free(marcas[i]);
        }
        free(marcas);
    }
    if (modelos != NULL) {
        for (i = 0; i < cantidad; i++) {
            free(modelos[i]);
        }
        free(modelos);
    }
    free(ids);
    free(anios);
    free(kilometrajes);
    free(combustibles);
    free(transmisiones);
    free(estados);
    free(consumos);
    free(mantenimientos);
}

int vehiculo_cargar_arreglos(
    sqlite3 *db,
    int solo_activos,
    int **ids,
    char ***marcas,
    char ***modelos,
    int **anios,
    float **kilometrajes,
    int **combustibles,
    int **transmisiones,
    int **estados,
    float **consumos,
    int **mantenimientos,
    int *cantidad_out
) {
    static const char *SQL_COUNT =
        "SELECT COUNT(*) FROM vehiculos WHERE (? = 0 OR activo = 1);";
    static const char *SQL_SELECT =
        "SELECT id_vehiculo, marca, modelo, anio, kilometraje, tipo_combustible, "
        "       tipo_transmision, estado_general, consumo, mantenimiento_al_dia "
        "FROM vehiculos "
        "WHERE (? = 0 OR activo = 1) "
        "ORDER BY id_vehiculo ASC;";

    sqlite3_stmt *stmt = NULL;
    int rc, total = 0, i = 0;

    if (db == NULL || ids == NULL || marcas == NULL || modelos == NULL ||
        anios == NULL || kilometrajes == NULL || combustibles == NULL ||
        transmisiones == NULL || estados == NULL || consumos == NULL ||
        mantenimientos == NULL || cantidad_out == NULL) {
        return BD_ERR_PARAM;
    }

    *ids = NULL;
    *marcas = NULL;
    *modelos = NULL;
    *anios = NULL;
    *kilometrajes = NULL;
    *combustibles = NULL;
    *transmisiones = NULL;
    *estados = NULL;
    *consumos = NULL;
    *mantenimientos = NULL;
    *cantidad_out = 0;

    rc = sqlite3_prepare_v2(db, SQL_COUNT, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }
    sqlite3_bind_int(stmt, 1, solo_activos ? 1 : 0);
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        total = sqlite3_column_int(stmt, 0);
    } else {
        sqlite3_finalize(stmt);
        return BD_ERR_SQL;
    }
    sqlite3_finalize(stmt);

    if (total <= 0) {
        return BD_OK;
    }

    *ids            = (int *)calloc((size_t)total, sizeof(int));
    *marcas         = (char **)calloc((size_t)total, sizeof(char *));
    *modelos        = (char **)calloc((size_t)total, sizeof(char *));
    *anios          = (int *)calloc((size_t)total, sizeof(int));
    *kilometrajes   = (float *)calloc((size_t)total, sizeof(float));
    *combustibles   = (int *)calloc((size_t)total, sizeof(int));
    *transmisiones  = (int *)calloc((size_t)total, sizeof(int));
    *estados        = (int *)calloc((size_t)total, sizeof(int));
    *consumos       = (float *)calloc((size_t)total, sizeof(float));
    *mantenimientos = (int *)calloc((size_t)total, sizeof(int));

    if (!*ids || !*marcas || !*modelos || !*anios || !*kilometrajes ||
        !*combustibles || !*transmisiones || !*estados || !*consumos || !*mantenimientos) {
        vehiculo_liberar_arreglos(*ids, *marcas, *modelos, *anios, *kilometrajes,
                                  *combustibles, *transmisiones, *estados,
                                  *consumos, *mantenimientos, total);
        *ids = NULL; *marcas = NULL; *modelos = NULL; *anios = NULL;
        *kilometrajes = NULL; *combustibles = NULL; *transmisiones = NULL;
        *estados = NULL; *consumos = NULL; *mantenimientos = NULL;
        return BD_ERR_MEMORIA;
    }

    rc = sqlite3_prepare_v2(db, SQL_SELECT, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        vehiculo_liberar_arreglos(*ids, *marcas, *modelos, *anios, *kilometrajes,
                                  *combustibles, *transmisiones, *estados,
                                  *consumos, *mantenimientos, total);
        *ids = NULL; *marcas = NULL; *modelos = NULL; *anios = NULL;
        *kilometrajes = NULL; *combustibles = NULL; *transmisiones = NULL;
        *estados = NULL; *consumos = NULL; *mantenimientos = NULL;
        return BD_ERR_SQL;
    }
    sqlite3_bind_int(stmt, 1, solo_activos ? 1 : 0);

    while (i < total && (rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        (*ids)[i]            = sqlite3_column_int(stmt, 0);
        (*marcas)[i]         = duplicar_cadena((const char *)sqlite3_column_text(stmt, 1));
        (*modelos)[i]        = duplicar_cadena((const char *)sqlite3_column_text(stmt, 2));
        (*anios)[i]          = sqlite3_column_int(stmt, 3);
        (*kilometrajes)[i]   = (float)sqlite3_column_double(stmt, 4);
        (*combustibles)[i]   = sqlite3_column_int(stmt, 5);
        (*transmisiones)[i]  = sqlite3_column_int(stmt, 6);
        (*estados)[i]        = sqlite3_column_int(stmt, 7);
        (*consumos)[i]       = (float)sqlite3_column_double(stmt, 8);
        (*mantenimientos)[i] = sqlite3_column_int(stmt, 9);

        if ((*marcas)[i] == NULL || (*modelos)[i] == NULL) {
            sqlite3_finalize(stmt);
            vehiculo_liberar_arreglos(*ids, *marcas, *modelos, *anios, *kilometrajes,
                                      *combustibles, *transmisiones, *estados,
                                      *consumos, *mantenimientos, i + 1);
            *ids = NULL; *marcas = NULL; *modelos = NULL; *anios = NULL;
            *kilometrajes = NULL; *combustibles = NULL; *transmisiones = NULL;
            *estados = NULL; *consumos = NULL; *mantenimientos = NULL;
            return BD_ERR_MEMORIA;
        }
        i++;
    }

    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE && i < total) {
        vehiculo_liberar_arreglos(*ids, *marcas, *modelos, *anios, *kilometrajes,
                                  *combustibles, *transmisiones, *estados,
                                  *consumos, *mantenimientos, i);
        *ids = NULL; *marcas = NULL; *modelos = NULL; *anios = NULL;
        *kilometrajes = NULL; *combustibles = NULL; *transmisiones = NULL;
        *estados = NULL; *consumos = NULL; *mantenimientos = NULL;
        return BD_ERR_SQL;
    }

    *cantidad_out = i;
    return BD_OK;
}

static void flujo_registrar(sqlite3 *db) {
    char marca[MAX_STR], modelo[MAX_STR];
    int anio, combustible, transmision, estado, mantenimiento, id_nuevo = 0, rc;
    float kilometraje, consumo;

    printf("\n--- Registrar Nuevo Vehiculo ---\n");
    leer_cadena_segura("Marca: ", marca, MAX_STR);
    leer_cadena_segura("Modelo: ", modelo, MAX_STR);
    anio = leer_entero_rango("Anio: ", ANIO_MIN, ANIO_MAX);
    kilometraje = leer_flotante_rango("Kilometraje (km): ", 0.0f, 2000000.0f);
    combustible = leer_entero_rango(
        "Combustible (1=Gasolina, 2=Diesel, 3=Hibrido, 4=Electrico): ",
        COMB_GASOLINA, COMB_ELECTRICO);
    transmision = leer_entero_rango(
        "Transmision (1=Manual, 2=Automatica): ",
        TRANS_MANUAL, TRANS_AUTOMATICA);
    estado = leer_entero_rango(
        "Estado general (1=Excelente, 2=Bueno, 3=Regular, 4=Deficiente): ",
        EST_EXCELENTE, EST_DEFICIENTE);
    consumo = leer_flotante_rango("Consumo promedio (km/L): ", 0.5f, 150.0f);
    mantenimiento = leer_confirmacion("Mantenimiento al dia?");

    rc = vehiculo_registrar(db, marca, modelo, anio, kilometraje,
                            combustible, transmision, estado, consumo,
                            mantenimiento, &id_nuevo);
    if (rc == BD_OK) {
        printf("\n  [OK] Vehiculo registrado con ID %d.\n", id_nuevo);
    } else {
        printf("\n  [Error] No se pudo registrar el vehiculo (codigo %d).\n", rc);
    }
}

static void flujo_editar(sqlite3 *db) {
    char marca[MAX_STR], modelo[MAX_STR];
    int id, anio, combustible, transmision, estado, mantenimiento, activo, rc;
    float kilometraje, consumo;

    if (vehiculo_listar_activos(db) <= 0) {
        return;
    }

    id = leer_entero_rango("\nID del vehiculo a editar: ", 1, 1000000);
    rc = vehiculo_obtener_por_id(db, id, marca, MAX_STR, modelo, MAX_STR,
                                 &anio, &kilometraje, &combustible, &transmision,
                                 &estado, &consumo, &mantenimiento, &activo);
    if (rc != BD_OK) {
        printf("  [Error] Vehiculo no encontrado.\n");
        return;
    }

    printf("\nEditando ID %d (%s %s, %d)\n", id, marca, modelo, anio);
    leer_cadena_segura("Nueva marca: ", marca, MAX_STR);
    leer_cadena_segura("Nuevo modelo: ", modelo, MAX_STR);
    anio = leer_entero_rango("Nuevo anio: ", ANIO_MIN, ANIO_MAX);
    kilometraje = leer_flotante_rango("Nuevo kilometraje (km): ", 0.0f, 2000000.0f);
    combustible = leer_entero_rango(
        "Combustible (1=Gasolina, 2=Diesel, 3=Hibrido, 4=Electrico): ",
        COMB_GASOLINA, COMB_ELECTRICO);
    transmision = leer_entero_rango(
        "Transmision (1=Manual, 2=Automatica): ",
        TRANS_MANUAL, TRANS_AUTOMATICA);
    estado = leer_entero_rango(
        "Estado general (1=Excelente, 2=Bueno, 3=Regular, 4=Deficiente): ",
        EST_EXCELENTE, EST_DEFICIENTE);
    consumo = leer_flotante_rango("Consumo promedio (km/L): ", 0.5f, 150.0f);
    mantenimiento = leer_confirmacion("Mantenimiento al dia?");

    rc = vehiculo_editar(db, id, marca, modelo, anio, kilometraje,
                         combustible, transmision, estado, consumo, mantenimiento);
    if (rc == BD_OK) {
        printf("\n  [OK] Vehiculo actualizado correctamente.\n");
    } else {
        printf("\n  [Error] No se pudo actualizar el vehiculo (codigo %d).\n", rc);
    }
}

static void flujo_buscar(sqlite3 *db) {
    char filtro[MAX_STR];
    int usar_texto, anio_min, anio_max, combustible, solo_activos;

    printf("\n--- Buscar Vehiculos ---\n");
    usar_texto = leer_confirmacion("Filtrar por marca o modelo?");
    if (usar_texto) {
        leer_cadena_segura("Texto a buscar: ", filtro, MAX_STR);
    } else {
        filtro[0] = '\0';
    }
    anio_min = leer_entero_rango("Anio minimo (0 para ignorar): ", 0, ANIO_MAX);
    anio_max = leer_entero_rango("Anio maximo (0 para ignorar): ", 0, ANIO_MAX);
    combustible = leer_entero_rango(
        "Combustible (0=Todos, 1=Gasolina, 2=Diesel, 3=Hibrido, 4=Electrico): ",
        0, COMB_ELECTRICO);
    solo_activos = leer_confirmacion("Mostrar solo activos?");

    vehiculo_buscar(db, filtro, anio_min, anio_max, combustible, solo_activos);
}

static void flujo_eliminar_logico(sqlite3 *db) {
    int id, rc;
    if (vehiculo_listar_activos(db) <= 0) {
        return;
    }
    id = leer_entero_rango("\nID del vehiculo a desactivar: ", 1, 1000000);
    if (!leer_confirmacion("Confirma la eliminacion logica?")) {
        printf("  Operacion cancelada.\n");
        return;
    }
    rc = vehiculo_eliminar_logico(db, id);
    if (rc == BD_OK) {
        printf("  [OK] Vehiculo desactivado (eliminacion logica).\n");
    } else {
        printf("  [Error] No se encontro el vehiculo o fallo la operacion.\n");
    }
}

static void flujo_reactivar(sqlite3 *db) {
    int id, rc;
    vehiculo_buscar(db, NULL, 0, 0, 0, 0);
    id = leer_entero_rango("\nID del vehiculo a reactivar: ", 1, 1000000);
    rc = vehiculo_reactivar(db, id);
    if (rc == BD_OK) {
        printf("  [OK] Vehiculo reactivado.\n");
    } else {
        printf("  [Error] No se encontro el vehiculo o fallo la operacion.\n");
    }
}

void vehiculo_menu_gestion(sqlite3 *db) {
    int opcion;

    if (db == NULL) {
        printf("  [Error] Base de datos no inicializada.\n");
        return;
    }

    do {
        printf("\n========================================\n");
        printf("       GESTION DE VEHICULOS\n");
        printf("========================================\n");
        printf("1. Registrar vehiculo\n");
        printf("2. Listar vehiculos activos\n");
        printf("3. Buscar vehiculos\n");
        printf("4. Editar vehiculo\n");
        printf("5. Eliminar vehiculo (logico)\n");
        printf("6. Reactivar vehiculo\n");
        printf("0. Volver\n");
        opcion = leer_entero_rango("Seleccione una opcion: ", 0, 6);

        switch (opcion) {
            case 1: flujo_registrar(db); break;
            case 2: vehiculo_listar_activos(db); break;
            case 3: flujo_buscar(db); break;
            case 4: flujo_editar(db); break;
            case 5: flujo_eliminar_logico(db); break;
            case 6: flujo_reactivar(db); break;
            case 0: break;
        }
    } while (opcion != 0);
}
