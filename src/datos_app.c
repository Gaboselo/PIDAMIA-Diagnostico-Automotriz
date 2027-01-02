#include "datos_app.h"
#include "bd.h"
#include "marcas_modelos.h"
#include "vehiculos.h"
#include "estadisticas.h"
#include "reportes.h"
#include "validaciones.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

/* Adaptador SQLite para Thor Engine (sin incluir config.h para evitar choque con TRANS_MANUAL).
 * En SQLite vehiculos.tipo_transmision usa 1=Manual, 2=Automatica;
 * en datos_app.h la interfaz usa TRANS_MANUAL=0, TRANS_AUTOMATICO=1. */

static sqlite3 *db_app = NULL;
static int id_cliente_demo_cache = -1;
static int id_mecanico_demo_cache = -1;

static void copiar_texto(char *destino, const char *origen, int tam_max) {
    if (destino == NULL || tam_max <= 0) {
        return;
    }
    if (origen == NULL) {
        destino[0] = '\0';
        return;
    }
    snprintf(destino, (size_t)tam_max, "%s", origen);
}

static int transmision_ui_a_bd(int transmision_ui) {
    if (transmision_ui == TRANS_AUTOMATICO) {
        return 2;
    }
    return 1;
}

static int transmision_bd_a_ui(int transmision_bd) {
    if (transmision_bd == 2) {
        return TRANS_AUTOMATICO;
    }
    return TRANS_MANUAL;
}

static int buscar_id_usuario_por_login(const char *usuario) {
    static const char *SQL_BUSCAR =
        "SELECT id_usuario FROM usuarios WHERE usuario = ? COLLATE NOCASE AND activo = 1;";
    sqlite3_stmt *consulta = NULL;
    int id_encontrado = -1;

    if (db_app == NULL || usuario == NULL || usuario[0] == '\0') {
        return -1;
    }
    if (sqlite3_prepare_v2(db_app, SQL_BUSCAR, -1, &consulta, NULL) != SQLITE_OK) {
        return -1;
    }
    sqlite3_bind_text(consulta, 1, usuario, -1, SQLITE_TRANSIENT);
    if (sqlite3_step(consulta) == SQLITE_ROW) {
        id_encontrado = sqlite3_column_int(consulta, 0);
    }
    sqlite3_finalize(consulta);
    return id_encontrado;
}

static int contar_total_vehiculos_bd(void) {
    static const char *SQL_CONTAR = "SELECT COUNT(*) FROM vehiculos;";
    sqlite3_stmt *consulta = NULL;
    int total = 0;

    if (db_app == NULL) {
        return 0;
    }
    if (sqlite3_prepare_v2(db_app, SQL_CONTAR, -1, &consulta, NULL) != SQLITE_OK) {
        return 0;
    }
    if (sqlite3_step(consulta) == SQLITE_ROW) {
        total = sqlite3_column_int(consulta, 0);
    }
    sqlite3_finalize(consulta);
    return total;
}

static int vehiculo_activo_existe(int id_vehiculo) {
    static const char *SQL_EXISTE =
        "SELECT 1 FROM vehiculos WHERE id_vehiculo = ? AND activo = 1 LIMIT 1;";
    sqlite3_stmt *consulta = NULL;
    int existe = 0;

    if (db_app == NULL || id_vehiculo <= 0) {
        return 0;
    }
    if (sqlite3_prepare_v2(db_app, SQL_EXISTE, -1, &consulta, NULL) != SQLITE_OK) {
        return 0;
    }
    sqlite3_bind_int(consulta, 1, id_vehiculo);
    if (sqlite3_step(consulta) == SQLITE_ROW) {
        existe = 1;
    }
    sqlite3_finalize(consulta);
    return existe;
}

void datos_normalizar_placa(const char *entrada, char salida[MAX_PLACA]) {
    int indice_entrada = 0;
    int indice_salida = 0;
    unsigned char caracter;

    if (salida == NULL) {
        return;
    }
    salida[0] = '\0';
    if (entrada == NULL) {
        return;
    }

    while (entrada[indice_entrada] != '\0' && indice_salida < MAX_PLACA - 1) {
        caracter = (unsigned char)entrada[indice_entrada];
        if (caracter != ' ' && caracter != '-' && caracter != '\t') {
            salida[indice_salida] = (char)toupper(caracter);
            indice_salida++;
        }
        indice_entrada++;
    }
    salida[indice_salida] = '\0';
}

int datos_inicializar_con_ruta(const char *ruta_db) {
    int id_v1 = 0, id_v2 = 0, id_v3 = 0;
    const char *ruta_final = RUTA_BD_DEFAULT;

    if (db_app != NULL) {
        return DATOS_OK;
    }
    if (ruta_db != NULL && ruta_db[0] != '\0') {
        ruta_final = ruta_db;
    }

    if (bd_abrir(ruta_final, &db_app) != BD_OK) {
        db_app = NULL;
        return DATOS_ERR_PARAM;
    }

    if (bd_inicializar_esquema(db_app) != BD_OK ||
        bd_sembrar_sintomas(db_app) != BD_OK ||
        bd_sembrar_fallas(db_app) != BD_OK ||
        marcas_modelos_sembrar(db_app) != BD_OK ||
        bd_sembrar_usuarios_demo(db_app) != BD_OK) {
        bd_cerrar(db_app);
        db_app = NULL;
        return DATOS_ERR_PARAM;
    }

    /* Importa el catalogo global de carros si el CSV esta presente junto al ejecutable */
    marcas_modelos_importar_csv(db_app, RUTA_CATALOGO_CSV, NULL, NULL, NULL);

    id_cliente_demo_cache = buscar_id_usuario_por_login("cliente");
    id_mecanico_demo_cache = buscar_id_usuario_por_login("mecanico");

    /* Solo sembrar carros demo si la tabla vehiculos nunca tuvo registros (incluye inactivos) */
    if (contar_total_vehiculos_bd() == 0 && id_cliente_demo_cache > 0 && id_mecanico_demo_cache > 0) {
        datos_agregar_vehiculo(
            id_cliente_demo_cache, "Toyota", "Corolla", 2016, "ABC-123",
            165000.0f, 0, 9.2f, TRANS_AUTOMATICO, &id_v1);
        datos_agregar_vehiculo(
            id_cliente_demo_cache, "Ford", "Fiesta", 2012, "XYZ-789",
            98000.0f, 1, 12.0f, TRANS_MANUAL, &id_v2);
        datos_agregar_vehiculo(
            id_mecanico_demo_cache, "Chevrolet", "Aveo", 2009, "MCN-404",
            205000.0f, 0, 8.5f, TRANS_MANUAL, &id_v3);
    }

    return DATOS_OK;
}

int datos_inicializar(void) {
    return datos_inicializar_con_ruta(RUTA_BD_DEFAULT);
}

void datos_cerrar(void) {
    if (db_app != NULL) {
        bd_cerrar(db_app);
        db_app = NULL;
    }
    id_cliente_demo_cache = -1;
    id_mecanico_demo_cache = -1;
}

int datos_login(
    const char *usuario,
    const char *clave,
    int *id_usuario,
    int *rol,
    char nombre[MAX_TEXTO_CORTO]
) {
    static const char *SQL_LOGIN =
        "SELECT id_usuario, clave, nombre, rol "
        "FROM usuarios WHERE usuario = ? COLLATE NOCASE AND activo = 1;";
    sqlite3_stmt *consulta = NULL;
    char clave_hash[MAX_TEXTO_CORTO];
    const unsigned char *clave_guardada;
    int resultado;

    if (db_app == NULL || usuario == NULL || clave == NULL || usuario[0] == '\0') {
        return DATOS_ERR_PARAM;
    }

    bd_hash_clave(clave, clave_hash, (int)sizeof(clave_hash));

    resultado = sqlite3_prepare_v2(db_app, SQL_LOGIN, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return DATOS_ERR_NO_ENCONTRADO;
    }

    sqlite3_bind_text(consulta, 1, usuario, -1, SQLITE_TRANSIENT);
    resultado = sqlite3_step(consulta);
    if (resultado == SQLITE_ROW) {
        clave_guardada = sqlite3_column_text(consulta, 1);
        if (clave_guardada != NULL && strcmp((const char *)clave_guardada, clave_hash) == 0) {
            if (id_usuario != NULL) {
                *id_usuario = sqlite3_column_int(consulta, 0);
            }
            if (nombre != NULL) {
                copiar_texto(nombre, (const char *)sqlite3_column_text(consulta, 2), MAX_TEXTO_CORTO);
            }
            if (rol != NULL) {
                *rol = sqlite3_column_int(consulta, 3);
            }
            sqlite3_finalize(consulta);
            return DATOS_OK;
        }
    }

    sqlite3_finalize(consulta);
    return DATOS_ERR_NO_ENCONTRADO;
}

int datos_registrar_usuario(
    const char *usuario,
    const char *clave,
    const char *nombre,
    int rol,
    int *id_nuevo
) {
    static const char *SQL_INSERTAR =
        "INSERT INTO usuarios (usuario, clave, nombre, rol, activo) "
        "VALUES (?, ?, ?, ?, 1);";
    sqlite3_stmt *consulta = NULL;
    char clave_hash[MAX_TEXTO_CORTO];
    int resultado;

    if (db_app == NULL || usuario == NULL || clave == NULL || nombre == NULL) {
        return DATOS_ERR_PARAM;
    }
    if (!texto_valido(usuario, TIPO_TEXTO) || clave[0] == '\0' || !texto_valido(nombre, TIPO_LETRAS)) {
        return DATOS_ERR_PARAM;
    }
    if (rol != ROL_CLIENTE && rol != ROL_MECANICO) {
        return DATOS_ERR_PARAM;
    }
    if (buscar_id_usuario_por_login(usuario) > 0) {
        return DATOS_ERR_DUPLICADO;
    }

    bd_hash_clave(clave, clave_hash, (int)sizeof(clave_hash));

    resultado = sqlite3_prepare_v2(db_app, SQL_INSERTAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return DATOS_ERR_PARAM;
    }

    sqlite3_bind_text(consulta, 1, usuario, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(consulta, 2, clave_hash, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(consulta, 3, nombre, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(consulta, 4, rol);

    resultado = sqlite3_step(consulta);
    sqlite3_finalize(consulta);

    if (resultado == SQLITE_CONSTRAINT) {
        return DATOS_ERR_DUPLICADO;
    }
    if (resultado != SQLITE_DONE) {
        return DATOS_ERR_PARAM;
    }

    if (id_nuevo != NULL) {
        *id_nuevo = (int)sqlite3_last_insert_rowid(db_app);
    }
    return DATOS_OK;
}

int datos_obtener_usuario_nombre(int id_usuario, char salida[MAX_TEXTO_CORTO]) {
    static const char *SQL_BUSCAR =
        "SELECT nombre FROM usuarios WHERE id_usuario = ?;";
    sqlite3_stmt *consulta = NULL;
    int resultado;

    if (salida == NULL) {
        return DATOS_ERR_PARAM;
    }
    copiar_texto(salida, "Desconocido", MAX_TEXTO_CORTO);

    if (db_app == NULL || id_usuario <= 0) {
        return DATOS_ERR_NO_ENCONTRADO;
    }

    resultado = sqlite3_prepare_v2(db_app, SQL_BUSCAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return DATOS_ERR_NO_ENCONTRADO;
    }

    sqlite3_bind_int(consulta, 1, id_usuario);
    resultado = sqlite3_step(consulta);
    if (resultado == SQLITE_ROW) {
        copiar_texto(salida, (const char *)sqlite3_column_text(consulta, 0), MAX_TEXTO_CORTO);
        sqlite3_finalize(consulta);
        return DATOS_OK;
    }

    sqlite3_finalize(consulta);
    return DATOS_ERR_NO_ENCONTRADO;
}

int datos_obtener_id_cliente_demo(void) {
    return id_cliente_demo_cache;
}

int datos_obtener_id_mecanico_demo(void) {
    return id_mecanico_demo_cache;
}

int datos_existe_placa(const char *placa) {
    char placa_normalizada[MAX_PLACA];

    if (db_app == NULL) {
        return 0;
    }
    datos_normalizar_placa(placa, placa_normalizada);
    if (placa_normalizada[0] == '\0') {
        return 0;
    }
    return vehiculo_existe_placa_activa(db_app, placa_normalizada);
}

int datos_agregar_vehiculo(
    int id_dueno,
    const char *marca,
    const char *modelo,
    int anio,
    const char *placa,
    float kilometraje,
    int mant_al_dia,
    float consumo,
    int transmision,
    int *id_nuevo
) {
    char placa_normalizada[MAX_PLACA];
    int resultado;

    if (db_app == NULL || marca == NULL || modelo == NULL || placa == NULL) {
        return DATOS_ERR_PARAM;
    }
    if (!texto_valido(marca, TIPO_LETRAS) || !texto_valido(modelo, TIPO_ALFANUM) || id_dueno <= 0) {
        return DATOS_ERR_PARAM;
    }
    if (anio < 1950 || anio > 2030 || kilometraje < 0.0f || consumo <= 0.0f) {
        return DATOS_ERR_PARAM;
    }
    if (mant_al_dia != 0 && mant_al_dia != 1) {
        return DATOS_ERR_PARAM;
    }
    if (transmision != TRANS_MANUAL && transmision != TRANS_AUTOMATICO) {
        return DATOS_ERR_PARAM;
    }

    datos_normalizar_placa(placa, placa_normalizada);
    if (!texto_valido(placa_normalizada, TIPO_ALFANUM)) {
        return DATOS_ERR_PARAM;
    }
    if (vehiculo_existe_placa_activa(db_app, placa_normalizada)) {
        return DATOS_ERR_DUPLICADO;
    }

    resultado = vehiculo_registrar_con_placa_y_dueno(
        db_app,
        id_dueno,
        marca,
        modelo,
        anio,
        placa_normalizada,
        kilometraje,
        0, /* 0 -> toma combustible tipico del catalogo o Gasolina */
        transmision_ui_a_bd(transmision),
        0, /* 0 -> estado general Bueno por defecto */
        consumo,
        mant_al_dia,
        id_nuevo
    );

    if (resultado != BD_OK) {
        return DATOS_ERR_PARAM;
    }
    return DATOS_OK;
}

int datos_obtener_vehiculo(
    int id_vehiculo,
    int *id_dueno,
    char marca[MAX_TEXTO_CORTO],
    char modelo[MAX_TEXTO_CORTO],
    int *anio,
    char placa[MAX_PLACA],
    float *kilometraje,
    int *mant_al_dia,
    float *consumo,
    int *transmision
) {
    static const char *SQL_BUSCAR =
        "SELECT COALESCE(id_dueno, 0), marca, modelo, anio, COALESCE(placa, ''), "
        "       kilometraje, mantenimiento_al_dia, consumo, tipo_transmision "
        "FROM vehiculos WHERE id_vehiculo = ? AND activo = 1;";
    sqlite3_stmt *consulta = NULL;
    int resultado;

    if (db_app == NULL || id_vehiculo <= 0) {
        return DATOS_ERR_NO_ENCONTRADO;
    }

    resultado = sqlite3_prepare_v2(db_app, SQL_BUSCAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return DATOS_ERR_NO_ENCONTRADO;
    }

    sqlite3_bind_int(consulta, 1, id_vehiculo);
    resultado = sqlite3_step(consulta);
    if (resultado == SQLITE_ROW) {
        if (id_dueno != NULL) {
            *id_dueno = sqlite3_column_int(consulta, 0);
        }
        if (marca != NULL) {
            copiar_texto(marca, (const char *)sqlite3_column_text(consulta, 1), MAX_TEXTO_CORTO);
        }
        if (modelo != NULL) {
            copiar_texto(modelo, (const char *)sqlite3_column_text(consulta, 2), MAX_TEXTO_CORTO);
        }
        if (anio != NULL) {
            *anio = sqlite3_column_int(consulta, 3);
        }
        if (placa != NULL) {
            copiar_texto(placa, (const char *)sqlite3_column_text(consulta, 4), MAX_PLACA);
        }
        if (kilometraje != NULL) {
            *kilometraje = (float)sqlite3_column_double(consulta, 5);
        }
        if (mant_al_dia != NULL) {
            *mant_al_dia = sqlite3_column_int(consulta, 6);
        }
        if (consumo != NULL) {
            *consumo = (float)sqlite3_column_double(consulta, 7);
        }
        if (transmision != NULL) {
            *transmision = transmision_bd_a_ui(sqlite3_column_int(consulta, 8));
        }
        sqlite3_finalize(consulta);
        return DATOS_OK;
    }

    sqlite3_finalize(consulta);
    return DATOS_ERR_NO_ENCONTRADO;
}

int datos_actualizar_vehiculo_uso(
    int id_vehiculo,
    float kilometraje,
    int mant_al_dia,
    float consumo
) {
    int resultado;

    if (db_app == NULL || id_vehiculo <= 0) {
        return DATOS_ERR_NO_ENCONTRADO;
    }
    if (kilometraje < 0.0f || consumo <= 0.0f || (mant_al_dia != 0 && mant_al_dia != 1)) {
        return DATOS_ERR_PARAM;
    }

    resultado = vehiculo_actualizar_uso(db_app, id_vehiculo, kilometraje, mant_al_dia, consumo);
    if (resultado == BD_ERR_NO_ENC) {
        return DATOS_ERR_NO_ENCONTRADO;
    }
    if (resultado != BD_OK) {
        return DATOS_ERR_PARAM;
    }
    return DATOS_OK;
}

int datos_listar_vehiculos_dueno(int id_dueno, int ids_salida[], int max_salida) {
    static const char *SQL_LISTAR =
        "SELECT id_vehiculo FROM vehiculos "
        "WHERE activo = 1 AND id_dueno = ? ORDER BY id_vehiculo ASC LIMIT ?;";
    sqlite3_stmt *consulta = NULL;
    int cantidad = 0;

    if (db_app == NULL || ids_salida == NULL || max_salida <= 0 || id_dueno <= 0) {
        return 0;
    }
    if (sqlite3_prepare_v2(db_app, SQL_LISTAR, -1, &consulta, NULL) != SQLITE_OK) {
        return 0;
    }

    sqlite3_bind_int(consulta, 1, id_dueno);
    sqlite3_bind_int(consulta, 2, max_salida);

    while (cantidad < max_salida && sqlite3_step(consulta) == SQLITE_ROW) {
        ids_salida[cantidad] = sqlite3_column_int(consulta, 0);
        cantidad++;
    }
    sqlite3_finalize(consulta);
    return cantidad;
}

int datos_listar_todos_vehiculos(int ids_salida[], int max_salida) {
    static const char *SQL_LISTAR =
        "SELECT id_vehiculo FROM vehiculos "
        "WHERE activo = 1 ORDER BY id_vehiculo ASC LIMIT ?;";
    sqlite3_stmt *consulta = NULL;
    int cantidad = 0;

    if (db_app == NULL || ids_salida == NULL || max_salida <= 0) {
        return 0;
    }
    if (sqlite3_prepare_v2(db_app, SQL_LISTAR, -1, &consulta, NULL) != SQLITE_OK) {
        return 0;
    }

    sqlite3_bind_int(consulta, 1, max_salida);

    while (cantidad < max_salida && sqlite3_step(consulta) == SQLITE_ROW) {
        ids_salida[cantidad] = sqlite3_column_int(consulta, 0);
        cantidad++;
    }
    sqlite3_finalize(consulta);
    return cantidad;
}

int datos_eliminar_vehiculo(int id_vehiculo) {
    int resultado;

    if (db_app == NULL || !vehiculo_activo_existe(id_vehiculo)) {
        return DATOS_ERR_NO_ENCONTRADO;
    }

    /* Eliminacion logica (activo = 0): preserva historial para estadisticas y libera placa */
    resultado = vehiculo_eliminar_logico(db_app, id_vehiculo);
    if (resultado != BD_OK) {
        return DATOS_ERR_NO_ENCONTRADO;
    }
    return DATOS_OK;
}

int datos_guardar_diagnostico(
    int id_vehiculo,
    const int sintomas[NUM_SINTOMAS],
    const float prob_fallas[NUM_FALLAS],
    int falla_principal,
    float prob_principal,
    int gravedad,
    float costo_min,
    float costo_max,
    const char recomendacion[MAX_RECOMENDACION],
    const char *nota,
    int *id_nuevo
) {
    int resultado;

    if (db_app == NULL || !vehiculo_activo_existe(id_vehiculo)) {
        return DATOS_ERR_NO_ENCONTRADO;
    }
    if (sintomas == NULL || prob_fallas == NULL || recomendacion == NULL) {
        return DATOS_ERR_PARAM;
    }
    if (falla_principal < 0 || falla_principal >= NUM_FALLAS ||
        prob_principal < 0.0f || prob_principal > 1.0f ||
        gravedad < 1 || gravedad > 4 ||
        costo_min < 0.0f || costo_max < costo_min) {
        return DATOS_ERR_PARAM;
    }

    resultado = bd_guardar_diagnostico_completo(
        db_app,
        id_vehiculo,
        NULL,
        sintomas,
        prob_fallas,
        falla_principal,
        prob_principal,
        gravedad,
        costo_min,
        costo_max,
        recomendacion,
        nota,
        EST_PENDIENTE,
        id_nuevo
    );
    if (resultado != BD_OK) {
        return DATOS_ERR_PARAM;
    }
    return DATOS_OK;
}

static int cargar_diagnostico_desde_consulta(
    sqlite3_stmt *consulta,
    int *id_diag,
    int *id_vehiculo,
    char fecha[MAX_FECHA],
    int sintomas[NUM_SINTOMAS],
    float prob_fallas[NUM_FALLAS],
    int *falla_principal,
    float *prob_principal,
    int *gravedad,
    float *costo_min,
    float *costo_max,
    char recomendacion[MAX_RECOMENDACION],
    char nota[MAX_NOTA],
    int *estado
) {
    static const char *SQL_SINTOMAS =
        "SELECT id_sintoma FROM diagnostico_sintomas WHERE id_diagnostico = ?;";
    static const char *SQL_FALLAS =
        "SELECT id_falla, probabilidad FROM diagnostico_fallas WHERE id_diagnostico = ?;";

    sqlite3_stmt *subconsulta = NULL;
    int id_encontrado = sqlite3_column_int(consulta, 0);
    int vehiculo_guardado = sqlite3_column_int(consulta, 1);
    int falla_guardada = sqlite3_column_int(consulta, 3);
    float prob_guardada = (float)sqlite3_column_double(consulta, 4);
    int indice, total_probs = 0;

    if (id_diag != NULL) {
        *id_diag = id_encontrado;
    }
    if (id_vehiculo != NULL) {
        *id_vehiculo = vehiculo_guardado;
    }
    if (fecha != NULL) {
        copiar_texto(fecha, (const char *)sqlite3_column_text(consulta, 2), MAX_FECHA);
    }
    if (falla_principal != NULL) {
        *falla_principal = falla_guardada;
    }
    if (prob_principal != NULL) {
        *prob_principal = prob_guardada;
    }
    if (gravedad != NULL) {
        *gravedad = sqlite3_column_int(consulta, 5);
    }
    if (costo_min != NULL) {
        *costo_min = (float)sqlite3_column_double(consulta, 6);
    }
    if (costo_max != NULL) {
        *costo_max = (float)sqlite3_column_double(consulta, 7);
    }
    if (recomendacion != NULL) {
        copiar_texto(recomendacion, (const char *)sqlite3_column_text(consulta, 8), MAX_RECOMENDACION);
    }
    if (nota != NULL) {
        copiar_texto(nota, (const char *)sqlite3_column_text(consulta, 9), MAX_NOTA);
    }
    if (estado != NULL) {
        *estado = sqlite3_column_int(consulta, 10);
    }

    if (sintomas != NULL) {
        for (indice = 0; indice < NUM_SINTOMAS; indice++) {
            sintomas[indice] = 0;
        }
        if (sqlite3_prepare_v2(db_app, SQL_SINTOMAS, -1, &subconsulta, NULL) == SQLITE_OK) {
            sqlite3_bind_int(subconsulta, 1, id_encontrado);
            while (sqlite3_step(subconsulta) == SQLITE_ROW) {
                int id_sintoma = sqlite3_column_int(subconsulta, 0);
                if (id_sintoma >= 0 && id_sintoma < NUM_SINTOMAS) {
                    sintomas[id_sintoma] = 1;
                }
            }
            sqlite3_finalize(subconsulta);
        }
    }

    if (prob_fallas != NULL) {
        for (indice = 0; indice < NUM_FALLAS; indice++) {
            prob_fallas[indice] = 0.0f;
        }
        if (sqlite3_prepare_v2(db_app, SQL_FALLAS, -1, &subconsulta, NULL) == SQLITE_OK) {
            sqlite3_bind_int(subconsulta, 1, id_encontrado);
            while (sqlite3_step(subconsulta) == SQLITE_ROW) {
                int id_falla = sqlite3_column_int(subconsulta, 0);
                if (id_falla >= 0 && id_falla < NUM_FALLAS) {
                    prob_fallas[id_falla] = (float)sqlite3_column_double(subconsulta, 1);
                    total_probs++;
                }
            }
            sqlite3_finalize(subconsulta);
        }
        /* Compatibilidad con diagnosticos previos guardados desde consola sin tabla diagnostico_fallas */
        if (total_probs == 0 && falla_guardada >= 0 && falla_guardada < NUM_FALLAS) {
            prob_fallas[falla_guardada] = prob_guardada;
        }
    }

    return DATOS_OK;
}

int datos_obtener_ultimo_diagnostico(
    int id_vehiculo,
    int *id_diag,
    char fecha[MAX_FECHA],
    int sintomas[NUM_SINTOMAS],
    float prob_fallas[NUM_FALLAS],
    int *falla_principal,
    float *prob_principal,
    int *gravedad,
    float *costo_min,
    float *costo_max,
    char recomendacion[MAX_RECOMENDACION],
    char nota[MAX_NOTA],
    int *estado
) {
    static const char *SQL_ULTIMO =
        "SELECT id_diagnostico, id_vehiculo, fecha, id_falla_principal, prob_principal, "
        "       gravedad_final, costo_min_est, costo_max_est, recomendacion, "
        "       COALESCE(nota, ''), COALESCE(estado, 0) "
        "FROM diagnosticos WHERE id_vehiculo = ? "
        "ORDER BY id_diagnostico DESC LIMIT 1;";
    sqlite3_stmt *consulta = NULL;
    int resultado;

    if (db_app == NULL || id_vehiculo <= 0) {
        return DATOS_ERR_NO_ENCONTRADO;
    }

    resultado = sqlite3_prepare_v2(db_app, SQL_ULTIMO, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return DATOS_ERR_NO_ENCONTRADO;
    }

    sqlite3_bind_int(consulta, 1, id_vehiculo);
    resultado = sqlite3_step(consulta);
    if (resultado != SQLITE_ROW) {
        sqlite3_finalize(consulta);
        return DATOS_ERR_NO_ENCONTRADO;
    }

    resultado = cargar_diagnostico_desde_consulta(
        consulta, id_diag, NULL, fecha, sintomas, prob_fallas,
        falla_principal, prob_principal, gravedad, costo_min, costo_max,
        recomendacion, nota, estado);
    sqlite3_finalize(consulta);
    return resultado;
}

int datos_obtener_diagnostico_por_id(
    int id_diag,
    int *id_vehiculo,
    char fecha[MAX_FECHA],
    int sintomas[NUM_SINTOMAS],
    float prob_fallas[NUM_FALLAS],
    int *falla_principal,
    float *prob_principal,
    int *gravedad,
    float *costo_min,
    float *costo_max,
    char recomendacion[MAX_RECOMENDACION],
    char nota[MAX_NOTA],
    int *estado
) {
    static const char *SQL_POR_ID =
        "SELECT id_diagnostico, id_vehiculo, fecha, id_falla_principal, prob_principal, "
        "       gravedad_final, costo_min_est, costo_max_est, recomendacion, "
        "       COALESCE(nota, ''), COALESCE(estado, 0) "
        "FROM diagnosticos WHERE id_diagnostico = ?;";
    sqlite3_stmt *consulta = NULL;
    int resultado;

    if (db_app == NULL || id_diag <= 0) {
        return DATOS_ERR_NO_ENCONTRADO;
    }

    resultado = sqlite3_prepare_v2(db_app, SQL_POR_ID, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return DATOS_ERR_NO_ENCONTRADO;
    }

    sqlite3_bind_int(consulta, 1, id_diag);
    resultado = sqlite3_step(consulta);
    if (resultado != SQLITE_ROW) {
        sqlite3_finalize(consulta);
        return DATOS_ERR_NO_ENCONTRADO;
    }

    resultado = cargar_diagnostico_desde_consulta(
        consulta, NULL, id_vehiculo, fecha, sintomas, prob_fallas,
        falla_principal, prob_principal, gravedad, costo_min, costo_max,
        recomendacion, nota, estado);
    sqlite3_finalize(consulta);
    return resultado;
}

int datos_listar_diagnosticos_vehiculo(int id_vehiculo, int ids_salida[], int max_salida) {
    static const char *SQL_LISTAR =
        "SELECT id_diagnostico FROM diagnosticos "
        "WHERE id_vehiculo = ? ORDER BY id_diagnostico DESC LIMIT ?;";
    sqlite3_stmt *consulta = NULL;
    int cantidad = 0;

    if (db_app == NULL || ids_salida == NULL || max_salida <= 0 || id_vehiculo <= 0) {
        return 0;
    }
    if (sqlite3_prepare_v2(db_app, SQL_LISTAR, -1, &consulta, NULL) != SQLITE_OK) {
        return 0;
    }

    sqlite3_bind_int(consulta, 1, id_vehiculo);
    sqlite3_bind_int(consulta, 2, max_salida);

    while (cantidad < max_salida && sqlite3_step(consulta) == SQLITE_ROW) {
        ids_salida[cantidad] = sqlite3_column_int(consulta, 0);
        cantidad++;
    }
    sqlite3_finalize(consulta);
    return cantidad;
}

int datos_cambiar_estado_diagnostico(int id_diag, int nuevo_estado) {
    int resultado;

    if (db_app == NULL || id_diag <= 0) {
        return DATOS_ERR_NO_ENCONTRADO;
    }
    if (nuevo_estado != EST_PENDIENTE &&
        nuevo_estado != EST_EN_REVISION &&
        nuevo_estado != EST_REPARADO) {
        return DATOS_ERR_PARAM;
    }

    resultado = bd_cambiar_estado_diagnostico(db_app, id_diag, nuevo_estado);
    if (resultado == BD_ERR_NO_ENC) {
        return DATOS_ERR_NO_ENCONTRADO;
    }
    if (resultado != BD_OK) {
        return DATOS_ERR_PARAM;
    }
    return DATOS_OK;
}

const char *datos_nombre_estado(int estado) {
    if (estado == EST_PENDIENTE)   return "Pendiente";
    if (estado == EST_EN_REVISION) return "En revision";
    if (estado == EST_REPARADO)    return "Reparado";
    return "Desconocido";
}

int datos_buscar_marcas(
    const char *filtro,
    int ids_salida[],
    char nombres_salida[][MAX_TEXTO_CORTO],
    int max_salida)
{
    static const char *SQL_BUSCAR =
        "SELECT id_marca, nombre FROM marcas "
        "WHERE activa = 1 AND nombre LIKE ? COLLATE NOCASE "
        "ORDER BY nombre COLLATE NOCASE LIMIT ?;";
    sqlite3_stmt *consulta = NULL;
    char patron[MAX_TEXTO_CORTO + 4];
    int cantidad = 0;

    if (db_app == NULL || ids_salida == NULL || nombres_salida == NULL || max_salida <= 0) {
        return 0;
    }

    if (filtro == NULL || filtro[0] == '\0') {
        snprintf(patron, sizeof(patron), "%%");
    } else {
        snprintf(patron, sizeof(patron), "%%%s%%", filtro);
    }

    if (sqlite3_prepare_v2(db_app, SQL_BUSCAR, -1, &consulta, NULL) != SQLITE_OK) {
        return 0;
    }

    sqlite3_bind_text(consulta, 1, patron, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(consulta, 2, max_salida);

    while (cantidad < max_salida && sqlite3_step(consulta) == SQLITE_ROW) {
        ids_salida[cantidad] = sqlite3_column_int(consulta, 0);
        copiar_texto(
            nombres_salida[cantidad],
            (const char *)sqlite3_column_text(consulta, 1),
            MAX_TEXTO_CORTO);
        cantidad++;
    }

    sqlite3_finalize(consulta);
    return cantidad;
}

int datos_buscar_modelos(
    int id_marca,
    const char *filtro,
    char modelos_salida[][MAX_TEXTO_CORTO],
    int anios_ini[],
    int anios_fin[],
    int transmisiones[],
    float consumos[],
    int max_salida)
{
    static const char *SQL_BUSCAR =
        "SELECT nombre, anio_inicio, anio_fin, transmision_tipica, consumo_referencia "
        "FROM modelos "
        "WHERE activo = 1 AND id_marca = ? AND nombre LIKE ? COLLATE NOCASE "
        "ORDER BY nombre COLLATE NOCASE LIMIT ?;";
    sqlite3_stmt *consulta = NULL;
    char patron[MAX_TEXTO_CORTO + 4];
    int cantidad = 0;

    if (db_app == NULL || id_marca <= 0 || modelos_salida == NULL || max_salida <= 0) {
        return 0;
    }

    if (filtro == NULL || filtro[0] == '\0') {
        snprintf(patron, sizeof(patron), "%%");
    } else {
        snprintf(patron, sizeof(patron), "%%%s%%", filtro);
    }

    if (sqlite3_prepare_v2(db_app, SQL_BUSCAR, -1, &consulta, NULL) != SQLITE_OK) {
        return 0;
    }

    sqlite3_bind_int(consulta, 1, id_marca);
    sqlite3_bind_text(consulta, 2, patron, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(consulta, 3, max_salida);

    while (cantidad < max_salida && sqlite3_step(consulta) == SQLITE_ROW) {
        copiar_texto(
            modelos_salida[cantidad],
            (const char *)sqlite3_column_text(consulta, 0),
            MAX_TEXTO_CORTO);
        if (anios_ini != NULL) {
            anios_ini[cantidad] = sqlite3_column_int(consulta, 1);
        }
        if (anios_fin != NULL) {
            anios_fin[cantidad] = sqlite3_column_int(consulta, 2);
        }
        if (transmisiones != NULL) {
            transmisiones[cantidad] = transmision_bd_a_ui(sqlite3_column_int(consulta, 3));
        }
        if (consumos != NULL) {
            consumos[cantidad] = (float)sqlite3_column_double(consulta, 4);
        }
        cantidad++;
    }

    sqlite3_finalize(consulta);
    return cantidad;
}

int datos_obtener_resumen_estadistico(
    int *total_vehiculos_activos,
    int *total_diagnosticos,
    float *prom_km,
    float *prom_consumo,
    float *prom_costo_medio,
    float *prom_gravedad,
    float *prom_probabilidad)
{
    int resultado;

    if (db_app == NULL) {
        return DATOS_ERR_PARAM;
    }

    resultado = estadisticas_resumen_general(
        db_app,
        total_vehiculos_activos,
        total_diagnosticos,
        prom_probabilidad,
        NULL,
        prom_gravedad,
        NULL,
        prom_costo_medio,
        NULL,
        prom_km,
        NULL,
        prom_consumo,
        NULL);

    if (resultado != BD_OK) {
        return DATOS_ERR_PARAM;
    }
    return DATOS_OK;
}

int datos_top_fallas_frecuentes(
    int ids_fallas[],
    int conteos[],
    float porcentajes[],
    int max_salida)
{
    static const char *SQL_TOP =
        "SELECT id_falla_principal, COUNT(*) AS total "
        "FROM diagnosticos "
        "GROUP BY id_falla_principal "
        "ORDER BY total DESC, id_falla_principal ASC LIMIT ?;";
    static const char *SQL_TOTAL = "SELECT COUNT(*) FROM diagnosticos;";
    sqlite3_stmt *consulta = NULL;
    int total_diag = 0;
    int cantidad = 0;

    if (db_app == NULL || ids_fallas == NULL || max_salida <= 0) {
        return 0;
    }

    if (sqlite3_prepare_v2(db_app, SQL_TOTAL, -1, &consulta, NULL) == SQLITE_OK) {
        if (sqlite3_step(consulta) == SQLITE_ROW) {
            total_diag = sqlite3_column_int(consulta, 0);
        }
        sqlite3_finalize(consulta);
    }
    if (total_diag <= 0) {
        return 0;
    }

    if (sqlite3_prepare_v2(db_app, SQL_TOP, -1, &consulta, NULL) != SQLITE_OK) {
        return 0;
    }
    sqlite3_bind_int(consulta, 1, max_salida);

    while (cantidad < max_salida && sqlite3_step(consulta) == SQLITE_ROW) {
        int id_falla = sqlite3_column_int(consulta, 0);
        int cuenta = sqlite3_column_int(consulta, 1);

        ids_fallas[cantidad] = id_falla;
        if (conteos != NULL) {
            conteos[cantidad] = cuenta;
        }
        if (porcentajes != NULL) {
            porcentajes[cantidad] = ((float)cuenta * 100.0f) / (float)total_diag;
        }
        cantidad++;
    }

    sqlite3_finalize(consulta);
    return cantidad;
}

int datos_top_marcas_incidencias(
    char marcas[][MAX_TEXTO_CORTO],
    int conteos[],
    float porcentajes[],
    float costo_prom_usd[],
    int max_salida)
{
    static const char *SQL_TOP =
        "SELECT v.marca, COUNT(d.id_diagnostico) AS total, "
        "       AVG((d.costo_min_est + d.costo_max_est) * 0.5) "
        "FROM diagnosticos d "
        "INNER JOIN vehiculos v ON v.id_vehiculo = d.id_vehiculo "
        "GROUP BY v.marca "
        "ORDER BY total DESC, v.marca ASC LIMIT ?;";
    static const char *SQL_TOTAL = "SELECT COUNT(*) FROM diagnosticos;";
    sqlite3_stmt *consulta = NULL;
    int total_diag = 0;
    int cantidad = 0;

    if (db_app == NULL || marcas == NULL || max_salida <= 0) {
        return 0;
    }

    if (sqlite3_prepare_v2(db_app, SQL_TOTAL, -1, &consulta, NULL) == SQLITE_OK) {
        if (sqlite3_step(consulta) == SQLITE_ROW) {
            total_diag = sqlite3_column_int(consulta, 0);
        }
        sqlite3_finalize(consulta);
    }
    if (total_diag <= 0) {
        return 0;
    }

    if (sqlite3_prepare_v2(db_app, SQL_TOP, -1, &consulta, NULL) != SQLITE_OK) {
        return 0;
    }
    sqlite3_bind_int(consulta, 1, max_salida);

    while (cantidad < max_salida && sqlite3_step(consulta) == SQLITE_ROW) {
        int cuenta = sqlite3_column_int(consulta, 1);

        copiar_texto(
            marcas[cantidad],
            (const char *)sqlite3_column_text(consulta, 0),
            MAX_TEXTO_CORTO);
        if (conteos != NULL) {
            conteos[cantidad] = cuenta;
        }
        if (porcentajes != NULL) {
            porcentajes[cantidad] = ((float)cuenta * 100.0f) / (float)total_diag;
        }
        if (costo_prom_usd != NULL) {
            costo_prom_usd[cantidad] = (float)sqlite3_column_double(consulta, 2);
        }
        cantidad++;
    }

    sqlite3_finalize(consulta);
    return cantidad;
}

static int generar_nombre_timestamp(const char *prefijo, const char *extension, char salida[MAX_RUTA]) {
    static const char *SQL_TS =
        "SELECT strftime('%Y%m%d_%H%M%S', 'now', 'localtime');";
    sqlite3_stmt *consulta = NULL;
    char sello[32];

    if (db_app == NULL || salida == NULL) {
        return DATOS_ERR_PARAM;
    }

    sello[0] = '\0';
    if (sqlite3_prepare_v2(db_app, SQL_TS, -1, &consulta, NULL) != SQLITE_OK) {
        return DATOS_ERR_PARAM;
    }
    if (sqlite3_step(consulta) == SQLITE_ROW) {
        copiar_texto(sello, (const char *)sqlite3_column_text(consulta, 0), (int)sizeof(sello));
    }
    sqlite3_finalize(consulta);

    if (sello[0] == '\0') {
        return DATOS_ERR_PARAM;
    }
    snprintf(salida, MAX_RUTA, "%s_%s.%s", prefijo, sello, extension);
    return DATOS_OK;
}

int datos_exportar_reporte_tecnico_txt(int id_diag, char ruta_out[MAX_RUTA]) {
    char ruta[MAX_RUTA];
    int resultado;

    if (db_app == NULL || id_diag <= 0) {
        return DATOS_ERR_PARAM;
    }
    snprintf(ruta, sizeof(ruta), "reporte_tecnico_%d.txt", id_diag);

    resultado = reporte_tecnico_txt(db_app, id_diag, ruta);
    if (resultado == BD_ERR_NO_ENC) {
        return DATOS_ERR_NO_ENCONTRADO;
    }
    if (resultado != BD_OK) {
        return DATOS_ERR_PARAM;
    }
    if (ruta_out != NULL) {
        copiar_texto(ruta_out, ruta, MAX_RUTA);
    }
    return DATOS_OK;
}

int datos_exportar_reporte_tecnico_csv(int id_diag, char ruta_out[MAX_RUTA]) {
    char ruta[MAX_RUTA];
    int resultado;

    if (db_app == NULL || id_diag <= 0) {
        return DATOS_ERR_PARAM;
    }
    snprintf(ruta, sizeof(ruta), "reporte_tecnico_%d.csv", id_diag);

    resultado = reporte_tecnico_csv(db_app, id_diag, ruta);
    if (resultado == BD_ERR_NO_ENC) {
        return DATOS_ERR_NO_ENCONTRADO;
    }
    if (resultado != BD_OK) {
        return DATOS_ERR_PARAM;
    }
    if (ruta_out != NULL) {
        copiar_texto(ruta_out, ruta, MAX_RUTA);
    }
    return DATOS_OK;
}

int datos_exportar_reporte_estadistico_txt(char ruta_out[MAX_RUTA]) {
    char ruta[MAX_RUTA];
    int resultado;

    if (db_app == NULL) {
        return DATOS_ERR_PARAM;
    }
    if (generar_nombre_timestamp("reporte_estadistico", "txt", ruta) != DATOS_OK) {
        return DATOS_ERR_PARAM;
    }

    resultado = reporte_estadistico_txt(db_app, ruta);
    if (resultado != BD_OK) {
        return DATOS_ERR_PARAM;
    }
    if (ruta_out != NULL) {
        copiar_texto(ruta_out, ruta, MAX_RUTA);
    }
    return DATOS_OK;
}

int datos_exportar_reporte_estadistico_csv(char ruta_out[MAX_RUTA]) {
    char ruta[MAX_RUTA];
    int resultado;

    if (db_app == NULL) {
        return DATOS_ERR_PARAM;
    }
    if (generar_nombre_timestamp("reporte_estadistico", "csv", ruta) != DATOS_OK) {
        return DATOS_ERR_PARAM;
    }

    resultado = reporte_estadistico_csv(db_app, ruta);
    if (resultado != BD_OK) {
        return DATOS_ERR_PARAM;
    }
    if (ruta_out != NULL) {
        copiar_texto(ruta_out, ruta, MAX_RUTA);
    }
    return DATOS_OK;
}

int datos_crear_respaldo(char ruta_out[MAX_RUTA]) {
    char ruta[MAX_RUTA];
    int resultado;

    if (db_app == NULL) {
        return DATOS_ERR_PARAM;
    }
    if (bd_generar_nombre_respaldo(db_app, ruta, (int)sizeof(ruta)) != BD_OK) {
        return DATOS_ERR_PARAM;
    }

    resultado = bd_crear_respaldo(db_app, ruta);
    if (resultado != BD_OK) {
        return DATOS_ERR_PARAM;
    }
    if (ruta_out != NULL) {
        copiar_texto(ruta_out, ruta, MAX_RUTA);
    }
    return DATOS_OK;
}

int datos_restaurar_respaldo(const char *ruta_respaldo) {
    int resultado;

    if (db_app == NULL || ruta_respaldo == NULL || ruta_respaldo[0] == '\0') {
        return DATOS_ERR_PARAM;
    }

    resultado = bd_restaurar_respaldo(ruta_respaldo, db_app);
    if (resultado == BD_ERR_ABRIR) {
        return DATOS_ERR_NO_ENCONTRADO;
    }
    if (resultado != BD_OK) {
        return DATOS_ERR_PARAM;
    }

    id_cliente_demo_cache = buscar_id_usuario_por_login("cliente");
    id_mecanico_demo_cache = buscar_id_usuario_por_login("mecanico");
    return DATOS_OK;
}
