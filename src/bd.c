#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "bd.h"

/* Helper interno para copiar texto de SQLite sin desbordar el arreglo destino */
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

static int ejecutar_sql_simple(sqlite3 *db, const char *sql) {
    char *mensaje_error = NULL;
    int resultado = sqlite3_exec(db, sql, NULL, NULL, &mensaje_error);

    if (resultado != SQLITE_OK) {
        if (mensaje_error != NULL) {
            fprintf(stderr, "  [BD Error] %s\n", mensaje_error);
            sqlite3_free(mensaje_error);
        }
        return BD_ERR_SQL;
    }
    return BD_OK;
}

int bd_abrir(const char *ruta_db, sqlite3 **db) {
    const char *ruta_final = RUTA_BD_DEFAULT;
    int resultado;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    *db = NULL;
    if (ruta_db != NULL && ruta_db[0] != '\0') {
        ruta_final = ruta_db;
    }

    resultado = sqlite3_open(ruta_final, db);
    if (resultado != SQLITE_OK) {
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

static int tabla_tiene_columna(sqlite3 *db, const char *tabla, const char *columna) {
    char sql[128];
    sqlite3_stmt *consulta = NULL;
    int encontrada = 0;

    snprintf(sql, sizeof(sql), "PRAGMA table_info(%s);", tabla);
    if (sqlite3_prepare_v2(db, sql, -1, &consulta, NULL) != SQLITE_OK) {
        return 0;
    }

    while (sqlite3_step(consulta) == SQLITE_ROW) {
        const unsigned char *nombre_actual = sqlite3_column_text(consulta, 1);
        if (nombre_actual != NULL && strcmp((const char *)nombre_actual, columna) == 0) {
            encontrada = 1;
            break;
        }
    }
    sqlite3_finalize(consulta);
    return encontrada;
}

int bd_inicializar_esquema(sqlite3 *db) {
    static const char *SQL_ESQUEMA =
        "PRAGMA foreign_keys = ON;"
        "CREATE TABLE IF NOT EXISTS usuarios ("
        "    id_usuario           INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    usuario              TEXT NOT NULL UNIQUE COLLATE NOCASE,"
        "    clave                TEXT NOT NULL,"
        "    nombre               TEXT NOT NULL,"
        "    rol                  INTEGER NOT NULL CHECK (rol IN (1, 2)),"
        "    activo               INTEGER NOT NULL DEFAULT 1 CHECK (activo IN (0, 1))"
        ");"
        "CREATE TABLE IF NOT EXISTS marcas ("
        "    id_marca             INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    nombre               TEXT NOT NULL UNIQUE COLLATE NOCASE,"
        "    pais_origen          TEXT NOT NULL DEFAULT 'Desconocido',"
        "    activa               INTEGER NOT NULL DEFAULT 1 CHECK (activa IN (0, 1))"
        ");"
        "CREATE TABLE IF NOT EXISTS modelos ("
        "    id_modelo            INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    id_marca             INTEGER NOT NULL,"
        "    nombre               TEXT NOT NULL COLLATE NOCASE,"
        "    segmento             TEXT NOT NULL DEFAULT 'Sedan',"
        "    anio_inicio          INTEGER NOT NULL DEFAULT 1990 CHECK (anio_inicio BETWEEN 1950 AND 2030),"
        "    anio_fin             INTEGER NOT NULL DEFAULT 2030 CHECK (anio_fin BETWEEN 1950 AND 2030 AND anio_fin >= anio_inicio),"
        "    combustible_tipico   INTEGER NOT NULL DEFAULT 1 CHECK (combustible_tipico BETWEEN 1 AND 4),"
        "    transmision_tipica   INTEGER NOT NULL DEFAULT 1 CHECK (transmision_tipica IN (1, 2)),"
        "    consumo_referencia   REAL NOT NULL DEFAULT 12.0 CHECK (consumo_referencia > 0),"
        "    activo               INTEGER NOT NULL DEFAULT 1 CHECK (activo IN (0, 1)),"
        "    UNIQUE (id_marca, nombre),"
        "    FOREIGN KEY (id_marca) REFERENCES marcas(id_marca) ON DELETE RESTRICT"
        ");"
        "CREATE TABLE IF NOT EXISTS vehiculos ("
        "    id_vehiculo          INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    id_dueno             INTEGER,"
        "    id_marca             INTEGER,"
        "    id_modelo            INTEGER,"
        "    marca                TEXT NOT NULL,"
        "    modelo               TEXT NOT NULL,"
        "    anio                 INTEGER NOT NULL CHECK (anio BETWEEN 1950 AND 2030),"
        "    placa                TEXT,"
        "    kilometraje          REAL NOT NULL CHECK (kilometraje >= 0),"
        "    tipo_combustible     INTEGER NOT NULL CHECK (tipo_combustible BETWEEN 1 AND 4),"
        "    tipo_transmision     INTEGER NOT NULL CHECK (tipo_transmision IN (1, 2)),"
        "    estado_general       INTEGER NOT NULL CHECK (estado_general BETWEEN 1 AND 4),"
        "    consumo              REAL NOT NULL CHECK (consumo > 0),"
        "    mantenimiento_al_dia INTEGER NOT NULL CHECK (mantenimiento_al_dia IN (0, 1)),"
        "    activo               INTEGER NOT NULL DEFAULT 1 CHECK (activo IN (0, 1)),"
        "    fecha_registro       TEXT NOT NULL DEFAULT (datetime('now', 'localtime')),"
        "    FOREIGN KEY (id_dueno) REFERENCES usuarios(id_usuario),"
        "    FOREIGN KEY (id_marca) REFERENCES marcas(id_marca),"
        "    FOREIGN KEY (id_modelo) REFERENCES modelos(id_modelo)"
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
        "    estado               INTEGER NOT NULL DEFAULT 0 CHECK (estado IN (0, 1, 2)),"
        "    nota                 TEXT NOT NULL DEFAULT '',"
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
        "CREATE TABLE IF NOT EXISTS diagnostico_fallas ("
        "    id_diagnostico       INTEGER NOT NULL,"
        "    id_falla             INTEGER NOT NULL,"
        "    probabilidad         REAL NOT NULL CHECK (probabilidad >= 0.0 AND probabilidad <= 1.0),"
        "    PRIMARY KEY (id_diagnostico, id_falla),"
        "    FOREIGN KEY (id_diagnostico) REFERENCES diagnosticos(id_diagnostico) ON DELETE CASCADE,"
        "    FOREIGN KEY (id_falla) REFERENCES fallas(id_falla)"
        ");"
        "CREATE INDEX IF NOT EXISTS idx_modelos_marca          ON modelos(id_marca, nombre);"
        "CREATE INDEX IF NOT EXISTS idx_vehiculos_activo_marca ON vehiculos(activo, marca, modelo);"
        "CREATE INDEX IF NOT EXISTS idx_diag_vehiculo_fecha    ON diagnosticos(id_vehiculo, fecha);"
        "CREATE INDEX IF NOT EXISTS idx_diag_falla             ON diagnosticos(id_falla_principal);"
        "CREATE INDEX IF NOT EXISTS idx_diagsint_sintoma       ON diagnostico_sintomas(id_sintoma);"
        "CREATE INDEX IF NOT EXISTS idx_diagfallas_falla       ON diagnostico_fallas(id_falla);";

    static const char *SQL_INDICES_MIGRADOS =
        "CREATE INDEX IF NOT EXISTS idx_vehiculos_fk_marca_modelo ON vehiculos(id_marca, id_modelo);"
        "CREATE INDEX IF NOT EXISTS idx_vehiculos_dueno           ON vehiculos(id_dueno, activo);"
        "CREATE UNIQUE INDEX IF NOT EXISTS idx_vehiculos_placa_activa "
        "    ON vehiculos(placa) "
        "    WHERE placa IS NOT NULL AND placa != '' AND activo = 1;";

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    if (ejecutar_sql_simple(db, SQL_ESQUEMA) != BD_OK) {
        return BD_ERR_SQL;
    }

    if (!tabla_tiene_columna(db, "vehiculos", "id_marca")) {
        if (ejecutar_sql_simple(db, "ALTER TABLE vehiculos ADD COLUMN id_marca INTEGER REFERENCES marcas(id_marca);") != BD_OK) {
            return BD_ERR_SQL;
        }
    }
    if (!tabla_tiene_columna(db, "vehiculos", "id_modelo")) {
        if (ejecutar_sql_simple(db, "ALTER TABLE vehiculos ADD COLUMN id_modelo INTEGER REFERENCES modelos(id_modelo);") != BD_OK) {
            return BD_ERR_SQL;
        }
    }
    if (!tabla_tiene_columna(db, "vehiculos", "id_dueno")) {
        if (ejecutar_sql_simple(db, "ALTER TABLE vehiculos ADD COLUMN id_dueno INTEGER REFERENCES usuarios(id_usuario);") != BD_OK) {
            return BD_ERR_SQL;
        }
    }
    if (!tabla_tiene_columna(db, "vehiculos", "placa")) {
        if (ejecutar_sql_simple(db, "ALTER TABLE vehiculos ADD COLUMN placa TEXT;") != BD_OK) {
            return BD_ERR_SQL;
        }
    }
    if (!tabla_tiene_columna(db, "diagnosticos", "estado")) {
        if (ejecutar_sql_simple(db, "ALTER TABLE diagnosticos ADD COLUMN estado INTEGER NOT NULL DEFAULT 0;") != BD_OK) {
            return BD_ERR_SQL;
        }
    }
    if (!tabla_tiene_columna(db, "diagnosticos", "nota")) {
        if (ejecutar_sql_simple(db, "ALTER TABLE diagnosticos ADD COLUMN nota TEXT NOT NULL DEFAULT '';") != BD_OK) {
            return BD_ERR_SQL;
        }
    }

    return ejecutar_sql_simple(db, SQL_INDICES_MIGRADOS);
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

    static const char *SQL_INSERTAR =
        "INSERT OR IGNORE INTO sintomas (id_sintoma, nombre, categoria, descripcion) "
        "VALUES (?, ?, ?, ?);";

    sqlite3_stmt *consulta = NULL;
    int indice, resultado;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    if (ejecutar_sql_simple(db, "BEGIN IMMEDIATE;") != BD_OK) {
        return BD_ERR_SQL;
    }

    resultado = sqlite3_prepare_v2(db, SQL_INSERTAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        ejecutar_sql_simple(db, "ROLLBACK;");
        return BD_ERR_SQL;
    }

    for (indice = 0; indice < NUM_SINTOMAS; indice++) {
        sqlite3_reset(consulta);
        sqlite3_clear_bindings(consulta);
        sqlite3_bind_int(consulta, 1, ids[indice]);
        sqlite3_bind_text(consulta, 2, nombres[indice], -1, SQLITE_STATIC);
        sqlite3_bind_text(consulta, 3, categorias[indice], -1, SQLITE_STATIC);
        sqlite3_bind_text(consulta, 4, descripciones[indice], -1, SQLITE_STATIC);

        if (sqlite3_step(consulta) != SQLITE_DONE) {
            sqlite3_finalize(consulta);
            ejecutar_sql_simple(db, "ROLLBACK;");
            return BD_ERR_SQL;
        }
    }

    sqlite3_finalize(consulta);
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

    static const char *SQL_INSERTAR =
        "INSERT OR IGNORE INTO fallas "
        "(id_falla, nombre, causas, soluciones, costo_min_usd, costo_max_usd, gravedad_base) "
        "VALUES (?, ?, ?, ?, ?, ?, ?);";

    sqlite3_stmt *consulta = NULL;
    int indice, resultado;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    if (ejecutar_sql_simple(db, "BEGIN IMMEDIATE;") != BD_OK) {
        return BD_ERR_SQL;
    }

    resultado = sqlite3_prepare_v2(db, SQL_INSERTAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        ejecutar_sql_simple(db, "ROLLBACK;");
        return BD_ERR_SQL;
    }

    for (indice = 0; indice < NUM_FALLAS; indice++) {
        sqlite3_reset(consulta);
        sqlite3_clear_bindings(consulta);
        sqlite3_bind_int(consulta, 1, ids[indice]);
        sqlite3_bind_text(consulta, 2, nombres[indice], -1, SQLITE_STATIC);
        sqlite3_bind_text(consulta, 3, causas[indice], -1, SQLITE_STATIC);
        sqlite3_bind_text(consulta, 4, soluciones[indice], -1, SQLITE_STATIC);
        sqlite3_bind_double(consulta, 5, (double)costos_min[indice]);
        sqlite3_bind_double(consulta, 6, (double)costos_max[indice]);
        sqlite3_bind_int(consulta, 7, gravedades[indice]);

        if (sqlite3_step(consulta) != SQLITE_DONE) {
            sqlite3_finalize(consulta);
            ejecutar_sql_simple(db, "ROLLBACK;");
            return BD_ERR_SQL;
        }
    }

    sqlite3_finalize(consulta);
    return ejecutar_sql_simple(db, "COMMIT;");
}

static int validar_datos_diagnostico(
    int id_vehiculo,
    const int sintomas[NUM_SINTOMAS],
    int id_falla_principal,
    float prob_principal,
    int gravedad_final,
    float costo_min_est,
    float costo_max_est,
    const char *recomendacion
) {
    int i;

    if (id_vehiculo <= 0 || sintomas == NULL || recomendacion == NULL) {
        return 0;
    }
    if (id_falla_principal < 0 || id_falla_principal >= NUM_FALLAS) {
        return 0;
    }
    if (prob_principal < 0.0f || prob_principal > 1.0f) {
        return 0;
    }
    if (gravedad_final < GRAVEDAD_BAJA || gravedad_final > GRAVEDAD_CRITICA) {
        return 0;
    }
    if (costo_min_est < 0.0f || costo_max_est < costo_min_est) {
        return 0;
    }
    for (i = 0; i < NUM_SINTOMAS; i++) {
        if (sintomas[i] != 0 && sintomas[i] != 1) {
            return 0;
        }
    }
    return 1;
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
    static const char *SQL_CON_FECHA =
        "INSERT INTO diagnosticos "
        "(id_vehiculo, fecha, id_falla_principal, prob_principal, gravedad_final, "
        " costo_min_est, costo_max_est, recomendacion) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?);";

    static const char *SQL_FECHA_AUTO =
        "INSERT INTO diagnosticos "
        "(id_vehiculo, id_falla_principal, prob_principal, gravedad_final, "
        " costo_min_est, costo_max_est, recomendacion) "
        "VALUES (?, ?, ?, ?, ?, ?, ?);";

    static const char *SQL_SINTOMA =
        "INSERT INTO diagnostico_sintomas (id_diagnostico, id_sintoma) VALUES (?, ?);";

    sqlite3_stmt *consulta_diag = NULL;
    sqlite3_stmt *consulta_sint = NULL;
    int usar_fecha = (fecha != NULL && fecha[0] != '\0');
    int columna = 1;
    int indice, resultado;
    sqlite3_int64 id_diagnostico;

    if (db == NULL || !validar_datos_diagnostico(
            id_vehiculo, sintomas, id_falla_principal, prob_principal,
            gravedad_final, costo_min_est, costo_max_est, recomendacion)) {
        return BD_ERR_PARAM;
    }

    if (ejecutar_sql_simple(db, "BEGIN IMMEDIATE;") != BD_OK) {
        return BD_ERR_SQL;
    }

    resultado = sqlite3_prepare_v2(
        db,
        usar_fecha ? SQL_CON_FECHA : SQL_FECHA_AUTO,
        -1,
        &consulta_diag,
        NULL
    );
    if (resultado != SQLITE_OK) {
        ejecutar_sql_simple(db, "ROLLBACK;");
        return BD_ERR_SQL;
    }

    sqlite3_bind_int(consulta_diag, columna++, id_vehiculo);
    if (usar_fecha) {
        sqlite3_bind_text(consulta_diag, columna++, fecha, -1, SQLITE_TRANSIENT);
    }
    sqlite3_bind_int(consulta_diag, columna++, id_falla_principal);
    sqlite3_bind_double(consulta_diag, columna++, (double)prob_principal);
    sqlite3_bind_int(consulta_diag, columna++, gravedad_final);
    sqlite3_bind_double(consulta_diag, columna++, (double)costo_min_est);
    sqlite3_bind_double(consulta_diag, columna++, (double)costo_max_est);
    sqlite3_bind_text(consulta_diag, columna++, recomendacion, -1, SQLITE_TRANSIENT);

    if (sqlite3_step(consulta_diag) != SQLITE_DONE) {
        sqlite3_finalize(consulta_diag);
        ejecutar_sql_simple(db, "ROLLBACK;");
        return BD_ERR_SQL;
    }
    sqlite3_finalize(consulta_diag);

    id_diagnostico = sqlite3_last_insert_rowid(db);

    resultado = sqlite3_prepare_v2(db, SQL_SINTOMA, -1, &consulta_sint, NULL);
    if (resultado != SQLITE_OK) {
        ejecutar_sql_simple(db, "ROLLBACK;");
        return BD_ERR_SQL;
    }

    for (indice = 0; indice < NUM_SINTOMAS; indice++) {
        if (sintomas[indice] == 1) {
            sqlite3_reset(consulta_sint);
            sqlite3_clear_bindings(consulta_sint);
            sqlite3_bind_int64(consulta_sint, 1, id_diagnostico);
            sqlite3_bind_int(consulta_sint, 2, indice);

            if (sqlite3_step(consulta_sint) != SQLITE_DONE) {
                sqlite3_finalize(consulta_sint);
                ejecutar_sql_simple(db, "ROLLBACK;");
                return BD_ERR_SQL;
            }
        }
    }
    sqlite3_finalize(consulta_sint);

    if (ejecutar_sql_simple(db, "COMMIT;") != BD_OK) {
        ejecutar_sql_simple(db, "ROLLBACK;");
        return BD_ERR_SQL;
    }

    if (id_diagnostico_out != NULL) {
        *id_diagnostico_out = (int)id_diagnostico;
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
    static const char *SQL_BUSCAR =
        "SELECT nombre, causas, soluciones, costo_min_usd, costo_max_usd, gravedad_base "
        "FROM fallas WHERE id_falla = ?;";

    sqlite3_stmt *consulta = NULL;
    int resultado;

    if (db == NULL || id_falla < 0 || id_falla >= NUM_FALLAS) {
        return BD_ERR_PARAM;
    }

    resultado = sqlite3_prepare_v2(db, SQL_BUSCAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_int(consulta, 1, id_falla);
    resultado = sqlite3_step(consulta);
    if (resultado == SQLITE_ROW) {
        copiar_texto_seguro(nombre, tam_nombre, sqlite3_column_text(consulta, 0));
        copiar_texto_seguro(causas, tam_causas, sqlite3_column_text(consulta, 1));
        copiar_texto_seguro(soluciones, tam_soluciones, sqlite3_column_text(consulta, 2));
        if (costo_min_usd != NULL) {
            *costo_min_usd = (float)sqlite3_column_double(consulta, 3);
        }
        if (costo_max_usd != NULL) {
            *costo_max_usd = (float)sqlite3_column_double(consulta, 4);
        }
        if (gravedad_base != NULL) {
            *gravedad_base = sqlite3_column_int(consulta, 5);
        }
        sqlite3_finalize(consulta);
        return BD_OK;
    }

    sqlite3_finalize(consulta);
    return (resultado == SQLITE_DONE) ? BD_ERR_NO_ENC : BD_ERR_SQL;
}

int bd_obtener_sintoma(
    sqlite3 *db,
    int id_sintoma,
    char *nombre, int tam_nombre,
    char *categoria, int tam_categoria,
    char *descripcion, int tam_desc
) {
    static const char *SQL_BUSCAR =
        "SELECT nombre, categoria, descripcion FROM sintomas WHERE id_sintoma = ?;";

    sqlite3_stmt *consulta = NULL;
    int resultado;

    if (db == NULL || id_sintoma < 0 || id_sintoma >= NUM_SINTOMAS) {
        return BD_ERR_PARAM;
    }

    resultado = sqlite3_prepare_v2(db, SQL_BUSCAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_int(consulta, 1, id_sintoma);
    resultado = sqlite3_step(consulta);
    if (resultado == SQLITE_ROW) {
        copiar_texto_seguro(nombre, tam_nombre, sqlite3_column_text(consulta, 0));
        copiar_texto_seguro(categoria, tam_categoria, sqlite3_column_text(consulta, 1));
        copiar_texto_seguro(descripcion, tam_desc, sqlite3_column_text(consulta, 2));
        sqlite3_finalize(consulta);
        return BD_OK;
    }

    sqlite3_finalize(consulta);
    return (resultado == SQLITE_DONE) ? BD_ERR_NO_ENC : BD_ERR_SQL;
}

int bd_generar_nombre_respaldo(sqlite3 *db, char *destino, int tam_destino) {
    static const char *SQL_NOMBRE =
        "SELECT strftime('pidamia_backup_%Y%m%d_%H%M%S.db', 'now', 'localtime');";
    sqlite3_stmt *consulta = NULL;
    int resultado;

    if (db == NULL || destino == NULL || tam_destino <= 1) {
        return BD_ERR_PARAM;
    }

    resultado = sqlite3_prepare_v2(db, SQL_NOMBRE, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    resultado = sqlite3_step(consulta);
    if (resultado == SQLITE_ROW) {
        copiar_texto_seguro(destino, tam_destino, sqlite3_column_text(consulta, 0));
        sqlite3_finalize(consulta);
        return BD_OK;
    }

    sqlite3_finalize(consulta);
    return BD_ERR_SQL;
}

static int bd_copiar_con_backup(sqlite3 *db_origen, sqlite3 *db_destino) {
    sqlite3_backup *respaldo = sqlite3_backup_init(db_destino, "main", db_origen, "main");
    int resultado_paso;
    int resultado_fin;

    if (respaldo == NULL) {
        return BD_ERR_SQL;
    }

    resultado_paso = sqlite3_backup_step(respaldo, -1);
    resultado_fin = sqlite3_backup_finish(respaldo);

    if (resultado_paso != SQLITE_DONE || resultado_fin != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    return BD_OK;
}

static int respaldo_esquema_valido(sqlite3 *db_origen) {
    static const char *SQL_VERIFICAR =
        "SELECT COUNT(*) FROM sqlite_master "
        "WHERE type = 'table' AND name IN ('vehiculos', 'sintomas', 'fallas', 'diagnosticos');";
    sqlite3_stmt *consulta = NULL;
    int tablas = 0;

    if (sqlite3_prepare_v2(db_origen, SQL_VERIFICAR, -1, &consulta, NULL) != SQLITE_OK) {
        return 0;
    }
    if (sqlite3_step(consulta) == SQLITE_ROW) {
        tablas = sqlite3_column_int(consulta, 0);
    }
    sqlite3_finalize(consulta);
    return (tablas == 4) ? 1 : 0;
}

int bd_crear_respaldo(sqlite3 *db_origen, const char *ruta_respaldo) {
    sqlite3 *db_destino = NULL;
    int resultado;

    if (db_origen == NULL || ruta_respaldo == NULL || ruta_respaldo[0] == '\0') {
        return BD_ERR_PARAM;
    }

    resultado = sqlite3_open(ruta_respaldo, &db_destino);
    if (resultado != SQLITE_OK) {
        if (db_destino != NULL) {
            sqlite3_close(db_destino);
        }
        return BD_ERR_ABRIR;
    }

    resultado = bd_copiar_con_backup(db_origen, db_destino);
    sqlite3_close(db_destino);
    return resultado;
}

int bd_restaurar_respaldo(const char *ruta_respaldo, sqlite3 *db_destino) {
    sqlite3 *db_origen = NULL;
    int resultado;

    if (ruta_respaldo == NULL || ruta_respaldo[0] == '\0' || db_destino == NULL) {
        return BD_ERR_PARAM;
    }

    resultado = sqlite3_open_v2(ruta_respaldo, &db_origen, SQLITE_OPEN_READONLY, NULL);
    if (resultado != SQLITE_OK) {
        if (db_origen != NULL) {
            sqlite3_close(db_origen);
        }
        return BD_ERR_ABRIR;
    }

    if (!respaldo_esquema_valido(db_origen)) {
        sqlite3_close(db_origen);
        return BD_ERR_PARAM;
    }

    resultado = bd_copiar_con_backup(db_origen, db_destino);
    sqlite3_close(db_origen);
    if (resultado != BD_OK) {
        return resultado;
    }

    return ejecutar_sql_simple(db_destino, "PRAGMA foreign_keys = ON;");
}

void bd_hash_clave(const char *clave, char *salida, int tam_salida) {
    static const char *SAL = "PIDAMIA#THOR#2026:";
    uint64_t hash_fnv = 14695981039346656037ULL;
    uint64_t hash_djb = 5381ULL;
    const unsigned char *puntero;

    if (salida == NULL || tam_salida <= 0) {
        return;
    }

    puntero = (const unsigned char *)SAL;
    while (*puntero != '\0') {
        hash_fnv ^= (uint64_t)(*puntero);
        hash_fnv *= 1099511628211ULL;
        hash_djb = ((hash_djb << 5) + hash_djb) ^ (uint64_t)(*puntero);
        puntero++;
    }

    if (clave != NULL) {
        puntero = (const unsigned char *)clave;
        while (*puntero != '\0') {
            hash_fnv ^= (uint64_t)(*puntero);
            hash_fnv *= 1099511628211ULL;
            hash_djb = ((hash_djb << 5) + hash_djb) ^ (uint64_t)(*puntero);
            puntero++;
        }
    }

    snprintf(
        salida,
        (size_t)tam_salida,
        "h1:%016llx%016llx",
        (unsigned long long)hash_fnv,
        (unsigned long long)hash_djb
    );
}

int bd_sembrar_usuarios_demo(sqlite3 *db) {
    static const char *usuarios_demo[2] = { "cliente", "mecanico" };
    static const char *nombres_demo[2] = { "Cliente Demo", "Mecanico Demo" };
    static const int roles_demo[2] = { 1, 2 };
    static const char *SQL_INSERTAR =
        "INSERT OR IGNORE INTO usuarios (usuario, clave, nombre, rol, activo) "
        "VALUES (?, ?, ?, ?, 1);";

    sqlite3_stmt *consulta = NULL;
    char clave_hash[MAX_TEXTO_CORTO];
    int indice, resultado;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    bd_hash_clave("1234", clave_hash, (int)sizeof(clave_hash));

    if (ejecutar_sql_simple(db, "BEGIN IMMEDIATE;") != BD_OK) {
        return BD_ERR_SQL;
    }

    resultado = sqlite3_prepare_v2(db, SQL_INSERTAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        ejecutar_sql_simple(db, "ROLLBACK;");
        return BD_ERR_SQL;
    }

    for (indice = 0; indice < 2; indice++) {
        sqlite3_reset(consulta);
        sqlite3_clear_bindings(consulta);
        sqlite3_bind_text(consulta, 1, usuarios_demo[indice], -1, SQLITE_STATIC);
        sqlite3_bind_text(consulta, 2, clave_hash, -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(consulta, 3, nombres_demo[indice], -1, SQLITE_STATIC);
        sqlite3_bind_int(consulta, 4, roles_demo[indice]);

        if (sqlite3_step(consulta) != SQLITE_DONE) {
            sqlite3_finalize(consulta);
            ejecutar_sql_simple(db, "ROLLBACK;");
            return BD_ERR_SQL;
        }
    }

    sqlite3_finalize(consulta);
    return ejecutar_sql_simple(db, "COMMIT;");
}

int bd_guardar_diagnostico_completo(
    sqlite3 *db,
    int id_vehiculo,
    const char *fecha,
    const int sintomas[NUM_SINTOMAS],
    const float prob_fallas[NUM_FALLAS],
    int id_falla_principal,
    float prob_principal,
    int gravedad_final,
    float costo_min_est,
    float costo_max_est,
    const char recomendacion[MAX_RECOMENDACION],
    const char *nota,
    int estado,
    int *id_diagnostico_out
) {
    static const char *SQL_CON_FECHA =
        "INSERT INTO diagnosticos "
        "(id_vehiculo, fecha, id_falla_principal, prob_principal, gravedad_final, "
        " costo_min_est, costo_max_est, recomendacion, estado, nota) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?);";

    static const char *SQL_FECHA_AUTO =
        "INSERT INTO diagnosticos "
        "(id_vehiculo, id_falla_principal, prob_principal, gravedad_final, "
        " costo_min_est, costo_max_est, recomendacion, estado, nota) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?);";

    static const char *SQL_SINTOMA =
        "INSERT INTO diagnostico_sintomas (id_diagnostico, id_sintoma) VALUES (?, ?);";

    static const char *SQL_FALLA_PROB =
        "INSERT INTO diagnostico_fallas (id_diagnostico, id_falla, probabilidad) VALUES (?, ?, ?);";

    sqlite3_stmt *consulta_diag = NULL;
    sqlite3_stmt *consulta_sint = NULL;
    sqlite3_stmt *consulta_prob = NULL;
    const char *nota_final = (nota != NULL) ? nota : "";
    int usar_fecha = (fecha != NULL && fecha[0] != '\0');
    int columna = 1;
    int indice, resultado;
    sqlite3_int64 id_diagnostico;

    if (db == NULL || estado < 0 || estado > 2 || !validar_datos_diagnostico(
            id_vehiculo, sintomas, id_falla_principal, prob_principal,
            gravedad_final, costo_min_est, costo_max_est, recomendacion)) {
        return BD_ERR_PARAM;
    }

    if (ejecutar_sql_simple(db, "BEGIN IMMEDIATE;") != BD_OK) {
        return BD_ERR_SQL;
    }

    resultado = sqlite3_prepare_v2(
        db,
        usar_fecha ? SQL_CON_FECHA : SQL_FECHA_AUTO,
        -1,
        &consulta_diag,
        NULL
    );
    if (resultado != SQLITE_OK) {
        ejecutar_sql_simple(db, "ROLLBACK;");
        return BD_ERR_SQL;
    }

    sqlite3_bind_int(consulta_diag, columna++, id_vehiculo);
    if (usar_fecha) {
        sqlite3_bind_text(consulta_diag, columna++, fecha, -1, SQLITE_TRANSIENT);
    }
    sqlite3_bind_int(consulta_diag, columna++, id_falla_principal);
    sqlite3_bind_double(consulta_diag, columna++, (double)prob_principal);
    sqlite3_bind_int(consulta_diag, columna++, gravedad_final);
    sqlite3_bind_double(consulta_diag, columna++, (double)costo_min_est);
    sqlite3_bind_double(consulta_diag, columna++, (double)costo_max_est);
    sqlite3_bind_text(consulta_diag, columna++, recomendacion, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(consulta_diag, columna++, estado);
    sqlite3_bind_text(consulta_diag, columna++, nota_final, -1, SQLITE_TRANSIENT);

    if (sqlite3_step(consulta_diag) != SQLITE_DONE) {
        sqlite3_finalize(consulta_diag);
        ejecutar_sql_simple(db, "ROLLBACK;");
        return BD_ERR_SQL;
    }
    sqlite3_finalize(consulta_diag);

    id_diagnostico = sqlite3_last_insert_rowid(db);

    resultado = sqlite3_prepare_v2(db, SQL_SINTOMA, -1, &consulta_sint, NULL);
    if (resultado != SQLITE_OK) {
        ejecutar_sql_simple(db, "ROLLBACK;");
        return BD_ERR_SQL;
    }

    for (indice = 0; indice < NUM_SINTOMAS; indice++) {
        if (sintomas[indice] == 1) {
            sqlite3_reset(consulta_sint);
            sqlite3_clear_bindings(consulta_sint);
            sqlite3_bind_int64(consulta_sint, 1, id_diagnostico);
            sqlite3_bind_int(consulta_sint, 2, indice);

            if (sqlite3_step(consulta_sint) != SQLITE_DONE) {
                sqlite3_finalize(consulta_sint);
                ejecutar_sql_simple(db, "ROLLBACK;");
                return BD_ERR_SQL;
            }
        }
    }
    sqlite3_finalize(consulta_sint);

    if (prob_fallas != NULL) {
        resultado = sqlite3_prepare_v2(db, SQL_FALLA_PROB, -1, &consulta_prob, NULL);
        if (resultado != SQLITE_OK) {
            ejecutar_sql_simple(db, "ROLLBACK;");
            return BD_ERR_SQL;
        }

        for (indice = 0; indice < NUM_FALLAS; indice++) {
            float prob_actual = prob_fallas[indice];
            if (prob_actual < 0.0f) prob_actual = 0.0f;
            if (prob_actual > 1.0f) prob_actual = 1.0f;

            sqlite3_reset(consulta_prob);
            sqlite3_clear_bindings(consulta_prob);
            sqlite3_bind_int64(consulta_prob, 1, id_diagnostico);
            sqlite3_bind_int(consulta_prob, 2, indice);
            sqlite3_bind_double(consulta_prob, 3, (double)prob_actual);

            if (sqlite3_step(consulta_prob) != SQLITE_DONE) {
                sqlite3_finalize(consulta_prob);
                ejecutar_sql_simple(db, "ROLLBACK;");
                return BD_ERR_SQL;
            }
        }
        sqlite3_finalize(consulta_prob);
    }

    if (ejecutar_sql_simple(db, "COMMIT;") != BD_OK) {
        ejecutar_sql_simple(db, "ROLLBACK;");
        return BD_ERR_SQL;
    }

    if (id_diagnostico_out != NULL) {
        *id_diagnostico_out = (int)id_diagnostico;
    }
    return BD_OK;
}

int bd_cambiar_estado_diagnostico(sqlite3 *db, int id_diagnostico, int nuevo_estado) {
    static const char *SQL_ACTUALIZAR =
        "UPDATE diagnosticos SET estado = ? WHERE id_diagnostico = ?;";
    sqlite3_stmt *consulta = NULL;
    int resultado, cambios;

    if (db == NULL || id_diagnostico <= 0 || nuevo_estado < 0 || nuevo_estado > 2) {
        return BD_ERR_PARAM;
    }

    resultado = sqlite3_prepare_v2(db, SQL_ACTUALIZAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_int(consulta, 1, nuevo_estado);
    sqlite3_bind_int(consulta, 2, id_diagnostico);

    if (sqlite3_step(consulta) != SQLITE_DONE) {
        sqlite3_finalize(consulta);
        return BD_ERR_SQL;
    }

    cambios = sqlite3_changes(db);
    sqlite3_finalize(consulta);
    return (cambios > 0) ? BD_OK : BD_ERR_NO_ENC;
}
