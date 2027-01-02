#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <sqlite3.h>

#include "constante.h"
#include "datos_app.h"
#include "bd.h"
#include "marcas_modelos.h"
#include "vehiculos.h"
#include "validaciones.h"

/* Suite automatizada independiente para la capa de datos SQLite (Estudiante 1).
 * Usa archivos temporales y los elimina al finalizar sin tocar pidamia.db.
 * Cumple cero struct, cero else if y compila con -Wall -Wextra. */

static const char *TMP_DB_APP     = "tmp_test_datos_app.db";
static const char *TMP_DB_CSV     = "tmp_test_datos_csv.db";
static const char *TMP_DB_LEGACY  = "tmp_test_datos_legacy.db";
static const char *TMP_DB_FAKE    = "tmp_test_datos_fake.db";
static const char *TMP_CSV_MALO   = "tmp_test_datos_malo.csv";

static int archivo_existe_no_vacio(const char *ruta) {
    FILE *f;
    long tam;

    if (ruta == NULL || ruta[0] == '\0') {
        return 0;
    }
    f = fopen(ruta, "rb");
    if (f == NULL) {
        return 0;
    }
    fseek(f, 0, SEEK_END);
    tam = ftell(f);
    fclose(f);
    return (tam > 0) ? 1 : 0;
}

static int consultar_conteo_sql(sqlite3 *db, const char *sql) {
    sqlite3_stmt *q = NULL;
    int total = -1;

    if (sqlite3_prepare_v2(db, sql, -1, &q, NULL) == SQLITE_OK) {
        if (sqlite3_step(q) == SQLITE_ROW) {
            total = sqlite3_column_int(q, 0);
        }
        sqlite3_finalize(q);
    }
    return total;
}

static void limpiar_temporales_base(void) {
    remove(TMP_DB_APP);
    remove(TMP_DB_CSV);
    remove(TMP_DB_LEGACY);
    remove(TMP_DB_FAKE);
    remove(TMP_CSV_MALO);
}

static void probar_login_registro_y_hash(void) {
    sqlite3 *db_check = NULL;
    sqlite3_stmt *q = NULL;
    int id_u = 0, rol = 0, id_nuevo = 0;
    char nombre[MAX_TEXTO_CORTO];
    char clave_bd[128];

    printf("[1/7] Probando login, registro, duplicados y hash de claves...\n");

    assert(datos_login("cliente", "1234", &id_u, &rol, nombre) == DATOS_OK);
    assert(id_u == datos_obtener_id_cliente_demo());
    assert(rol == ROL_CLIENTE);
    assert(datos_login("CLIENTE", "1234", &id_u, &rol, nombre) == DATOS_OK);
    assert(datos_login("cliente", "incorrecta", &id_u, &rol, nombre) == DATOS_ERR_NO_ENCONTRADO);

    assert(datos_login("mecanico", "1234", &id_u, &rol, nombre) == DATOS_OK);
    assert(id_u == datos_obtener_id_mecanico_demo());
    assert(rol == ROL_MECANICO);

    /* Verificar que la clave guardada en SQLite esta hasheada ("h1:...") y no en texto plano */
    assert(sqlite3_open_v2(TMP_DB_APP, &db_check, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK);
    assert(sqlite3_prepare_v2(db_check, "SELECT clave FROM usuarios WHERE usuario = 'cliente';", -1, &q, NULL) == SQLITE_OK);
    assert(sqlite3_step(q) == SQLITE_ROW);
    snprintf(clave_bd, sizeof(clave_bd), "%s", (const char *)sqlite3_column_text(q, 0));
    sqlite3_finalize(q);
    sqlite3_close(db_check);
    assert(strncmp(clave_bd, "h1:", 3) == 0);
    assert(strcmp(clave_bd, "1234") != 0);

    /* Registro valido y rechazo de duplicado (case-insensitive) */
    assert(datos_registrar_usuario("ana_taller", "segura99", "Ana Gomez", ROL_CLIENTE, &id_nuevo) == DATOS_OK);
    assert(id_nuevo > 0);
    assert(datos_registrar_usuario("ANA_TALLER", "otra", "Ana Gomez", ROL_CLIENTE, &id_nuevo) == DATOS_ERR_DUPLICADO);
    assert(datos_registrar_usuario("cliente", "1234", "Otro", ROL_CLIENTE, &id_nuevo) == DATOS_ERR_DUPLICADO);
    assert(datos_registrar_usuario("mal|user", "1234", "Juan", ROL_CLIENTE, &id_nuevo) == DATOS_ERR_PARAM);
    assert(datos_registrar_usuario("juan2", "1234", "12345", ROL_CLIENTE, &id_nuevo) == DATOS_ERR_PARAM);
    assert(datos_login("ana_taller", "segura99", &id_u, &rol, nombre) == DATOS_OK);
    assert(strcmp(nombre, "Ana Gomez") == 0);

    printf("  OK: Login, hash de claves y duplicados verificados.\n");
}

static void probar_placas_y_baja_logica(void) {
    char placa_norm[MAX_PLACA];
    char marca_l[MAX_TEXTO_CORTO], modelo_l[MAX_TEXTO_CORTO], placa_l[MAX_PLACA];
    int id_dueno_cli = datos_obtener_id_cliente_demo();
    int id_v = 0, id_v2 = 0, anio_l = 0, mant_l = 0, trans_l = -1, dueno_l = 0;
    float km_l = 0.0f, cons_l = 0.0f;

    printf("[2/7] Probando placas normalizadas, duplicados, baja logica y reutilizacion...\n");

    datos_normalizar_placa("  ab-123 cd ", placa_norm);
    assert(strcmp(placa_norm, "AB123CD") == 0);

    /* ABC-123 ya existe en los carros demo */
    assert(datos_existe_placa("abc 123") == 1);
    assert(datos_agregar_vehiculo(id_dueno_cli, "Audi", "A4", 2021, "abc-123",
                                  32000.0f, 1, 13.5f, TRANS_AUTOMATICO, &id_v) == DATOS_ERR_DUPLICADO);

    /* Alta valida con placa nueva */
    assert(datos_agregar_vehiculo(id_dueno_cli, "Audi", "A4", 2021, "aud - 777",
                                  32000.0f, 1, 13.5f, TRANS_AUTOMATICO, &id_v) == DATOS_OK);
    assert(id_v > 0);
    assert(datos_existe_placa("AUD777") == 1);

    assert(datos_obtener_vehiculo(id_v, &dueno_l, marca_l, modelo_l, &anio_l,
                                  placa_l, &km_l, &mant_l, &cons_l, &trans_l) == DATOS_OK);
    assert(dueno_l == id_dueno_cli);
    assert(strcmp(marca_l, "Audi") == 0);
    assert(strcmp(modelo_l, "A4") == 0);
    assert(anio_l == 2021);
    assert(strcmp(placa_l, "AUD777") == 0);
    assert(trans_l == TRANS_AUTOMATICO);

    /* Baja logica libera la placa y permite reutilizarla */
    assert(datos_eliminar_vehiculo(id_v) == DATOS_OK);
    assert(datos_existe_placa("AUD-777") == 0);
    assert(datos_obtener_vehiculo(id_v, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL) == DATOS_ERR_NO_ENCONTRADO);

    assert(datos_agregar_vehiculo(id_dueno_cli, "Ford", "Mustang", 2022, "AUD-777",
                                  18000.0f, 1, 9.0f, TRANS_MANUAL, &id_v2) == DATOS_OK);
    assert(id_v2 > id_v);
    assert(datos_existe_placa("aud 777") == 1);

    printf("  OK: Placas normalizadas, baja logica y reutilizacion verificadas.\n");
}

static void probar_historial_estados_y_selector(void) {
    int ids_v[16], ids_d[16], n_v, n_d;
    int id_vehiculo, id_d1 = 0, id_d2 = 0;
    int sint1[NUM_SINTOMAS], sint2[NUM_SINTOMAS], sint_l[NUM_SINTOMAS];
    float probs1[NUM_FALLAS], probs2[NUM_FALLAS], probs_l[NUM_FALLAS];
    int id_v_l = 0, falla_l = -1, grav_l = 0, est_l = -1, i;
    float prob_l = 0.0f, cmin_l = 0.0f, cmax_l = 0.0f;
    char fecha_l[MAX_FECHA], recom1[MAX_RECOMENDACION], recom2[MAX_RECOMENDACION];
    char recom_l[MAX_RECOMENDACION], nota_l[MAX_NOTA];

    /* Selector marcas y modelos (pantalla Registrar Vehiculo) */
    int ids_marcas[32], anios_ini[32], anios_fin[32], trans_mod[32];
    float cons_mod[32];
    char nom_marcas[32][MAX_TEXTO_CORTO];
    char nom_modelos[32][MAX_TEXTO_CORTO];
    int n_marcas, n_modelos, id_audi = 0;

    printf("[3/7] Probando historial por ID, estados y selector de marcas/modelos...\n");

    n_marcas = datos_buscar_marcas("Audi", ids_marcas, nom_marcas, 32);
    assert(n_marcas >= 1);
    for (i = 0; i < n_marcas; i++) {
        if (strcmp(nom_marcas[i], "Audi") == 0) {
            id_audi = ids_marcas[i];
        }
    }
    assert(id_audi > 0);
    n_modelos = datos_buscar_modelos(id_audi, "A4", nom_modelos, anios_ini, anios_fin, trans_mod, cons_mod, 32);
    assert(n_modelos >= 1);
    assert(anios_ini[0] >= 1950 && anios_fin[0] <= 2030 && cons_mod[0] > 0.0f);
    assert(trans_mod[0] == TRANS_MANUAL || trans_mod[0] == TRANS_AUTOMATICO);

    n_v = datos_listar_todos_vehiculos(ids_v, 16);
    assert(n_v >= 1);
    id_vehiculo = ids_v[0];

    memset(sint1, 0, sizeof(sint1));
    sint1[SINT_HUMO_NEGRO] = 1;
    sint1[SINT_PERDIDA_POTENCIA] = 1;
    memset(sint2, 0, sizeof(sint2));
    sint2[SINT_FRENOS_SUAVES] = 1;

    for (i = 0; i < NUM_FALLAS; i++) {
        probs1[i] = 0.02f;
        probs2[i] = 0.01f;
    }
    probs1[FALLA_SISTEMA_INYECCION] = 0.82f;
    probs2[FALLA_SISTEMA_FRENOS] = 0.91f;

    snprintf(recom1, sizeof(recom1), "Limpiar inyectores y revisar mezcla.");
    snprintf(recom2, sizeof(recom2), "Revisar liquido y pastillas de freno urgente.");

    assert(datos_guardar_diagnostico(
               id_vehiculo, sint1, probs1, FALLA_SISTEMA_INYECCION, 0.82f,
               GRAVEDAD_MEDIA, 80.0f, 320.0f, recom1, "Primera visita por humo", &id_d1) == DATOS_OK);
    assert(datos_guardar_diagnostico(
               id_vehiculo, sint2, probs2, FALLA_SISTEMA_FRENOS, 0.91f,
               GRAVEDAD_CRITICA, 65.0f, 280.0f, recom2, "Pedal esponjoso hoy", &id_d2) == DATOS_OK);
    assert(id_d2 > id_d1);

    /* Cambio de estado en el primer diagnostico y verificacion */
    assert(datos_cambiar_estado_diagnostico(id_d1, 99) == DATOS_ERR_PARAM);
    assert(datos_cambiar_estado_diagnostico(id_d1, EST_EN_REVISION) == DATOS_OK);
    assert(datos_cambiar_estado_diagnostico(id_d1, EST_REPARADO) == DATOS_OK);

    /* Listar historial del vehiculo (orden descendente: primero id_d2, luego id_d1) */
    n_d = datos_listar_diagnosticos_vehiculo(id_vehiculo, ids_d, 16);
    assert(n_d == 2);
    assert(ids_d[0] == id_d2);
    assert(ids_d[1] == id_d1);

    /* Consultar diagnostico historico #1 por ID */
    assert(datos_obtener_diagnostico_por_id(
               id_d1, &id_v_l, fecha_l, sint_l, probs_l, &falla_l, &prob_l,
               &grav_l, &cmin_l, &cmax_l, recom_l, nota_l, &est_l) == DATOS_OK);
    assert(id_v_l == id_vehiculo);
    assert(strlen(fecha_l) >= 10);
    assert(falla_l == FALLA_SISTEMA_INYECCION);
    assert(prob_l > 0.80f && prob_l < 0.85f);
    assert(grav_l == GRAVEDAD_MEDIA);
    assert(cmin_l == 80.0f && cmax_l == 320.0f);
    assert(sint_l[SINT_HUMO_NEGRO] == 1 && sint_l[SINT_FRENOS_SUAVES] == 0);
    assert(probs_l[FALLA_SISTEMA_INYECCION] > 0.80f);
    assert(strcmp(nota_l, "Primera visita por humo") == 0);
    assert(est_l == EST_REPARADO);

    /* Consultar diagnostico #2 por ID */
    assert(datos_obtener_diagnostico_por_id(
               id_d2, &id_v_l, fecha_l, sint_l, probs_l, &falla_l, &prob_l,
               &grav_l, &cmin_l, &cmax_l, recom_l, nota_l, &est_l) == DATOS_OK);
    assert(falla_l == FALLA_SISTEMA_FRENOS);
    assert(est_l == EST_PENDIENTE);
    assert(datos_obtener_diagnostico_por_id(999999, NULL, NULL, NULL, NULL, NULL, NULL,
                                            NULL, NULL, NULL, NULL, NULL, NULL) == DATOS_ERR_NO_ENCONTRADO);

    printf("  OK: Historial por ID, estados y selector de catalogo verificados.\n");
}

static void probar_puentes_estadisticas_reportes_y_respaldo(void) {
    int total_v = 0, total_d = 0;
    float p_km = 0.0f, p_cons = 0.0f, p_costo = 0.0f, p_grav = 0.0f, p_prob = 0.0f;
    int top_fallas[MAX_TOP_STATS], top_f_cnt[MAX_TOP_STATS];
    float top_f_pct[MAX_TOP_STATS];
    char top_marcas[MAX_TOP_STATS][MAX_TEXTO_CORTO];
    int top_m_cnt[MAX_TOP_STATS];
    float top_m_pct[MAX_TOP_STATS], top_m_costo[MAX_TOP_STATS];
    int n_f, n_m, ids_v[16], ids_d[16], id_d;
    char ruta_txt[MAX_RUTA], ruta_csv[MAX_RUTA], ruta_est_txt[MAX_RUTA], ruta_est_csv[MAX_RUTA];
    char ruta_bkp[MAX_RUTA];

    printf("[4/7] Probando puentes de estadisticas, reportes 1-clic y respaldo/restauracion...\n");

    assert(datos_obtener_resumen_estadistico(
               &total_v, &total_d, &p_km, &p_cons, &p_costo, &p_grav, &p_prob) == DATOS_OK);
    assert(total_v >= 3);
    assert(total_d == 2);
    assert(p_km > 0.0f && p_cons > 0.0f && p_costo > 0.0f && p_grav >= 1.0f && p_prob > 0.0f);

    n_f = datos_top_fallas_frecuentes(top_fallas, top_f_cnt, top_f_pct, MAX_TOP_STATS);
    assert(n_f == 2);
    assert(top_f_cnt[0] == 1 && top_f_pct[0] > 49.0f && top_f_pct[0] < 51.0f);

    n_m = datos_top_marcas_incidencias(top_marcas, top_m_cnt, top_m_pct, top_m_costo, MAX_TOP_STATS);
    assert(n_m == 1);
    assert(top_m_cnt[0] == 2 && top_m_pct[0] > 99.0f && top_m_costo[0] > 0.0f);

    assert(datos_listar_todos_vehiculos(ids_v, 16) >= 1);
    assert(datos_listar_diagnosticos_vehiculo(ids_v[0], ids_d, 16) >= 1);
    id_d = ids_d[0];

    /* Exportar 4 reportes y verificar creacion no vacia */
    assert(datos_exportar_reporte_tecnico_txt(id_d, ruta_txt) == DATOS_OK);
    assert(datos_exportar_reporte_tecnico_csv(id_d, ruta_csv) == DATOS_OK);
    assert(datos_exportar_reporte_estadistico_txt(ruta_est_txt) == DATOS_OK);
    assert(datos_exportar_reporte_estadistico_csv(ruta_est_csv) == DATOS_OK);
    assert(datos_exportar_reporte_tecnico_txt(999999, ruta_txt) == DATOS_ERR_NO_ENCONTRADO);

    assert(archivo_existe_no_vacio(ruta_txt));
    assert(archivo_existe_no_vacio(ruta_csv));
    assert(archivo_existe_no_vacio(ruta_est_txt));
    assert(archivo_existe_no_vacio(ruta_est_csv));

    /* Limpiar reportes generados por la prueba */
    remove(ruta_txt);
    remove(ruta_csv);
    remove(ruta_est_txt);
    remove(ruta_est_csv);

    /* Respaldo rapido, eliminacion temporal de un carro y restauracion */
    assert(datos_crear_respaldo(ruta_bkp) == DATOS_OK);
    assert(archivo_existe_no_vacio(ruta_bkp));

    assert(datos_eliminar_vehiculo(ids_v[0]) == DATOS_OK);
    assert(datos_listar_todos_vehiculos(ids_v, 16) == total_v - 1);

    /* Rechazar archivo SQLite ajeno/corrupto sin destruir la BD activa */
    {
        sqlite3 *fake = NULL;
        assert(sqlite3_open(TMP_DB_FAKE, &fake) == SQLITE_OK);
        assert(sqlite3_exec(fake, "CREATE TABLE tabla_ajena (x INT);", NULL, NULL, NULL) == SQLITE_OK);
        sqlite3_close(fake);
    }
    assert(datos_restaurar_respaldo(TMP_DB_FAKE) == DATOS_ERR_PARAM);
    assert(datos_listar_todos_vehiculos(ids_v, 16) == total_v - 1);

    /* Restaurar respaldo valido recupera el vehiculo */
    assert(datos_restaurar_respaldo(ruta_bkp) == DATOS_OK);
    assert(datos_listar_todos_vehiculos(ids_v, 16) == total_v);

    remove(ruta_bkp);
    printf("  OK: Estadisticas, exportaciones y respaldo/restauracion verificados.\n");
}

static void probar_importacion_csv_global(void) {
    sqlite3 *db = NULL;
    int m_nuevas = 0, mo_nuevos = 0, omitidas = 0;
    int total_marcas = 0, total_modelos = 0;
    FILE *f;

    printf("[6/7] Probando importacion de catalogos/carros_mundo.csv e idempotencia...\n");

    remove(TMP_DB_CSV);
    assert(bd_abrir(TMP_DB_CSV, &db) == BD_OK);
    assert(bd_inicializar_esquema(db) == BD_OK);
    assert(marcas_modelos_sembrar(db) == BD_OK);

    assert(marcas_modelos_importar_csv(db, RUTA_CATALOGO_CSV, &m_nuevas, &mo_nuevos, &omitidas) == BD_OK);
    total_marcas = consultar_conteo_sql(db, "SELECT COUNT(*) FROM marcas WHERE activa = 1;");
    total_modelos = consultar_conteo_sql(db, "SELECT COUNT(*) FROM modelos WHERE activo = 1;");
    assert(omitidas == 0);
    assert(total_marcas >= 75);
    assert(total_modelos >= 800);

    /* Re-importacion debe ser idempotente (0 nuevas, 0 omitidas) */
    assert(marcas_modelos_importar_csv(db, RUTA_CATALOGO_CSV, &m_nuevas, &mo_nuevos, &omitidas) == BD_OK);
    assert(m_nuevas == 0 && mo_nuevos == 0 && omitidas == 0);

    /* Filas invalidas en un CSV externo se omiten sin abortar */
    f = fopen(TMP_CSV_MALO, "w");
    assert(f != NULL);
    fprintf(f, "marca,pais,modelo,segmento,anio_inicio,anio_fin,combustible,transmision,consumo_kml\n");
    fprintf(f, "999Bad,Pais,Mod,Sedan,2020,2024,1,1,12.0\n");
    fprintf(f, "Audi,Alemania,AnioMalo,Sedan,1900,2024,1,1,12.0\n");
    fprintf(f, "MarcaTestCSV,Japon,ModeloTestCSV,Sedan,2020,2026,1,2,14.5\n");
    fclose(f);

    assert(marcas_modelos_importar_csv(db, TMP_CSV_MALO, &m_nuevas, &mo_nuevos, &omitidas) == BD_OK);
    assert(omitidas == 2 && m_nuevas == 1 && mo_nuevos == 1);

    bd_cerrar(db);
    printf("  OK: CSV global importado (%d marcas, %d modelos, 0 omitidas).\n",
           total_marcas, total_modelos);
}

static void probar_migracion_legacy(void) {
    sqlite3 *db = NULL;
    static const char *SQL_LEGACY =
        "CREATE TABLE vehiculos ("
        "  id_vehiculo INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  marca TEXT NOT NULL, modelo TEXT NOT NULL,"
        "  anio INTEGER NOT NULL, kilometraje REAL NOT NULL,"
        "  tipo_combustible INTEGER NOT NULL, tipo_transmision INTEGER NOT NULL,"
        "  estado_general INTEGER NOT NULL, consumo REAL NOT NULL,"
        "  mantenimiento_al_dia INTEGER NOT NULL, activo INTEGER NOT NULL DEFAULT 1,"
        "  fecha_registro TEXT NOT NULL DEFAULT (datetime('now','localtime'))"
        ");"
        "CREATE TABLE diagnosticos ("
        "  id_diagnostico INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  id_vehiculo INTEGER NOT NULL,"
        "  fecha TEXT NOT NULL DEFAULT (datetime('now','localtime')),"
        "  id_falla_principal INTEGER NOT NULL,"
        "  prob_principal REAL NOT NULL,"
        "  gravedad_final INTEGER NOT NULL,"
        "  costo_min_est REAL NOT NULL,"
        "  costo_max_est REAL NOT NULL,"
        "  recomendacion TEXT NOT NULL"
        ");"
        "INSERT INTO vehiculos (marca, modelo, anio, kilometraje, tipo_combustible, "
        " tipo_transmision, estado_general, consumo, mantenimiento_al_dia) "
        "VALUES ('Toyota', 'Corolla', 2015, 120000.0, 1, 2, 2, 13.0, 1);";

    printf("[7/7] Probando migracion segura de base de datos legacy...\n");

    remove(TMP_DB_LEGACY);
    assert(bd_abrir(TMP_DB_LEGACY, &db) == BD_OK);
    assert(sqlite3_exec(db, SQL_LEGACY, NULL, NULL, NULL) == SQLITE_OK);

    /* Ejecutar inicializacion moderna sobre el esquema antiguo */
    assert(bd_inicializar_esquema(db) == BD_OK);
    assert(bd_sembrar_sintomas(db) == BD_OK);
    assert(bd_sembrar_fallas(db) == BD_OK);
    assert(bd_sembrar_usuarios_demo(db) == BD_OK);

    /* Verificar que el vehiculo antiguo sigue intacto y existen las columnas/tablas nuevas */
    assert(consultar_conteo_sql(db, "SELECT COUNT(*) FROM vehiculos WHERE marca = 'Toyota';") == 1);
    assert(consultar_conteo_sql(db, "SELECT COUNT(*) FROM usuarios;") == 2);
    assert(consultar_conteo_sql(db, "SELECT COUNT(*) FROM diagnostico_fallas;") == 0);
    assert(sqlite3_exec(db, "SELECT id_dueno, placa, id_marca, id_modelo FROM vehiculos LIMIT 1;", NULL, NULL, NULL) == SQLITE_OK);
    assert(sqlite3_exec(db, "SELECT estado, nota FROM diagnosticos LIMIT 1;", NULL, NULL, NULL) == SQLITE_OK);

    bd_cerrar(db);
    printf("  OK: Migracion legacy verificada sin perdida de datos.\n");
}

static void probar_no_reaparicion_demos_al_reiniciar(void) {
    int ids[16], n, i;

    printf("[5/7] Probando no-reaparicion de carros demo al reiniciar...\n");

    n = datos_listar_todos_vehiculos(ids, 16);
    assert(n >= 3);
    for (i = 0; i < n; i++) {
        assert(datos_eliminar_vehiculo(ids[i]) == DATOS_OK);
    }
    datos_cerrar();

    /* Al reabrir la misma BD, no deben volver a sembrarse los carros demo */
    assert(datos_inicializar_con_ruta(TMP_DB_APP) == DATOS_OK);
    assert(datos_listar_todos_vehiculos(ids, 16) == 0);
    datos_cerrar();

    printf("  OK: Carros demo eliminados no reaparecen al reiniciar.\n");
}

int main(void) {
    printf("============================================================\n");
    printf("    PIDAMIA / THOR ENGINE - PRUEBAS DE CAPA DE DATOS SQLITE\n");
    printf("============================================================\n");

    limpiar_temporales_base();

    assert(datos_inicializar_con_ruta(TMP_DB_APP) == DATOS_OK);
    probar_login_registro_y_hash();
    probar_placas_y_baja_logica();
    probar_historial_estados_y_selector();
    probar_puentes_estadisticas_reportes_y_respaldo();
    probar_no_reaparicion_demos_al_reiniciar();
    probar_importacion_csv_global();
    probar_migracion_legacy();

    limpiar_temporales_base();

    printf("\n============================================================\n");
    printf("  [OK] TODAS LAS PRUEBAS DE CAPA DE DATOS PASARON (7/7)\n");
    printf("============================================================\n");
    return 0;
}
