#ifndef VALIDACIONES_H
#define VALIDACIONES_H

void limpiar_buffer(void);
void pausar_consola(void);
void limpiar_pantalla(void);

int leer_entero_rango(const char *mensaje, int min, int max);
float leer_flotante_rango(const char *mensaje, float min, float max);
void leer_cadena_segura(const char *mensaje, char *destino, int tam_max);
int leer_confirmacion(const char *mensaje);

#endif