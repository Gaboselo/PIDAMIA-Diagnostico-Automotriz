#ifndef MARCAS_MODELOS_H
#define MARCAS_MODELOS_H

#include <sqlite3.h>

#define RUTA_CATALOGO_CSV "catalogos/carros_mundo.csv"

/* Carga inicial del catalogo de marcas y modelos en SQLite (idempotente) */
int marcas_modelos_sembrar(sqlite3 *db);

/* Importa marcas y modelos de carros desde un archivo CSV (idempotente) */
int marcas_modelos_importar_csv(
    sqlite3 *db,
    const char *ruta_csv,
    int *marcas_nuevas,
    int *modelos_nuevos,
    int *filas_omitidas
);

/* Gestion y consultas de marcas */
int marca_registrar(
    sqlite3 *db,
    const char *nombre,
    const char *pais_origen,
    int *id_marca_out
);

int marca_obtener_por_id(
    sqlite3 *db,
    int id_marca,
    char *nombre, int tam_nombre,
    char *pais_origen, int tam_pais
);

int marca_buscar_por_nombre(
    sqlite3 *db,
    const char *nombre,
    int *id_marca_out,
    char *nombre_oficial, int tam_nombre
);

int marca_listar_todas(sqlite3 *db);
int marca_buscar(sqlite3 *db, const char *filtro_texto);

int marca_cargar_arreglos(
    sqlite3 *db,
    int **ids,
    char ***nombres,
    char ***paises,
    int *cantidad_out
);

void marca_liberar_arreglos(
    int *ids,
    char **nombres,
    char **paises,
    int cantidad
);

/* Gestion y consultas de modelos */
int modelo_registrar(
    sqlite3 *db,
    int id_marca,
    const char *nombre,
    const char *segmento,
    int anio_inicio,
    int anio_fin,
    int combustible_tipico,
    int transmision_tipica,
    float consumo_referencia,
    int *id_modelo_out
);

int modelo_obtener_por_id(
    sqlite3 *db,
    int id_modelo,
    int *id_marca,
    char *nombre_marca, int tam_marca,
    char *nombre_modelo, int tam_modelo,
    char *segmento, int tam_segmento,
    int *anio_inicio,
    int *anio_fin,
    int *combustible_tipico,
    int *transmision_tipica,
    float *consumo_referencia
);

int modelo_buscar_por_marca_y_nombre(
    sqlite3 *db,
    int id_marca,
    const char *nombre_modelo,
    int *id_modelo_out,
    char *nombre_oficial, int tam_nombre
);

int modelo_listar_por_marca(sqlite3 *db, int id_marca);
int modelo_buscar(sqlite3 *db, const char *filtro_texto, int filtro_combustible);

int modelo_cargar_arreglos_por_marca(
    sqlite3 *db,
    int id_marca,
    int **ids,
    char ***nombres,
    char ***segmentos,
    int **anios_inicio,
    int **anios_fin,
    int **combustibles,
    int **transmisiones,
    float **consumos,
    int *cantidad_out
);

void modelo_liberar_arreglos(
    int *ids,
    char **nombres,
    char **segmentos,
    int *anios_inicio,
    int *anios_fin,
    int *combustibles,
    int *transmisiones,
    float *consumos,
    int cantidad
);

/* Asegura que la marca y el modelo existan en SQLite y devuelve sus IDs y nombres canonicos */
int marcas_modelos_asegurar(
    sqlite3 *db,
    const char *marca_entrada,
    const char *modelo_entrada,
    int anio,
    int combustible,
    int transmision,
    float consumo,
    int *id_marca_out,
    int *id_modelo_out,
    char *marca_canonica, int tam_marca,
    char *modelo_canonico, int tam_modelo
);

/* Seleccion asistida desde consola para registrar o editar vehiculos */
int marcas_modelos_seleccionar_consola(
    sqlite3 *db,
    char *marca_out, int tam_marca,
    char *modelo_out, int tam_modelo,
    int *combustible_sugerido,
    int *transmision_sugerida,
    float *consumo_sugerido
);

/* Menu interactivo de consola del catalogo de marcas y modelos */
void marcas_modelos_menu_gestion(sqlite3 *db);

#endif
