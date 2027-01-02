#ifndef VEHICULOS_H
#define VEHICULOS_H

#include <sqlite3.h>

/* CRUD en SQLite usando tipos primitivos (sin struct) */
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
);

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
);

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
);

/* Eliminacion logica (UPDATE vehiculos SET activo = 0) */
int vehiculo_eliminar_logico(sqlite3 *db, int id_vehiculo);
int vehiculo_reactivar(sqlite3 *db, int id_vehiculo);

/* Extensiones compatibles para interfaz con dueno y placa normalizada */
int vehiculo_existe_placa_activa(sqlite3 *db, const char *placa_normalizada);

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
);

int vehiculo_actualizar_uso(
    sqlite3 *db,
    int id_vehiculo,
    float kilometraje,
    int mantenimiento_al_dia,
    float consumo
);

/* Listado y busquedas */
int vehiculo_listar_activos(sqlite3 *db);
int vehiculo_buscar(
    sqlite3 *db,
    const char *filtro_marca_modelo, /* NULL o "" para ignorar */
    int filtro_anio_min,             /* 0 para ignorar */
    int filtro_anio_max,             /* 0 para ignorar */
    int filtro_combustible,          /* 0 para ignorar */
    int solo_activos                 /* 1 = solo activos, 0 = todos */
);

/* Carga de arreglos paralelos dinamicos (el llamador libera con vehiculo_liberar_arreglos) */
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
);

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
);

/* Helpers de texto para UI y reportes */
const char *vehiculo_texto_combustible(int codigo);
const char *vehiculo_texto_transmision(int codigo);
const char *vehiculo_texto_estado(int codigo);

/* Flujos interactivos de consola (usan validaciones.h) */
void vehiculo_menu_gestion(sqlite3 *db);

#endif
