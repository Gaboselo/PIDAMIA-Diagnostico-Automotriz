#include "datos_app.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

/* Almacenamiento temporal en arreglos paralelos para probar la interfaz
 * antes de conectar la capa SQLite de Samuel. */

/* Usuarios */
static int usr_count = 0;
static int usr_id[MAX_USUARIOS];
static char usr_usuario[MAX_USUARIOS][MAX_TEXTO_CORTO];
static char usr_clave[MAX_USUARIOS][MAX_TEXTO_CORTO];
static char usr_nombre[MAX_USUARIOS][MAX_TEXTO_CORTO];
static int usr_rol[MAX_USUARIOS];
static int id_cliente_demo = -1;
static int id_mecanico_demo = -1;

/* Vehiculos */
static int veh_count = 0;
static int veh_id[MAX_VEHICULOS];
static int veh_dueno[MAX_VEHICULOS];
static char veh_marca[MAX_VEHICULOS][MAX_TEXTO_CORTO];
static char veh_modelo[MAX_VEHICULOS][MAX_TEXTO_CORTO];
static int veh_anio[MAX_VEHICULOS];
static char veh_placa[MAX_VEHICULOS][MAX_PLACA];
static float veh_km[MAX_VEHICULOS];
static int veh_mant[MAX_VEHICULOS];
static float veh_consumo[MAX_VEHICULOS];
static int veh_trans[MAX_VEHICULOS];

/* Diagnosticos */
static int diag_count = 0;
static int diag_id[MAX_DIAGNOSTICOS];
static int diag_veh[MAX_DIAGNOSTICOS];
static char diag_fecha[MAX_DIAGNOSTICOS][MAX_FECHA];
static int diag_sint[MAX_DIAGNOSTICOS][NUM_SINTOMAS];
static float diag_probs[MAX_DIAGNOSTICOS][NUM_FALLAS];
static int diag_falla[MAX_DIAGNOSTICOS];
static float diag_prob[MAX_DIAGNOSTICOS];
static int diag_grav[MAX_DIAGNOSTICOS];
static float diag_cmin[MAX_DIAGNOSTICOS];
static float diag_cmax[MAX_DIAGNOSTICOS];
static char diag_rec[MAX_DIAGNOSTICOS][MAX_RECOMENDACION];
static char diag_nota[MAX_DIAGNOSTICOS][MAX_NOTA];
static int diag_estado[MAX_DIAGNOSTICOS];

static int iniciado = 0;

static void copiar_seguro(char *dst, const char *src, int max_len)
{
    if (dst == NULL || max_len <= 0)
    {
        return;
    }
    if (src == NULL)
    {
        dst[0] = '\0';
        return;
    }
    snprintf(dst, (size_t)max_len, "%s", src);
}

static void fecha_actual(char salida[MAX_FECHA])
{
    time_t ahora = time(NULL);
    const char *txt = ctime(&ahora);

    if (txt == NULL || strlen(txt) < 16)
    {
        copiar_seguro(salida, "0000-00-00", MAX_FECHA);
        return;
    }
    /* ctime: "Wed Dec 27 23:20:00 2026\n" -> "Dec 27 2026 23:20" */
    snprintf(
        salida,
        MAX_FECHA,
        "%.3s %.2s %.4s %.5s",
        txt + 4,
        txt + 8,
        txt + 20,
        txt + 11);
}

static int buscar_idx_vehiculo(int id_vehiculo)
{
    int i;
    for (i = 0; i < veh_count; i++)
    {
        if (veh_id[i] == id_vehiculo)
        {
            return i;
        }
    }
    return -1;
}

static int buscar_idx_diag(int id_diag)
{
    int i;
    for (i = 0; i < diag_count; i++)
    {
        if (diag_id[i] == id_diag)
        {
            return i;
        }
    }
    return -1;
}

void datos_normalizar_placa(const char *entrada, char salida[MAX_PLACA])
{
    int i = 0;
    int j = 0;
    unsigned char c;

    if (salida == NULL)
    {
        return;
    }
    salida[0] = '\0';
    if (entrada == NULL)
    {
        return;
    }

    while (entrada[i] != '\0' && j < MAX_PLACA - 1)
    {
        c = (unsigned char)entrada[i];
        if (c != ' ' && c != '-' && c != '\t')
        {
            salida[j] = (char)toupper(c);
            j++;
        }
        i++;
    }
    salida[j] = '\0';
}

int datos_inicializar(void)
{
    int id_v1, id_v2, id_v3;

    if (iniciado)
    {
        return DATOS_OK;
    }

    usr_count = 0;
    veh_count = 0;
    diag_count = 0;
    iniciado = 1;

    /* Perfiles de prueba */
    datos_registrar_usuario("cliente", "1234", "Cliente Demo", ROL_CLIENTE, &id_cliente_demo);
    datos_registrar_usuario("mecanico", "1234", "Mecanico Demo", ROL_MECANICO, &id_mecanico_demo);

    /* Vehiculos de ejemplo */
    datos_agregar_vehiculo(
        id_cliente_demo, "Toyota", "Corolla", 2016, "ABC-123",
        165000.0f, 0, 9.2f, TRANS_AUTOMATICO, &id_v1);
    datos_agregar_vehiculo(
        id_cliente_demo, "Ford", "Fiesta", 2012, "XYZ-789",
        98000.0f, 1, 12.0f, TRANS_MANUAL, &id_v2);
    datos_agregar_vehiculo(
        id_mecanico_demo, "Chevrolet", "Aveo", 2009, "MCN-404",
        205000.0f, 0, 8.5f, TRANS_MANUAL, &id_v3);

    return DATOS_OK;
}

void datos_cerrar(void)
{
    iniciado = 0;
}

int datos_login(
    const char *usuario,
    const char *clave,
    int *id_usuario,
    int *rol,
    char nombre[MAX_TEXTO_CORTO])
{
    int i;

    if (usuario == NULL || clave == NULL || usuario[0] == '\0')
    {
        return DATOS_ERR_PARAM;
    }

    for (i = 0; i < usr_count; i++)
    {
        if (strcmp(usr_usuario[i], usuario) == 0 && strcmp(usr_clave[i], clave) == 0)
        {
            if (id_usuario != NULL)
            {
                *id_usuario = usr_id[i];
            }
            if (rol != NULL)
            {
                *rol = usr_rol[i];
            }
            if (nombre != NULL)
            {
                copiar_seguro(nombre, usr_nombre[i], MAX_TEXTO_CORTO);
            }
            return DATOS_OK;
        }
    }

    return DATOS_ERR_NO_ENCONTRADO;
}

int datos_registrar_usuario(
    const char *usuario,
    const char *clave,
    const char *nombre,
    int rol,
    int *id_nuevo)
{
    int i;
    int idx;

    if (usuario == NULL || clave == NULL || nombre == NULL)
    {
        return DATOS_ERR_PARAM;
    }
    if (usuario[0] == '\0' || clave[0] == '\0' || nombre[0] == '\0')
    {
        return DATOS_ERR_PARAM;
    }
    if (rol != ROL_CLIENTE && rol != ROL_MECANICO)
    {
        return DATOS_ERR_PARAM;
    }
    if (usr_count >= MAX_USUARIOS)
    {
        return DATOS_ERR_LLENO;
    }

    for (i = 0; i < usr_count; i++)
    {
        if (strcmp(usr_usuario[i], usuario) == 0)
        {
            return DATOS_ERR_DUPLICADO;
        }
    }

    idx = usr_count;
    usr_id[idx] = idx + 1;
    copiar_seguro(usr_usuario[idx], usuario, MAX_TEXTO_CORTO);
    copiar_seguro(usr_clave[idx], clave, MAX_TEXTO_CORTO);
    copiar_seguro(usr_nombre[idx], nombre, MAX_TEXTO_CORTO);
    usr_rol[idx] = rol;
    usr_count++;

    if (id_nuevo != NULL)
    {
        *id_nuevo = usr_id[idx];
    }
    return DATOS_OK;
}

int datos_obtener_usuario_nombre(int id_usuario, char salida[MAX_TEXTO_CORTO])
{
    int i;
    if (salida == NULL)
    {
        return DATOS_ERR_PARAM;
    }
    for (i = 0; i < usr_count; i++)
    {
        if (usr_id[i] == id_usuario)
        {
            copiar_seguro(salida, usr_nombre[i], MAX_TEXTO_CORTO);
            return DATOS_OK;
        }
    }
    copiar_seguro(salida, "Desconocido", MAX_TEXTO_CORTO);
    return DATOS_ERR_NO_ENCONTRADO;
}

int datos_obtener_id_cliente_demo(void)
{
    return id_cliente_demo;
}

int datos_obtener_id_mecanico_demo(void)
{
    return id_mecanico_demo;
}

int datos_existe_placa(const char *placa)
{
    char norm[MAX_PLACA];
    int i;

    datos_normalizar_placa(placa, norm);
    if (norm[0] == '\0')
    {
        return 0;
    }

    for (i = 0; i < veh_count; i++)
    {
        if (strcmp(veh_placa[i], norm) == 0)
        {
            return 1;
        }
    }
    return 0;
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
    int *id_nuevo)
{
    char norm[MAX_PLACA];
    int idx;

    if (marca == NULL || modelo == NULL || placa == NULL)
    {
        return DATOS_ERR_PARAM;
    }
    if (marca[0] == '\0' || modelo[0] == '\0' || id_dueno <= 0)
    {
        return DATOS_ERR_PARAM;
    }
    if (anio < 1950 || anio > 2030 || kilometraje < 0.0f || consumo <= 0.0f)
    {
        return DATOS_ERR_PARAM;
    }
    if (mant_al_dia != 0 && mant_al_dia != 1)
    {
        return DATOS_ERR_PARAM;
    }
    if (transmision != TRANS_MANUAL && transmision != TRANS_AUTOMATICO)
    {
        return DATOS_ERR_PARAM;
    }

    datos_normalizar_placa(placa, norm);
    if (norm[0] == '\0')
    {
        return DATOS_ERR_PARAM;
    }
    if (datos_existe_placa(norm))
    {
        return DATOS_ERR_DUPLICADO;
    }
    if (veh_count >= MAX_VEHICULOS)
    {
        return DATOS_ERR_LLENO;
    }

    idx = veh_count;
    veh_id[idx] = idx + 1;
    veh_dueno[idx] = id_dueno;
    copiar_seguro(veh_marca[idx], marca, MAX_TEXTO_CORTO);
    copiar_seguro(veh_modelo[idx], modelo, MAX_TEXTO_CORTO);
    veh_anio[idx] = anio;
    copiar_seguro(veh_placa[idx], norm, MAX_PLACA);
    veh_km[idx] = kilometraje;
    veh_mant[idx] = mant_al_dia;
    veh_consumo[idx] = consumo;
    veh_trans[idx] = transmision;
    veh_count++;

    if (id_nuevo != NULL)
    {
        *id_nuevo = veh_id[idx];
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
    int *transmision)
{
    int idx = buscar_idx_vehiculo(id_vehiculo);
    if (idx < 0)
    {
        return DATOS_ERR_NO_ENCONTRADO;
    }

    if (id_dueno != NULL)
    {
        *id_dueno = veh_dueno[idx];
    }
    if (marca != NULL)
    {
        copiar_seguro(marca, veh_marca[idx], MAX_TEXTO_CORTO);
    }
    if (modelo != NULL)
    {
        copiar_seguro(modelo, veh_modelo[idx], MAX_TEXTO_CORTO);
    }
    if (anio != NULL)
    {
        *anio = veh_anio[idx];
    }
    if (placa != NULL)
    {
        copiar_seguro(placa, veh_placa[idx], MAX_PLACA);
    }
    if (kilometraje != NULL)
    {
        *kilometraje = veh_km[idx];
    }
    if (mant_al_dia != NULL)
    {
        *mant_al_dia = veh_mant[idx];
    }
    if (consumo != NULL)
    {
        *consumo = veh_consumo[idx];
    }
    if (transmision != NULL)
    {
        *transmision = veh_trans[idx];
    }
    return DATOS_OK;
}

int datos_actualizar_vehiculo_uso(
    int id_vehiculo,
    float kilometraje,
    int mant_al_dia,
    float consumo)
{
    int idx = buscar_idx_vehiculo(id_vehiculo);
    if (idx < 0)
    {
        return DATOS_ERR_NO_ENCONTRADO;
    }
    if (kilometraje < 0.0f || consumo <= 0.0f)
    {
        return DATOS_ERR_PARAM;
    }
    if (mant_al_dia != 0 && mant_al_dia != 1)
    {
        return DATOS_ERR_PARAM;
    }

    veh_km[idx] = kilometraje;
    veh_mant[idx] = mant_al_dia;
    veh_consumo[idx] = consumo;
    return DATOS_OK;
}

int datos_listar_vehiculos_dueno(int id_dueno, int ids_salida[], int max_salida)
{
    int i;
    int n = 0;

    if (ids_salida == NULL || max_salida <= 0)
    {
        return 0;
    }

    for (i = 0; i < veh_count && n < max_salida; i++)
    {
        if (veh_dueno[i] == id_dueno)
        {
            ids_salida[n] = veh_id[i];
            n++;
        }
    }
    return n;
}

int datos_listar_todos_vehiculos(int ids_salida[], int max_salida)
{
    int i;
    int n = 0;

    if (ids_salida == NULL || max_salida <= 0)
    {
        return 0;
    }

    for (i = 0; i < veh_count && n < max_salida; i++)
    {
        ids_salida[n] = veh_id[i];
        n++;
    }
    return n;
}

int datos_eliminar_vehiculo(int id_vehiculo)
{
    int idx = buscar_idx_vehiculo(id_vehiculo);
    int i, j, k;

    if (idx < 0)
    {
        return DATOS_ERR_NO_ENCONTRADO;
    }

    /* Eliminar vehiculo desplazando los arreglos paralelos */
    for (i = idx; i < veh_count - 1; i++)
    {
        veh_id[i] = veh_id[i + 1];
        veh_dueno[i] = veh_dueno[i + 1];
        copiar_seguro(veh_marca[i], veh_marca[i + 1], MAX_TEXTO_CORTO);
        copiar_seguro(veh_modelo[i], veh_modelo[i + 1], MAX_TEXTO_CORTO);
        veh_anio[i] = veh_anio[i + 1];
        copiar_seguro(veh_placa[i], veh_placa[i + 1], MAX_PLACA);
        veh_km[i] = veh_km[i + 1];
        veh_mant[i] = veh_mant[i + 1];
        veh_consumo[i] = veh_consumo[i + 1];
        veh_trans[i] = veh_trans[i + 1];
    }
    veh_count--;

    /* Eliminar diagnosticos asociados a ese vehiculo */
    i = 0;
    while (i < diag_count)
    {
        if (diag_veh[i] == id_vehiculo)
        {
            for (j = i; j < diag_count - 1; j++)
            {
                diag_id[j] = diag_id[j + 1];
                diag_veh[j] = diag_veh[j + 1];
                copiar_seguro(diag_fecha[j], diag_fecha[j + 1], MAX_FECHA);
                for (k = 0; k < NUM_SINTOMAS; k++)
                {
                    diag_sint[j][k] = diag_sint[j + 1][k];
                }
                for (k = 0; k < NUM_FALLAS; k++)
                {
                    diag_probs[j][k] = diag_probs[j + 1][k];
                }
                diag_falla[j] = diag_falla[j + 1];
                diag_prob[j] = diag_prob[j + 1];
                diag_grav[j] = diag_grav[j + 1];
                diag_cmin[j] = diag_cmin[j + 1];
                diag_cmax[j] = diag_cmax[j + 1];
                copiar_seguro(diag_rec[j], diag_rec[j + 1], MAX_RECOMENDACION);
                copiar_seguro(diag_nota[j], diag_nota[j + 1], MAX_NOTA);
                diag_estado[j] = diag_estado[j + 1];
            }
            diag_count--;
        }
        else
        {
            i++;
        }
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
    int *id_nuevo)
{
    int i;
    int idx;

    if (buscar_idx_vehiculo(id_vehiculo) < 0)
    {
        return DATOS_ERR_NO_ENCONTRADO;
    }
    if (sintomas == NULL || prob_fallas == NULL || recomendacion == NULL)
    {
        return DATOS_ERR_PARAM;
    }
    if (diag_count >= MAX_DIAGNOSTICOS)
    {
        return DATOS_ERR_LLENO;
    }

    idx = diag_count;
    diag_id[idx] = idx + 1;
    diag_veh[idx] = id_vehiculo;
    fecha_actual(diag_fecha[idx]);

    for (i = 0; i < NUM_SINTOMAS; i++)
    {
        diag_sint[idx][i] = sintomas[i];
    }
    for (i = 0; i < NUM_FALLAS; i++)
    {
        diag_probs[idx][i] = prob_fallas[i];
    }

    diag_falla[idx] = falla_principal;
    diag_prob[idx] = prob_principal;
    diag_grav[idx] = gravedad;
    diag_cmin[idx] = costo_min;
    diag_cmax[idx] = costo_max;
    copiar_seguro(diag_rec[idx], recomendacion, MAX_RECOMENDACION);
    copiar_seguro(diag_nota[idx], nota, MAX_NOTA);
    diag_estado[idx] = EST_PENDIENTE;
    diag_count++;

    if (id_nuevo != NULL)
    {
        *id_nuevo = diag_id[idx];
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
    int *estado)
{
    int i;
    int idx = -1;

    for (i = diag_count - 1; i >= 0; i--)
    {
        if (diag_veh[i] == id_vehiculo)
        {
            idx = i;
            break;
        }
    }

    if (idx < 0)
    {
        return DATOS_ERR_NO_ENCONTRADO;
    }

    if (id_diag != NULL)
    {
        *id_diag = diag_id[idx];
    }
    if (fecha != NULL)
    {
        copiar_seguro(fecha, diag_fecha[idx], MAX_FECHA);
    }
    if (sintomas != NULL)
    {
        for (i = 0; i < NUM_SINTOMAS; i++)
        {
            sintomas[i] = diag_sint[idx][i];
        }
    }
    if (prob_fallas != NULL)
    {
        for (i = 0; i < NUM_FALLAS; i++)
        {
            prob_fallas[i] = diag_probs[idx][i];
        }
    }
    if (falla_principal != NULL)
    {
        *falla_principal = diag_falla[idx];
    }
    if (prob_principal != NULL)
    {
        *prob_principal = diag_prob[idx];
    }
    if (gravedad != NULL)
    {
        *gravedad = diag_grav[idx];
    }
    if (costo_min != NULL)
    {
        *costo_min = diag_cmin[idx];
    }
    if (costo_max != NULL)
    {
        *costo_max = diag_cmax[idx];
    }
    if (recomendacion != NULL)
    {
        copiar_seguro(recomendacion, diag_rec[idx], MAX_RECOMENDACION);
    }
    if (nota != NULL)
    {
        copiar_seguro(nota, diag_nota[idx], MAX_NOTA);
    }
    if (estado != NULL)
    {
        *estado = diag_estado[idx];
    }

    return DATOS_OK;
}

int datos_listar_diagnosticos_vehiculo(int id_vehiculo, int ids_salida[], int max_salida)
{
    int i;
    int n = 0;

    if (ids_salida == NULL || max_salida <= 0)
    {
        return 0;
    }

    for (i = diag_count - 1; i >= 0 && n < max_salida; i--)
    {
        if (diag_veh[i] == id_vehiculo)
        {
            ids_salida[n] = diag_id[i];
            n++;
        }
    }
    return n;
}

int datos_cambiar_estado_diagnostico(int id_diag, int nuevo_estado)
{
    int idx = buscar_idx_diag(id_diag);
    if (idx < 0)
    {
        return DATOS_ERR_NO_ENCONTRADO;
    }
    if (nuevo_estado != EST_PENDIENTE && nuevo_estado != EST_EN_REVISION && nuevo_estado != EST_REPARADO)
    {
        return DATOS_ERR_PARAM;
    }

    diag_estado[idx] = nuevo_estado;
    return DATOS_OK;
}

const char *datos_nombre_estado(int estado)
{
    switch (estado)
    {
    case EST_PENDIENTE:
        return "Pendiente";
    case EST_EN_REVISION:
        return "En revision";
    case EST_REPARADO:
        return "Reparado";
    default:
        return "Desconocido";
    }
}
