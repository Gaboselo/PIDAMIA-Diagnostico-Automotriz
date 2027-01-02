#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vehiculos.h"
#include "bd.h"
#include "marcas_modelos.h"
#include "config.h"
#include "validaciones.h"

static void copiar_texto_seguro(char *destino, int tam_destino, const unsigned char *origen) {
    size_t longitud;
    if (destino == NULL || tam_destino <= 0) {
        return;
    }
    if (origen == NULL) {
        destino[0] = '\0';
        return;
    }
    longitud = strlen((const char *)origen);
    if (longitud >= (size_t)tam_destino) {
        longitud = (size_t)tam_destino - 1;
    }
    memcpy(destino, origen, longitud);
    destino[longitud] = '\0';
}

static char *duplicar_cadena(const char *origen) {
    size_t longitud;
    char *copia;
    if (origen == NULL) {
        origen = "";
    }
    longitud = strlen(origen);
    copia = (char *)malloc(longitud + 1);
    if (copia != NULL) {
        memcpy(copia, origen, longitud + 1);
    }
    return copia;
}

const char *vehiculo_texto_combustible(int codigo) {
    if (codigo == COMB_GASOLINA)  return "Gasolina";
    if (codigo == COMB_DIESEL)    return "Diesel";
    if (codigo == COMB_HIBRIDO)   return "Hibrido";
    if (codigo == COMB_ELECTRICO) return "Electrico";
    return "Desconocido";
}

const char *vehiculo_texto_transmision(int codigo) {
    if (codigo == TRANS_MANUAL)     return "Manual";
    if (codigo == TRANS_AUTOMATICA) return "Automatica";
    return "Desconocida";
}

const char *vehiculo_texto_estado(int codigo) {
    if (codigo == EST_EXCELENTE)  return "Excelente";
    if (codigo == EST_BUENO)      return "Bueno";
    if (codigo == EST_REGULAR)    return "Regular";
    if (codigo == EST_DEFICIENTE) return "Deficiente";
    return "Desconocido";
}

static int validar_datos_vehiculo(
    const char *marca,
    const char *modelo,
    int anio,
    float kilometraje,
    int combustible,
    int transmision,
    int estado,
    float consumo,
    int mantenimiento
) {
    if (!texto_valido(marca, TIPO_LETRAS) || !texto_valido(modelo, TIPO_ALFANUM)) {
        return 0;
    }
    if (anio < ANIO_MIN || anio > ANIO_MAX) {
        return 0;
    }
    if (kilometraje < 0.0f || consumo <= 0.0f) {
        return 0;
    }
    if (combustible < COMB_GASOLINA || combustible > COMB_ELECTRICO) {
        return 0;
    }
    if (transmision < TRANS_MANUAL || transmision > TRANS_AUTOMATICA) {
        return 0;
    }
    if (estado < EST_EXCELENTE || estado > EST_DEFICIENTE) {
        return 0;
    }
    if (mantenimiento != 0 && mantenimiento != 1) {
        return 0;
    }
    return 1;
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
    static const char *SQL_INSERTAR =
        "INSERT INTO vehiculos "
        "(id_marca, id_modelo, marca, modelo, anio, kilometraje, tipo_combustible, "
        " tipo_transmision, estado_general, consumo, mantenimiento_al_dia, activo) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, 1);";

    sqlite3_stmt *consulta = NULL;
    char marca_canonica[MAX_STR];
    char modelo_canonico[MAX_STR];
    int id_marca = 0, id_modelo = 0, resultado;

    if (db == NULL || !validar_datos_vehiculo(
            marca, modelo, anio, kilometraje, tipo_combustible,
            tipo_transmision, estado_general, consumo, mantenimiento_al_dia)) {
        return BD_ERR_PARAM;
    }

    resultado = marcas_modelos_asegurar(
        db, marca, modelo, anio, tipo_combustible, tipo_transmision, consumo,
        &id_marca, &id_modelo,
        marca_canonica, sizeof(marca_canonica),
        modelo_canonico, sizeof(modelo_canonico)
    );
    if (resultado != BD_OK) {
        return resultado;
    }

    resultado = sqlite3_prepare_v2(db, SQL_INSERTAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_int(consulta, 1, id_marca);
    sqlite3_bind_int(consulta, 2, id_modelo);
    sqlite3_bind_text(consulta, 3, marca_canonica, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(consulta, 4, modelo_canonico, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(consulta, 5, anio);
    sqlite3_bind_double(consulta, 6, (double)kilometraje);
    sqlite3_bind_int(consulta, 7, tipo_combustible);
    sqlite3_bind_int(consulta, 8, tipo_transmision);
    sqlite3_bind_int(consulta, 9, estado_general);
    sqlite3_bind_double(consulta, 10, (double)consumo);
    sqlite3_bind_int(consulta, 11, mantenimiento_al_dia);

    if (sqlite3_step(consulta) != SQLITE_DONE) {
        sqlite3_finalize(consulta);
        return BD_ERR_SQL;
    }

    if (id_out != NULL) {
        *id_out = (int)sqlite3_last_insert_rowid(db);
    }

    sqlite3_finalize(consulta);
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
    static const char *SQL_BUSCAR =
        "SELECT marca, modelo, anio, kilometraje, tipo_combustible, tipo_transmision, "
        "       estado_general, consumo, mantenimiento_al_dia, activo "
        "FROM vehiculos WHERE id_vehiculo = ?;";

    sqlite3_stmt *consulta = NULL;
    int resultado;

    if (db == NULL || id_vehiculo <= 0) {
        return BD_ERR_PARAM;
    }

    resultado = sqlite3_prepare_v2(db, SQL_BUSCAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_int(consulta, 1, id_vehiculo);
    resultado = sqlite3_step(consulta);
    if (resultado == SQLITE_ROW) {
        copiar_texto_seguro(marca, tam_marca, sqlite3_column_text(consulta, 0));
        copiar_texto_seguro(modelo, tam_modelo, sqlite3_column_text(consulta, 1));
        if (anio != NULL)                 *anio = sqlite3_column_int(consulta, 2);
        if (kilometraje != NULL)          *kilometraje = (float)sqlite3_column_double(consulta, 3);
        if (tipo_combustible != NULL)     *tipo_combustible = sqlite3_column_int(consulta, 4);
        if (tipo_transmision != NULL)     *tipo_transmision = sqlite3_column_int(consulta, 5);
        if (estado_general != NULL)       *estado_general = sqlite3_column_int(consulta, 6);
        if (consumo != NULL)              *consumo = (float)sqlite3_column_double(consulta, 7);
        if (mantenimiento_al_dia != NULL) *mantenimiento_al_dia = sqlite3_column_int(consulta, 8);
        if (activo != NULL)               *activo = sqlite3_column_int(consulta, 9);
        sqlite3_finalize(consulta);
        return BD_OK;
    }

    sqlite3_finalize(consulta);
    return (resultado == SQLITE_DONE) ? BD_ERR_NO_ENC : BD_ERR_SQL;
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
    static const char *SQL_ACTUALIZAR =
        "UPDATE vehiculos "
        "SET id_marca = ?, id_modelo = ?, marca = ?, modelo = ?, anio = ?, kilometraje = ?, "
        "    tipo_combustible = ?, tipo_transmision = ?, estado_general = ?, "
        "    consumo = ?, mantenimiento_al_dia = ? "
        "WHERE id_vehiculo = ?;";

    sqlite3_stmt *consulta = NULL;
    char marca_canonica[MAX_STR];
    char modelo_canonico[MAX_STR];
    int id_marca = 0, id_modelo = 0, resultado, cambios;

    if (db == NULL || id_vehiculo <= 0 || !validar_datos_vehiculo(
            marca, modelo, anio, kilometraje, tipo_combustible,
            tipo_transmision, estado_general, consumo, mantenimiento_al_dia)) {
        return BD_ERR_PARAM;
    }

    resultado = marcas_modelos_asegurar(
        db, marca, modelo, anio, tipo_combustible, tipo_transmision, consumo,
        &id_marca, &id_modelo,
        marca_canonica, sizeof(marca_canonica),
        modelo_canonico, sizeof(modelo_canonico)
    );
    if (resultado != BD_OK) {
        return resultado;
    }

    resultado = sqlite3_prepare_v2(db, SQL_ACTUALIZAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_int(consulta, 1, id_marca);
    sqlite3_bind_int(consulta, 2, id_modelo);
    sqlite3_bind_text(consulta, 3, marca_canonica, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(consulta, 4, modelo_canonico, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(consulta, 5, anio);
    sqlite3_bind_double(consulta, 6, (double)kilometraje);
    sqlite3_bind_int(consulta, 7, tipo_combustible);
    sqlite3_bind_int(consulta, 8, tipo_transmision);
    sqlite3_bind_int(consulta, 9, estado_general);
    sqlite3_bind_double(consulta, 10, (double)consumo);
    sqlite3_bind_int(consulta, 11, mantenimiento_al_dia);
    sqlite3_bind_int(consulta, 12, id_vehiculo);

    if (sqlite3_step(consulta) != SQLITE_DONE) {
        sqlite3_finalize(consulta);
        return BD_ERR_SQL;
    }

    cambios = sqlite3_changes(db);
    sqlite3_finalize(consulta);
    return (cambios > 0) ? BD_OK : BD_ERR_NO_ENC;
}

static int vehiculo_cambiar_activo(sqlite3 *db, int id_vehiculo, int nuevo_estado) {
    static const char *SQL_ACTUALIZAR =
        "UPDATE vehiculos SET activo = ? WHERE id_vehiculo = ?;";

    sqlite3_stmt *consulta = NULL;
    int resultado, cambios;

    if (db == NULL || id_vehiculo <= 0 || (nuevo_estado != 0 && nuevo_estado != 1)) {
        return BD_ERR_PARAM;
    }

    resultado = sqlite3_prepare_v2(db, SQL_ACTUALIZAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_int(consulta, 1, nuevo_estado);
    sqlite3_bind_int(consulta, 2, id_vehiculo);

    if (sqlite3_step(consulta) != SQLITE_DONE) {
        sqlite3_finalize(consulta);
        return BD_ERR_SQL;
    }

    cambios = sqlite3_changes(db);
    sqlite3_finalize(consulta);
    return (cambios > 0) ? BD_OK : BD_ERR_NO_ENC;
}

int vehiculo_eliminar_logico(sqlite3 *db, int id_vehiculo) {
    return vehiculo_cambiar_activo(db, id_vehiculo, 0);
}

int vehiculo_reactivar(sqlite3 *db, int id_vehiculo) {
    return vehiculo_cambiar_activo(db, id_vehiculo, 1);
}

int vehiculo_existe_placa_activa(sqlite3 *db, const char *placa_normalizada) {
    static const char *SQL_EXISTE =
        "SELECT 1 FROM vehiculos WHERE placa = ? AND activo = 1 LIMIT 1;";
    sqlite3_stmt *consulta = NULL;
    int existe = 0;

    if (db == NULL || placa_normalizada == NULL || placa_normalizada[0] == '\0') {
        return 0;
    }

    if (sqlite3_prepare_v2(db, SQL_EXISTE, -1, &consulta, NULL) != SQLITE_OK) {
        return 0;
    }

    sqlite3_bind_text(consulta, 1, placa_normalizada, -1, SQLITE_TRANSIENT);
    if (sqlite3_step(consulta) == SQLITE_ROW) {
        existe = 1;
    }
    sqlite3_finalize(consulta);
    return existe;
}

int vehiculo_registrar_con_placa_y_dueno(
    sqlite3 *db,
    int id_dueno,
    const char *marca,
    const char *modelo,
    int anio,
    const char *placa_normalizada,
    float kilometraje,
    int tipo_combustible,
    int tipo_transmision,
    int estado_general,
    float consumo,
    int mantenimiento_al_dia,
    int *id_out
) {
    static const char *SQL_INSERTAR =
        "INSERT INTO vehiculos "
        "(id_dueno, id_marca, id_modelo, marca, modelo, anio, placa, kilometraje, "
        " tipo_combustible, tipo_transmision, estado_general, consumo, mantenimiento_al_dia, activo) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, 1);";

    sqlite3_stmt *consulta = NULL;
    char marca_canonica[MAX_STR];
    char modelo_canonico[MAX_STR];
    int id_marca = 0, id_modelo = 0, resultado;
    int combustible_final = tipo_combustible;
    int estado_final = estado_general;
    int combustible_catalogo = 0;

    if (combustible_final <= 0) {
        combustible_final = COMB_GASOLINA;
    }
    if (estado_final <= 0) {
        estado_final = EST_BUENO;
    }

    if (db == NULL || !validar_datos_vehiculo(
            marca, modelo, anio, kilometraje, combustible_final,
            tipo_transmision, estado_final, consumo, mantenimiento_al_dia)) {
        return BD_ERR_PARAM;
    }

    resultado = marcas_modelos_asegurar(
        db, marca, modelo, anio, combustible_final, tipo_transmision, consumo,
        &id_marca, &id_modelo,
        marca_canonica, sizeof(marca_canonica),
        modelo_canonico, sizeof(modelo_canonico)
    );
    if (resultado != BD_OK) {
        return resultado;
    }

    if (tipo_combustible <= 0) {
        if (modelo_obtener_por_id(
                db, id_modelo, NULL, NULL, 0, NULL, 0, NULL, 0,
                NULL, NULL, &combustible_catalogo, NULL, NULL) == BD_OK) {
            if (combustible_catalogo >= COMB_GASOLINA && combustible_catalogo <= COMB_ELECTRICO) {
                combustible_final = combustible_catalogo;
            }
        }
    }

    resultado = sqlite3_prepare_v2(db, SQL_INSERTAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    if (id_dueno > 0) {
        sqlite3_bind_int(consulta, 1, id_dueno);
    } else {
        sqlite3_bind_null(consulta, 1);
    }
    sqlite3_bind_int(consulta, 2, id_marca);
    sqlite3_bind_int(consulta, 3, id_modelo);
    sqlite3_bind_text(consulta, 4, marca_canonica, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(consulta, 5, modelo_canonico, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(consulta, 6, anio);
    if (placa_normalizada != NULL && placa_normalizada[0] != '\0') {
        sqlite3_bind_text(consulta, 7, placa_normalizada, -1, SQLITE_TRANSIENT);
    } else {
        sqlite3_bind_null(consulta, 7);
    }
    sqlite3_bind_double(consulta, 8, (double)kilometraje);
    sqlite3_bind_int(consulta, 9, combustible_final);
    sqlite3_bind_int(consulta, 10, tipo_transmision);
    sqlite3_bind_int(consulta, 11, estado_final);
    sqlite3_bind_double(consulta, 12, (double)consumo);
    sqlite3_bind_int(consulta, 13, mantenimiento_al_dia);

    if (sqlite3_step(consulta) != SQLITE_DONE) {
        sqlite3_finalize(consulta);
        return BD_ERR_SQL;
    }

    if (id_out != NULL) {
        *id_out = (int)sqlite3_last_insert_rowid(db);
    }

    sqlite3_finalize(consulta);
    return BD_OK;
}

int vehiculo_actualizar_uso(
    sqlite3 *db,
    int id_vehiculo,
    float kilometraje,
    int mantenimiento_al_dia,
    float consumo
) {
    static const char *SQL_ACTUALIZAR =
        "UPDATE vehiculos "
        "SET kilometraje = ?, mantenimiento_al_dia = ?, consumo = ? "
        "WHERE id_vehiculo = ? AND activo = 1;";
    sqlite3_stmt *consulta = NULL;
    int resultado, cambios;

    if (db == NULL || id_vehiculo <= 0 || kilometraje < 0.0f || consumo <= 0.0f ||
        (mantenimiento_al_dia != 0 && mantenimiento_al_dia != 1)) {
        return BD_ERR_PARAM;
    }

    resultado = sqlite3_prepare_v2(db, SQL_ACTUALIZAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_double(consulta, 1, (double)kilometraje);
    sqlite3_bind_int(consulta, 2, mantenimiento_al_dia);
    sqlite3_bind_double(consulta, 3, (double)consumo);
    sqlite3_bind_int(consulta, 4, id_vehiculo);

    if (sqlite3_step(consulta) != SQLITE_DONE) {
        sqlite3_finalize(consulta);
        return BD_ERR_SQL;
    }

    cambios = sqlite3_changes(db);
    sqlite3_finalize(consulta);
    return (cambios > 0) ? BD_OK : BD_ERR_NO_ENC;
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

    sqlite3_stmt *consulta = NULL;
    char patron[MAX_STR + 3];
    const char *texto_filtro = (filtro_marca_modelo != NULL) ? filtro_marca_modelo : "";
    int resultado, encontrados = 0;

    if (db == NULL || filtro_combustible < 0 || filtro_combustible > COMB_ELECTRICO) {
        return BD_ERR_PARAM;
    }
    if (filtro_anio_min > 0 && filtro_anio_max > 0 && filtro_anio_min > filtro_anio_max) {
        return BD_ERR_PARAM;
    }

    if (texto_filtro[0] != '\0') {
        snprintf(patron, sizeof(patron), "%%%s%%", texto_filtro);
    } else {
        patron[0] = '\0';
    }

    resultado = sqlite3_prepare_v2(db, SQL_BUSCAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_int(consulta, 1, solo_activos ? 1 : 0);
    sqlite3_bind_text(consulta, 2, texto_filtro, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(consulta, 3, patron, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(consulta, 4, patron, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(consulta, 5, filtro_anio_min);
    sqlite3_bind_int(consulta, 6, filtro_anio_min);
    sqlite3_bind_int(consulta, 7, filtro_anio_max);
    sqlite3_bind_int(consulta, 8, filtro_anio_max);
    sqlite3_bind_int(consulta, 9, filtro_combustible);
    sqlite3_bind_int(consulta, 10, filtro_combustible);

    while ((resultado = sqlite3_step(consulta)) == SQLITE_ROW) {
        if (encontrados == 0) {
            imprimir_encabezado_tabla();
        }
        printf("%-4d %-14s %-14s %-6d %-10.1f %-10s %-10s %-10s %-8.2f %-5s %-8s\n",
               sqlite3_column_int(consulta, 0),
               (const char *)sqlite3_column_text(consulta, 1),
               (const char *)sqlite3_column_text(consulta, 2),
               sqlite3_column_int(consulta, 3),
               sqlite3_column_double(consulta, 4),
               vehiculo_texto_combustible(sqlite3_column_int(consulta, 5)),
               vehiculo_texto_transmision(sqlite3_column_int(consulta, 6)),
               vehiculo_texto_estado(sqlite3_column_int(consulta, 7)),
               sqlite3_column_double(consulta, 8),
               sqlite3_column_int(consulta, 9) ? "Si" : "No",
               sqlite3_column_int(consulta, 10) ? "Activo" : "Inactivo");
        encontrados++;
    }

    sqlite3_finalize(consulta);

    if (resultado != SQLITE_DONE) {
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
    int indice;
    if (marcas != NULL) {
        for (indice = 0; indice < cantidad; indice++) {
            free(marcas[indice]);
        }
        free(marcas);
    }
    if (modelos != NULL) {
        for (indice = 0; indice < cantidad; indice++) {
            free(modelos[indice]);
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
    static const char *SQL_CONTAR =
        "SELECT COUNT(*) FROM vehiculos WHERE (? = 0 OR activo = 1);";
    static const char *SQL_SELECCIONAR =
        "SELECT id_vehiculo, marca, modelo, anio, kilometraje, tipo_combustible, "
        "       tipo_transmision, estado_general, consumo, mantenimiento_al_dia "
        "FROM vehiculos "
        "WHERE (? = 0 OR activo = 1) "
        "ORDER BY id_vehiculo ASC;";

    sqlite3_stmt *consulta = NULL;
    int resultado, total = 0, indice = 0;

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

    resultado = sqlite3_prepare_v2(db, SQL_CONTAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }
    sqlite3_bind_int(consulta, 1, solo_activos ? 1 : 0);
    if (sqlite3_step(consulta) == SQLITE_ROW) {
        total = sqlite3_column_int(consulta, 0);
    } else {
        sqlite3_finalize(consulta);
        return BD_ERR_SQL;
    }
    sqlite3_finalize(consulta);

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

    resultado = sqlite3_prepare_v2(db, SQL_SELECCIONAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        vehiculo_liberar_arreglos(*ids, *marcas, *modelos, *anios, *kilometrajes,
                                  *combustibles, *transmisiones, *estados,
                                  *consumos, *mantenimientos, total);
        *ids = NULL; *marcas = NULL; *modelos = NULL; *anios = NULL;
        *kilometrajes = NULL; *combustibles = NULL; *transmisiones = NULL;
        *estados = NULL; *consumos = NULL; *mantenimientos = NULL;
        return BD_ERR_SQL;
    }
    sqlite3_bind_int(consulta, 1, solo_activos ? 1 : 0);

    while (indice < total && (resultado = sqlite3_step(consulta)) == SQLITE_ROW) {
        (*ids)[indice]            = sqlite3_column_int(consulta, 0);
        (*marcas)[indice]         = duplicar_cadena((const char *)sqlite3_column_text(consulta, 1));
        (*modelos)[indice]        = duplicar_cadena((const char *)sqlite3_column_text(consulta, 2));
        (*anios)[indice]          = sqlite3_column_int(consulta, 3);
        (*kilometrajes)[indice]   = (float)sqlite3_column_double(consulta, 4);
        (*combustibles)[indice]   = sqlite3_column_int(consulta, 5);
        (*transmisiones)[indice]  = sqlite3_column_int(consulta, 6);
        (*estados)[indice]        = sqlite3_column_int(consulta, 7);
        (*consumos)[indice]       = (float)sqlite3_column_double(consulta, 8);
        (*mantenimientos)[indice] = sqlite3_column_int(consulta, 9);
        indice++;
    }

    sqlite3_finalize(consulta);
    *cantidad_out = indice;
    return BD_OK;
}

static void flujo_registrar(sqlite3 *db) {
    char marca[MAX_STR], modelo[MAX_STR];
    int modo_marca, combustible_sugerido = 0, transmision_sugerida = 0;
    float consumo_sugerido = 0.0f;
    int anio, combustible, transmision, estado, mantenimiento;
    int id_nuevo = 0, resultado;
    float kilometraje, consumo;

    printf("\n--- Registrar Nuevo Vehiculo ---\n");
    printf("1. Seleccionar marca y modelo del catalogo SQLite\n");
    printf("2. Ingresar marca y modelo manualmente\n");
    modo_marca = leer_entero_rango("Seleccione modo: ", 1, 2);

    if (modo_marca == 1) {
        marcas_modelos_seleccionar_consola(
            db, marca, sizeof(marca), modelo, sizeof(modelo),
            &combustible_sugerido, &transmision_sugerida, &consumo_sugerido
        );
    } else {
        leer_texto_tipo("Marca: ", marca, MAX_STR, TIPO_LETRAS);
        leer_texto_tipo("Modelo: ", modelo, MAX_STR, TIPO_ALFANUM);
    }

    anio = leer_entero_rango("Anio: ", ANIO_MIN, ANIO_MAX);
    kilometraje = leer_flotante_rango("Kilometraje (km): ", 0.0f, 2000000.0f);

    if (combustible_sugerido > 0 &&
        leer_confirmacion("Usar combustible, transmision y consumo sugeridos por el catalogo?")) {
        combustible = combustible_sugerido;
        transmision = transmision_sugerida;
        consumo = consumo_sugerido;
    } else {
        combustible = leer_entero_rango(
            "Combustible (1=Gasolina, 2=Diesel, 3=Hibrido, 4=Electrico): ",
            COMB_GASOLINA, COMB_ELECTRICO);
        transmision = leer_entero_rango(
            "Transmision (1=Manual, 2=Automatica): ",
            TRANS_MANUAL, TRANS_AUTOMATICA);
        consumo = leer_flotante_rango("Consumo promedio (km/L): ", 0.5f, 150.0f);
    }

    estado = leer_entero_rango(
        "Estado general (1=Excelente, 2=Bueno, 3=Regular, 4=Deficiente): ",
        EST_EXCELENTE, EST_DEFICIENTE);
    mantenimiento = leer_confirmacion("Mantenimiento al dia?");

    resultado = vehiculo_registrar(db, marca, modelo, anio, kilometraje,
                                   combustible, transmision, estado, consumo,
                                   mantenimiento, &id_nuevo);
    if (resultado == BD_OK) {
        printf("\n  [OK] Vehiculo registrado con ID %d.\n", id_nuevo);
    } else {
        printf("\n  [Error] No se pudo registrar el vehiculo (codigo %d).\n", resultado);
    }
}

static void flujo_editar(sqlite3 *db) {
    char marca[MAX_STR], modelo[MAX_STR];
    int modo_marca, combustible_sugerido = 0, transmision_sugerida = 0;
    float consumo_sugerido = 0.0f;
    int id_vehiculo, anio, combustible, transmision, estado, mantenimiento, activo, resultado;
    float kilometraje, consumo;

    if (vehiculo_listar_activos(db) <= 0) {
        return;
    }

    id_vehiculo = leer_entero_rango("\nID del vehiculo a editar: ", 1, 1000000);
    resultado = vehiculo_obtener_por_id(db, id_vehiculo, marca, MAX_STR, modelo, MAX_STR,
                                        &anio, &kilometraje, &combustible, &transmision,
                                        &estado, &consumo, &mantenimiento, &activo);
    if (resultado != BD_OK) {
        printf("  [Error] Vehiculo no encontrado.\n");
        return;
    }

    printf("\nEditando ID %d (%s %s, %d)\n", id_vehiculo, marca, modelo, anio);
    printf("1. Seleccionar marca y modelo del catalogo SQLite\n");
    printf("2. Ingresar marca y modelo manualmente\n");
    modo_marca = leer_entero_rango("Seleccione modo: ", 1, 2);

    if (modo_marca == 1) {
        marcas_modelos_seleccionar_consola(
            db, marca, sizeof(marca), modelo, sizeof(modelo),
            &combustible_sugerido, &transmision_sugerida, &consumo_sugerido
        );
    } else {
        leer_texto_tipo("Nueva marca: ", marca, MAX_STR, TIPO_LETRAS);
        leer_texto_tipo("Nuevo modelo: ", modelo, MAX_STR, TIPO_ALFANUM);
    }

    anio = leer_entero_rango("Nuevo anio: ", ANIO_MIN, ANIO_MAX);
    kilometraje = leer_flotante_rango("Nuevo kilometraje (km): ", 0.0f, 2000000.0f);

    if (combustible_sugerido > 0 &&
        leer_confirmacion("Usar combustible, transmision y consumo sugeridos por el catalogo?")) {
        combustible = combustible_sugerido;
        transmision = transmision_sugerida;
        consumo = consumo_sugerido;
    } else {
        combustible = leer_entero_rango(
            "Combustible (1=Gasolina, 2=Diesel, 3=Hibrido, 4=Electrico): ",
            COMB_GASOLINA, COMB_ELECTRICO);
        transmision = leer_entero_rango(
            "Transmision (1=Manual, 2=Automatica): ",
            TRANS_MANUAL, TRANS_AUTOMATICA);
        consumo = leer_flotante_rango("Consumo promedio (km/L): ", 0.5f, 150.0f);
    }

    estado = leer_entero_rango(
        "Estado general (1=Excelente, 2=Bueno, 3=Regular, 4=Deficiente): ",
        EST_EXCELENTE, EST_DEFICIENTE);
    mantenimiento = leer_confirmacion("Mantenimiento al dia?");

    resultado = vehiculo_editar(db, id_vehiculo, marca, modelo, anio, kilometraje,
                                combustible, transmision, estado, consumo, mantenimiento);
    if (resultado == BD_OK) {
        printf("\n  [OK] Vehiculo actualizado correctamente.\n");
    } else {
        printf("\n  [Error] No se pudo actualizar el vehiculo (codigo %d).\n", resultado);
    }
}

static void flujo_buscar(sqlite3 *db) {
    char filtro[MAX_STR];
    int usar_texto, anio_min, anio_max, combustible, solo_activos;

    printf("\n--- Buscar Vehiculos ---\n");
    usar_texto = leer_confirmacion("Filtrar por marca o modelo?");
    if (usar_texto) {
        leer_texto_tipo("Texto a buscar: ", filtro, MAX_STR, TIPO_ALFANUM);
    } else {
        filtro[0] = '\0';
    }
    anio_min = leer_entero_rango("Anio minimo (0 para ignorar): ", 0, ANIO_MAX);
    anio_max = leer_entero_rango("Anio maximo (0 para ignorar): ", 0, ANIO_MAX);
    if (anio_min > 0 && anio_max > 0 && anio_max < anio_min) {
        printf("  [Aviso] El anio maximo era menor que el minimo; se ajusto a %d.\n", anio_min);
        anio_max = anio_min;
    }
    combustible = leer_entero_rango(
        "Combustible (0=Todos, 1=Gasolina, 2=Diesel, 3=Hibrido, 4=Electrico): ",
        0, COMB_ELECTRICO);
    solo_activos = leer_confirmacion("Mostrar solo activos?");

    vehiculo_buscar(db, filtro, anio_min, anio_max, combustible, solo_activos);
}

static void flujo_eliminar_logico(sqlite3 *db) {
    int id_vehiculo, resultado;
    if (vehiculo_listar_activos(db) <= 0) {
        return;
    }
    id_vehiculo = leer_entero_rango("\nID del vehiculo a desactivar: ", 1, 1000000);
    if (!leer_confirmacion("Confirma la eliminacion logica?")) {
        printf("  Operacion cancelada.\n");
        return;
    }
    resultado = vehiculo_eliminar_logico(db, id_vehiculo);
    if (resultado == BD_OK) {
        printf("  [OK] Vehiculo desactivado (eliminacion logica).\n");
    } else {
        printf("  [Error] No se encontro el vehiculo o fallo la operacion.\n");
    }
}

static void flujo_reactivar(sqlite3 *db) {
    int id_vehiculo, resultado;
    vehiculo_buscar(db, NULL, 0, 0, 0, 0);
    id_vehiculo = leer_entero_rango("\nID del vehiculo a reactivar: ", 1, 1000000);
    resultado = vehiculo_reactivar(db, id_vehiculo);
    if (resultado == BD_OK) {
        printf("  [OK] Vehiculo reactivado.\n");
    } else {
        printf("  [Error] No se encontro el vehiculo o fallo la operacion.\n");
    }
}

void vehiculo_menu_gestion(sqlite3 *db) {
    int opcion;

    if (db == NULL) {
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
        printf("7. Catalogo de marcas y modelos\n");
        printf("0. Volver\n");
        opcion = leer_entero_rango("Seleccione una opcion: ", 0, 7);

        if (opcion == 1) flujo_registrar(db);
        if (opcion == 2) vehiculo_listar_activos(db);
        if (opcion == 3) flujo_buscar(db);
        if (opcion == 4) flujo_editar(db);
        if (opcion == 5) flujo_eliminar_logico(db);
        if (opcion == 6) flujo_reactivar(db);
        if (opcion == 7) marcas_modelos_menu_gestion(db);
    } while (opcion != 0);
}
