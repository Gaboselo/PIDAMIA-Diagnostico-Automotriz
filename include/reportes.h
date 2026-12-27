#ifndef REPORTES_H
#define REPORTES_H

#include <sqlite3.h>

/* Exportacion de reporte tecnico de un diagnostico */
int reporte_tecnico_txt(sqlite3 *db, int id_diagnostico, const char *ruta_salida);
int reporte_tecnico_csv(sqlite3 *db, int id_diagnostico, const char *ruta_salida);

/* Exportacion de reporte estadistico general */
int reporte_estadistico_txt(sqlite3 *db, const char *ruta_salida);
int reporte_estadistico_csv(sqlite3 *db, const char *ruta_salida);

/* Menu interactivo de consola (sin struct) */
void reportes_menu_gestion(sqlite3 *db);

#endif
