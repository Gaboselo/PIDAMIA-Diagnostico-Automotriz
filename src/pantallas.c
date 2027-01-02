#include "pantallas.h"
#include "constante.h"
#include "datos_app.h"
#include "diagnostico.h"
#include "recomendaciones.h"
#include "ui_raylib.h"
#include "raylib.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Estado de navegacion y sesion */
static int pant_actual = PANT_LOGIN;
static int sesion_id = -1;
static int sesion_rol = 0;
static char sesion_nombre[MAX_TEXTO_CORTO] = "";
static int campo_activo = -1;
static char msg_aviso[160] = "";
static int aviso_es_error = 0;
static int confirmar_eliminar_id = -1;

/* Campos de login y registro */
static char in_usuario[MAX_TEXTO_CORTO] = "";
static char in_clave[MAX_TEXTO_CORTO] = "";
static char in_reg_nombre[MAX_TEXTO_CORTO] = "";
static char in_reg_usuario[MAX_TEXTO_CORTO] = "";
static char in_reg_clave[MAX_TEXTO_CORTO] = "";
static int in_reg_rol = ROL_CLIENTE;

/* Campos de formulario de vehiculo */
static char in_marca[MAX_TEXTO_CORTO] = "";
static char in_modelo[MAX_TEXTO_CORTO] = "";
static char in_anio[12] = "";
static char in_placa[MAX_PLACA] = "";
static char in_km[20] = "";
static char in_consumo[20] = "";
static int in_mant = 1;
static int in_trans = TRANS_MANUAL;
static int cat_marca_id = -1;
static char cat_marca_nom[MAX_TEXTO_CORTO] = "";
static int cat_pag = 0;

/* Vehiculo seleccionado y sintomas */
static int veh_sel_id = -1;
static int sint_sel[NUM_SINTOMAS];
static char in_nota[MAX_NOTA] = "";

/* Paginacion y filtros */
static int pag_cliente = 0;
static int pag_mecanico = 0;
static char filtro_placa[MAX_PLACA] = "";
static int filtro_grav = 0; /* 0 = todos, 4 = critica, 3 = alta, 2 = media/baja */

static void limpiar_aviso(void)
{
    msg_aviso[0] = '\0';
    aviso_es_error = 0;
}

static void poner_aviso(const char *texto, int es_error)
{
    if (texto == NULL)
    {
        limpiar_aviso();
        return;
    }
    snprintf(msg_aviso, sizeof(msg_aviso), "%s", texto);
    aviso_es_error = es_error;
}

static void ir_a_pantalla(int nueva)
{
    pant_actual = nueva;
    campo_activo = -1;
    confirmar_eliminar_id = -1;
    limpiar_aviso();
}

static void limpiar_form_carro(void)
{
    in_marca[0] = '\0';
    in_modelo[0] = '\0';
    in_anio[0] = '\0';
    in_placa[0] = '\0';
    in_km[0] = '\0';
    in_consumo[0] = '\0';
    in_mant = 1;
    in_trans = TRANS_MANUAL;
    cat_marca_id = -1;
    cat_marca_nom[0] = '\0';
    cat_pag = 0;
}

static void limpiar_sintomas(void)
{
    int i;
    for (i = 0; i < NUM_SINTOMAS; i++)
    {
        sint_sel[i] = 0;
    }
    in_nota[0] = '\0';
}

static void cerrar_sesion(void)
{
    sesion_id = -1;
    sesion_rol = 0;
    sesion_nombre[0] = '\0';
    in_usuario[0] = '\0';
    in_clave[0] = '\0';
    veh_sel_id = -1;
    pag_cliente = 0;
    pag_mecanico = 0;
    filtro_placa[0] = '\0';
    filtro_grav = 0;
    confirmar_eliminar_id = -1;
    ir_a_pantalla(PANT_LOGIN);
}

static void ordenar_fallas_desc(const float probs[NUM_FALLAS], int orden[NUM_FALLAS])
{
    int i, j, mejor, tmp;
    for (i = 0; i < NUM_FALLAS; i++)
    {
        orden[i] = i;
    }
    for (i = 0; i < NUM_FALLAS - 1; i++)
    {
        mejor = i;
        for (j = i + 1; j < NUM_FALLAS; j++)
        {
            if (probs[orden[j]] > probs[orden[mejor]])
            {
                mejor = j;
            }
        }
        if (mejor != i)
        {
            tmp = orden[i];
            orden[i] = orden[mejor];
            orden[mejor] = tmp;
        }
    }
}

static int contiene_texto_mayus(const char *texto, const char *busq)
{
    int i, j;
    int len_t, len_b;

    if (busq == NULL || busq[0] == '\0')
    {
        return 1;
    }
    if (texto == NULL)
    {
        return 0;
    }

    len_t = (int)strlen(texto);
    len_b = (int)strlen(busq);
    if (len_b > len_t)
    {
        return 0;
    }

    for (i = 0; i <= len_t - len_b; i++)
    {
        int ok = 1;
        for (j = 0; j < len_b; j++)
        {
            if (toupper((unsigned char)texto[i + j]) != toupper((unsigned char)busq[j]))
            {
                ok = 0;
                break;
            }
        }
        if (ok)
        {
            return 1;
        }
    }
    return 0;
}

static void ejecutar_diag_demo(int id_veh, const char *placa_demo, const int sint[NUM_SINTOMAS], const char *nota)
{
    char placa[MAX_PLACA];
    float km = 0.0f;
    int mant = 1;
    float cons = 10.0f;
    float probs[NUM_FALLAS];
    int rank[NUM_FALLAS];
    int grav = 0;
    float cmin = 0.0f, cmax = 0.0f;
    char rec[MAX_RECOMENDACION];

    if (datos_obtener_vehiculo(id_veh, NULL, NULL, NULL, NULL, placa, &km, &mant, &cons, NULL) != DATOS_OK)
    {
        return;
    }
    if (placa_demo == NULL || strcmp(placa, placa_demo) != 0)
    {
        return;
    }
    /* No duplicar ni inventar diagnosticos si ya existe uno guardado en SQLite */
    if (datos_obtener_ultimo_diagnostico(
            id_veh, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL) == DATOS_OK)
    {
        return;
    }
    if (ia_diagnosticar(sint, km, mant, cons, probs, rank, &grav, &cmin, &cmax, rec) == IA_OK)
    {
        datos_guardar_diagnostico(
            id_veh, sint, probs, rank[0], probs[rank[0]], grav, cmin, cmax, rec, nota, NULL);
    }
}

void pantallas_inicializar(void)
{
    int ids[MAX_VEHICULOS];
    int total;
    int i;
    int s1[NUM_SINTOMAS] = {0};
    int s2[NUM_SINTOMAS] = {0};
    int s3[NUM_SINTOMAS] = {0};

    pant_actual = PANT_LOGIN;
    campo_activo = -1;
    confirmar_eliminar_id = -1;
    limpiar_aviso();
    limpiar_form_carro();
    limpiar_sintomas();

    s1[SINT_HUMO_BLANCO] = 1;
    s1[SINT_RECALENTAMIENTO] = 1;
    s1[SINT_LUCES_ENCENDIDAS] = 1;

    s2[SINT_FRENOS_SUAVES] = 1;
    s2[SINT_VIBRACION_CARRO] = 1;

    s3[SINT_HUMO_NEGRO] = 1;
    s3[SINT_PERDIDA_POTENCIA] = 1;
    s3[SINT_CORCOBEO] = 1;

    total = datos_listar_todos_vehiculos(ids, MAX_VEHICULOS);
    for (i = 0; i < total; i++)
    {
        ejecutar_diag_demo(ids[i], "ABC123", s1, "Empezo a subir la temperatura en trafico.");
        ejecutar_diag_demo(ids[i], "XYZ789", s2, "El pedal se siente esponjoso al frenar fuerte.");
        ejecutar_diag_demo(ids[i], "MCN404", s3, "Consume mucha gasolina y tironea en segunda.");
    }
}

static void dibujar_aviso(int x, int y, int w)
{
    unsigned int bg = UI_COL_VERDE;
    if (msg_aviso[0] == '\0')
    {
        return;
    }
    if (aviso_es_error)
    {
        bg = UI_COL_ROJO;
    }
    ui_panel(x, y, w, 34, bg, bg);
    ui_texto(x + 12, y + 8, msg_aviso, 17, UI_COL_BLANCO);
}

static void dibujar_panel_marca(int alto)
{
    int logo_tam = 430;
    int centro_x = 340;
    int logo_x = centro_x - logo_tam / 2;
    int logo_y = (alto - (logo_tam + 98)) / 2;
    const char *bienvenida = "Bienvenido a Thor Engine";
    const char *sub = "Diagnostico Automotriz Inteligente";
    int bw = ui_medir_texto(bienvenida, 36);
    int sw = ui_medir_texto(sub, 19);

    if (logo_y < 40)
    {
        logo_y = 40;
    }

    ui_dibujar_logo(logo_x, logo_y, logo_tam);

    /* Sombra suave para dar contraste al texto blanco sobre el celeste */
    ui_texto(centro_x - bw / 2 + 2, logo_y + logo_tam + 22, bienvenida, 36, 0x2F85A988);
    ui_texto(centro_x - bw / 2, logo_y + logo_tam + 20, bienvenida, 36, UI_COL_BLANCO);

    ui_texto(centro_x - sw / 2, logo_y + logo_tam + 66, sub, 19, 0xF0FAFEFF);
}

static void pantalla_login(int ancho, int alto)
{
    int card_w = 430;
    int card_h = 528;
    int cx = ancho - card_w - 64;
    int cy = (alto - card_h) / 2;
    int id_u = -1;
    int rol_u = 0;
    char nom_u[MAX_TEXTO_CORTO];

    DrawRectangle(0, 0, ancho, alto, GetColor(UI_COL_THOR));

    dibujar_panel_marca(alto);

    /* Sombra sutil y tarjeta blanca de inicio de sesion */
    DrawRectangle(cx + 6, cy + 8, card_w, card_h, GetColor(0x1E678626));
    ui_panel(cx, cy, card_w, card_h, UI_COL_BLANCO, 0xBCE3F2FF);

    ui_texto(cx + 32, cy + 28, "Iniciar sesion", 28, UI_COL_TEXTO);
    ui_texto(cx + 32, cy + 62, "Ingresa con tu cuenta o usa un perfil demo", 15, UI_COL_SUBTEXTO);

    ui_campo_texto(cx + 32, cy + 122, card_w - 64, 42, "Usuario", in_usuario, MAX_TEXTO_CORTO, 1, &campo_activo, 0, 0);
    ui_campo_texto(cx + 32, cy + 198, card_w - 64, 42, "Contrasena", in_clave, MAX_TEXTO_CORTO, 2, &campo_activo, 1, 0);

    if (ui_boton(cx + 32, cy + 260, card_w - 64, 44, "Entrar", UI_COL_THOR_OSCURO, UI_COL_THOR_OSCURO_H, UI_COL_BLANCO, 19))
    {
        if (datos_login(in_usuario, in_clave, &id_u, &rol_u, nom_u) == DATOS_OK)
        {
            sesion_id = id_u;
            sesion_rol = rol_u;
            snprintf(sesion_nombre, sizeof(sesion_nombre), "%s", nom_u);
            if (sesion_rol == ROL_MECANICO)
            {
                ir_a_pantalla(PANT_MECANICO_PANEL);
            }
            else
            {
                ir_a_pantalla(PANT_CLIENTE_CARROS);
            }
            return;
        }
        else
        {
            poner_aviso("Usuario o contrasena incorrectos.", 1);
        }
    }

    if (ui_boton(cx + 32, cy + 314, card_w - 64, 38, "Crear cuenta nueva", UI_COL_CLARO, UI_COL_CLARO_H, UI_COL_TEXTO, 17))
    {
        in_reg_nombre[0] = '\0';
        in_reg_usuario[0] = '\0';
        in_reg_clave[0] = '\0';
        in_reg_rol = ROL_CLIENTE;
        ir_a_pantalla(PANT_REGISTRO);
        return;
    }

    DrawRectangle(cx + 32, cy + 370, card_w - 64, 1, GetColor(UI_COL_BORDE));
    ui_texto(cx + 32, cy + 382, "Acceso rapido (perfiles de prueba):", 16, UI_COL_SUBTEXTO);

    if (ui_boton(cx + 32, cy + 410, (card_w - 76) / 2, 42, "Cliente Demo", UI_COL_VERDE, UI_COL_VERDE_H, UI_COL_BLANCO, 17))
    {
        if (datos_login("cliente", "1234", &id_u, &rol_u, nom_u) == DATOS_OK)
        {
            sesion_id = id_u;
            sesion_rol = rol_u;
            snprintf(sesion_nombre, sizeof(sesion_nombre), "%s", nom_u);
            ir_a_pantalla(PANT_CLIENTE_CARROS);
            return;
        }
    }

    if (ui_boton(cx + 44 + (card_w - 76) / 2, cy + 410, (card_w - 76) / 2, 42, "Mecanico Demo", UI_COL_SECUNDARIO, UI_COL_SECUNDARIO_H, UI_COL_BLANCO, 17))
    {
        if (datos_login("mecanico", "1234", &id_u, &rol_u, nom_u) == DATOS_OK)
        {
            sesion_id = id_u;
            sesion_rol = rol_u;
            snprintf(sesion_nombre, sizeof(sesion_nombre), "%s", nom_u);
            ir_a_pantalla(PANT_MECANICO_PANEL);
            return;
        }
    }

    dibujar_aviso(cx + 32, cy + 468, card_w - 64);
}

static void pantalla_registro(int ancho, int alto)
{
    int card_w = 430;
    int card_h = 548;
    int cx = ancho - card_w - 64;
    int cy = (alto - card_h) / 2;
    int id_nuevo = -1;
    int res;
    unsigned int col_cli = UI_COL_CLARO;
    unsigned int col_mec = UI_COL_CLARO;
    unsigned int txt_cli = UI_COL_TEXTO;
    unsigned int txt_mec = UI_COL_TEXTO;

    if (in_reg_rol == ROL_CLIENTE)
    {
        col_cli = UI_COL_THOR_OSCURO;
        txt_cli = UI_COL_BLANCO;
    }
    else
    {
        col_mec = UI_COL_THOR_OSCURO;
        txt_mec = UI_COL_BLANCO;
    }

    DrawRectangle(0, 0, ancho, alto, GetColor(UI_COL_THOR));

    dibujar_panel_marca(alto);

    DrawRectangle(cx + 6, cy + 8, card_w, card_h, GetColor(0x1E678626));
    ui_panel(cx, cy, card_w, card_h, UI_COL_BLANCO, 0xBCE3F2FF);
    ui_texto(cx + 32, cy + 28, "Crear cuenta", 28, UI_COL_TEXTO);
    ui_texto(cx + 32, cy + 62, "Registrate en Thor Engine", 15, UI_COL_SUBTEXTO);

    ui_campo_texto(cx + 32, cy + 114, card_w - 64, 40, "Nombre completo", in_reg_nombre, MAX_TEXTO_CORTO, 10, &campo_activo, 0, 0);
    ui_campo_texto(cx + 32, cy + 188, card_w - 64, 40, "Usuario", in_reg_usuario, MAX_TEXTO_CORTO, 11, &campo_activo, 0, 0);
    ui_campo_texto(cx + 32, cy + 262, card_w - 64, 40, "Contrasena", in_reg_clave, MAX_TEXTO_CORTO, 12, &campo_activo, 1, 0);

    ui_texto(cx + 32, cy + 314, "Tipo de perfil", 17, UI_COL_SUBTEXTO);
    if (ui_boton(cx + 32, cy + 340, (card_w - 76) / 2, 38, "Cliente", col_cli, UI_COL_THOR_OSCURO_H, txt_cli, 17))
    {
        in_reg_rol = ROL_CLIENTE;
    }
    if (ui_boton(cx + 44 + (card_w - 76) / 2, cy + 340, (card_w - 76) / 2, 38, "Mecanico", col_mec, UI_COL_THOR_OSCURO_H, txt_mec, 17))
    {
        in_reg_rol = ROL_MECANICO;
    }

    if (ui_boton(cx + 32, cy + 400, card_w - 64, 44, "Registrarme y entrar", UI_COL_VERDE, UI_COL_VERDE_H, UI_COL_BLANCO, 18))
    {
        res = datos_registrar_usuario(in_reg_usuario, in_reg_clave, in_reg_nombre, in_reg_rol, &id_nuevo);
        if (res == DATOS_OK)
        {
            sesion_id = id_nuevo;
            sesion_rol = in_reg_rol;
            snprintf(sesion_nombre, sizeof(sesion_nombre), "%s", in_reg_nombre);
            if (sesion_rol == ROL_MECANICO)
            {
                ir_a_pantalla(PANT_MECANICO_PANEL);
            }
            else
            {
                ir_a_pantalla(PANT_CLIENTE_CARROS);
            }
            return;
        }
        else
        {
            if (res == DATOS_ERR_DUPLICADO)
            {
                poner_aviso("Ese nombre de usuario ya existe.", 1);
            }
            else
            {
                poner_aviso("Completa todos los campos para registrarte.", 1);
            }
        }
    }

    if (ui_boton(cx + 32, cy + 454, card_w - 64, 36, "Volver al inicio de sesion", UI_COL_CLARO, UI_COL_CLARO_H, UI_COL_TEXTO, 17))
    {
        ir_a_pantalla(PANT_LOGIN);
        return;
    }

    dibujar_aviso(cx + 32, cy + 502, card_w - 64);
}

static void pantalla_cliente_carros(int ancho, int alto)
{
    int ids[MAX_VEHICULOS];
    int total;
    int por_pag = 5;
    int inicio;
    int i;
    int y;

    ui_encabezado(ancho, "Thor Engine - Mis Vehiculos", "Registra tus carros y realiza diagnosticos inteligentes", sesion_nombre, "Perfil: Cliente");

    if (ui_boton(24, 92, 210, 40, "+ Agregar vehiculo", UI_COL_PRIMARIO, UI_COL_PRIMARIO_H, UI_COL_BLANCO, 18))
    {
        limpiar_form_carro();
        ir_a_pantalla(PANT_FORM_CARRO);
        return;
    }

    if (ui_boton(ancho - 174, 92, 150, 40, "Cerrar sesion", UI_COL_SECUNDARIO, UI_COL_SECUNDARIO_H, UI_COL_BLANCO, 17))
    {
        cerrar_sesion();
        return;
    }

    total = datos_listar_vehiculos_dueno(sesion_id, ids, MAX_VEHICULOS);
    if (pag_cliente * por_pag >= total && pag_cliente > 0)
    {
        pag_cliente = 0;
    }

    if (total == 0)
    {
        ui_panel(24, 154, ancho - 48, 120, UI_COL_TARJETA, UI_COL_BORDE);
        ui_texto(48, 182, "Aun no tienes vehiculos registrados.", 24, UI_COL_TEXTO);
        ui_texto(48, 218, "Haz clic en '+ Agregar vehiculo' para registrar tu primer carro.", 18, UI_COL_SUBTEXTO);
        return;
    }

    inicio = pag_cliente * por_pag;
    y = 152;

    for (i = inicio; i < total && i < inicio + por_pag; i++)
    {
        char marca[MAX_TEXTO_CORTO], modelo[MAX_TEXTO_CORTO], placa[MAX_PLACA];
        int anio = 0, mant = 0, trans = 0;
        float km = 0.0f, cons = 0.0f;
        int falla = -1, grav = 0, estado = 0;
        float prob = 0.0f, cmin = 0.0f, cmax = 0.0f;
        int tiene_diag = 0;
        int en_confirm;
        char titulo[160];
        char sub[180];
        char diag_txt[160];

        datos_obtener_vehiculo(ids[i], NULL, marca, modelo, &anio, placa, &km, &mant, &cons, &trans);
        if (datos_obtener_ultimo_diagnostico(ids[i], NULL, NULL, NULL, NULL, &falla, &prob, &grav, &cmin, &cmax, NULL, NULL, &estado) == DATOS_OK)
        {
            tiene_diag = 1;
        }

        ui_panel(24, y, ancho - 48, 100, UI_COL_TARJETA, UI_COL_BORDE);

        snprintf(titulo, sizeof(titulo), "%s %s (%d)", marca, modelo, anio);
        ui_texto(44, y + 12, titulo, 23, UI_COL_TEXTO);
        ui_badge(44 + ui_medir_texto(titulo, 23) + 14, y + 12, 104, 26, placa, UI_COL_HEADER, UI_COL_BLANCO, 16);

        snprintf(
            sub,
            sizeof(sub),
            "Km: %.0f  |  Consumo: %.1f km/L  |  Mant. al dia: %s  |  %s",
            km,
            cons,
            mant ? "Si" : "No",
            trans == TRANS_AUTOMATICO ? "Automatico" : "Manual");
        ui_texto(44, y + 44, sub, 16, UI_COL_SUBTEXTO);

        if (tiene_diag)
        {
            snprintf(
                diag_txt,
                sizeof(diag_txt),
                "Ultimo diagnostico: %s (%.0f%%)  |  Est: $%.0f-$%.0f USD",
                rec_nombre_falla(falla),
                prob * 100.0f,
                rec_ajustar_costo_anio(cmin, anio),
                rec_ajustar_costo_anio(cmax, anio));
            ui_texto(44, y + 68, diag_txt, 16, UI_COL_TEXTO);
            ui_badge(ancho - 555, y + 34, 95, 30, rec_nombre_gravedad(grav), ui_color_gravedad(grav), UI_COL_BLANCO, 16);
        }
        else
        {
            ui_texto(44, y + 68, "Sin diagnostico todavia", 16, UI_COL_SUBTEXTO);
        }

        if (ui_boton(ancho - 450, y + 30, 140, 38, "Diagnosticar", UI_COL_PRIMARIO, UI_COL_PRIMARIO_H, UI_COL_BLANCO, 17))
        {
            veh_sel_id = ids[i];
            limpiar_sintomas();
            ir_a_pantalla(PANT_SINTOMAS);
            return;
        }

        if (tiene_diag)
        {
            if (ui_boton(ancho - 300, y + 30, 145, 38, "Ver resultado", UI_COL_VERDE, UI_COL_VERDE_H, UI_COL_BLANCO, 17))
            {
                veh_sel_id = ids[i];
                ir_a_pantalla(PANT_RESULTADO);
                return;
            }
        }
        else
        {
            ui_panel(ancho - 300, y + 30, 145, 38, UI_COL_CLARO, UI_COL_BORDE);
            ui_texto(ancho - 275, y + 40, "Sin resultado", 16, UI_COL_SUBTEXTO);
        }

        en_confirm = (confirmar_eliminar_id == ids[i]);
        if (ui_boton(
                ancho - 145,
                y + 30,
                105,
                38,
                en_confirm ? "Confirmar?" : "Eliminar",
                en_confirm ? UI_COL_ROJO_H : UI_COL_ROJO,
                UI_COL_ROJO_H,
                UI_COL_BLANCO,
                16))
        {
            if (en_confirm)
            {
                datos_eliminar_vehiculo(ids[i]);
                if (veh_sel_id == ids[i])
                {
                    veh_sel_id = -1;
                }
                confirmar_eliminar_id = -1;
                return;
            }
            else
            {
                confirmar_eliminar_id = ids[i];
            }
        }

        y += 110;
    }

    if (total > por_pag)
    {
        char pag_txt[48];
        int total_pags = (total + por_pag - 1) / por_pag;
        snprintf(pag_txt, sizeof(pag_txt), "Pagina %d de %d", pag_cliente + 1, total_pags);
        ui_texto(ancho / 2 - 55, alto - 42, pag_txt, 17, UI_COL_SUBTEXTO);

        if (pag_cliente > 0)
        {
            if (ui_boton(24, alto - 50, 120, 34, "< Anterior", UI_COL_CLARO, UI_COL_CLARO_H, UI_COL_TEXTO, 16))
            {
                pag_cliente--;
                confirmar_eliminar_id = -1;
            }
        }
        if ((pag_cliente + 1) * por_pag < total)
        {
            if (ui_boton(ancho - 144, alto - 50, 120, 34, "Siguiente >", UI_COL_CLARO, UI_COL_CLARO_H, UI_COL_TEXTO, 16))
            {
                pag_cliente++;
                confirmar_eliminar_id = -1;
            }
        }
    }
}

static void pantalla_form_carro(int ancho, int alto)
{
    int cx = 28;
    int cy = 104;
    int card_w = 684;
    int card_h = 560;
    int col_w = (card_w - 84) / 2;
    int x1 = cx + 28;
    int x2 = cx + 56 + col_w;
    int px = cx + card_w + 20;
    int pw = ancho - px - 28;
    unsigned int c_man = UI_COL_CLARO;
    unsigned int c_aut = UI_COL_CLARO;
    unsigned int t_man = UI_COL_TEXTO;
    unsigned int t_aut = UI_COL_TEXTO;
    int guardar_y_diag = 0;
    int solo_guardar = 0;
    int por_pag = 10;
    int i;
    int ry;

    (void)alto;

    ui_encabezado(
        ancho,
        "Thor Engine - Registrar Vehiculo",
        "Escribe o elige marca y modelo desde el catalogo global",
        sesion_nombre,
        sesion_rol == ROL_MECANICO ? "Perfil: Mecanico" : "Perfil: Cliente");

    ui_panel(cx, cy, card_w, card_h, UI_COL_TARJETA, UI_COL_BORDE);
    ui_texto(x1, cy + 20, "Datos del vehiculo", 24, UI_COL_TEXTO);

    if (ui_campo_texto(x1, cy + 84, col_w, 38, "Marca (ej. Toyota)", in_marca, MAX_TEXTO_CORTO, 20, &campo_activo, 0, 0))
    {
        cat_marca_id = -1;
        cat_marca_nom[0] = '\0';
        cat_pag = 0;
    }
    if (ui_campo_texto(x2, cy + 84, col_w, 38, "Modelo (ej. Corolla)", in_modelo, MAX_TEXTO_CORTO, 21, &campo_activo, 0, 0))
    {
        cat_pag = 0;
    }

    ui_campo_texto(x1, cy + 162, col_w, 38, "Anio (1950 - 2030)", in_anio, 6, 22, &campo_activo, 0, 1);
    ui_campo_texto(x2, cy + 162, col_w, 38, "Placa (ej. ABC-123)", in_placa, MAX_PLACA, 23, &campo_activo, 0, 0);

    ui_campo_texto(x1, cy + 240, col_w, 38, "Kilometraje actual (km)", in_km, 16, 24, &campo_activo, 0, 1);
    ui_campo_texto(x2, cy + 240, col_w, 38, "Consumo promedio (km/L)", in_consumo, 16, 25, &campo_activo, 0, 1);

    ui_checkbox(x1, cy + 310, 24, "Mantenimiento preventivo al dia", &in_mant, 17);

    ui_texto(x2, cy + 290, "Transmision", 17, UI_COL_SUBTEXTO);
    if (in_trans == TRANS_MANUAL)
    {
        c_man = UI_COL_PRIMARIO;
        t_man = UI_COL_BLANCO;
    }
    else
    {
        c_aut = UI_COL_PRIMARIO;
        t_aut = UI_COL_BLANCO;
    }

    if (ui_boton(x2, cy + 314, (col_w - 10) / 2, 36, "Manual", c_man, UI_COL_PRIMARIO_H, t_man, 17))
    {
        in_trans = TRANS_MANUAL;
    }
    if (ui_boton(x2 + (col_w - 10) / 2 + 10, cy + 314, (col_w - 10) / 2, 36, "Automatico", c_aut, UI_COL_PRIMARIO_H, t_aut, 17))
    {
        in_trans = TRANS_AUTOMATICO;
    }

    dibujar_aviso(x1, cy + 378, card_w - 56);

    if (ui_boton(x1, cy + 432, 224, 44, "Guardar y diagnosticar", UI_COL_PRIMARIO, UI_COL_PRIMARIO_H, UI_COL_BLANCO, 17))
    {
        guardar_y_diag = 1;
    }
    if (ui_boton(x1 + 236, cy + 432, 166, 44, "Solo guardar", UI_COL_VERDE, UI_COL_VERDE_H, UI_COL_BLANCO, 17))
    {
        solo_guardar = 1;
    }
    if (ui_boton(cx + card_w - 156, cy + 432, 128, 44, "Cancelar", UI_COL_CLARO, UI_COL_CLARO_H, UI_COL_TEXTO, 17))
    {
        if (sesion_rol == ROL_MECANICO)
        {
            ir_a_pantalla(PANT_MECANICO_PANEL);
        }
        else
        {
            ir_a_pantalla(PANT_CLIENTE_CARROS);
        }
        return;
    }

    /* Panel derecho: catalogo global de marcas y modelos */
    ui_panel(px, cy, pw, card_h, UI_COL_TARJETA, UI_COL_BORDE);

    if (cat_marca_id <= 0)
    {
        int ids_m[80];
        char noms_m[80][MAX_TEXTO_CORTO];
        int total_m = datos_buscar_marcas(in_marca, ids_m, noms_m, 80);
        int inicio;

        ui_texto(px + 20, cy + 18, "Catalogo: Marcas", 21, UI_COL_TEXTO);
        ui_texto(px + 20, cy + 44, "Filtra escribiendo en Marca o haz clic", 14, UI_COL_SUBTEXTO);
        DrawRectangle(px + 20, cy + 68, pw - 40, 1, GetColor(UI_COL_BORDE));

        if (cat_pag * por_pag >= total_m && cat_pag > 0)
        {
            cat_pag = 0;
        }
        inicio = cat_pag * por_pag;

        if (total_m == 0)
        {
            ui_texto(px + 20, cy + 92, "Sin coincidencias en el catalogo.", 16, UI_COL_SUBTEXTO);
            ui_texto(px + 20, cy + 118, "Puedes escribirla manualmente.", 15, UI_COL_SUBTEXTO);
        }
        else
        {
            ry = cy + 80;
            for (i = inicio; i < total_m && i < inicio + por_pag; i++)
            {
                if (ui_boton(px + 20, ry, pw - 40, 36, noms_m[i], UI_COL_CLARO, UI_COL_CLARO_H, UI_COL_TEXTO, 16))
                {
                    cat_marca_id = ids_m[i];
                    snprintf(cat_marca_nom, sizeof(cat_marca_nom), "%s", noms_m[i]);
                    snprintf(in_marca, sizeof(in_marca), "%s", noms_m[i]);
                    in_modelo[0] = '\0';
                    cat_pag = 0;
                    break;
                }
                ry += 42;
            }

            if (total_m > por_pag)
            {
                char ptxt[40];
                snprintf(ptxt, sizeof(ptxt), "%d / %d", cat_pag + 1, (total_m + por_pag - 1) / por_pag);
                ui_texto(px + pw / 2 - 20, cy + card_h - 38, ptxt, 15, UI_COL_SUBTEXTO);
                if (cat_pag > 0)
                {
                    if (ui_boton(px + 20, cy + card_h - 46, 92, 32, "< Ant", UI_COL_CLARO, UI_COL_CLARO_H, UI_COL_TEXTO, 15))
                    {
                        cat_pag--;
                    }
                }
                if ((cat_pag + 1) * por_pag < total_m)
                {
                    if (ui_boton(px + pw - 112, cy + card_h - 46, 92, 32, "Sig >", UI_COL_CLARO, UI_COL_CLARO_H, UI_COL_TEXTO, 15))
                    {
                        cat_pag++;
                    }
                }
            }
        }
    }
    else
    {
        char mods[80][MAX_TEXTO_CORTO];
        int aini[80];
        int afin[80];
        int trs[80];
        float cns[80];
        int total_mod = datos_buscar_modelos(cat_marca_id, in_modelo, mods, aini, afin, trs, cns, 80);
        int inicio;
        char cab[96];

        snprintf(cab, sizeof(cab), "Modelos: %s", cat_marca_nom);
        ui_texto(px + 20, cy + 18, cab, 20, UI_COL_TEXTO);
        if (ui_boton(px + pw - 142, cy + 14, 122, 30, "< Marcas", UI_COL_CLARO, UI_COL_CLARO_H, UI_COL_TEXTO, 14))
        {
            cat_marca_id = -1;
            cat_marca_nom[0] = '\0';
            in_marca[0] = '\0';
            in_modelo[0] = '\0';
            cat_pag = 0;
        }
        ui_texto(px + 20, cy + 44, "Elige uno para rellenar consumo y caja", 14, UI_COL_SUBTEXTO);
        DrawRectangle(px + 20, cy + 68, pw - 40, 1, GetColor(UI_COL_BORDE));

        if (cat_pag * por_pag >= total_mod && cat_pag > 0)
        {
            cat_pag = 0;
        }
        inicio = cat_pag * por_pag;

        if (total_mod == 0)
        {
            ui_texto(px + 20, cy + 92, "Sin modelos que coincidan.", 16, UI_COL_SUBTEXTO);
            ui_texto(px + 20, cy + 118, "Puedes escribirlo manualmente.", 15, UI_COL_SUBTEXTO);
        }
        else
        {
            ry = cy + 80;
            for (i = inicio; i < total_mod && i < inicio + por_pag; i++)
            {
                char etiq[128];
                snprintf(etiq, sizeof(etiq), "%s  (%d-%d)  %.1f km/L", mods[i], aini[i], afin[i], cns[i]);
                if (ui_boton(px + 20, ry, pw - 40, 36, etiq, UI_COL_CLARO, UI_COL_CLARO_H, UI_COL_TEXTO, 14))
                {
                    snprintf(in_modelo, sizeof(in_modelo), "%s", mods[i]);
                    snprintf(in_consumo, sizeof(in_consumo), "%.1f", cns[i]);
                    in_trans = trs[i];
                    break;
                }
                ry += 42;
            }

            if (total_mod > por_pag)
            {
                char ptxt[40];
                snprintf(ptxt, sizeof(ptxt), "%d / %d", cat_pag + 1, (total_mod + por_pag - 1) / por_pag);
                ui_texto(px + pw / 2 - 20, cy + card_h - 38, ptxt, 15, UI_COL_SUBTEXTO);
                if (cat_pag > 0)
                {
                    if (ui_boton(px + 20, cy + card_h - 46, 92, 32, "< Ant", UI_COL_CLARO, UI_COL_CLARO_H, UI_COL_TEXTO, 15))
                    {
                        cat_pag--;
                    }
                }
                if ((cat_pag + 1) * por_pag < total_mod)
                {
                    if (ui_boton(px + pw - 112, cy + card_h - 46, 92, 32, "Sig >", UI_COL_CLARO, UI_COL_CLARO_H, UI_COL_TEXTO, 15))
                    {
                        cat_pag++;
                    }
                }
            }
        }
    }

    if (guardar_y_diag || solo_guardar)
    {
        int anio = atoi(in_anio);
        float km = (float)atof(in_km);
        float cons = (float)atof(in_consumo);
        int id_nuevo = -1;
        int res;

        if (in_marca[0] == '\0' || in_modelo[0] == '\0' || in_placa[0] == '\0')
        {
            poner_aviso("Marca, modelo y placa son obligatorios.", 1);
            return;
        }
        if (anio < 1950 || anio > 2030)
        {
            poner_aviso("Ingresa un anio valido entre 1950 y 2030.", 1);
            return;
        }
        if (in_km[0] == '\0' || km < 0.0f)
        {
            poner_aviso("Ingresa un kilometraje valido (>= 0).", 1);
            return;
        }
        if (in_consumo[0] == '\0' || cons <= 0.0f)
        {
            poner_aviso("Ingresa un consumo valido en km/L (> 0).", 1);
            return;
        }

        res = datos_agregar_vehiculo(
            sesion_id, in_marca, in_modelo, anio, in_placa, km, in_mant, cons, in_trans, &id_nuevo);

        if (res == DATOS_ERR_DUPLICADO)
        {
            poner_aviso("Ya existe un vehiculo registrado con esa misma placa.", 1);
            return;
        }
        if (res != DATOS_OK)
        {
            poner_aviso("No se pudo guardar el vehiculo. Verifica los datos.", 1);
            return;
        }

        veh_sel_id = id_nuevo;
        if (guardar_y_diag)
        {
            limpiar_sintomas();
            ir_a_pantalla(PANT_SINTOMAS);
        }
        else
        {
            if (sesion_rol == ROL_MECANICO)
            {
                ir_a_pantalla(PANT_MECANICO_PANEL);
            }
            else
            {
                ir_a_pantalla(PANT_CLIENTE_CARROS);
            }
        }
    }
}

static void dibujar_grupo_sintomas(
    int x,
    int y,
    int w,
    int h,
    const char *titulo,
    const int lista[],
    int cantidad,
    int transmision)
{
    int i;
    int cy = y + 40;

    ui_panel(x, y, w, h, UI_COL_TARJETA, UI_COL_BORDE);
    ui_texto(x + 16, y + 10, titulo, 20, UI_COL_PRIMARIO);
    DrawRectangle(x + 16, y + 34, w - 32, 1, GetColor(UI_COL_BORDE));

    for (i = 0; i < cantidad; i++)
    {
        int id_s = lista[i];
        char etiq[96];

        if (id_s == SINT_NO_ENCIENDE_SIN_CLUTCH && transmision == TRANS_AUTOMATICO)
        {
            sint_sel[id_s] = 0;
            snprintf(etiq, sizeof(etiq), "%s (solo manual)", rec_nombre_sintoma(id_s));
            ui_texto(x + 46, cy + 1, etiq, 17, 0x94A3B8FF);
        }
        else
        {
            ui_checkbox(x + 16, cy, 20, rec_nombre_sintoma(id_s), &sint_sel[id_s], 18);
        }
        cy += 31;
    }
}

static void pantalla_sintomas(int ancho, int alto)
{
    static const int g_motor[6] = {
        SINT_HUMO_NEGRO, SINT_HUMO_BLANCO, SINT_RECALENTAMIENTO,
        SINT_PERDIDA_POTENCIA, SINT_CORCOBEO, SINT_APAGA_EN_SUBIDAS};
    static const int g_arranque[5] = {
        SINT_LUCES_ENCENDIDAS, SINT_ARRANCA_FORZADO, SINT_APAGA_TIEMPO_PARADO,
        SINT_NO_ENCIENDE_SIN_CLUTCH, SINT_MOTOR_TOSE_ARRANCAR};
    static const int g_trans[4] = {
        SINT_SONIDO_TRANSMISION, SINT_SONIDO_DAR_VUELTA,
        SINT_VIBRACION_CARRO, SINT_NO_REALIZA_VELOCIDADES};
    static const int g_frenos[4] = {
        SINT_CARRO_VA_UN_LADO, SINT_FRENOS_SUAVES,
        SINT_BOTA_ACEITE_DEBAJO, SINT_VOLANTE_DURO};

    char marca[MAX_TEXTO_CORTO], modelo[MAX_TEXTO_CORTO], placa[MAX_PLACA];
    int anio = 0, mant = 0, trans = 0;
    float km = 0.0f, cons = 0.0f;
    char info[300];
    int col_w = (ancho - 64) / 2;
    int marcados = 0;
    int i;
    char cont_txt[64];

    datos_obtener_vehiculo(veh_sel_id, NULL, marca, modelo, &anio, placa, &km, &mant, &cons, &trans);

    ui_encabezado(
        ancho,
        "Thor Engine - Seleccion de Sintomas",
        "Marca todos los sintomas que presente el vehiculo (sin limite)",
        sesion_nombre,
        sesion_rol == ROL_MECANICO ? "Perfil: Mecanico" : "Perfil: Cliente");

    ui_panel(24, 84, ancho - 48, 46, UI_COL_TARJETA, UI_COL_BORDE);
    snprintf(
        info,
        sizeof(info),
        "Vehiculo: %s %s (%d)  |  Placa: %s  |  %.0f km  |  %.1f km/L  |  %s",
        marca, modelo, anio, placa, km, cons, trans == TRANS_AUTOMATICO ? "Automatico" : "Manual");
    ui_texto(40, 98, info, 18, UI_COL_TEXTO);

    dibujar_grupo_sintomas(24, 142, col_w, 232, "Motor y Combustible", g_motor, 6, trans);
    dibujar_grupo_sintomas(40 + col_w, 142, col_w, 232, "Arranque y Electrico", g_arranque, 5, trans);
    dibujar_grupo_sintomas(24, 386, col_w, 174, "Transmision y Rodaje", g_trans, 4, trans);
    dibujar_grupo_sintomas(40 + col_w, 386, col_w, 174, "Frenos, Direccion y Fugas", g_frenos, 4, trans);

    ui_campo_texto(
        24, 596, ancho - 48, 38,
        "Nota adicional para el mecanico (opcional)",
        in_nota, MAX_NOTA, 30, &campo_activo, 0, 0);

    for (i = 0; i < NUM_SINTOMAS; i++)
    {
        if (sint_sel[i])
        {
            marcados++;
        }
    }

    snprintf(cont_txt, sizeof(cont_txt), "Sintomas seleccionados: %d", marcados);
    ui_texto(24, alto - 88, cont_txt, 18, UI_COL_TEXTO);
    dibujar_aviso(300, alto - 96, 480);

    if (ui_boton(24, alto - 54, 140, 40, "< Volver", UI_COL_CLARO, UI_COL_CLARO_H, UI_COL_TEXTO, 17))
    {
        if (sesion_rol == ROL_MECANICO)
        {
            ir_a_pantalla(PANT_MECANICO_PANEL);
        }
        else
        {
            ir_a_pantalla(PANT_CLIENTE_CARROS);
        }
        return;
    }

    if (ui_boton(176, alto - 54, 140, 40, "Limpiar", UI_COL_CLARO, UI_COL_CLARO_H, UI_COL_TEXTO, 17))
    {
        limpiar_sintomas();
        limpiar_aviso();
    }

    if (ui_boton(ancho - 274, alto - 54, 250, 40, "Ejecutar diagnostico IA", UI_COL_VERDE, UI_COL_VERDE_H, UI_COL_BLANCO, 18))
    {
        float probs[NUM_FALLAS];
        int rank[NUM_FALLAS];
        int grav = 0;
        float cmin = 0.0f, cmax = 0.0f;
        char rec[MAX_RECOMENDACION];

        if (marcados == 0)
        {
            poner_aviso("Marca al menos 1 sintoma para ejecutar el diagnostico.", 1);
            return;
        }

        if (ia_diagnosticar(sint_sel, km, mant, cons, probs, rank, &grav, &cmin, &cmax, rec) != IA_OK)
        {
            poner_aviso("Error interno al ejecutar el motor de diagnostico.", 1);
            return;
        }

        datos_guardar_diagnostico(
            veh_sel_id, sint_sel, probs, rank[0], probs[rank[0]], grav, cmin, cmax, rec, in_nota, NULL);

        if (sesion_rol == ROL_MECANICO)
        {
            ir_a_pantalla(PANT_MECANICO_DETALLE);
        }
        else
        {
            ir_a_pantalla(PANT_RESULTADO);
        }
    }
}

static void pantalla_resultado_cliente(int ancho, int alto)
{
    char marca[MAX_TEXTO_CORTO], modelo[MAX_TEXTO_CORTO], placa[MAX_PLACA];
    int anio = 0, mant = 0, trans = 0;
    float km = 0.0f, cons = 0.0f;
    char fecha[MAX_FECHA];
    float probs[NUM_FALLAS];
    int orden[NUM_FALLAS];
    int falla = 0, grav = 1, estado = 0;
    float prob = 0.0f, cmin = 0.0f, cmax = 0.0f;
    char rec[MAX_RECOMENDACION];
    char nota[MAX_NOTA];
    float tot_min, tot_max, mo_min, mo_max, hrs;
    char linea[240];
    int i, y;

    (void)alto;

    ui_encabezado(ancho, "Thor Engine - Resultado del Diagnostico", "Resumen de fallas, recomendaciones y estimado de costos", sesion_nombre, "Perfil: Cliente");

    if (datos_obtener_vehiculo(veh_sel_id, NULL, marca, modelo, &anio, placa, &km, &mant, &cons, &trans) != DATOS_OK)
    {
        ir_a_pantalla(PANT_CLIENTE_CARROS);
        return;
    }

    if (datos_obtener_ultimo_diagnostico(
            veh_sel_id, NULL, fecha, NULL, probs, &falla, &prob, &grav, &cmin, &cmax, rec, nota, &estado) != DATOS_OK)
    {
        ir_a_pantalla(PANT_CLIENTE_CARROS);
        return;
    }

    ordenar_fallas_desc(probs, orden);

    if (ui_boton(24, 88, 190, 38, "< Volver a mis carros", UI_COL_CLARO, UI_COL_CLARO_H, UI_COL_TEXTO, 17))
    {
        ir_a_pantalla(PANT_CLIENTE_CARROS);
        return;
    }
    if (ui_boton(ancho - 224, 88, 200, 38, "Nuevo diagnostico", UI_COL_PRIMARIO, UI_COL_PRIMARIO_H, UI_COL_BLANCO, 17))
    {
        limpiar_sintomas();
        ir_a_pantalla(PANT_SINTOMAS);
        return;
    }

    /* Banner del vehiculo */
    ui_panel(24, 140, ancho - 48, 56, UI_COL_TARJETA, UI_COL_BORDE);
    snprintf(linea, sizeof(linea), "%s %s (%d)  |  Placa: %s  |  Fecha: %s", marca, modelo, anio, placa, fecha);
    ui_texto(42, 157, linea, 20, UI_COL_TEXTO);
    ui_badge(ancho - 170, 153, 128, 30, datos_nombre_estado(estado), ui_color_estado(estado), UI_COL_BLANCO, 16);

    /* Tarjeta principal: falla y recomendacion */
    ui_panel(24, 210, 720, 290, UI_COL_TARJETA, UI_COL_BORDE);
    ui_texto(44, 226, "Falla principal probable", 17, UI_COL_SUBTEXTO);
    ui_texto(44, 250, rec_nombre_falla(falla), 30, UI_COL_TEXTO);

    snprintf(linea, sizeof(linea), "Confianza: %.1f%%", prob * 100.0f);
    ui_texto(44, 292, linea, 19, UI_COL_PRIMARIO);
    ui_badge(240, 288, 140, 28, rec_nombre_gravedad(grav), ui_color_gravedad(grav), UI_COL_BLANCO, 17);

    DrawRectangle(44, 330, 680, 1, GetColor(UI_COL_BORDE));
    ui_texto(44, 344, "Recomendacion:", 18, UI_COL_TEXTO);
    ui_texto_multilinea(44, 370, 680, rec, 18, UI_COL_SUBTEXTO);

    /* Tarjeta costos */
    tot_min = rec_ajustar_costo_anio(cmin, anio);
    tot_max = rec_ajustar_costo_anio(cmax, anio);
    mo_min = rec_ajustar_costo_anio(rec_mano_obra_min_usd(falla), anio);
    mo_max = rec_ajustar_costo_anio(rec_mano_obra_max_usd(falla), anio);
    hrs = rec_horas_estimadas(falla);

    ui_panel(760, 210, ancho - 784, 290, UI_COL_TARJETA, UI_COL_BORDE);
    ui_texto(780, 226, "Estimado de reparacion (USD)", 21, UI_COL_TEXTO);
    DrawRectangle(780, 258, ancho - 824, 1, GetColor(UI_COL_BORDE));

    ui_texto(780, 272, "Costo total aprox. (repuestos + mano de obra):", 16, UI_COL_SUBTEXTO);
    snprintf(linea, sizeof(linea), "$%.0f - $%.0f USD", tot_min, tot_max);
    ui_texto(780, 296, linea, 30, UI_COL_VERDE);

    ui_texto(780, 344, "Mano de obra estimada:", 16, UI_COL_SUBTEXTO);
    snprintf(linea, sizeof(linea), "$%.0f - $%.0f USD", mo_min, mo_max);
    ui_texto(780, 368, linea, 24, UI_COL_TEXTO);

    snprintf(linea, sizeof(linea), "Tiempo estimado en taller: %.1f horas", hrs);
    ui_texto(780, 412, linea, 17, UI_COL_SUBTEXTO);
    ui_texto(780, 444, "Valores referenciales ajustados al anio del carro.", 15, UI_COL_SUBTEXTO);

    /* Otras posibles fallas (Top 3) */
    ui_panel(24, 514, ancho - 48, 214, UI_COL_TARJETA, UI_COL_BORDE);
    ui_texto(44, 530, "Otras fallas posibles detectadas por la IA", 21, UI_COL_TEXTO);

    y = 570;
    for (i = 0; i < 3; i++)
    {
        int id_f = orden[i];
        snprintf(linea, sizeof(linea), "%d) %s", i + 1, rec_nombre_falla(id_f));
        ui_texto(44, y, linea, 18, UI_COL_TEXTO);

        ui_barra_progreso(390, y + 3, 540, 18, probs[id_f], ui_color_gravedad(rec_gravedad_base(id_f)), UI_COL_CLARO);

        snprintf(linea, sizeof(linea), "%.1f%%", probs[id_f] * 100.0f);
        ui_texto(950, y, linea, 18, UI_COL_TEXTO);
        y += 46;
    }
}

static void pantalla_mecanico_panel(int ancho, int alto)
{
    int todos[MAX_VEHICULOS];
    int filtrados[MAX_VEHICULOS];
    int total_todos;
    int total_filt = 0;
    int por_pag = 5;
    int inicio;
    int i, y;
    unsigned int c0, c4, c3, c2;

    ui_encabezado(ancho, "Thor Engine - Panel de Taller (Mecanico)", "Todos los vehiculos registrados y su diagnostico tecnico", sesion_nombre, "Perfil: Mecanico");

    /* Barra de controles */
    ui_campo_texto(24, 108, 250, 36, "Buscar por placa", filtro_placa, MAX_PLACA, 40, &campo_activo, 0, 0);

    c0 = filtro_grav == 0 ? UI_COL_PRIMARIO : UI_COL_CLARO;
    c4 = filtro_grav == 4 ? UI_COL_ROJO : UI_COL_CLARO;
    c3 = filtro_grav == 3 ? UI_COL_NARANJA : UI_COL_CLARO;
    c2 = filtro_grav == 2 ? UI_COL_AMARILLO : UI_COL_CLARO;

    if (ui_boton(290, 108, 90, 36, "Todos", c0, UI_COL_PRIMARIO_H, filtro_grav == 0 ? UI_COL_BLANCO : UI_COL_TEXTO, 16))
    {
        filtro_grav = 0;
        pag_mecanico = 0;
        confirmar_eliminar_id = -1;
    }
    if (ui_boton(388, 108, 90, 36, "Critica", c4, UI_COL_ROJO_H, filtro_grav == 4 ? UI_COL_BLANCO : UI_COL_TEXTO, 16))
    {
        filtro_grav = 4;
        pag_mecanico = 0;
        confirmar_eliminar_id = -1;
    }
    if (ui_boton(486, 108, 80, 36, "Alta", c3, UI_COL_NARANJA, filtro_grav == 3 ? UI_COL_BLANCO : UI_COL_TEXTO, 16))
    {
        filtro_grav = 3;
        pag_mecanico = 0;
        confirmar_eliminar_id = -1;
    }
    if (ui_boton(574, 108, 118, 36, "Media/Baja", c2, UI_COL_AMARILLO, filtro_grav == 2 ? UI_COL_BLANCO : UI_COL_TEXTO, 16))
    {
        filtro_grav = 2;
        pag_mecanico = 0;
        confirmar_eliminar_id = -1;
    }

    if (ui_boton(ancho - 364, 106, 180, 38, "+ Agregar vehiculo", UI_COL_VERDE, UI_COL_VERDE_H, UI_COL_BLANCO, 17))
    {
        limpiar_form_carro();
        ir_a_pantalla(PANT_FORM_CARRO);
        return;
    }
    if (ui_boton(ancho - 174, 106, 150, 38, "Cerrar sesion", UI_COL_SECUNDARIO, UI_COL_SECUNDARIO_H, UI_COL_BLANCO, 17))
    {
        cerrar_sesion();
        return;
    }

    total_todos = datos_listar_todos_vehiculos(todos, MAX_VEHICULOS);
    for (i = 0; i < total_todos; i++)
    {
        char placa[MAX_PLACA];
        int grav = 0;
        int tiene_diag = 0;
        int pasa_grav = 1;

        datos_obtener_vehiculo(todos[i], NULL, NULL, NULL, NULL, placa, NULL, NULL, NULL, NULL);
        if (!contiene_texto_mayus(placa, filtro_placa))
        {
            continue;
        }

        if (datos_obtener_ultimo_diagnostico(todos[i], NULL, NULL, NULL, NULL, NULL, NULL, &grav, NULL, NULL, NULL, NULL, NULL) == DATOS_OK)
        {
            tiene_diag = 1;
        }

        if (filtro_grav == 4)
        {
            pasa_grav = tiene_diag && (grav == GRAVEDAD_CRITICA);
        }
        else
        {
            if (filtro_grav == 3)
            {
                pasa_grav = tiene_diag && (grav == GRAVEDAD_ALTA);
            }
            else
            {
                if (filtro_grav == 2)
                {
                    pasa_grav = tiene_diag && (grav == GRAVEDAD_MEDIA || grav == GRAVEDAD_BAJA);
                }
            }
        }

        if (pasa_grav)
        {
            filtrados[total_filt] = todos[i];
            total_filt++;
        }
    }

    if (pag_mecanico * por_pag >= total_filt && pag_mecanico > 0)
    {
        pag_mecanico = 0;
    }

    if (total_filt == 0)
    {
        ui_panel(24, 164, ancho - 48, 100, UI_COL_TARJETA, UI_COL_BORDE);
        ui_texto(48, 200, "No hay vehiculos que coincidan con el filtro.", 21, UI_COL_SUBTEXTO);
        return;
    }

    inicio = pag_mecanico * por_pag;
    y = 162;

    for (i = inicio; i < total_filt && i < inicio + por_pag; i++)
    {
        int id_dueno = 0;
        char nom_dueno[MAX_TEXTO_CORTO];
        char marca[MAX_TEXTO_CORTO], modelo[MAX_TEXTO_CORTO], placa[MAX_PLACA];
        int anio = 0, mant = 0, trans = 0;
        float km = 0.0f, cons = 0.0f;
        int falla = -1, grav = 0, estado = 0;
        float prob = 0.0f, cmin = 0.0f, cmax = 0.0f;
        int tiene_diag = 0;
        int en_confirm;
        char titulo[256];
        char detalle[200];

        datos_obtener_vehiculo(filtrados[i], &id_dueno, marca, modelo, &anio, placa, &km, &mant, &cons, &trans);
        datos_obtener_usuario_nombre(id_dueno, nom_dueno);
        if (datos_obtener_ultimo_diagnostico(
                filtrados[i], NULL, NULL, NULL, NULL, &falla, &prob, &grav, &cmin, &cmax, NULL, NULL, &estado) == DATOS_OK)
        {
            tiene_diag = 1;
        }

        ui_panel(24, y, ancho - 48, 100, UI_COL_TARJETA, UI_COL_BORDE);
        ui_badge(40, y + 16, 104, 28, placa, UI_COL_HEADER, UI_COL_BLANCO, 16);

        snprintf(titulo, sizeof(titulo), "%s %s (%d)  -  Dueno: %s", marca, modelo, anio, nom_dueno);
        ui_texto(158, y + 18, titulo, 20, UI_COL_TEXTO);

        if (tiene_diag)
        {
            snprintf(
                detalle,
                sizeof(detalle),
                "Falla: %s (%.1f%%)  |  Est. taller: $%.0f-$%.0f USD  |  %.1fh",
                rec_nombre_falla(falla),
                prob * 100.0f,
                rec_ajustar_costo_anio(cmin, anio),
                rec_ajustar_costo_anio(cmax, anio),
                rec_horas_estimadas(falla));
            ui_texto(40, y + 58, detalle, 17, UI_COL_SUBTEXTO);

            ui_badge(ancho - 580, y + 16, 95, 26, rec_nombre_gravedad(grav), ui_color_gravedad(grav), UI_COL_BLANCO, 15);
            ui_badge(ancho - 477, y + 16, 105, 26, datos_nombre_estado(estado), ui_color_estado(estado), UI_COL_BLANCO, 15);

            if (ui_boton(ancho - 362, y + 26, 120, 44, "Ver detalle", UI_COL_PRIMARIO, UI_COL_PRIMARIO_H, UI_COL_BLANCO, 17))
            {
                veh_sel_id = filtrados[i];
                ir_a_pantalla(PANT_MECANICO_DETALLE);
                return;
            }
        }
        else
        {
            ui_texto(40, y + 58, "Sin diagnostico registrado todavia.", 17, UI_COL_SUBTEXTO);
        }

        if (ui_boton(ancho - 234, y + 26, 90, 44, "Evaluar", UI_COL_CLARO, UI_COL_CLARO_H, UI_COL_TEXTO, 17))
        {
            veh_sel_id = filtrados[i];
            limpiar_sintomas();
            ir_a_pantalla(PANT_SINTOMAS);
            return;
        }

        en_confirm = (confirmar_eliminar_id == filtrados[i]);
        if (ui_boton(
                ancho - 136,
                y + 26,
                98,
                44,
                en_confirm ? "Confirmar?" : "Eliminar",
                en_confirm ? UI_COL_ROJO_H : UI_COL_ROJO,
                UI_COL_ROJO_H,
                UI_COL_BLANCO,
                16))
        {
            if (en_confirm)
            {
                datos_eliminar_vehiculo(filtrados[i]);
                if (veh_sel_id == filtrados[i])
                {
                    veh_sel_id = -1;
                }
                confirmar_eliminar_id = -1;
                return;
            }
            else
            {
                confirmar_eliminar_id = filtrados[i];
            }
        }

        y += 108;
    }

    if (total_filt > por_pag)
    {
        char pag_txt[48];
        int total_pags = (total_filt + por_pag - 1) / por_pag;
        snprintf(pag_txt, sizeof(pag_txt), "Pagina %d de %d", pag_mecanico + 1, total_pags);
        ui_texto(ancho / 2 - 55, alto - 42, pag_txt, 17, UI_COL_SUBTEXTO);

        if (pag_mecanico > 0)
        {
            if (ui_boton(24, alto - 50, 120, 34, "< Anterior", UI_COL_CLARO, UI_COL_CLARO_H, UI_COL_TEXTO, 16))
            {
                pag_mecanico--;
                confirmar_eliminar_id = -1;
            }
        }
        if ((pag_mecanico + 1) * por_pag < total_filt)
        {
            if (ui_boton(ancho - 144, alto - 50, 120, 34, "Siguiente >", UI_COL_CLARO, UI_COL_CLARO_H, UI_COL_TEXTO, 16))
            {
                pag_mecanico++;
                confirmar_eliminar_id = -1;
            }
        }
    }
}

static void pantalla_mecanico_detalle(int ancho, int alto)
{
    int id_dueno = 0;
    char nom_dueno[MAX_TEXTO_CORTO];
    char marca[MAX_TEXTO_CORTO], modelo[MAX_TEXTO_CORTO], placa[MAX_PLACA];
    int anio = 0, mant = 0, trans = 0;
    float km = 0.0f, cons = 0.0f;
    int id_diag = -1, falla = 0, grav = 1, estado = 0;
    char fecha[MAX_FECHA];
    int sint[NUM_SINTOMAS];
    float probs[NUM_FALLAS];
    int orden[NUM_FALLAS];
    float prob = 0.0f, cmin = 0.0f, cmax = 0.0f;
    char rec[MAX_RECOMENDACION];
    char nota[MAX_NOTA];
    float tot_min, tot_max, mo_min, mo_max, rep_min, rep_max, hrs;
    char linea[240];
    int i, y;
    const char *emerg;

    (void)alto;

    ui_encabezado(ancho, "Thor Engine - Diagnostico Tecnico", "Vista especializada para mecanico", sesion_nombre, "Perfil: Mecanico");

    if (datos_obtener_vehiculo(veh_sel_id, &id_dueno, marca, modelo, &anio, placa, &km, &mant, &cons, &trans) != DATOS_OK)
    {
        ir_a_pantalla(PANT_MECANICO_PANEL);
        return;
    }
    datos_obtener_usuario_nombre(id_dueno, nom_dueno);

    if (datos_obtener_ultimo_diagnostico(
            veh_sel_id, &id_diag, fecha, sint, probs, &falla, &prob, &grav, &cmin, &cmax, rec, nota, &estado) != DATOS_OK)
    {
        ir_a_pantalla(PANT_MECANICO_PANEL);
        return;
    }

    ordenar_fallas_desc(probs, orden);

    if (ui_boton(24, 86, 180, 36, "< Volver al panel", UI_COL_CLARO, UI_COL_CLARO_H, UI_COL_TEXTO, 17))
    {
        ir_a_pantalla(PANT_MECANICO_PANEL);
        return;
    }
    if (ui_boton(ancho - 224, 86, 200, 36, "Re-evaluar sintomas", UI_COL_PRIMARIO, UI_COL_PRIMARIO_H, UI_COL_BLANCO, 17))
    {
        for (i = 0; i < NUM_SINTOMAS; i++)
        {
            sint_sel[i] = sint[i];
        }
        snprintf(in_nota, sizeof(in_nota), "%s", nota);
        ir_a_pantalla(PANT_SINTOMAS);
        return;
    }

    /* Columna izquierda: vehiculo + sintomas + top 5 fallas */
    ui_panel(24, 134, 580, 210, UI_COL_TARJETA, UI_COL_BORDE);
    snprintf(linea, sizeof(linea), "%s %s (%d)", marca, modelo, anio);
    ui_texto(40, 146, linea, 24, UI_COL_TEXTO);
    ui_badge(470, 146, 116, 28, placa, UI_COL_HEADER, UI_COL_BLANCO, 16);

    snprintf(linea, sizeof(linea), "Dueno: %s  |  Fecha: %s", nom_dueno, fecha);
    ui_texto(40, 180, linea, 16, UI_COL_SUBTEXTO);
    snprintf(
        linea,
        sizeof(linea),
        "Km: %.0f  |  Consumo: %.1f km/L  |  Mant: %s  |  %s",
        km, cons, mant ? "Al dia" : "Atrasado", trans == TRANS_AUTOMATICO ? "Automatico" : "Manual");
    ui_texto(40, 202, linea, 16, UI_COL_TEXTO);

    ui_texto(40, 232, "Sintomas reportados:", 17, UI_COL_PRIMARIO);
    linea[0] = '\0';
    for (i = 0; i < NUM_SINTOMAS; i++)
    {
        if (sint[i])
        {
            if (linea[0] != '\0' && strlen(linea) + 3 < sizeof(linea))
            {
                strcat(linea, ", ");
            }
            if (strlen(linea) + strlen(rec_nombre_sintoma(i)) + 2 < sizeof(linea))
            {
                strcat(linea, rec_nombre_sintoma(i));
            }
        }
    }
    ui_texto_multilinea(40, 254, 548, linea, 16, UI_COL_TEXTO);

    /* Top 5 fallas */
    ui_panel(24, 356, 580, 380, UI_COL_TARJETA, UI_COL_BORDE);
    ui_texto(40, 370, "Top 5 fallas segun el motor de IA", 21, UI_COL_TEXTO);

    y = 410;
    for (i = 0; i < 5; i++)
    {
        int id_f = orden[i];
        snprintf(linea, sizeof(linea), "%d) %s", i + 1, rec_nombre_falla(id_f));
        ui_texto(40, y, linea, 17, UI_COL_TEXTO);
        snprintf(linea, sizeof(linea), "%.1f%%", probs[id_f] * 100.0f);
        ui_texto(530, y, linea, 17, UI_COL_TEXTO);
        ui_barra_progreso(40, y + 23, 544, 14, probs[id_f], ui_color_gravedad(rec_gravedad_base(id_f)), UI_COL_CLARO);
        y += 56;
    }

    if (nota[0] != '\0')
    {
        snprintf(linea, sizeof(linea), "Nota cliente: %s", nota);
        ui_texto(40, 696, linea, 15, UI_COL_SUBTEXTO);
    }

    /* Columna derecha: guia tecnica + estado + desglose de costos */
    ui_panel(620, 134, ancho - 644, 344, UI_COL_TARJETA, UI_COL_BORDE);
    ui_texto(640, 148, "Guia tecnica de inspeccion", 22, UI_COL_TEXTO);
    ui_badge(ancho - 170, 148, 128, 28, rec_nombre_gravedad(grav), ui_color_gravedad(grav), UI_COL_BLANCO, 16);

    snprintf(linea, sizeof(linea), "Falla principal: %s (%.1f%%)", rec_nombre_falla(falla), prob * 100.0f);
    ui_texto(640, 184, linea, 19, UI_COL_PRIMARIO);

    y = ui_texto_multilinea(640, 216, ancho - 684, rec_texto_mecanico(falla), 17, UI_COL_TEXTO);

    emerg = rec_accion_emergencia(falla);
    if (emerg != NULL && emerg[0] != '\0')
    {
        ui_panel(640, y + 8, ancho - 684, 58, 0xFEF2F2FF, UI_COL_ROJO);
        ui_texto_multilinea(650, y + 16, ancho - 704, emerg, 15, UI_COL_ROJO);
    }

    ui_texto(640, 392, "Estado del trabajo:", 17, UI_COL_SUBTEXTO);
    if (ui_boton(
            640, 418, 160, 38, "Pendiente",
            estado == EST_PENDIENTE ? UI_COL_AMARILLO : UI_COL_CLARO,
            UI_COL_AMARILLO,
            estado == EST_PENDIENTE ? UI_COL_BLANCO : UI_COL_TEXTO,
            16))
    {
        datos_cambiar_estado_diagnostico(id_diag, EST_PENDIENTE);
    }
    if (ui_boton(
            810, 418, 160, 38, "En revision",
            estado == EST_EN_REVISION ? UI_COL_PRIMARIO : UI_COL_CLARO,
            UI_COL_PRIMARIO_H,
            estado == EST_EN_REVISION ? UI_COL_BLANCO : UI_COL_TEXTO,
            16))
    {
        datos_cambiar_estado_diagnostico(id_diag, EST_EN_REVISION);
    }
    if (ui_boton(
            980, 418, 160, 38, "Reparado",
            estado == EST_REPARADO ? UI_COL_VERDE : UI_COL_CLARO,
            UI_COL_VERDE_H,
            estado == EST_REPARADO ? UI_COL_BLANCO : UI_COL_TEXTO,
            16))
    {
        datos_cambiar_estado_diagnostico(id_diag, EST_REPARADO);
    }

    /* Desglose de costos para este carro */
    tot_min = rec_ajustar_costo_anio(cmin, anio);
    tot_max = rec_ajustar_costo_anio(cmax, anio);
    mo_min = rec_ajustar_costo_anio(rec_mano_obra_min_usd(falla), anio);
    mo_max = rec_ajustar_costo_anio(rec_mano_obra_max_usd(falla), anio);
    rep_min = tot_min - mo_min;
    rep_max = tot_max - mo_max;
    if (rep_min < 0.0f)
    {
        rep_min = 0.0f;
    }
    if (rep_max < rep_min)
    {
        rep_max = rep_min;
    }
    hrs = rec_horas_estimadas(falla);

    ui_panel(620, 492, ancho - 644, 244, UI_COL_TARJETA, UI_COL_BORDE);
    snprintf(linea, sizeof(linea), "Presupuesto estimado (%s %s %d)", marca, modelo, anio);
    ui_texto(640, 506, linea, 21, UI_COL_TEXTO);
    DrawRectangle(640, 538, ancho - 684, 1, GetColor(UI_COL_BORDE));

    snprintf(linea, sizeof(linea), "Repuestos estimados:        $%.0f - $%.0f USD", rep_min, rep_max);
    ui_texto(640, 554, linea, 18, UI_COL_TEXTO);

    snprintf(linea, sizeof(linea), "Mano de obra estimada:      $%.0f - $%.0f USD", mo_min, mo_max);
    ui_texto(640, 586, linea, 18, UI_COL_TEXTO);

    snprintf(linea, sizeof(linea), "Horas de taller aprox.:     %.1f h", hrs);
    ui_texto(640, 618, linea, 18, UI_COL_SUBTEXTO);

    DrawRectangle(640, 650, ancho - 684, 1, GetColor(UI_COL_BORDE));
    snprintf(linea, sizeof(linea), "TOTAL ESTIMADO:  $%.0f - $%.0f USD", tot_min, tot_max);
    ui_texto(640, 666, linea, 24, UI_COL_VERDE);
}

void pantallas_actualizar_y_dibujar(int ancho, int alto)
{
    switch (pant_actual)
    {
    case PANT_LOGIN:
        pantalla_login(ancho, alto);
        break;
    case PANT_REGISTRO:
        pantalla_registro(ancho, alto);
        break;
    case PANT_CLIENTE_CARROS:
        pantalla_cliente_carros(ancho, alto);
        break;
    case PANT_FORM_CARRO:
        pantalla_form_carro(ancho, alto);
        break;
    case PANT_SINTOMAS:
        pantalla_sintomas(ancho, alto);
        break;
    case PANT_RESULTADO:
        pantalla_resultado_cliente(ancho, alto);
        break;
    case PANT_MECANICO_PANEL:
        pantalla_mecanico_panel(ancho, alto);
        break;
    case PANT_MECANICO_DETALLE:
        pantalla_mecanico_detalle(ancho, alto);
        break;
    default:
        pantalla_login(ancho, alto);
        break;
    }
}
