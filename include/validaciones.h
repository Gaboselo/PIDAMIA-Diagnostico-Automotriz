#ifndef VALIDACIONES_H
#define VALIDACIONES_H

/* Modos ASCII para la funcion unificada leer() y texto_valido()
 *  1 = Solo numeros enteros (0..9 y '-' opcional al inicio)
 *  2 = Solo letras (A-Z, a-z, espacio, '-' y '.')
 *  3 = Solo S y N (mayus y minus)
 *  4 = Decimal positivo (0..9 y un solo '.')
 *  5 = Alfanumerico (letras, numeros, espacio, '-' y '.') -> modelos/placas
 *  6 = Texto libre / rutas (imprimibles sin '|', '<', '>', ':', '"', '?', '*')
 */
#define TIPO_ENTERO  1
#define TIPO_LETRAS  2
#define TIPO_SN      3
#define TIPO_DECIMAL 4
#define TIPO_ALFANUM 5
#define TIPO_TEXTO   6

void limpiar_buffer(void);
void pausar_consola(void);
void limpiar_pantalla(void);
void recortar_espacios(char *texto);

/* Validacion pura de texto segun modo ASCII (reutilizable en consola, CSV y SQLite) */
int texto_valido(const char *texto, int tipo);

/* Lectura tecla por tecla con conio.h en Windows (y respaldo fgets en Linux) */
void leer(char destino[], int max, int tipo, const char *mensaje);

/* Lectores de apoyo sobre leer() */
int leer_entero_rango(const char *mensaje, int min, int max);
float leer_flotante_rango(const char *mensaje, float min, float max);
void leer_cadena_segura(const char *mensaje, char *destino, int tam_max);
void leer_texto_tipo(const char *mensaje, char *destino, int tam_max, int tipo);
int leer_confirmacion(const char *mensaje);

#endif