#ifndef DATOS_APP_H
#define DATOS_APP_H

#include "constante.h"

/* Roles de usuario */
#define ROL_CLIENTE 1
#define ROL_MECANICO 2

/* Estados de diagnostico */
#define EST_PENDIENTE 0
#define EST_EN_REVISION 1
#define EST_REPARADO 2

/* Tipo de transmision */
#define TRANS_MANUAL 0
#define TRANS_AUTOMATICO 1

/* Codigos de retorno */
#define DATOS_OK 0
#define DATOS_ERR_PARAM -1
#define DATOS_ERR_DUPLICADO -2
#define DATOS_ERR_NO_ENCONTRADO -3
#define DATOS_ERR_LLENO -4

/* Capacidades base en memoria */
#define MAX_USUARIOS 50
#define MAX_VEHICULOS 100
#define MAX_DIAGNOSTICOS 200
#define MAX_PLACA 16
#define MAX_FECHA 20
#define MAX_NOTA 160
#define MAX_RUTA 256
#define MAX_TOP_STATS 5

/* Inicializacion y cierre de la capa de datos */
int datos_inicializar(void);
int datos_inicializar_con_ruta(const char *ruta_db);
void datos_cerrar(void);

/* Normaliza placa (mayusculas, sin espacios ni guiones) */
void datos_normalizar_placa(const char *entrada, char salida[MAX_PLACA]);

/* Usuarios */
int datos_login(
    const char *usuario,
    const char *clave,
    int *id_usuario,
    int *rol,
    char nombre[MAX_TEXTO_CORTO]);

int datos_registrar_usuario(
    const char *usuario,
    const char *clave,
    const char *nombre,
    int rol,
    int *id_nuevo);

int datos_obtener_usuario_nombre(int id_usuario, char salida[MAX_TEXTO_CORTO]);
int datos_obtener_id_cliente_demo(void);
int datos_obtener_id_mecanico_demo(void);

/* Vehiculos */
int datos_existe_placa(const char *placa);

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
    int *id_nuevo);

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
    int *transmision);

int datos_actualizar_vehiculo_uso(
    int id_vehiculo,
    float kilometraje,
    int mant_al_dia,
    float consumo);

int datos_listar_vehiculos_dueno(int id_dueno, int ids_salida[], int max_salida);
int datos_listar_todos_vehiculos(int ids_salida[], int max_salida);
int datos_eliminar_vehiculo(int id_vehiculo);

/* Diagnosticos */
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
    int *id_nuevo);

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
    int *estado);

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
    int *estado);

int datos_listar_diagnosticos_vehiculo(int id_vehiculo, int ids_salida[], int max_salida);
int datos_cambiar_estado_diagnostico(int id_diag, int nuevo_estado);
const char *datos_nombre_estado(int estado);

/* Catalogo global de marcas y modelos */
int datos_buscar_marcas(
    const char *filtro,
    int ids_salida[],
    char nombres_salida[][MAX_TEXTO_CORTO],
    int max_salida);

int datos_buscar_modelos(
    int id_marca,
    const char *filtro,
    char modelos_salida[][MAX_TEXTO_CORTO],
    int anios_ini[],
    int anios_fin[],
    int transmisiones[],
    float consumos[],
    int max_salida);

/* Resumen estadistico para panel del Mecanico (tipos primitivos y arreglos paralelos) */
int datos_obtener_resumen_estadistico(
    int *total_vehiculos_activos,
    int *total_diagnosticos,
    float *prom_km,
    float *prom_consumo,
    float *prom_costo_medio,
    float *prom_gravedad,
    float *prom_probabilidad);

int datos_top_fallas_frecuentes(
    int ids_fallas[],
    int conteos[],
    float porcentajes[],
    int max_salida);

int datos_top_marcas_incidencias(
    char marcas[][MAX_TEXTO_CORTO],
    int conteos[],
    float porcentajes[],
    float costo_prom_usd[],
    int max_salida);

/* Exportacion de reportes con un clic desde la UI */
int datos_exportar_reporte_tecnico_txt(int id_diag, char ruta_out[MAX_RUTA]);
int datos_exportar_reporte_tecnico_csv(int id_diag, char ruta_out[MAX_RUTA]);
int datos_exportar_reporte_estadistico_txt(char ruta_out[MAX_RUTA]);
int datos_exportar_reporte_estadistico_csv(char ruta_out[MAX_RUTA]);

/* Respaldo y restauracion rapida de la base de datos */
int datos_crear_respaldo(char ruta_out[MAX_RUTA]);
int datos_restaurar_respaldo(const char *ruta_respaldo);

#endif
