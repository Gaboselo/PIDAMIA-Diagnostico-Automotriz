#ifndef RECOMENDACIONES_H
#define RECOMENDACIONES_H

#include "constante.h"

/* Modulo 10: nombres, gravedad, costos (USD) y recomendaciones */

const char *rec_nombre_falla(int falla_id);
const char *rec_nombre_sintoma(int sintoma_id);
int rec_gravedad_base(int falla_id);
const char *rec_nombre_gravedad(int gravedad);
float rec_costo_min_usd(int falla_id);
float rec_costo_max_usd(int falla_id);
float rec_mano_obra_min_usd(int falla_id);
float rec_mano_obra_max_usd(int falla_id);
float rec_horas_estimadas(int falla_id);
float rec_ajustar_costo_anio(float costo, int anio_vehiculo);
const char *rec_texto_base(int falla_id);
const char *rec_texto_mecanico(int falla_id);
const char *rec_accion_emergencia(int falla_id);

int rec_evaluar_gravedad(int falla_id, float prob, float km, int mant_al_dia);
int rec_generar_mensaje(int falla_id, int gravedad, float prob, char salida[MAX_RECOMENDACION]);

#endif
