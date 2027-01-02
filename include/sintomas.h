#ifndef SINTOMAS_H
#define SINTOMAS_H

#include <sqlite3.h>
#include "constante.h"

/* Listado y busquedas del catalogo de sintomas (0..18) */
int sintomas_listar_todos(sqlite3 *db);
int sintomas_listar_categorias(sqlite3 *db);
int sintomas_listar_por_categoria(sqlite3 *db, const char *categoria);
int sintomas_buscar(sqlite3 *db, const char *texto);

/* Captura interactiva del vector binario sintomas[NUM_SINTOMAS] (0 o 1) */
int sintomas_capturar_vector(sqlite3 *db, int sintomas[NUM_SINTOMAS]);

/* Historial de diagnosticos y sintomas reportados */
int sintomas_historial_vehiculo(sqlite3 *db, int id_vehiculo);
int sintomas_historial_por_sintoma(sqlite3 *db, int id_sintoma);
int sintomas_mostrar_detalle_diagnostico(sqlite3 *db, int id_diagnostico);

/* Consulta de base de conocimiento de fallas (0..14) */
int fallas_listar_catalogo(sqlite3 *db);
int fallas_mostrar_detalle(sqlite3 *db, int id_falla);

/* Helper de texto para nivel de gravedad (1..4) */
const char *sintomas_texto_gravedad(int gravedad);

/* Menus interactivos de consola (sin struct) */
void sintomas_menu_gestion(sqlite3 *db);

#endif
