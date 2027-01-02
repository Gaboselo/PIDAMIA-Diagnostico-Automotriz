#ifndef BD_H
#define BD_H

#include <sqlite3.h>
#include "constante.h"

#define BD_OK           0
#define BD_ERR_ABRIR   -1
#define BD_ERR_SQL     -2
#define BD_ERR_PARAM   -3
#define BD_ERR_NO_ENC  -4
#define BD_ERR_MEMORIA -5

/* Ruta por defecto en la capa de datos (evita conflicto con data/ del motor IA) */
#define RUTA_BD_DEFAULT "pidamia.db"

/* Ciclo de vida de la conexion */
int bd_abrir(const char *ruta_db, sqlite3 **db);
void bd_cerrar(sqlite3 *db);

/* Creacion de tablas, indices y carga inicial (si estan vacias) */
int bd_inicializar_esquema(sqlite3 *db);
int bd_sembrar_sintomas(sqlite3 *db);   /* 0..18 alineados a constante.h */
int bd_sembrar_fallas(sqlite3 *db);     /* 0..14 alineadas a constante.h */
int bd_sembrar_usuarios_demo(sqlite3 *db);

/* Hash simple determinista en C estandar (FNV-1a + djb2) para claves */
void bd_hash_clave(const char *clave, char *salida, int tam_salida);

/* Registro de diagnostico + sintomas activos (en transaccion) */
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
);

/* Registro completo con prob_fallas[NUM_FALLAS], nota y estado (0..2) */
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
);

int bd_cambiar_estado_diagnostico(sqlite3 *db, int id_diagnostico, int nuevo_estado);

/* Consultas rapidas de catalogos (base de conocimiento y sintomas) */
int bd_obtener_falla(
    sqlite3 *db,
    int id_falla,
    char *nombre, int tam_nombre,
    char *causas, int tam_causas,
    char *soluciones, int tam_soluciones,
    float *costo_min_usd,
    float *costo_max_usd,
    int *gravedad_base
);

int bd_obtener_sintoma(
    sqlite3 *db,
    int id_sintoma,
    char *nombre, int tam_nombre,
    char *categoria, int tam_categoria,
    char *descripcion, int tam_desc
);

/* Respaldo y restauracion segura con la API nativa sqlite3_backup */
int bd_generar_nombre_respaldo(sqlite3 *db, char *destino, int tam_destino);
int bd_crear_respaldo(sqlite3 *db_origen, const char *ruta_respaldo);
int bd_restaurar_respaldo(const char *ruta_respaldo, sqlite3 *db_destino);

#endif
