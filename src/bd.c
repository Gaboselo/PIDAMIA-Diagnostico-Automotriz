#include <stdio.h>
#include <string.h>
#include "bd.h"

/* Helper interno para copiar cadenas de SQLite evitando desbordamientos */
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

static int ejecutar_sql_simple(sqlite3 *db, const char *sql) {
    char *err_msg = NULL;
    int rc;

    if (db == NULL || sql == NULL) {
        return BD_ERR_PARAM;
    }

    rc = sqlite3_exec(db, sql, NULL, NULL, &err_msg);
    if (rc != SQLITE_OK) {
        if (err_msg != NULL) {
            fprintf(stderr, "  [BD Error] %s\n", err_msg);
            sqlite3_free(err_msg);
        }
        return BD_ERR_SQL;
    }
    return BD_OK;
}

int bd_abrir(const char *ruta_db, sqlite3 **db) {
    int rc;
    const char *ruta_final;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }
    *db = NULL;

    ruta_final = (ruta_db != NULL && ruta_db[0] != '\0') ? ruta_db : RUTA_BD_DEFAULT;

    rc = sqlite3_open(ruta_final, db);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "  [BD Error] No se pudo abrir '%s': %s\n",
                ruta_final, (*db != NULL) ? sqlite3_errmsg(*db) : "error desconocido");
        if (*db != NULL) {
            sqlite3_close(*db);
            *db = NULL;
        }
        return BD_ERR_ABRIR;
    }

    if (ejecutar_sql_simple(*db, "PRAGMA foreign_keys = ON;") != BD_OK) {
        sqlite3_close(*db);
        *db = NULL;
        return BD_ERR_SQL;
    }

    return BD_OK;
}

void bd_cerrar(sqlite3 *db) {
    if (db != NULL) {
        sqlite3_close(db);
    }
}

int bd_inicializar_esquema(sqlite3 *db) {
    static const char *SQL_ESQUEMA =
        "PRAGMA foreign_keys = ON;"
        "CREATE TABLE IF NOT EXISTS vehiculos ("
        "    id_vehiculo          INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    marca                TEXT NOT NULL,"
        "    modelo               TEXT NOT NULL,"
        "    anio                 INTEGER NOT NULL CHECK (anio BETWEEN 1950 AND 2026),"
        "    kilometraje          REAL NOT NULL CHECK (kilometraje >= 0),"
        "    tipo_combustible     INTEGER NOT NULL CHECK (tipo_combustible BETWEEN 1 AND 4),"
        "    tipo_transmision     INTEGER NOT NULL CHECK (tipo_transmision IN (1, 2)),"
        "    estado_general       INTEGER NOT NULL CHECK (estado_general BETWEEN 1 AND 4),"
        "    consumo              REAL NOT NULL CHECK (consumo > 0),"
        "    mantenimiento_al_dia INTEGER NOT NULL CHECK (mantenimiento_al_dia IN (0, 1)),"
        "    activo               INTEGER NOT NULL DEFAULT 1 CHECK (activo IN (0, 1)),"
        "    fecha_registro       TEXT NOT NULL DEFAULT (datetime('now', 'localtime'))"
        ");"
        "CREATE TABLE IF NOT EXISTS sintomas ("
        "    id_sintoma           INTEGER PRIMARY KEY CHECK (id_sintoma BETWEEN 0 AND 18),"
        "    nombre               TEXT NOT NULL UNIQUE,"
        "    categoria            TEXT NOT NULL,"
        "    descripcion          TEXT NOT NULL"
        ");"
        "CREATE TABLE IF NOT EXISTS fallas ("
        "    id_falla             INTEGER PRIMARY KEY CHECK (id_falla BETWEEN 0 AND 14),"
        "    nombre               TEXT NOT NULL UNIQUE,"
        "    causas               TEXT NOT NULL,"
        "    soluciones           TEXT NOT NULL,"
        "    costo_min_usd        REAL NOT NULL CHECK (costo_min_usd >= 0),"
        "    costo_max_usd        REAL NOT NULL CHECK (costo_max_usd >= costo_min_usd),"
        "    gravedad_base        INTEGER NOT NULL CHECK (gravedad_base BETWEEN 1 AND 4)"
        ");"
        "CREATE TABLE IF NOT EXISTS diagnosticos ("
        "    id_diagnostico       INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    id_vehiculo          INTEGER NOT NULL,"
        "    fecha                TEXT NOT NULL DEFAULT (datetime('now', 'localtime')),"
        "    id_falla_principal   INTEGER NOT NULL,"
        "    prob_principal       REAL NOT NULL CHECK (prob_principal >= 0.0 AND prob_principal <= 1.0),"
        "    gravedad_final       INTEGER NOT NULL CHECK (gravedad_final BETWEEN 1 AND 4),"
        "    costo_min_est        REAL NOT NULL CHECK (costo_min_est >= 0),"
        "    costo_max_est        REAL NOT NULL CHECK (costo_max_est >= costo_min_est),"
        "    recomendacion        TEXT NOT NULL,"
        "    FOREIGN KEY (id_vehiculo) REFERENCES vehiculos(id_vehiculo),"
        "    FOREIGN KEY (id_falla_principal) REFERENCES fallas(id_falla)"
        ");"
        "CREATE TABLE IF NOT EXISTS diagnostico_sintomas ("
        "    id_diagnostico       INTEGER NOT NULL,"
        "    id_sintoma           INTEGER NOT NULL,"
        "    PRIMARY KEY (id_diagnostico, id_sintoma),"
        "    FOREIGN KEY (id_diagnostico) REFERENCES diagnosticos(id_diagnostico) ON DELETE CASCADE,"
        "    FOREIGN KEY (id_sintoma) REFERENCES sintomas(id_sintoma)"
        ");"
        "CREATE INDEX IF NOT EXISTS idx_vehiculos_activo_marca ON vehiculos(activo, marca, modelo);"
        "CREATE INDEX IF NOT EXISTS idx_diag_vehiculo_fecha    ON diagnosticos(id_vehiculo, fecha);"
        "CREATE INDEX IF NOT EXISTS idx_diag_falla             ON diagnosticos(id_falla_principal);"
        "CREATE INDEX IF NOT EXISTS idx_diagsint_sintoma       ON diagnostico_sintomas(id_sintoma);";

    if (db == NULL) {
        return BD_ERR_PARAM;
    }
    return ejecutar_sql_simple(db, SQL_ESQUEMA);
}

int bd_sembrar_sintomas(sqlite3 *db) {
    /* Arreglos paralelos estrictamente alineados a SINT_* (0..18) de constante.h */
    static const int ids[NUM_SINTOMAS] = {
        SINT_HUMO_NEGRO,
        SINT_HUMO_BLANCO,
        SINT_RECALENTAMIENTO,
        SINT_LUCES_ENCENDIDAS,
        SINT_PERDIDA_POTENCIA,
        SINT_SONIDO_TRANSMISION,
        SINT_CORCOBEO,
        SINT_SONIDO_DAR_VUELTA,
        SINT_VIBRACION_CARRO,
        SINT_CARRO_VA_UN_LADO,
        SINT_NO_REALIZA_VELOCIDADES,
        SINT_FRENOS_SUAVES,
        SINT_ARRANCA_FORZADO,
        SINT_BOTA_ACEITE_DEBAJO,
        SINT_APAGA_TIEMPO_PARADO,
        SINT_NO_ENCIENDE_SIN_CLUTCH,
        SINT_VOLANTE_DURO,
        SINT_APAGA_EN_SUBIDAS,
        SINT_MOTOR_TOSE_ARRANCAR
    };

    static const char *nombres[NUM_SINTOMAS] = {
        "Humo negro",
        "Humo blanco",
        "Recalentamiento",
        "Luces de advertencia encendidas",
        "Perdida de potencia",
        "Sonido extrano en transmision",
        "Corcobeo",
        "Sonido al dar una vuelta",
        "Vibracion en el vehiculo",
        "Vehiculo se desvia a un lado",
        "No realiza las velocidades",
        "Frenos suaves o esponjosos",
        "Arranque forzado",
        "Fuga de aceite por debajo",
        "Se apaga tras estar parado",
        "No enciende sin apretar el clutch",
        "Volante duro",
        "Se apaga en subidas",
        "Motor tose al arrancar"
    };

    static const char *categorias[NUM_SINTOMAS] = {
        "Motor y Combustible",
        "Motor y Enfriamiento",
        "Enfriamiento",
        "Electrico y Sensores",
        "Motor y Combustible",
        "Transmision",
        "Motor y Encendido",
        "Suspension y Tren Delantero",
        "Suspension y Soportes",
        "Neumaticos y Alineacion",
        "Transmision",
        "Frenos",
        "Electrico y Encendido",
        "Lubricacion",
        "Electrico y Combustible",
        "Electrico y Sensores",
        "Direccion",
        "Motor y Combustible",
        "Motor y Encendido"
    };

    static const char *descripciones[NUM_SINTOMAS] = {
        "Emision de humo oscuro por el escape, asociado a mezcla rica de combustible.",
        "Emision persistente de humo blanco por el escape, posible paso de refrigerante.",
        "Temperatura del motor por encima del rango normal de operacion.",
        "Testigos encendidos en el tablero (check engine, aceite, bateria o temperatura).",
        "Respuesta pobre al acelerar o incapacidad para mantener velocidad.",
        "Ruidos metalicos, zumbidos o golpes provenientes de la caja o transmision.",
        "Tirones o sacudidas intermitentes al acelerar o mantener la marcha.",
        "Chasquidos o golpeteos al girar el volante en curvas o maniobras.",
        "Vibracion perceptible en el volante, piso o carroceria durante la marcha.",
        "Tendencia del vehiculo a desviarse lateralmente en linea recta.",
        "Dificultad o imposibilidad para engranar o cambiar marchas.",
        "Pedal de freno con recorrido largo o baja firmeza al frenar.",
        "El motor tarda en encender o gira con esfuerzo durante el arranque.",
        "Presencia de manchas o goteo de aceite debajo del vehiculo.",
        "El motor se detiene cuando permanece en ralenti o estacionado.",
        "El vehiculo solo arranca al presionar completamente el pedal del embrague.",
        "Resistencia excesiva al girar el volante, especialmente a baja velocidad.",
        "Perdida brusca y apagado del motor al afrontar pendientes.",
        "Detonaciones irregulares, ahogo o tosido del motor al encender."
    };

    static const char *SQL_INSERT =
        "INSERT OR IGNORE INTO sintomas (id_sintoma, nombre, categoria, descripcion) "
        "VALUES (?, ?, ?, ?);";

    sqlite3_stmt *stmt = NULL;
    int i, rc;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    if (ejecutar_sql_simple(db, "BEGIN IMMEDIATE;") != BD_OK) {
        return BD_ERR_SQL;
    }

    rc = sqlite3_prepare_v2(db, SQL_INSERT, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        ejecutar_sql_simple(db, "ROLLBACK;");
        return BD_ERR_SQL;
    }

    for (i = 0; i < NUM_SINTOMAS; i++) {
        sqlite3_reset(stmt);
        sqlite3_clear_bindings(stmt);
        sqlite3_bind_int(stmt, 1, ids[i]);
        sqlite3_bind_text(stmt, 2, nombres[i], -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 3, categorias[i], -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 4, descripciones[i], -1, SQLITE_STATIC);

        if (sqlite3_step(stmt) != SQLITE_DONE) {
            sqlite3_finalize(stmt);
            ejecutar_sql_simple(db, "ROLLBACK;");
            return BD_ERR_SQL;
        }
    }

    sqlite3_finalize(stmt);
    return ejecutar_sql_simple(db, "COMMIT;");
}

int bd_sembrar_fallas(sqlite3 *db) {
    /* Arreglos paralelos estrictamente alineados a FALLA_* (0..14) de constante.h */
    static const int ids[NUM_FALLAS] = {
        FALLA_SISTEMA_INYECCION,
        FALLA_COMBUSTIBLE_PRESION,
        FALLA_ENCENDIDO_BUJIAS,
        FALLA_SISTEMA_ENFRIAMIENTO,
        FALLA_EMPAQUE_CULATA,
        FALLA_LUBRICACION_SELLOS,
        FALLA_SENSOR_INTERRUPTOR,
        FALLA_TRANSMISION_EMBRAGUE,
        FALLA_TREN_DELANTERO_EJES,
        FALLA_NEUMATICOS_ALINEACION,
        FALLA_BALANCEO_SOPORTES,
        FALLA_SISTEMA_FRENOS,
        FALLA_DIRECCION_ASISTIDA,
        FALLA_BATERIA_ALTERNADOR,
        FALLA_ADMISION_SENSORES_AIRE
    };

    static const char *nombres[NUM_FALLAS] = {
        "Sistema de inyeccion",
        "Presion de combustible",
        "Sistema de encendido y bujias",
        "Sistema de enfriamiento",
        "Empaque de culata",
        "Lubricacion y sellos",
        "Sensores e interruptores",
        "Transmision y embrague",
        "Tren delantero y ejes",
        "Neumaticos y alineacion",
        "Balanceo y soportes de motor",
        "Sistema de frenos",
        "Direccion asistida",
        "Bateria y alternador",
        "Admision y sensores de aire"
    };

    static const char *causas[NUM_FALLAS] = {
        "Inyectores sucios, desgastados o con fugas; mezcla aire-combustible rica.",
        "Bomba de gasolina debil, regulador defectuoso o filtro de combustible tapado.",
        "Bujias carbonizadas o desgastadas, cables deteriorados o bobinas en mal estado.",
        "Termostato trabado, bajo nivel de refrigerante, bomba de agua o radiador obstruido.",
        "Sobrecalentamiento severo o desgaste que permite paso de refrigerante/aceite a camara.",
        "Fugas por empacadura de carter, estoperas danadas o nivel bajo de aceite.",
        "Sensores de motor en corto o interruptor de seguridad de clutch/arranque averiado.",
        "Desgaste de discos de embrague, sincronizadores, rodamientos o aceite de caja degradado.",
        "Juntas homocineticas, rotulas, terminales de direccion o rodamientos de rueda danados.",
        "Presion de inflado desigual, desgaste irregular de cauchos o perdida de alineacion.",
        "Rines desbalanceados, llantas deformadas o soportes de motor/caja vencidos.",
        "Liquido de frenos bajo, presencia de aire en lineas o cilindro maestro/pastillas gastadas.",
        "Bomba de direccion hidraulica fatigada, correa floja o nivel bajo de liquido.",
        "Bateria descargada o agotada, bornes sulfatados o alternador sin carga adecuada.",
        "Fugas de vacio en mangueras, sensor MAF/MAP sucio o cuerpo de aceleracion obstruido."
    };

    static const char *soluciones[NUM_FALLAS] = {
        "Limpieza por ultrasonido o reemplazo de inyectores y revision de mezcla.",
        "Medir presion de riel, cambiar filtro de combustible y reemplazar bomba si procede.",
        "Sustituir bujias, inspeccionar cables y probar o cambiar bobinas de encendido.",
        "Revisar nivel, reemplazar termostato/bomba de agua y limpiar o reparar radiador.",
        "Desmontar culata, rectificar superficie si aplica y reemplazar kit de empaque.",
        "Reparar fugas, reemplazar estoperas o empacadura de carter y renovar aceite/filtro.",
        "Escanear codigos OBD-II y reemplazar sensor o interruptor defectuoso.",
        "Cambiar aceite de transmision o reparar conjunto de embrague y sincronizadores.",
        "Reemplazar homocineticas, rotulas, terminales o rodamientos afectados y alinear.",
        "Ajustar presion de neumaticos, rotar o sustituir cauchos y realizar alineacion.",
        "Balancear rines y reemplazar soportes de motor o transmision deteriorados.",
        "Purgar circuito de frenos, revisar fugas y sustituir liquido, pastillas o bomba.",
        "Rellenar y purgar fluido, tensar correa o reparar/reemplazar bomba de direccion.",
        "Limpiar bornes, probar carga de alternador y sustituir bateria o regulador.",
        "Reparar fugas de vacio, limpiar cuerpo de aceleracion y sensores MAF/MAP."
    };

    static const float costos_min[NUM_FALLAS] = {
        80.0f, 70.0f, 45.0f, 60.0f, 250.0f,
        55.0f, 35.0f, 180.0f, 90.0f, 30.0f,
        50.0f, 65.0f, 80.0f, 75.0f, 45.0f
    };

    static const float costos_max[NUM_FALLAS] = {
        320.0f, 260.0f, 180.0f, 300.0f, 900.0f,
        240.0f, 160.0f, 850.0f, 380.0f, 140.0f,
        220.0f, 280.0f, 360.0f, 300.0f, 200.0f
    };

    static const int gravedades[NUM_FALLAS] = {
        GRAVEDAD_MEDIA,   /* 0 */
        GRAVEDAD_ALTA,    /* 1 */
        GRAVEDAD_MEDIA,   /* 2 */
        GRAVEDAD_ALTA,    /* 3 */
        GRAVEDAD_CRITICA, /* 4 */
        GRAVEDAD_ALTA,    /* 5 */
        GRAVEDAD_BAJA,    /* 6 */
        GRAVEDAD_ALTA,    /* 7 */
        GRAVEDAD_ALTA,    /* 8 */
        GRAVEDAD_BAJA,    /* 9 */
        GRAVEDAD_MEDIA,   /* 10 */
        GRAVEDAD_CRITICA, /* 11 */
        GRAVEDAD_MEDIA,   /* 12 */
        GRAVEDAD_MEDIA,   /* 13 */
        GRAVEDAD_MEDIA    /* 14 */
    };

    static const char *SQL_INSERT =
        "INSERT OR IGNORE INTO fallas "
        "(id_falla, nombre, causas, soluciones, costo_min_usd, costo_max_usd, gravedad_base) "
        "VALUES (?, ?, ?, ?, ?, ?, ?);";

    sqlite3_stmt *stmt = NULL;
    int i, rc;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    if (ejecutar_sql_simple(db, "BEGIN IMMEDIATE;") != BD_OK) {
        return BD_ERR_SQL;
    }

    rc = sqlite3_prepare_v2(db, SQL_INSERT, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        ejecutar_sql_simple(db, "ROLLBACK;");
        return BD_ERR_SQL;
    }

    for (i = 0; i < NUM_FALLAS; i++) {
        sqlite3_reset(stmt);
        sqlite3_clear_bindings(stmt);
        sqlite3_bind_int(stmt, 1, ids[i]);
        sqlite3_bind_text(stmt, 2, nombres[i], -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 3, causas[i], -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 4, soluciones[i], -1, SQLITE_STATIC);
        sqlite3_bind_double(stmt, 5, (double)costos_min[i]);
        sqlite3_bind_double(stmt, 6, (double)costos_max[i]);
        sqlite3_bind_int(stmt, 7, gravedades[i]);

        if (sqlite3_step(stmt) != SQLITE_DONE) {
            sqlite3_finalize(stmt);
            ejecutar_sql_simple(db, "ROLLBACK;");
            return BD_ERR_SQL;
        }
    }

    sqlite3_finalize(stmt);
    return ejecutar_sql_simple(db, "COMMIT;");
}

int bd_guardar_diagnostico(
    sqlite3 *db,
    int id_vehiculo,
    const char *fecha,
    const int sintomas[NUM_SINTOMAS],
    int id_falla_principal,
    float prob_principal,
    int gravedad_final,
    float costo_min_est,
    float costo_max_est,
    const char recomendacion[MAX_RECOMENDACION],
    int *id_diagnostico_out
) {
    static const char *SQL_INSERT_DIAG_CON_FECHA =
        "INSERT INTO diagnosticos "
        "(id_vehiculo, fecha, id_falla_principal, prob_principal, gravedad_final, "
        " costo_min_est, costo_max_est, recomendacion) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?);";

    static const char *SQL_INSERT_DIAG_AUTO =
        "INSERT INTO diagnosticos "
        "(id_vehiculo, id_falla_principal, prob_principal, gravedad_final, "
        " costo_min_est, costo_max_est, recomendacion) "
        "VALUES (?, ?, ?, ?, ?, ?, ?);";

    static const char *SQL_INSERT_SINT =
        "INSERT INTO diagnostico_sintomas (id_diagnostico, id_sintoma) VALUES (?, ?);";

    sqlite3_stmt *stmt_diag = NULL;
    sqlite3_stmt *stmt_sint = NULL;
    int usar_fecha, idx, i, rc;
    sqlite3_int64 id_diag;

    if (db == NULL || sintomas == NULL || recomendacion == NULL) {
        return BD_ERR_PARAM;
    }
    if (id_vehiculo <= 0 ||
        id_falla_principal < 0 || id_falla_principal >= NUM_FALLAS ||
        prob_principal < 0.0f || prob_principal > 1.0f ||
        gravedad_final < GRAVEDAD_BAJA || gravedad_final > GRAVEDAD_CRITICA ||
        costo_min_est < 0.0f || costo_max_est < costo_min_est) {
        return BD_ERR_PARAM;
    }

    usar_fecha = (fecha != NULL && fecha[0] != '\0');

    if (ejecutar_sql_simple(db, "BEGIN IMMEDIATE;") != BD_OK) {
        return BD_ERR_SQL;
    }

    rc = sqlite3_prepare_v2(
        db,
        usar_fecha ? SQL_INSERT_DIAG_CON_FECHA : SQL_INSERT_DIAG_AUTO,
        -1,
        &stmt_diag,
        NULL
    );
    if (rc != SQLITE_OK) {
        ejecutar_sql_simple(db, "ROLLBACK;");
        return BD_ERR_SQL;
    }

    idx = 1;
    sqlite3_bind_int(stmt_diag, idx++, id_vehiculo);
    if (usar_fecha) {
        sqlite3_bind_text(stmt_diag, idx++, fecha, -1, SQLITE_TRANSIENT);
    }
    sqlite3_bind_int(stmt_diag, idx++, id_falla_principal);
    sqlite3_bind_double(stmt_diag, idx++, (double)prob_principal);
    sqlite3_bind_int(stmt_diag, idx++, gravedad_final);
    sqlite3_bind_double(stmt_diag, idx++, (double)costo_min_est);
    sqlite3_bind_double(stmt_diag, idx++, (double)costo_max_est);
    sqlite3_bind_text(stmt_diag, idx++, recomendacion, -1, SQLITE_TRANSIENT);

    if (sqlite3_step(stmt_diag) != SQLITE_DONE) {
        sqlite3_finalize(stmt_diag);
        ejecutar_sql_simple(db, "ROLLBACK;");
        return BD_ERR_SQL;
    }
    sqlite3_finalize(stmt_diag);

    id_diag = sqlite3_last_insert_rowid(db);

    rc = sqlite3_prepare_v2(db, SQL_INSERT_SINT, -1, &stmt_sint, NULL);
    if (rc != SQLITE_OK) {
        ejecutar_sql_simple(db, "ROLLBACK;");
        return BD_ERR_SQL;
    }

    for (i = 0; i < NUM_SINTOMAS; i++) {
        if (sintomas[i] == 1) {
            sqlite3_reset(stmt_sint);
            sqlite3_clear_bindings(stmt_sint);
            sqlite3_bind_int64(stmt_sint, 1, id_diag);
            sqlite3_bind_int(stmt_sint, 2, i);

            if (sqlite3_step(stmt_sint) != SQLITE_DONE) {
                sqlite3_finalize(stmt_sint);
                ejecutar_sql_simple(db, "ROLLBACK;");
                return BD_ERR_SQL;
            }
        }
    }
    sqlite3_finalize(stmt_sint);

    if (ejecutar_sql_simple(db, "COMMIT;") != BD_OK) {
        ejecutar_sql_simple(db, "ROLLBACK;");
        return BD_ERR_SQL;
    }

    if (id_diagnostico_out != NULL) {
        *id_diagnostico_out = (int)id_diag;
    }
    return BD_OK;
}

int bd_obtener_falla(
    sqlite3 *db,
    int id_falla,
    char *nombre, int tam_nombre,
    char *causas, int tam_causas,
    char *soluciones, int tam_soluciones,
    float *costo_min_usd,
    float *costo_max_usd,
    int *gravedad_base
) {
    static const char *SQL_SELECT =
        "SELECT nombre, causas, soluciones, costo_min_usd, costo_max_usd, gravedad_base "
        "FROM fallas WHERE id_falla = ?;";

    sqlite3_stmt *stmt = NULL;
    int rc;

    if (db == NULL || id_falla < 0 || id_falla >= NUM_FALLAS) {
        return BD_ERR_PARAM;
    }

    rc = sqlite3_prepare_v2(db, SQL_SELECT, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_int(stmt, 1, id_falla);
    rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) {
        copiar_texto_seguro(nombre, tam_nombre, sqlite3_column_text(stmt, 0));
        copiar_texto_seguro(causas, tam_causas, sqlite3_column_text(stmt, 1));
        copiar_texto_seguro(soluciones, tam_soluciones, sqlite3_column_text(stmt, 2));
        if (costo_min_usd != NULL) {
            *costo_min_usd = (float)sqlite3_column_double(stmt, 3);
        }
        if (costo_max_usd != NULL) {
            *costo_max_usd = (float)sqlite3_column_double(stmt, 4);
        }
        if (gravedad_base != NULL) {
            *gravedad_base = sqlite3_column_int(stmt, 5);
        }
        sqlite3_finalize(stmt);
        return BD_OK;
    }

    sqlite3_finalize(stmt);
    return (rc == SQLITE_DONE) ? BD_ERR_NO_ENC : BD_ERR_SQL;
}

int bd_obtener_sintoma(
    sqlite3 *db,
    int id_sintoma,
    char *nombre, int tam_nombre,
    char *categoria, int tam_categoria,
    char *descripcion, int tam_desc
) {
    static const char *SQL_SELECT =
        "SELECT nombre, categoria, descripcion FROM sintomas WHERE id_sintoma = ?;";

    sqlite3_stmt *stmt = NULL;
    int rc;

    if (db == NULL || id_sintoma < 0 || id_sintoma >= NUM_SINTOMAS) {
        return BD_ERR_PARAM;
    }

    rc = sqlite3_prepare_v2(db, SQL_SELECT, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_int(stmt, 1, id_sintoma);
    rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) {
        copiar_texto_seguro(nombre, tam_nombre, sqlite3_column_text(stmt, 0));
        copiar_texto_seguro(categoria, tam_categoria, sqlite3_column_text(stmt, 1));
        copiar_texto_seguro(descripcion, tam_desc, sqlite3_column_text(stmt, 2));
        sqlite3_finalize(stmt);
        return BD_OK;
    }

    sqlite3_finalize(stmt);
    return (rc == SQLITE_DONE) ? BD_ERR_NO_ENC : BD_ERR_SQL;
}
