#include "recomendaciones.h"
#include <stdio.h>

/* =========================================================
 * CATALOGO DE SINTOMAS (arreglos paralelos, 0..NUM_SINTOMAS-1)
 * ========================================================= */

static const char *NOMBRES_SINTOMAS[NUM_SINTOMAS] = {

    "Humo negro",
    "Humo blanco",
    "Recalentamiento",
    "Luces encendidas en tablero",
    "Perdida de potencia",
    "Sonido raro en transmision",
    "Corcobeo",
    "Sonido al dar vuelta",
    "Vibracion en el vehiculo",
    "Vehiculo se va hacia un lado",
    "No realiza las velocidades",
    "Frenos suaves",
    "Arranque forzado",
    "Bota aceite por debajo",
    "Se apaga tras tiempo parado",
    "No enciende sin apretar clutch",
    "Volante duro",
    "Se apaga en subidas",
    "Motor tose al arrancar"

};

/* =========================================================
 * CATALOGO DE FALLAS (arreglos paralelos, 0..NUM_FALLAS-1)
 * ========================================================= */

static const char *NOMBRES_FALLAS[NUM_FALLAS] = {

    "Sistema de inyeccion",
    "Combustible y presion",
    "Encendido y bujias",
    "Sistema de enfriamiento",
    "Empaque de culata",
    "Lubricacion y sellos",
    "Sensor o interruptor",
    "Transmision y embrague",
    "Tren delantero y ejes",
    "Neumaticos y alineacion",
    "Balanceo y soportes",
    "Sistema de frenos",
    "Direccion asistida",
    "Bateria y alternador",
    "Admision y sensores de aire"

};

static const int GRAVEDAD_BASE_FALLAS[NUM_FALLAS] = {

    GRAVEDAD_MEDIA,   /* 0: Sistema de inyeccion */
    GRAVEDAD_MEDIA,   /* 1: Combustible y presion */
    GRAVEDAD_MEDIA,   /* 2: Encendido y bujias */
    GRAVEDAD_ALTA,    /* 3: Sistema de enfriamiento */
    GRAVEDAD_CRITICA, /* 4: Empaque de culata */
    GRAVEDAD_ALTA,    /* 5: Lubricacion y sellos */
    GRAVEDAD_BAJA,    /* 6: Sensor o interruptor */
    GRAVEDAD_ALTA,    /* 7: Transmision y embrague */
    GRAVEDAD_ALTA,    /* 8: Tren delantero y ejes */
    GRAVEDAD_MEDIA,   /* 9: Neumaticos y alineacion */
    GRAVEDAD_BAJA,    /* 10: Balanceo y soportes */
    GRAVEDAD_CRITICA, /* 11: Sistema de frenos */
    GRAVEDAD_ALTA,    /* 12: Direccion asistida */
    GRAVEDAD_MEDIA,   /* 13: Bateria y alternador */
    GRAVEDAD_MEDIA    /* 14: Admision y sensores de aire */
};

/* Costos estimados en USD (repuestos + mano de obra referencial) */
static const float COSTO_MIN_USD[NUM_FALLAS] = {

    80.0f,  /* 0: Sistema de inyeccion */
    60.0f,  /* 1: Combustible y presion */
    40.0f,  /* 2: Encendido y bujias */
    70.0f,  /* 3: Sistema de enfriamiento */
    350.0f, /* 4: Empaque de culata */
    50.0f,  /* 5: Lubricacion y sellos */
    25.0f,  /* 6: Sensor o interruptor */
    180.0f, /* 7: Transmision y embrague */
    120.0f, /* 8: Tren delantero y ejes */
    30.0f,  /* 9: Neumaticos y alineacion */
    35.0f,  /* 10: Balanceo y soportes */
    90.0f,  /* 11: Sistema de frenos */
    100.0f, /* 12: Direccion asistida */
    80.0f,  /* 13: Bateria y alternador */
    50.0f   /* 14: Admision y sensores de aire */
};

static const float COSTO_MAX_USD[NUM_FALLAS] = {

    300.0f, /* 0: Sistema de inyeccion */
    250.0f, /* 1: Combustible y presion */
    180.0f, /* 2: Encendido y bujias */
    350.0f, /* 3: Sistema de enfriamiento */
    900.0f, /* 4: Empaque de culata */
    280.0f, /* 5: Lubricacion y sellos */
    150.0f, /* 6: Sensor o interruptor */
    850.0f, /* 7: Transmision y embrague */
    450.0f, /* 8: Tren delantero y ejes */
    200.0f, /* 9: Neumaticos y alineacion */
    190.0f, /* 10: Balanceo y soportes */
    400.0f, /* 11: Sistema de frenos */
    420.0f, /* 12: Direccion asistida */
    320.0f, /* 13: Bateria y alternador */
    220.0f  /* 14: Admision y sensores de aire */
};

/* Mano de obra estimada en USD (incluida dentro del rango total) */
static const float MANO_OBRA_MIN_USD[NUM_FALLAS] = {

    35.0f,  /* 0: Sistema de inyeccion */
    30.0f,  /* 1: Combustible y presion */
    20.0f,  /* 2: Encendido y bujias */
    35.0f,  /* 3: Sistema de enfriamiento */
    200.0f, /* 4: Empaque de culata */
    25.0f,  /* 5: Lubricacion y sellos */
    15.0f,  /* 6: Sensor o interruptor */
    100.0f, /* 7: Transmision y embrague */
    50.0f,  /* 8: Tren delantero y ejes */
    15.0f,  /* 9: Neumaticos y alineacion */
    20.0f,  /* 10: Balanceo y soportes */
    40.0f,  /* 11: Sistema de frenos */
    45.0f,  /* 12: Direccion asistida */
    20.0f,  /* 13: Bateria y alternador */
    25.0f   /* 14: Admision y sensores de aire */
};

static const float MANO_OBRA_MAX_USD[NUM_FALLAS] = {

    110.0f, /* 0: Sistema de inyeccion */
    95.0f,  /* 1: Combustible y presion */
    70.0f,  /* 2: Encendido y bujias */
    140.0f, /* 3: Sistema de enfriamiento */
    500.0f, /* 4: Empaque de culata */
    130.0f, /* 5: Lubricacion y sellos */
    60.0f,  /* 6: Sensor o interruptor */
    420.0f, /* 7: Transmision y embrague */
    180.0f, /* 8: Tren delantero y ejes */
    55.0f,  /* 9: Neumaticos y alineacion */
    85.0f,  /* 10: Balanceo y soportes */
    150.0f, /* 11: Sistema de frenos */
    170.0f, /* 12: Direccion asistida */
    90.0f,  /* 13: Bateria y alternador */
    95.0f   /* 14: Admision y sensores de aire */
};

/* Horas aproximadas de taller */
static const float HORAS_ESTIMADAS[NUM_FALLAS] = {

    2.0f,  /* 0: Sistema de inyeccion */
    1.5f,  /* 1: Combustible y presion */
    1.0f,  /* 2: Encendido y bujias */
    2.5f,  /* 3: Sistema de enfriamiento */
    10.0f, /* 4: Empaque de culata */
    2.0f,  /* 5: Lubricacion y sellos */
    1.0f,  /* 6: Sensor o interruptor */
    6.0f,  /* 7: Transmision y embrague */
    3.0f,  /* 8: Tren delantero y ejes */
    1.0f,  /* 9: Neumaticos y alineacion */
    1.5f,  /* 10: Balanceo y soportes */
    2.0f,  /* 11: Sistema de frenos */
    2.5f,  /* 12: Direccion asistida */
    1.5f,  /* 13: Bateria y alternador */
    1.5f   /* 14: Admision y sensores de aire */
};

static const char *RECOMENDACIONES_BASE[NUM_FALLAS] = {

    "Limpiar/calibrar inyectores, revisar regulador de presion y escanear mezcla.",
    "Revisar presion de la bomba de gasolina y reemplazar el filtro de combustible.",
    "Inspeccionar bujias, cables y bobinas de encendido; cambiar piezas desgastadas.",
    "Revisar refrigerante, termostato, radiador y bomba de agua en las proximas 48 h.",
    "Realizar prueba de compresion y fugas en culata; no exigir el motor.",
    "Verificar nivel de aceite y buscar fugas en carter, empaques y estoperas.",
    "Escanear codigos OBD-II y revisar conector/interruptor de clutch o sensores.",
    "Revisar nivel/estado de aceite de caja, sincronizadores y sistema de embrague.",
    "Inspeccionar homocineticas, rotulas, terminales y rodamientos del tren delantero.",
    "Verificar presion de neumaticos, desgaste irregular y realizar alineacion.",
    "Balancear rines y revisar estado de soportes de motor y transmision.",
    "Inspeccionar liquido de frenos, purgar aire y revisar pastillas, bomba y cilindros.",
    "Revisar nivel de liquido hidraulico, correa y bomba de direccion asistida.",
    "Probar voltaje de bateria y carga del alternador; limpiar bornes sulfatados.",
    "Buscar fugas de vacio, limpiar cuerpo de aceleracion y revisar sensor MAF/MAP."};

/* Guia tecnica para la vista de mecanico */
static const char *RECOMENDACIONES_MECANICO[NUM_FALLAS] = {

    "OBD-II fuel trim (STFT/LTFT). Prueba de estanqueidad y caudal en banco de inyectores; medir presion en riel.",
    "Manometro en linea de combustible (verificar presion en arranque y carga). Revisar rele, filtro y consumo de bomba.",
    "Verificar luz de electrodos, resistencia de cables y pulso de bobinas con osciloscopio o probador de chispa.",
    "Prueba de presion al sistema de enfriamiento. Revisar apertura de termostato, electroventilador y bomba de agua.",
    "Prueba de compresion seca/humeda, fuga de cilindros y test quimico de CO2 en refrigerante. Revisar planitud de culata.",
    "Inspeccion con luz UV/tinte en estoperas de ciguenal, tapa de valvulas y carter. Medir presion de aceite en caliente.",
    "Leer DTC congelados y datos en vivo. Comprobar continuidad de arnes, masas e interruptor de pedal de clutch.",
    "Drenar muestra de valvulina para descartar limalla. Revisar juego axial, bombin/guaya y plato/disco de embrague.",
    "Revisar holgura en rotulas, terminales, bujes y tricetas en elevador. Inspeccionar guardapolvos y rodamientos.",
    "Medir profundidad de banda, presion en frio y parametros de camber, caster y convergencia en alineadora.",
    "Balanceo dinamico de ruedas y revision de deformacion en rines. Verificar rotura/asentamiento de bases de motor.",
    "Medir espesor de discos/pastillas y humedad del liquido. Descartar fuga en bomba/calipers; purgar circuito en cruz.",
    "Medir presion de bomba hidraulica en tope de giro. Revisar tension de correa, mangueras y sellos de cremallera.",
    "Test de carga CCA en bateria. Medir voltaje en reposo (12.6 V) y en marcha (13.8-14.4 V); revisar diodos y fuga parasita.",
    "Prueba de humo para fugas de vacio. Limpiar mariposa/IAC y contrastar lectura MAF/MAP con parametros del fabricante."};

static const char *ACCIONES_EMERGENCIA[NUM_FALLAS] = {
    "",
    "",
    "",
    "Detenga el vehiculo si la temperatura supera el limite; no abra el radiador caliente.",
    "No conduzca el vehiculo: riesgo alto de dano severo al motor. Solicite grua.",
    "Apague el motor si enciende testigo de aceite o la fuga es abundante.",
    "",
    "Evite forzar los cambios y traslade el vehiculo con precaucion al taller.",
    "Reduzca la velocidad de inmediato y evite maniobras bruscas hasta revisar ejes.",
    "",
    "",
    "No conduzca el vehiculo con perdida de frenado: riesgo critico. Use grua.",
    "Conduzca a baja velocidad hasta un lugar seguro si pierde asistencia al girar.",
    "",
    ""};

const char *rec_nombre_falla(int falla_id)
{
    if (falla_id < 0 || falla_id >= NUM_FALLAS)
    {
        return "Falla desconocida";
    }
    return NOMBRES_FALLAS[falla_id];
}

const char *rec_nombre_sintoma(int sintoma_id)
{
    if (sintoma_id < 0 || sintoma_id >= NUM_SINTOMAS)
    {
        return "Sintoma desconocido";
    }
    return NOMBRES_SINTOMAS[sintoma_id];
}

int rec_gravedad_base(int falla_id)
{
    if (falla_id < 0 || falla_id >= NUM_FALLAS)
    {
        return 0;
    }
    return GRAVEDAD_BASE_FALLAS[falla_id];
}

const char *rec_nombre_gravedad(int gravedad)
{

    switch (gravedad)
    {
    case GRAVEDAD_BAJA:
        return "Baja";
    case GRAVEDAD_MEDIA:
        return "Media";
    case GRAVEDAD_ALTA:
        return "Alta";
    case GRAVEDAD_CRITICA:
        return "Critica";
    default:
        return "Desconocida";
    }
}

float rec_costo_min_usd(int falla_id)
{
    if (falla_id < 0 || falla_id >= NUM_FALLAS)
    {
        return -1.0f;
    }
    return COSTO_MIN_USD[falla_id];
}

float rec_costo_max_usd(int falla_id)
{

    if (falla_id < 0 || falla_id >= NUM_FALLAS)
    {
        return -1.0f;
    }
    return COSTO_MAX_USD[falla_id];
}

float rec_mano_obra_min_usd(int falla_id)
{
    if (falla_id < 0 || falla_id >= NUM_FALLAS)
    {
        return -1.0f;
    }
    return MANO_OBRA_MIN_USD[falla_id];
}

float rec_mano_obra_max_usd(int falla_id)
{
    if (falla_id < 0 || falla_id >= NUM_FALLAS)
    {
        return -1.0f;
    }
    return MANO_OBRA_MAX_USD[falla_id];
}

float rec_horas_estimadas(int falla_id)
{
    if (falla_id < 0 || falla_id >= NUM_FALLAS)
    {
        return -1.0f;
    }
    return HORAS_ESTIMADAS[falla_id];
}

float rec_ajustar_costo_anio(float costo, int anio_vehiculo)
{
    if (costo < 0.0f || anio_vehiculo < 1950 || anio_vehiculo > 2030)
    {
        return costo;
    }

    if (anio_vehiculo >= 2020)
    {
        return costo * 1.15f;
    }
    else
    {
        if (anio_vehiculo <= 2005)
        {
            return costo * 0.90f;
        }
    }

    return costo;
}

const char *rec_texto_base(int falla_id)
{
    if (falla_id < 0 || falla_id >= NUM_FALLAS)
    {
        return "No hay recomendacion disponible para esta falla.";
    }
    return RECOMENDACIONES_BASE[falla_id];
}

const char *rec_texto_mecanico(int falla_id)
{
    if (falla_id < 0 || falla_id >= NUM_FALLAS)
    {
        return "Sin guia tecnica disponible para esta falla.";
    }
    return RECOMENDACIONES_MECANICO[falla_id];
}

const char *rec_accion_emergencia(int falla_id)
{
    if (falla_id < 0 || falla_id >= NUM_FALLAS)
    {
        return "";
    }
    return ACCIONES_EMERGENCIA[falla_id];
}

int rec_evaluar_gravedad(
    int falla_id,
    float prob,
    float kilometraje,
    int mantenimiento_al_dia)
{
    int gravedad = rec_gravedad_base(falla_id);
    if (gravedad == 0)
    {
        return 0;
    }

    /* Si la probabilidad es muy baja, no escalamos la severidad */
    if (prob < 0.25f)
    {
        return gravedad;
    }

    /* Vehiculos con alto kilometraje o sin mantenimiento al dia tienen mayor riesgo */
    if (kilometraje >= 150000.0f && mantenimiento_al_dia == 0 && prob >= 0.50f)
    {
        if (gravedad < GRAVEDAD_CRITICA)
        {
            gravedad++;
        }
    }
    else
    {
        if (kilometraje >= 200000.0f && prob >= 0.65f)
        {
            if (gravedad < GRAVEDAD_CRITICA)
            {
                gravedad++;
            }
        }
        else
        {
            if (mantenimiento_al_dia == 0 && prob >= 0.75f && gravedad == GRAVEDAD_ALTA)
            {
                gravedad = GRAVEDAD_CRITICA;
            }
        }
    }

    return gravedad;
}

int rec_generar_mensaje(
    int falla_id,
    int gravedad,
    float prob,
    char salida[MAX_RECOMENDACION]

)
{
    const char *base;
    const char *emergencia;
    int pct;

    if (salida == NULL || falla_id < 0 || falla_id >= NUM_FALLAS)
    {
        return -1;
    }

    if (prob < 0.0f)
    {
        prob = 0.0f;
    }
    else
    {
        if (prob > 1.0f)
        {
            prob = 1.0f;
        }
    }
    pct = (int)(prob * 100.0f + 0.5f);

    base = rec_texto_base(falla_id);
    emergencia = rec_accion_emergencia(falla_id);

    if (gravedad == GRAVEDAD_CRITICA && emergencia[0] != '\0')
    {

        snprintf(
            salida,
            MAX_RECOMENDACION,
            "[ALERTA CRITICA - %d%%] %s %s",
            pct,
            emergencia,
            base);
    }
    else
    {
        if (gravedad == GRAVEDAD_ALTA && emergencia[0] != '\0')
        {
            snprintf(
                salida,
                MAX_RECOMENDACION,
                "[Prioridad Alta - %d%%] %s %s",
                pct,
                base,
                emergencia);
        }
        else
        {
            snprintf(
                salida,
                MAX_RECOMENDACION,
                "[Gravedad %s - %d%%] %s",
                rec_nombre_gravedad(gravedad),
                pct,
                base);
        }
    }

    return 0;
}
