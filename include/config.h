#ifndef CONFIG_H
#define CONFIG_H

#define _CRT_SECURE_NO_WARNINGS

/* Longitudes de cadenas */
#define MAX_STR  50
#define MAX_DESC 150

/* Capacidad inicial para arreglos dinamicos */
#define CAP_INICIAL 10

/* Rango valido para anios de vehiculos */
#define ANIO_MIN 1950
#define ANIO_MAX 2026

/* Rutas de archivos de datos */
#define RUTA_VEHICULOS    "data/vehiculos.bin"
#define RUTA_SINTOMAS_CAT "data/sintomas_cat.txt"
#define RUTA_HISTORIAL    "data/historial.bin"
#define RUTA_CONOCIMIENTO "data/conocimiento.txt"
#define RUTA_USUARIOS     "data/usuarios.bin"

/* Codigos de tipo de combustible */
#define COMB_GASOLINA  1
#define COMB_DIESEL    2
#define COMB_HIBRIDO   3
#define COMB_ELECTRICO 4

/* Codigos de tipo de transmision */
#define TRANS_MANUAL     1
#define TRANS_AUTOMATICA 2

/* Codigos de estado general del vehiculo */
#define EST_EXCELENTE  1
#define EST_BUENO      2
#define EST_REGULAR    3
#define EST_DEFICIENTE 4

/* Niveles de gravedad de fallas */
#define GRAV_BAJA    1
#define GRAV_MEDIA   2
#define GRAV_ALTA    3
#define GRAV_CRITICA 4

#endif