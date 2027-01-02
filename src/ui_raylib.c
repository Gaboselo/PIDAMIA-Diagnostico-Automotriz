#include "ui_raylib.h"
#include "constante.h"
#include "datos_app.h"
#include "raylib.h"
#include <string.h>

static Font fuente_ui;
static int fuente_cargada = 0;
static Texture2D logo_thor;
static int logo_cargado = 0;

void ui_iniciar_logo(void)
{
    if (logo_cargado)
    {
        return;
    }

    if (FileExists("assets/logo_thor.png"))
    {
        logo_thor = LoadTexture("assets/logo_thor.png");
        if (IsTextureValid(logo_thor))
        {
            SetTextureFilter(logo_thor, TEXTURE_FILTER_BILINEAR);
            logo_cargado = 1;
        }
    }
}

void ui_liberar_logo(void)
{
    if (logo_cargado)
    {
        UnloadTexture(logo_thor);
        logo_cargado = 0;
    }
}

void ui_dibujar_logo(int x, int y, int tam)
{
    Rectangle src;
    Rectangle dst;
    Vector2 origen;

    if (!logo_cargado)
    {
        return;
    }

    src.x = 0.0f;
    src.y = 0.0f;
    src.width = (float)logo_thor.width;
    src.height = (float)logo_thor.height;

    dst.x = (float)x;
    dst.y = (float)y;
    dst.width = (float)tam;
    dst.height = (float)tam;

    origen.x = 0.0f;
    origen.y = 0.0f;

    DrawTexturePro(logo_thor, src, dst, origen, 0.0f, WHITE);
}

void ui_iniciar_fuente(void)
{
    if (fuente_cargada)
    {
        return;
    }

    if (FileExists("C:\\Windows\\Fonts\\segoeui.ttf"))
    {
        fuente_ui = LoadFontEx("C:\\Windows\\Fonts\\segoeui.ttf", 48, NULL, 0);
        if (fuente_ui.texture.id > 0)
        {
            SetTextureFilter(fuente_ui.texture, TEXTURE_FILTER_BILINEAR);
            fuente_cargada = 1;
            return;
        }
    }

    if (FileExists("C:\\Windows\\Fonts\\arial.ttf"))
    {
        fuente_ui = LoadFontEx("C:\\Windows\\Fonts\\arial.ttf", 48, NULL, 0);
        if (fuente_ui.texture.id > 0)
        {
            SetTextureFilter(fuente_ui.texture, TEXTURE_FILTER_BILINEAR);
            fuente_cargada = 1;
            return;
        }
    }
}

void ui_liberar_fuente(void)
{
    if (fuente_cargada)
    {
        UnloadFont(fuente_ui);
        fuente_cargada = 0;
    }
}

void ui_texto(int x, int y, const char *texto, int tam_fuente, unsigned int color)
{
    Vector2 pos;

    if (texto == NULL)
    {
        return;
    }

    if (fuente_cargada)
    {
        pos.x = (float)x;
        pos.y = (float)y;
        DrawTextEx(fuente_ui, texto, pos, (float)tam_fuente, 0.5f, GetColor(color));
    }
    else
    {
        DrawText(texto, x, y, tam_fuente, GetColor(color));
    }
}

int ui_medir_texto(const char *texto, int tam_fuente)
{
    Vector2 med;

    if (texto == NULL)
    {
        return 0;
    }

    if (fuente_cargada)
    {
        med = MeasureTextEx(fuente_ui, texto, (float)tam_fuente, 0.5f);
        return (int)(med.x + 0.5f);
    }
    return MeasureText(texto, tam_fuente);
}

int ui_mouse_en(int x, int y, int w, int h)
{
    int mx = GetMouseX();
    int my = GetMouseY();

    if (mx >= x && mx <= x + w && my >= y && my <= y + h)
    {
        return 1;
    }
    return 0;
}

void ui_panel(int x, int y, int w, int h, unsigned int fondo, unsigned int borde)
{
    DrawRectangle(x, y, w, h, GetColor(fondo));
    DrawRectangleLines(x, y, w, h, GetColor(borde));
}

int ui_boton(
    int x,
    int y,
    int w,
    int h,
    const char *texto,
    unsigned int fondo,
    unsigned int fondo_hover,
    unsigned int color_texto,
    int tam_fuente)
{
    int hover = ui_mouse_en(x, y, w, h);
    unsigned int col = fondo;
    int tw;
    int tx;
    int ty;

    if (hover)
    {
        col = fondo_hover;
    }

    DrawRectangle(x, y, w, h, GetColor(col));
    DrawRectangleLines(x, y, w, h, GetColor(0x00000022));

    if (texto != NULL)
    {
        tw = ui_medir_texto(texto, tam_fuente);
        tx = x + (w - tw) / 2;
        ty = y + (h - tam_fuente) / 2;
        ui_texto(tx, ty, texto, tam_fuente, color_texto);
    }

    if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        return 1;
    }
    return 0;
}

int ui_checkbox(
    int x,
    int y,
    int tam,
    const char *etiqueta,
    int *marcado,
    int tam_fuente)
{
    int tw = 0;
    int hover;
    int cambio = 0;

    if (marcado == NULL)
    {
        return 0;
    }

    if (etiqueta != NULL)
    {
        tw = ui_medir_texto(etiqueta, tam_fuente);
    }

    hover = ui_mouse_en(x, y, tam + 10 + tw, tam);
    if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        if (*marcado)
        {
            *marcado = 0;
        }
        else
        {
            *marcado = 1;
        }
        cambio = 1;
    }

    if (*marcado)
    {
        DrawRectangle(x, y, tam, tam, GetColor(UI_COL_PRIMARIO));
        DrawRectangleLines(x, y, tam, tam, GetColor(UI_COL_PRIMARIO_H));
        DrawRectangle(x + 4, y + 4, tam - 8, tam - 8, GetColor(UI_COL_BLANCO));
    }
    else
    {
        if (hover)
        {
            DrawRectangle(x, y, tam, tam, GetColor(UI_COL_CLARO));
        }
        else
        {
            DrawRectangle(x, y, tam, tam, GetColor(UI_COL_BLANCO));
        }
        DrawRectangleLines(x, y, tam, tam, GetColor(UI_COL_SUBTEXTO));
    }

    if (etiqueta != NULL)
    {
        ui_texto(x + tam + 8, y + (tam - tam_fuente) / 2, etiqueta, tam_fuente, UI_COL_TEXTO);
    }

    return cambio;
}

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
    int solo_numero)
{
    int activo = 0;
    int len;
    int tecla;
    int i;
    int tiene_punto = 0;
    int cambio = 0;
    char visible[MAX_NOTA + 4];
    int n_vis;
    unsigned int borde = UI_COL_BORDE;

    if (buffer == NULL || max_len <= 1 || campo_activo == NULL)
    {
        return 0;
    }

    if (etiqueta != NULL)
    {
        ui_texto(x, y - 22, etiqueta, 17, UI_COL_SUBTEXTO);
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        if (ui_mouse_en(x, y, w, h))
        {
            *campo_activo = id_campo;
        }
    }

    if (*campo_activo == id_campo)
    {
        activo = 1;
        borde = UI_COL_PRIMARIO;
    }

    len = (int)strlen(buffer);

    if (activo)
    {
        tecla = GetCharPressed();
        while (tecla > 0)
        {
            int valido = 0;
            if (solo_numero)
            {
                if (tecla >= '0' && tecla <= '9')
                {
                    valido = 1;
                }
                else
                {
                    if (tecla == '.')
                    {
                        tiene_punto = 0;
                        for (i = 0; i < len; i++)
                        {
                            if (buffer[i] == '.')
                            {
                                tiene_punto = 1;
                            }
                        }
                        if (!tiene_punto)
                        {
                            valido = 1;
                        }
                    }
                }
            }
            else
            {
                if (tecla >= 32 && tecla <= 126)
                {
                    valido = 1;
                }
            }

            if (valido && len < max_len - 1)
            {
                buffer[len] = (char)tecla;
                len++;
                buffer[len] = '\0';
                cambio = 1;
            }
            tecla = GetCharPressed();
        }

        if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && len > 0)
        {
            len--;
            buffer[len] = '\0';
            cambio = 1;
        }
    }

    DrawRectangle(x, y, w, h, GetColor(UI_COL_BLANCO));
    DrawRectangleLines(x, y, w, h, GetColor(borde));

    n_vis = len;
    if (n_vis > MAX_NOTA)
    {
        n_vis = MAX_NOTA;
    }

    if (modo_clave)
    {
        for (i = 0; i < n_vis; i++)
        {
            visible[i] = '*';
        }
        visible[n_vis] = '\0';
    }
    else
    {
        memcpy(visible, buffer, (size_t)n_vis);
        visible[n_vis] = '\0';
    }

    if (activo && ((int)(GetTime() * 2.0) % 2 == 0) && n_vis < MAX_NOTA + 2)
    {
        visible[n_vis] = '|';
        visible[n_vis + 1] = '\0';
    }

    ui_texto(x + 10, y + (h - 20) / 2, visible, 20, UI_COL_TEXTO);
    return cambio;
}

void ui_barra_progreso(
    int x,
    int y,
    int w,
    int h,
    float valor,
    unsigned int color_relleno,
    unsigned int color_fondo)
{
    int relleno_w;

    if (valor < 0.0f)
    {
        valor = 0.0f;
    }
    if (valor > 1.0f)
    {
        valor = 1.0f;
    }

    relleno_w = (int)((float)w * valor + 0.5f);
    DrawRectangle(x, y, w, h, GetColor(color_fondo));
    if (relleno_w > 0)
    {
        DrawRectangle(x, y, relleno_w, h, GetColor(color_relleno));
    }
    DrawRectangleLines(x, y, w, h, GetColor(UI_COL_BORDE));
}

void ui_badge(
    int x,
    int y,
    int w,
    int h,
    const char *texto,
    unsigned int fondo,
    unsigned int color_texto,
    int tam_fuente)
{
    int tw;

    DrawRectangle(x, y, w, h, GetColor(fondo));
    if (texto != NULL)
    {
        tw = ui_medir_texto(texto, tam_fuente);
        ui_texto(x + (w - tw) / 2, y + (h - tam_fuente) / 2, texto, tam_fuente, color_texto);
    }
}

int ui_texto_multilinea(
    int x,
    int y,
    int max_w,
    const char *texto,
    int tam_fuente,
    unsigned int color)
{
    char linea[512];
    char palabra[128];
    char prueba[512];
    int i = 0;
    int p;
    int cy = y;
    int salto = tam_fuente + 5;

    if (texto == NULL || texto[0] == '\0')
    {
        return cy;
    }

    linea[0] = '\0';

    while (texto[i] != '\0')
    {
        while (texto[i] == ' ')
        {
            i++;
        }
        p = 0;
        while (texto[i] != '\0' && texto[i] != ' ' && texto[i] != '\n' && p < 127)
        {
            palabra[p] = texto[i];
            p++;
            i++;
        }
        palabra[p] = '\0';

        if (p > 0)
        {
            if (linea[0] == '\0')
            {
                strcpy(prueba, palabra);
            }
            else
            {
                strcpy(prueba, linea);
                if (strlen(prueba) + 1 + strlen(palabra) < sizeof(prueba) - 1)
                {
                    strcat(prueba, " ");
                    strcat(prueba, palabra);
                }
            }

            if (ui_medir_texto(prueba, tam_fuente) > max_w && linea[0] != '\0')
            {
                ui_texto(x, cy, linea, tam_fuente, color);
                cy += salto;
                strcpy(linea, palabra);
            }
            else
            {
                strcpy(linea, prueba);
            }
        }

        if (texto[i] == '\n')
        {
            if (linea[0] != '\0')
            {
                ui_texto(x, cy, linea, tam_fuente, color);
                cy += salto;
                linea[0] = '\0';
            }
            i++;
        }
    }

    if (linea[0] != '\0')
    {
        ui_texto(x, cy, linea, tam_fuente, color);
        cy += salto;
    }

    return cy;
}

unsigned int ui_color_gravedad(int gravedad)
{
    switch (gravedad)
    {
    case GRAVEDAD_BAJA:
        return UI_COL_VERDE;
    case GRAVEDAD_MEDIA:
        return UI_COL_AMARILLO;
    case GRAVEDAD_ALTA:
        return UI_COL_NARANJA;
    case GRAVEDAD_CRITICA:
        return UI_COL_ROJO;
    default:
        return UI_COL_SECUNDARIO;
    }
}

unsigned int ui_color_estado(int estado)
{
    switch (estado)
    {
    case EST_PENDIENTE:
        return UI_COL_AMARILLO;
    case EST_EN_REVISION:
        return UI_COL_PRIMARIO;
    case EST_REPARADO:
        return UI_COL_VERDE;
    default:
        return UI_COL_SECUNDARIO;
    }
}

void ui_encabezado(
    int ancho_ventana,
    const char *titulo,
    const char *subtitulo,
    const char *usuario,
    const char *rol_texto)
{
    int tw;
    int texto_x = 24;

    DrawRectangle(0, 0, ancho_ventana, 72, GetColor(UI_COL_HEADER));
    DrawRectangle(0, 69, ancho_ventana, 3, GetColor(UI_COL_THOR));

    if (logo_cargado)
    {
        ui_dibujar_logo(20, 10, 50);
        texto_x = 82;
    }

    if (titulo != NULL)
    {
        ui_texto(texto_x, 12, titulo, 26, UI_COL_BLANCO);
    }
    if (subtitulo != NULL)
    {
        ui_texto(texto_x, 42, subtitulo, 16, 0xCAEAF6FF);
    }

    if (usuario != NULL)
    {
        tw = ui_medir_texto(usuario, 19);
        ui_texto(ancho_ventana - tw - 24, 14, usuario, 19, UI_COL_BLANCO);
    }
    if (rol_texto != NULL)
    {
        tw = ui_medir_texto(rol_texto, 15);
        ui_texto(ancho_ventana - tw - 24, 40, rol_texto, 15, UI_COL_THOR);
    }
}
