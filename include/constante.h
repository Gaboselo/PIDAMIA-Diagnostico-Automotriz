#ifndef CONSTANTES_H
#define CONSTANTES_H

/* =========================================================
 * CATALOGO DE SINTOMAS (Indices de 0 a NUM_SINTOMAS - 1)
 * En un vector de sintomas: 1 = presente, 0 = ausente
 * ========================================================= */

#define NUM_SINTOMAS 19
#define MAX_TEXTO_CORTO 64
#define MAX_RECOMENDACION 256

#define SINT_HUMO_NEGRO 0              /* Humo negro */
#define SINT_HUMO_BLANCO 1             /* Humo blanco */
#define SINT_RECALENTAMIENTO 2         /* Recalentamiento */
#define SINT_LUCES_ENCENDIDAS 3        /* Luces encendidas (motor, aceite, etc.) */
#define SINT_PERDIDA_POTENCIA 4        /* Perdida de potencia */
#define SINT_SONIDO_TRANSMISION 5      /* Sonido raro de transmision */
#define SINT_CORCOBEO 6                /* Corcobeo */
#define SINT_SONIDO_DAR_VUELTA 7       /* Sonido al dar una vuelta */
#define SINT_VIBRACION_CARRO 8         /* Vibracion en el carro */
#define SINT_CARRO_VA_UN_LADO 9        /* Carro se va a un lado */
#define SINT_NO_REALIZA_VELOCIDADES 10 /* No realiza las velocidades */
#define SINT_FRENOS_SUAVES 11          /* Frenos suaves */
#define SINT_ARRANCA_FORZADO 12        /* El carro arranca forzado */
#define SINT_BOTA_ACEITE_DEBAJO 13     /* Bota aceite por debajo */
#define SINT_APAGA_TIEMPO_PARADO 14    /* Se apaga si dura mucho tiempo parado */
#define SINT_NO_ENCIENDE_SIN_CLUTCH 15 /* El carro no enciende sin apretar el clutch */
#define SINT_VOLANTE_DURO 16           /* El volante esta duro */
#define SINT_APAGA_EN_SUBIDAS 17       /* El carro se apaga en subidas */
#define SINT_MOTOR_TOSE_ARRANCAR 18    /* El motor tose cuando arranca */

/* =========================================================
 * CATALOGO DE FALLAS BASICAS (Indices de 0 a NUM_FALLAS - 1)
 * ========================================================= */

#define NUM_FALLAS 15

#define FALLA_SISTEMA_INYECCION 0       /* Inyectores sucios/fallando, mezcla rica */
#define FALLA_COMBUSTIBLE_PRESION 1     /* Bomba de gasolina debil o filtro tapado */
#define FALLA_ENCENDIDO_BUJIAS 2        /* Bujias, cables o bobinas en mal estado */
#define FALLA_SISTEMA_ENFRIAMIENTO 3    /* Termostato, refrigerante, bomba agua o radiador */
#define FALLA_EMPAQUE_CULATA 4          /* Paso de refrigerante/aceite hacia camara */
#define FALLA_LUBRICACION_SELLOS 5      /* Fuga por carter, estoperas o nivel bajo aceite */
#define FALLA_SENSOR_INTERRUPTOR 6      /* Sensores de motor o interruptor de clutch/arranque */
#define FALLA_TRANSMISION_EMBRAGUE 7    /* Caja, sincronizadores, aceite caja o clutch */
#define FALLA_TREN_DELANTERO_EJES 8     /* Homocineticas, rotulas, terminales o rodamientos */
#define FALLA_NEUMATICOS_ALINEACION 9   /* Presion desigual, desgaste o desalineacion */
#define FALLA_BALANCEO_SOPORTES 10      /* Rines desbalanceados o soportes de motor/caja */
#define FALLA_SISTEMA_FRENOS 11         /* Liquido de frenos bajo, aire o bomba/cilindros */
#define FALLA_DIRECCION_ASISTIDA 12     /* Bomba direccion hidraulica, correa o liquido */
#define FALLA_BATERIA_ALTERNADOR 13     /* Bateria descargada/vieja o alternador cargando mal */
#define FALLA_ADMISION_SENSORES_AIRE 14 /* Fugas de vacio, sensor MAF/MAP o cuerpo aceleracion */

/* =========================================================
 * NIVELES DE GRAVEDAD
 * ========================================================= */
#define GRAVEDAD_BAJA 1
#define GRAVEDAD_MEDIA 2
#define GRAVEDAD_ALTA 3
#define GRAVEDAD_CRITICA 4

#endif
