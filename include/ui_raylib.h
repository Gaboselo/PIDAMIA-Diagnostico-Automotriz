#ifndef UI_RAYLIB_H
#define UI_RAYLIB_H

/* Paleta de colores en formato 0xRRGGBBAA */
#define UI_COL_FONDO 0xF1F5F9FF
#define UI_COL_TARJETA 0xFFFFFFFF
#define UI_COL_BORDE 0xCBD5E1FF
#define UI_COL_HEADER 0x0F172AFF
#define UI_COL_TEXTO 0x0F172AFF
#define UI_COL_SUBTEXTO 0x475569FF
#define UI_COL_BLANCO 0xFFFFFFFF

#define UI_COL_PRIMARIO 0x1D4ED8FF
#define UI_COL_PRIMARIO_H 0x1E40AFFF
#define UI_COL_SECUNDARIO 0x334155FF
#define UI_COL_SECUNDARIO_H 0x1E293BFF
#define UI_COL_CLARO 0xE2E8F0FF
#define UI_COL_CLARO_H 0xCBD5E1FF

#define UI_COL_VERDE 0x15803DFF
#define UI_COL_VERDE_H 0x166534FF
#define UI_COL_AMARILLO 0xB45309FF
#define UI_COL_NARANJA 0xC2410CFF
#define UI_COL_ROJO 0xB91C1CFF
#define UI_COL_ROJO_H 0x991B1BFF

#define UI_COL_THOR 0x78CBE4FF
#define UI_COL_THOR_OSCURO 0x1F81AEFF
#define UI_COL_THOR_OSCURO_H 0x176990FF

void ui_iniciar_fuente(void);
void ui_liberar_fuente(void);
void ui_iniciar_logo(void);
void ui_liberar_logo(void);
void ui_dibujar_logo(int x, int y, int tam);
void ui_texto(int x, int y, const char *texto, int tam_fuente, unsigned int color);
int ui_medir_texto(const char *texto, int tam_fuente);

int ui_mouse_en(int x, int y, int w, int h);
void ui_panel(int x, int y, int w, int h, unsigned int fondo, unsigned int borde);

int ui_boton(
    int x,
    int y,
    int w,
    int h,
    const char *texto,
    unsigned int fondo,
    unsigned int fondo_hover,
    unsigned int color_texto,
    int tam_fuente);

int ui_checkbox(
    int x,
    int y,
    int tam,
    const char *etiqueta,
    int *marcado,
    int tam_fuente);

int ui_campo_texto(
    int x,
    int y,
    int w,
    int h,
    const char *etiqueta,
    char *buffer,
    int max_len,
    int id_campo,
    int *campo_activo,
    int modo_clave,
    int solo_numero);

void ui_barra_progreso(
    int x,
    int y,
    int w,
    int h,
    float valor,
    unsigned int color_relleno,
    unsigned int color_fondo);

void ui_badge(
    int x,
    int y,
    int w,
    int h,
    const char *texto,
    unsigned int fondo,
    unsigned int color_texto,
    int tam_fuente);

int ui_texto_multilinea(
    int x,
    int y,
    int max_w,
    const char *texto,
    int tam_fuente,
    unsigned int color);

unsigned int ui_color_gravedad(int gravedad);
unsigned int ui_color_estado(int estado);

void ui_encabezado(
    int ancho_ventana,
    const char *titulo,
    const char *subtitulo,
    const char *usuario,
    const char *rol_texto);

#endif
