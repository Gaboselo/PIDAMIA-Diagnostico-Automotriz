#include "datos_app.h"
#include "diagnostico.h"
#include "pantallas.h"
#include "ui_raylib.h"
#include "raylib.h"
#include <stdio.h>

#define VENTANA_ANCHO 1200
#define VENTANA_ALTO 760

int main(void)
{
    int res_ia;

    res_ia = ia_inicializar("data");
    if (res_ia != IA_OK)
    {
        printf("Error al inicializar el motor de IA (codigo %d).\n", res_ia);
        printf("Asegurate de ejecutar pidamia.exe desde la raiz del proyecto.\n");
        return 1;
    }

    datos_inicializar();
    pantallas_inicializar();

    InitWindow(VENTANA_ANCHO, VENTANA_ALTO, "Thor Engine - Diagnostico Automotriz");
    ui_iniciar_fuente();
    ui_iniciar_logo();
    SetTargetFPS(60);

    while (!WindowShouldClose())
    {
        BeginDrawing();
        ClearBackground(GetColor(UI_COL_FONDO));
        pantallas_actualizar_y_dibujar(VENTANA_ANCHO, VENTANA_ALTO);
        EndDrawing();
    }

    ui_liberar_logo();
    ui_liberar_fuente();
    CloseWindow();
    datos_cerrar();
    ia_liberar();
    return 0;
}
