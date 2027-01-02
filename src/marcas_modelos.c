#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "marcas_modelos.h"
#include "bd.h"
#include "vehiculos.h"
#include "config.h"
#include "validaciones.h"

static void copiar_texto_seguro(char *destino, int tam_destino, const unsigned char *origen) {
    size_t longitud;
    if (destino == NULL || tam_destino <= 0) {
        return;
    }
    if (origen == NULL) {
        destino[0] = '\0';
        return;
    }
    longitud = strlen((const char *)origen);
    if (longitud >= (size_t)tam_destino) {
        longitud = (size_t)tam_destino - 1;
    }
    memcpy(destino, origen, longitud);
    destino[longitud] = '\0';
}

static char *duplicar_cadena(const char *origen) {
    size_t longitud;
    char *copia;
    if (origen == NULL) {
        origen = "";
    }
    longitud = strlen(origen);
    copia = (char *)malloc(longitud + 1);
    if (copia != NULL) {
        memcpy(copia, origen, longitud + 1);
    }
    return copia;
}

static int ejecutar_sql_transaccion(sqlite3 *db, const char *sql) {
    char *mensaje_error = NULL;
    int resultado = sqlite3_exec(db, sql, NULL, NULL, &mensaje_error);
    if (resultado != SQLITE_OK) {
        if (mensaje_error != NULL) {
            fprintf(stderr, "  [Catalogo Error] %s\n", mensaje_error);
            sqlite3_free(mensaje_error);
        }
        return BD_ERR_SQL;
    }
    return BD_OK;
}

static int insertar_lote_modelos(
    sqlite3 *db,
    sqlite3_stmt *consulta_modelo,
    const char *nombre_marca,
    const char *modelos[],
    const char *segmentos[],
    const int anios_inicio[],
    const int anios_fin[],
    const int combustibles[],
    const int transmisiones[],
    const float consumos[],
    int cantidad
) {
    int id_marca = 0;
    int indice;

    if (marca_buscar_por_nombre(db, nombre_marca, &id_marca, NULL, 0) != BD_OK) {
        return BD_ERR_NO_ENC;
    }

    for (indice = 0; indice < cantidad; indice++) {
        sqlite3_reset(consulta_modelo);
        sqlite3_clear_bindings(consulta_modelo);
        sqlite3_bind_int(consulta_modelo, 1, id_marca);
        sqlite3_bind_text(consulta_modelo, 2, modelos[indice], -1, SQLITE_STATIC);
        sqlite3_bind_text(consulta_modelo, 3, segmentos[indice], -1, SQLITE_STATIC);
        sqlite3_bind_int(consulta_modelo, 4, anios_inicio[indice]);
        sqlite3_bind_int(consulta_modelo, 5, anios_fin[indice]);
        sqlite3_bind_int(consulta_modelo, 6, combustibles[indice]);
        sqlite3_bind_int(consulta_modelo, 7, transmisiones[indice]);
        sqlite3_bind_double(consulta_modelo, 8, (double)consumos[indice]);

        if (sqlite3_step(consulta_modelo) != SQLITE_DONE) {
            return BD_ERR_SQL;
        }
    }

    return BD_OK;
}

int marcas_modelos_sembrar(sqlite3 *db) {
    static const char *marcas_nombres[] = {
        "Toyota", "Chevrolet", "Ford", "Hyundai", "Kia", "Mitsubishi",
        "Nissan", "Honda", "Mazda", "Jeep", "Volkswagen", "Renault",
        "Fiat", "Chery", "Suzuki", "Dodge", "Peugeot", "JAC",
        "Daihatsu", "BMW", "Mercedes-Benz", "Changan", "BYD", "Tesla"
    };

    static const char *marcas_paises[] = {
        "Japon", "Estados Unidos", "Estados Unidos", "Corea del Sur", "Corea del Sur", "Japon",
        "Japon", "Japon", "Japon", "Estados Unidos", "Alemania", "Francia",
        "Italia", "China", "Japon", "Estados Unidos", "Francia", "China",
        "Japon", "Alemania", "Alemania", "China", "China", "Estados Unidos"
    };

    /* Modelos por marca usando arreglos paralelos (sin struct) */
    static const char *toyota_mod[] = {
        "Corolla", "Yaris", "Camry", "Hilux", "Fortuner", "4Runner",
        "Land Cruiser", "Prado", "Rav4", "Starlet", "Meru", "Tacoma"
    };
    static const char *toyota_seg[] = {
        "Sedan", "Hatchback", "Sedan", "Pickup", "SUV", "SUV",
        "Todoterreno", "SUV", "SUV", "Hatchback", "Todoterreno", "Pickup"
    };
    static const int toyota_ini[] = { 1986, 1999, 1992, 1990, 2006, 1996, 1980, 1998, 1998, 1990, 2005, 2005 };
    static const int toyota_fin[] = { 2026, 2026, 2026, 2026, 2026, 2026, 2026, 2026, 2026, 1999, 2009, 2026 };
    static const int toyota_com[] = {
        COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_DIESEL, COMB_GASOLINA, COMB_GASOLINA,
        COMB_GASOLINA, COMB_GASOLINA, COMB_HIBRIDO, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA
    };
    static const int toyota_trn[] = {
        TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_AUTOMATICA,
        TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_MANUAL, TRANS_MANUAL, TRANS_AUTOMATICA
    };
    static const float toyota_con[] = { 14.5f, 16.0f, 12.0f, 10.5f, 8.5f, 8.0f, 6.5f, 7.8f, 17.5f, 16.5f, 8.5f, 9.0f };

    static const char *chevrolet_mod[] = {
        "Aveo", "Optra", "Spark", "Cruze", "Corsa", "Malibu",
        "Silverado", "Tahoe", "TrailBlazer", "Captiva", "Onix", "Tracker"
    };
    static const char *chevrolet_seg[] = {
        "Sedan", "Sedan", "Hatchback", "Sedan", "Hatchback", "Sedan",
        "Pickup", "SUV", "SUV", "SUV", "Sedan", "SUV"
    };
    static const int chevrolet_ini[] = { 2004, 2004, 2006, 2010, 1996, 1978, 1999, 1998, 2002, 2007, 2019, 2013 };
    static const int chevrolet_fin[] = { 2024, 2012, 2022, 2023, 2011, 2024, 2026, 2026, 2026, 2026, 2026, 2026 };
    static const int chevrolet_com[] = {
        COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA,
        COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA
    };
    static const int chevrolet_trn[] = {
        TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_MANUAL, TRANS_AUTOMATICA,
        TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA
    };
    static const float chevrolet_con[] = { 13.5f, 11.5f, 16.5f, 13.0f, 14.0f, 10.5f, 7.0f, 6.8f, 7.5f, 11.0f, 16.0f, 14.0f };

    static const char *ford_mod[] = {
        "Fiesta", "Focus", "EcoSport", "Explorer", "F-150", "Mustang",
        "Ranger", "Fusion", "Escape", "Ka", "Bronco"
    };
    static const char *ford_seg[] = {
        "Hatchback", "Sedan", "SUV", "SUV", "Pickup", "Deportivo",
        "Pickup", "Sedan", "SUV", "Hatchback", "Todoterreno"
    };
    static const int ford_ini[] = { 1997, 2000, 2004, 1995, 1985, 1965, 1998, 2006, 2001, 2004, 1980 };
    static const int ford_fin[] = { 2019, 2018, 2022, 2026, 2026, 2026, 2026, 2020, 2026, 2021, 2026 };
    static const int ford_com[] = {
        COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA,
        COMB_DIESEL, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA
    };
    static const int ford_trn[] = {
        TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA,
        TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_MANUAL, TRANS_AUTOMATICA
    };
    static const float ford_con[] = { 14.0f, 12.5f, 12.0f, 8.0f, 7.2f, 8.8f, 10.8f, 11.8f, 12.2f, 15.5f, 8.5f };

    static const char *hyundai_mod[] = { "Accent", "Elantra", "Getz", "Tucson", "Santa Fe", "Sonata", "Grand i10", "Creta" };
    static const char *hyundai_seg[] = { "Sedan", "Sedan", "Hatchback", "SUV", "SUV", "Sedan", "Hatchback", "SUV" };
    static const int hyundai_ini[] = { 1997, 1996, 2005, 2005, 2001, 2000, 2014, 2016 };
    static const int hyundai_fin[] = { 2026, 2026, 2012, 2026, 2026, 2026, 2026, 2026 };
    static const int hyundai_com[] = { COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA };
    static const int hyundai_trn[] = { TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_MANUAL, TRANS_AUTOMATICA };
    static const float hyundai_con[] = { 14.8f, 13.8f, 14.2f, 11.8f, 10.2f, 12.0f, 17.0f, 13.5f };

    static const char *kia_mod[] = { "Rio", "Picanto", "Cerato", "Sportage", "Sorento", "Optima", "Seltos", "Soul" };
    static const char *kia_seg[] = { "Sedan", "Hatchback", "Sedan", "SUV", "SUV", "Sedan", "SUV", "Hatchback" };
    static const int kia_ini[] = { 2001, 2005, 2005, 2005, 2003, 2006, 2020, 2010 };
    static const int kia_fin[] = { 2026, 2026, 2026, 2026, 2026, 2020, 2026, 2025 };
    static const int kia_com[] = { COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA };
    static const int kia_trn[] = { TRANS_MANUAL, TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA };
    static const float kia_con[] = { 15.0f, 17.5f, 13.8f, 11.5f, 10.0f, 12.0f, 13.8f, 13.2f };

    static const char *mitsubishi_mod[] = { "Lancer", "Signo", "Montero", "Montero Sport", "L200", "Outlander", "ASX", "Eclipse Cross" };
    static const char *mitsubishi_seg[] = { "Sedan", "Sedan", "Todoterreno", "SUV", "Pickup", "SUV", "SUV", "SUV" };
    static const int mitsubishi_ini[] = { 1993, 2001, 1992, 2000, 1998, 2005, 2011, 2018 };
    static const int mitsubishi_fin[] = { 2017, 2010, 2021, 2026, 2026, 2026, 2024, 2026 };
    static const int mitsubishi_com[] = { COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_DIESEL, COMB_DIESEL, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA };
    static const int mitsubishi_trn[] = { TRANS_AUTOMATICA, TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA };
    static const float mitsubishi_con[] = { 12.8f, 14.5f, 7.5f, 10.0f, 10.8f, 11.5f, 12.5f, 12.5f };

    static const char *nissan_mod[] = { "Sentra", "Versa", "Tiida", "Frontier", "Pathfinder", "X-Trail", "Patrol", "Kicks" };
    static const char *nissan_seg[] = { "Sedan", "Sedan", "Hatchback", "Pickup", "SUV", "SUV", "Todoterreno", "SUV" };
    static const int nissan_ini[] = { 1995, 2012, 2006, 1998, 1996, 2002, 1995, 2017 };
    static const int nissan_fin[] = { 2026, 2026, 2016, 2026, 2026, 2026, 2026, 2026 };
    static const int nissan_com[] = { COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_DIESEL, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA };
    static const int nissan_trn[] = { TRANS_AUTOMATICA, TRANS_MANUAL, TRANS_MANUAL, TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA };
    static const float nissan_con[] = { 14.2f, 15.8f, 14.0f, 10.6f, 8.5f, 11.8f, 6.8f, 15.0f };

    static const char *honda_mod[] = { "Civic", "Accord", "Fit", "CR-V", "HR-V", "Pilot", "City" };
    static const char *honda_seg[] = { "Sedan", "Sedan", "Hatchback", "SUV", "SUV", "SUV", "Sedan" };
    static const int honda_ini[] = { 1992, 1994, 2005, 1998, 2016, 2005, 2010 };
    static const int honda_fin[] = { 2026, 2026, 2024, 2026, 2026, 2026, 2026 };
    static const int honda_com[] = { COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA };
    static const int honda_trn[] = { TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA };
    static const float honda_con[] = { 14.5f, 12.5f, 16.5f, 12.2f, 14.0f, 9.0f, 15.8f };

    static const char *mazda_mod[] = { "Mazda 2", "Mazda 3", "Mazda 6", "CX-3", "CX-5", "BT-50", "Allegro" };
    static const char *mazda_seg[] = { "Hatchback", "Sedan", "Sedan", "SUV", "SUV", "Pickup", "Sedan" };
    static const int mazda_ini[] = { 2008, 2004, 2003, 2016, 2013, 2007, 1995 };
    static const int mazda_fin[] = { 2026, 2026, 2022, 2026, 2026, 2026, 2007 };
    static const int mazda_com[] = { COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_DIESEL, COMB_GASOLINA };
    static const int mazda_trn[] = { TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_MANUAL, TRANS_MANUAL };
    static const float mazda_con[] = { 16.0f, 13.8f, 12.0f, 14.5f, 12.2f, 10.5f, 13.5f };

    static const char *jeep_mod[] = { "Grand Cherokee", "Cherokee", "Wrangler", "Compass", "Renegade", "Gladiator" };
    static const char *jeep_seg[] = { "SUV", "SUV", "Todoterreno", "SUV", "SUV", "Pickup" };
    static const int jeep_ini[] = { 1995, 1990, 1990, 2007, 2015, 2020 };
    static const int jeep_fin[] = { 2026, 2023, 2026, 2026, 2026, 2026 };
    static const int jeep_com[] = { COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA };
    static const int jeep_trn[] = { TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA };
    static const float jeep_con[] = { 7.8f, 8.8f, 8.2f, 11.5f, 12.5f, 7.8f };

    static const char *vw_mod[] = { "Gol", "Fox", "Jetta", "Golf", "Polo", "Tiguan", "Amarok", "T-Cross" };
    static const char *vw_seg[] = { "Hatchback", "Hatchback", "Sedan", "Hatchback", "Hatchback", "SUV", "Pickup", "SUV" };
    static const int vw_ini[] = { 1998, 2005, 1995, 1995, 2002, 2009, 2011, 2020 };
    static const int vw_fin[] = { 2023, 2021, 2026, 2026, 2026, 2026, 2026, 2026 };
    static const int vw_com[] = { COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_DIESEL, COMB_GASOLINA };
    static const int vw_trn[] = { TRANS_MANUAL, TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA };
    static const float vw_con[] = { 14.5f, 14.0f, 13.5f, 13.8f, 15.2f, 11.5f, 10.8f, 14.5f };

    static const char *renault_mod[] = { "Logan", "Sandero", "Duster", "Clio", "Megane", "Symbol", "Twingo", "Kwid" };
    static const char *renault_seg[] = { "Sedan", "Hatchback", "SUV", "Hatchback", "Sedan", "Sedan", "Hatchback", "Hatchback" };
    static const int renault_ini[] = { 2006, 2008, 2012, 1998, 2000, 2000, 1996, 2018 };
    static const int renault_fin[] = { 2026, 2026, 2026, 2024, 2016, 2021, 2012, 2026 };
    static const int renault_com[] = { COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA };
    static const int renault_trn[] = { TRANS_MANUAL, TRANS_MANUAL, TRANS_MANUAL, TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_MANUAL, TRANS_MANUAL, TRANS_MANUAL };
    static const float renault_con[] = { 14.5f, 14.2f, 12.2f, 15.5f, 12.5f, 14.5f, 16.8f, 18.0f };

    static const char *fiat_mod[] = { "Palio", "Siena", "Uno", "500", "Strada", "Cronos", "Argo" };
    static const char *fiat_seg[] = { "Hatchback", "Sedan", "Hatchback", "Hatchback", "Pickup", "Sedan", "Hatchback" };
    static const int fiat_ini[] = { 1998, 1998, 1990, 2007, 2000, 2018, 2018 };
    static const int fiat_fin[] = { 2017, 2016, 2021, 2026, 2026, 2026, 2026 };
    static const int fiat_com[] = { COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA };
    static const int fiat_trn[] = { TRANS_MANUAL, TRANS_MANUAL, TRANS_MANUAL, TRANS_MANUAL, TRANS_MANUAL, TRANS_MANUAL, TRANS_MANUAL };
    static const float fiat_con[] = { 14.5f, 14.2f, 15.5f, 16.5f, 13.8f, 15.0f, 15.2f };

    static const char *chery_mod[] = { "Arauca", "Orinoco", "QQ", "X1", "Tiggo 2", "Tiggo 4", "Tiggo 7", "Tiggo 8" };
    static const char *chery_seg[] = { "Hatchback", "Sedan", "Hatchback", "Crossover", "SUV", "SUV", "SUV", "SUV" };
    static const int chery_ini[] = { 2011, 2011, 2006, 2012, 2018, 2019, 2020, 2020 };
    static const int chery_fin[] = { 2018, 2018, 2016, 2018, 2026, 2026, 2026, 2026 };
    static const int chery_com[] = { COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA };
    static const int chery_trn[] = { TRANS_MANUAL, TRANS_MANUAL, TRANS_MANUAL, TRANS_MANUAL, TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA };
    static const float chery_con[] = { 15.5f, 13.0f, 17.5f, 14.5f, 14.0f, 13.0f, 12.5f, 11.5f };

    static const char *suzuki_mod[] = { "Grand Vitara", "Swift", "Jimny", "Vitara", "Alto", "Dzire", "S-Cross" };
    static const char *suzuki_seg[] = { "SUV", "Hatchback", "Todoterreno", "SUV", "Hatchback", "Sedan", "SUV" };
    static const int suzuki_ini[] = { 1999, 2005, 1998, 2016, 2008, 2018, 2015 };
    static const int suzuki_fin[] = { 2026, 2026, 2026, 2026, 2024, 2026, 2026 };
    static const int suzuki_com[] = { COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA };
    static const int suzuki_trn[] = { TRANS_AUTOMATICA, TRANS_MANUAL, TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_MANUAL, TRANS_MANUAL, TRANS_AUTOMATICA };
    static const float suzuki_con[] = { 11.5f, 17.0f, 13.5f, 14.5f, 19.0f, 17.5f, 14.8f };

    static const char *dodge_mod[] = { "Caliber", "Neon", "Forza", "Ram 1500", "Ram 2500", "Durango", "Journey" };
    static const char *dodge_seg[] = { "Hatchback", "Sedan", "Sedan", "Pickup", "Pickup", "SUV", "SUV" };
    static const int dodge_ini[] = { 2007, 1996, 2013, 1995, 1998, 1998, 2009 };
    static const int dodge_fin[] = { 2012, 2005, 2016, 2026, 2026, 2026, 2026 };
    static const int dodge_com[] = { COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_DIESEL, COMB_GASOLINA, COMB_GASOLINA };
    static const int dodge_trn[] = { TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA };
    static const float dodge_con[] = { 11.5f, 12.5f, 14.5f, 7.2f, 8.0f, 7.5f, 10.5f };

    static const char *peugeot_mod[] = { "206", "207", "208", "307", "2008", "3008", "308" };
    static const char *peugeot_seg[] = { "Hatchback", "Hatchback", "Hatchback", "Hatchback", "SUV", "SUV", "Hatchback" };
    static const int peugeot_ini[] = { 2000, 2007, 2013, 2002, 2014, 2010, 2008 };
    static const int peugeot_fin[] = { 2012, 2015, 2026, 2011, 2026, 2026, 2026 };
    static const int peugeot_com[] = { COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA };
    static const int peugeot_trn[] = { TRANS_MANUAL, TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA };
    static const float peugeot_con[] = { 15.0f, 14.8f, 15.8f, 13.0f, 14.5f, 13.5f, 14.5f };

    static const char *jac_mod[] = { "Arena", "Nevado", "Tepuy", "S2", "S3", "T6", "T8" };
    static const char *jac_seg[] = { "Pickup", "SUV", "SUV", "Crossover", "SUV", "Pickup", "Pickup" };
    static const int jac_ini[] = { 2021, 2021, 2022, 2017, 2017, 2018, 2020 };
    static const int jac_fin[] = { 2026, 2026, 2026, 2025, 2025, 2026, 2026 };
    static const int jac_com[] = { COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_DIESEL, COMB_DIESEL };
    static const int jac_trn[] = { TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_MANUAL, TRANS_MANUAL };
    static const float jac_con[] = { 10.5f, 12.0f, 11.5f, 14.0f, 13.0f, 11.0f, 10.5f };

    static const char *daihatsu_mod[] = { "Terios", "Bego", "Sirion", "Rocky" };
    static const char *daihatsu_seg[] = { "SUV", "SUV", "Hatchback", "SUV" };
    static const int daihatsu_ini[] = { 1998, 2006, 2005, 2020 };
    static const int daihatsu_fin[] = { 2017, 2016, 2015, 2026 };
    static const int daihatsu_com[] = { COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA };
    static const int daihatsu_trn[] = { TRANS_MANUAL, TRANS_AUTOMATICA, TRANS_MANUAL, TRANS_AUTOMATICA };
    static const float daihatsu_con[] = { 12.5f, 12.2f, 16.0f, 15.5f };

    static const char *bmw_mod[] = { "Serie 3", "Serie 5", "X1", "X3", "X5" };
    static const char *bmw_seg[] = { "Sedan", "Sedan", "SUV", "SUV", "SUV" };
    static const int bmw_ini[] = { 1995, 1996, 2010, 2004, 2000 };
    static const int bmw_fin[] = { 2026, 2026, 2026, 2026, 2026 };
    static const int bmw_com[] = { COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA };
    static const int bmw_trn[] = { TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA };
    static const float bmw_con[] = { 12.0f, 10.5f, 12.5f, 11.0f, 9.0f };

    static const char *mercedes_mod[] = { "Clase C", "Clase E", "GLA", "GLC", "Clase A" };
    static const char *mercedes_seg[] = { "Sedan", "Sedan", "SUV", "SUV", "Hatchback" };
    static const int mercedes_ini[] = { 1995, 1996, 2014, 2016, 1998 };
    static const int mercedes_fin[] = { 2026, 2026, 2026, 2026, 2026 };
    static const int mercedes_com[] = { COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA };
    static const int mercedes_trn[] = { TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA };
    static const float mercedes_con[] = { 12.0f, 10.8f, 13.0f, 11.2f, 14.2f };

    static const char *changan_mod[] = { "Alsvin", "CS15", "CS35 Plus", "CS55 Plus", "Hunter", "Uni-T" };
    static const char *changan_seg[] = { "Sedan", "SUV", "SUV", "SUV", "Pickup", "SUV" };
    static const int changan_ini[] = { 2020, 2018, 2019, 2021, 2020, 2021 };
    static const int changan_fin[] = { 2026, 2026, 2026, 2026, 2026, 2026 };
    static const int changan_com[] = { COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_GASOLINA, COMB_DIESEL, COMB_GASOLINA };
    static const int changan_trn[] = { TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_MANUAL, TRANS_AUTOMATICA };
    static const float changan_con[] = { 15.5f, 14.0f, 13.2f, 12.8f, 11.0f, 12.5f };

    static const char *byd_mod[] = { "Dolphin", "Yuan Plus", "Song Plus", "Seal", "F3" };
    static const char *byd_seg[] = { "Hatchback", "SUV", "SUV", "Sedan", "Sedan" };
    static const int byd_ini[] = { 2022, 2022, 2022, 2023, 2009 };
    static const int byd_fin[] = { 2026, 2026, 2026, 2026, 2018 };
    static const int byd_com[] = { COMB_ELECTRICO, COMB_ELECTRICO, COMB_HIBRIDO, COMB_ELECTRICO, COMB_GASOLINA };
    static const int byd_trn[] = { TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_MANUAL };
    static const float byd_con[] = { 35.0f, 32.0f, 22.0f, 34.0f, 14.0f };

    static const char *tesla_mod[] = { "Model 3", "Model Y", "Model S", "Model X" };
    static const char *tesla_seg[] = { "Sedan", "SUV", "Sedan", "SUV" };
    static const int tesla_ini[] = { 2018, 2020, 2013, 2016 };
    static const int tesla_fin[] = { 2026, 2026, 2026, 2026 };
    static const int tesla_com[] = { COMB_ELECTRICO, COMB_ELECTRICO, COMB_ELECTRICO, COMB_ELECTRICO };
    static const int tesla_trn[] = { TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA, TRANS_AUTOMATICA };
    static const float tesla_con[] = { 38.0f, 35.0f, 33.0f, 30.0f };

    static const char *SQL_INSERTAR_MARCA =
        "INSERT OR IGNORE INTO marcas (nombre, pais_origen, activa) VALUES (?, ?, 1);";
    static const char *SQL_INSERTAR_MODELO =
        "INSERT OR IGNORE INTO modelos "
        "(id_marca, nombre, segmento, anio_inicio, anio_fin, "
        " combustible_tipico, transmision_tipica, consumo_referencia, activo) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, 1);";

    sqlite3_stmt *consulta_marca = NULL;
    sqlite3_stmt *consulta_modelo = NULL;
    int total_marcas = (int)(sizeof(marcas_nombres) / sizeof(marcas_nombres[0]));
    int indice, resultado;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    if (ejecutar_sql_transaccion(db, "BEGIN IMMEDIATE;") != BD_OK) {
        return BD_ERR_SQL;
    }

    resultado = sqlite3_prepare_v2(db, SQL_INSERTAR_MARCA, -1, &consulta_marca, NULL);
    if (resultado != SQLITE_OK) {
        ejecutar_sql_transaccion(db, "ROLLBACK;");
        return BD_ERR_SQL;
    }

    for (indice = 0; indice < total_marcas; indice++) {
        sqlite3_reset(consulta_marca);
        sqlite3_clear_bindings(consulta_marca);
        sqlite3_bind_text(consulta_marca, 1, marcas_nombres[indice], -1, SQLITE_STATIC);
        sqlite3_bind_text(consulta_marca, 2, marcas_paises[indice], -1, SQLITE_STATIC);

        if (sqlite3_step(consulta_marca) != SQLITE_DONE) {
            sqlite3_finalize(consulta_marca);
            ejecutar_sql_transaccion(db, "ROLLBACK;");
            return BD_ERR_SQL;
        }
    }
    sqlite3_finalize(consulta_marca);

    resultado = sqlite3_prepare_v2(db, SQL_INSERTAR_MODELO, -1, &consulta_modelo, NULL);
    if (resultado != SQLITE_OK) {
        ejecutar_sql_transaccion(db, "ROLLBACK;");
        return BD_ERR_SQL;
    }

    resultado = BD_OK;
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "Toyota", toyota_mod, toyota_seg, toyota_ini, toyota_fin, toyota_com, toyota_trn, toyota_con, 12);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "Chevrolet", chevrolet_mod, chevrolet_seg, chevrolet_ini, chevrolet_fin, chevrolet_com, chevrolet_trn, chevrolet_con, 12);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "Ford", ford_mod, ford_seg, ford_ini, ford_fin, ford_com, ford_trn, ford_con, 11);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "Hyundai", hyundai_mod, hyundai_seg, hyundai_ini, hyundai_fin, hyundai_com, hyundai_trn, hyundai_con, 8);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "Kia", kia_mod, kia_seg, kia_ini, kia_fin, kia_com, kia_trn, kia_con, 8);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "Mitsubishi", mitsubishi_mod, mitsubishi_seg, mitsubishi_ini, mitsubishi_fin, mitsubishi_com, mitsubishi_trn, mitsubishi_con, 8);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "Nissan", nissan_mod, nissan_seg, nissan_ini, nissan_fin, nissan_com, nissan_trn, nissan_con, 8);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "Honda", honda_mod, honda_seg, honda_ini, honda_fin, honda_com, honda_trn, honda_con, 7);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "Mazda", mazda_mod, mazda_seg, mazda_ini, mazda_fin, mazda_com, mazda_trn, mazda_con, 7);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "Jeep", jeep_mod, jeep_seg, jeep_ini, jeep_fin, jeep_com, jeep_trn, jeep_con, 6);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "Volkswagen", vw_mod, vw_seg, vw_ini, vw_fin, vw_com, vw_trn, vw_con, 8);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "Renault", renault_mod, renault_seg, renault_ini, renault_fin, renault_com, renault_trn, renault_con, 8);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "Fiat", fiat_mod, fiat_seg, fiat_ini, fiat_fin, fiat_com, fiat_trn, fiat_con, 7);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "Chery", chery_mod, chery_seg, chery_ini, chery_fin, chery_com, chery_trn, chery_con, 8);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "Suzuki", suzuki_mod, suzuki_seg, suzuki_ini, suzuki_fin, suzuki_com, suzuki_trn, suzuki_con, 7);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "Dodge", dodge_mod, dodge_seg, dodge_ini, dodge_fin, dodge_com, dodge_trn, dodge_con, 7);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "Peugeot", peugeot_mod, peugeot_seg, peugeot_ini, peugeot_fin, peugeot_com, peugeot_trn, peugeot_con, 7);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "JAC", jac_mod, jac_seg, jac_ini, jac_fin, jac_com, jac_trn, jac_con, 7);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "Daihatsu", daihatsu_mod, daihatsu_seg, daihatsu_ini, daihatsu_fin, daihatsu_com, daihatsu_trn, daihatsu_con, 4);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "BMW", bmw_mod, bmw_seg, bmw_ini, bmw_fin, bmw_com, bmw_trn, bmw_con, 5);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "Mercedes-Benz", mercedes_mod, mercedes_seg, mercedes_ini, mercedes_fin, mercedes_com, mercedes_trn, mercedes_con, 5);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "Changan", changan_mod, changan_seg, changan_ini, changan_fin, changan_com, changan_trn, changan_con, 6);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "BYD", byd_mod, byd_seg, byd_ini, byd_fin, byd_com, byd_trn, byd_con, 5);
    if (resultado == BD_OK) resultado = insertar_lote_modelos(db, consulta_modelo, "Tesla", tesla_mod, tesla_seg, tesla_ini, tesla_fin, tesla_com, tesla_trn, tesla_con, 4);

    sqlite3_finalize(consulta_modelo);

    if (resultado != BD_OK) {
        ejecutar_sql_transaccion(db, "ROLLBACK;");
        return resultado;
    }

    return ejecutar_sql_transaccion(db, "COMMIT;");
}

static int partir_csv(char *linea, char *campos[], int max_campos) {
    int total = 0;
    char *p = linea;

    while (p != NULL && total < max_campos) {
        char *coma = strchr(p, ',');
        campos[total] = p;
        total++;
        if (coma != NULL) {
            *coma = '\0';
            p = coma + 1;
        } else {
            p = NULL;
        }
    }

    if (p != NULL) {
        return -1;
    }
    return total;
}

int marcas_modelos_importar_csv(
    sqlite3 *db,
    const char *ruta_csv,
    int *marcas_nuevas,
    int *modelos_nuevos,
    int *filas_omitidas
) {
    static const char *SQL_INS_MARCA =
        "INSERT OR IGNORE INTO marcas (nombre, pais_origen, activa) VALUES (?, ?, 1);";
    static const char *SQL_BUSCAR_MARCA =
        "SELECT id_marca FROM marcas WHERE nombre = ? COLLATE NOCASE;";
    static const char *SQL_INS_MODELO =
        "INSERT OR IGNORE INTO modelos "
        "(id_marca, nombre, segmento, anio_inicio, anio_fin, "
        " combustible_tipico, transmision_tipica, consumo_referencia, activo) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, 1);";
    FILE *archivo = NULL;
    sqlite3_stmt *q_marca = NULL;
    sqlite3_stmt *q_buscar = NULL;
    sqlite3_stmt *q_modelo = NULL;
    char linea[512];
    char *campos[9];
    int nuevas_m = 0, nuevos_mo = 0, omitidas = 0;
    int primera = 1;

    if (marcas_nuevas != NULL) *marcas_nuevas = 0;
    if (modelos_nuevos != NULL) *modelos_nuevos = 0;
    if (filas_omitidas != NULL) *filas_omitidas = 0;

    if (db == NULL || ruta_csv == NULL || ruta_csv[0] == '\0') {
        return BD_ERR_PARAM;
    }

    archivo = fopen(ruta_csv, "r");
    if (archivo == NULL) {
        return BD_ERR_NO_ENC;
    }

    if (ejecutar_sql_transaccion(db, "BEGIN IMMEDIATE;") != BD_OK) {
        fclose(archivo);
        return BD_ERR_SQL;
    }

    if (sqlite3_prepare_v2(db, SQL_INS_MARCA, -1, &q_marca, NULL) != SQLITE_OK ||
        sqlite3_prepare_v2(db, SQL_BUSCAR_MARCA, -1, &q_buscar, NULL) != SQLITE_OK ||
        sqlite3_prepare_v2(db, SQL_INS_MODELO, -1, &q_modelo, NULL) != SQLITE_OK) {
        sqlite3_finalize(q_marca);
        sqlite3_finalize(q_buscar);
        sqlite3_finalize(q_modelo);
        ejecutar_sql_transaccion(db, "ROLLBACK;");
        fclose(archivo);
        return BD_ERR_SQL;
    }

    while (fgets(linea, sizeof(linea), archivo) != NULL) {
        int n_campos, i, anio_ini, anio_fin, comb, trans, id_marca = 0;
        float consumo;

        recortar_espacios(linea);
        if (linea[0] == '\0' || linea[0] == '#') {
            continue;
        }

        n_campos = partir_csv(linea, campos, 9);
        if (n_campos != 9) {
            omitidas++;
            continue;
        }

        for (i = 0; i < 9; i++) {
            recortar_espacios(campos[i]);
        }

        if (primera) {
            primera = 0;
            if (strcmp(campos[0], "marca") == 0) {
                continue;
            }
        }

        if (!texto_valido(campos[0], TIPO_LETRAS) ||
            !texto_valido(campos[1], TIPO_LETRAS) ||
            !texto_valido(campos[2], TIPO_ALFANUM) ||
            !texto_valido(campos[3], TIPO_LETRAS) ||
            !texto_valido(campos[4], TIPO_ENTERO) ||
            !texto_valido(campos[5], TIPO_ENTERO) ||
            !texto_valido(campos[6], TIPO_ENTERO) ||
            !texto_valido(campos[7], TIPO_ENTERO) ||
            !texto_valido(campos[8], TIPO_DECIMAL)) {
            omitidas++;
            continue;
        }

        anio_ini = atoi(campos[4]);
        anio_fin = atoi(campos[5]);
        comb = atoi(campos[6]);
        trans = atoi(campos[7]);
        consumo = (float)atof(campos[8]);

        if (anio_ini < ANIO_MIN || anio_ini > ANIO_MAX ||
            anio_fin < anio_ini || anio_fin > ANIO_MAX ||
            comb < COMB_GASOLINA || comb > COMB_ELECTRICO ||
            trans < TRANS_MANUAL || trans > TRANS_AUTOMATICA ||
            consumo <= 0.0f || consumo > 200.0f) {
            omitidas++;
            continue;
        }

        sqlite3_reset(q_marca);
        sqlite3_clear_bindings(q_marca);
        sqlite3_bind_text(q_marca, 1, campos[0], -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(q_marca, 2, campos[1], -1, SQLITE_TRANSIENT);
        if (sqlite3_step(q_marca) != SQLITE_DONE) {
            omitidas++;
            continue;
        }
        if (sqlite3_changes(db) > 0) {
            nuevas_m++;
        }

        sqlite3_reset(q_buscar);
        sqlite3_clear_bindings(q_buscar);
        sqlite3_bind_text(q_buscar, 1, campos[0], -1, SQLITE_TRANSIENT);
        if (sqlite3_step(q_buscar) == SQLITE_ROW) {
            id_marca = sqlite3_column_int(q_buscar, 0);
        }
        if (id_marca <= 0) {
            omitidas++;
            continue;
        }

        sqlite3_reset(q_modelo);
        sqlite3_clear_bindings(q_modelo);
        sqlite3_bind_int(q_modelo, 1, id_marca);
        sqlite3_bind_text(q_modelo, 2, campos[2], -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(q_modelo, 3, campos[3], -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(q_modelo, 4, anio_ini);
        sqlite3_bind_int(q_modelo, 5, anio_fin);
        sqlite3_bind_int(q_modelo, 6, comb);
        sqlite3_bind_int(q_modelo, 7, trans);
        sqlite3_bind_double(q_modelo, 8, (double)consumo);
        if (sqlite3_step(q_modelo) != SQLITE_DONE) {
            omitidas++;
            continue;
        }
        if (sqlite3_changes(db) > 0) {
            nuevos_mo++;
        }
    }

    sqlite3_finalize(q_marca);
    sqlite3_finalize(q_buscar);
    sqlite3_finalize(q_modelo);
    fclose(archivo);

    if (ejecutar_sql_transaccion(db, "COMMIT;") != BD_OK) {
        ejecutar_sql_transaccion(db, "ROLLBACK;");
        return BD_ERR_SQL;
    }

    if (marcas_nuevas != NULL) *marcas_nuevas = nuevas_m;
    if (modelos_nuevos != NULL) *modelos_nuevos = nuevos_mo;
    if (filas_omitidas != NULL) *filas_omitidas = omitidas;
    return BD_OK;
}

int marca_registrar(
    sqlite3 *db,
    const char *nombre,
    const char *pais_origen,
    int *id_marca_out
) {
    static const char *SQL_INSERTAR =
        "INSERT INTO marcas (nombre, pais_origen, activa) VALUES (?, ?, 1);";
    sqlite3_stmt *consulta = NULL;
    const char *pais_final = (pais_origen != NULL && pais_origen[0] != '\0') ? pais_origen : "Desconocido";
    int resultado;

    if (db == NULL || !texto_valido(nombre, TIPO_LETRAS)) {
        return BD_ERR_PARAM;
    }
    if (pais_origen != NULL && pais_origen[0] != '\0' && !texto_valido(pais_origen, TIPO_LETRAS)) {
        return BD_ERR_PARAM;
    }

    resultado = sqlite3_prepare_v2(db, SQL_INSERTAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_text(consulta, 1, nombre, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(consulta, 2, pais_final, -1, SQLITE_TRANSIENT);

    if (sqlite3_step(consulta) != SQLITE_DONE) {
        sqlite3_finalize(consulta);
        return BD_ERR_SQL;
    }

    if (id_marca_out != NULL) {
        *id_marca_out = (int)sqlite3_last_insert_rowid(db);
    }

    sqlite3_finalize(consulta);
    return BD_OK;
}

int marca_obtener_por_id(
    sqlite3 *db,
    int id_marca,
    char *nombre, int tam_nombre,
    char *pais_origen, int tam_pais
) {
    static const char *SQL_BUSCAR =
        "SELECT nombre, pais_origen FROM marcas WHERE id_marca = ?;";
    sqlite3_stmt *consulta = NULL;
    int resultado;

    if (db == NULL || id_marca <= 0) {
        return BD_ERR_PARAM;
    }

    resultado = sqlite3_prepare_v2(db, SQL_BUSCAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_int(consulta, 1, id_marca);
    resultado = sqlite3_step(consulta);
    if (resultado == SQLITE_ROW) {
        copiar_texto_seguro(nombre, tam_nombre, sqlite3_column_text(consulta, 0));
        copiar_texto_seguro(pais_origen, tam_pais, sqlite3_column_text(consulta, 1));
        sqlite3_finalize(consulta);
        return BD_OK;
    }

    sqlite3_finalize(consulta);
    return (resultado == SQLITE_DONE) ? BD_ERR_NO_ENC : BD_ERR_SQL;
}

int marca_buscar_por_nombre(
    sqlite3 *db,
    const char *nombre,
    int *id_marca_out,
    char *nombre_oficial, int tam_nombre
) {
    static const char *SQL_BUSCAR =
        "SELECT id_marca, nombre FROM marcas WHERE nombre = ? COLLATE NOCASE;";
    sqlite3_stmt *consulta = NULL;
    int resultado;

    if (db == NULL || nombre == NULL || nombre[0] == '\0') {
        return BD_ERR_PARAM;
    }

    resultado = sqlite3_prepare_v2(db, SQL_BUSCAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_text(consulta, 1, nombre, -1, SQLITE_TRANSIENT);
    resultado = sqlite3_step(consulta);
    if (resultado == SQLITE_ROW) {
        if (id_marca_out != NULL) {
            *id_marca_out = sqlite3_column_int(consulta, 0);
        }
        copiar_texto_seguro(nombre_oficial, tam_nombre, sqlite3_column_text(consulta, 1));
        sqlite3_finalize(consulta);
        return BD_OK;
    }

    sqlite3_finalize(consulta);
    return (resultado == SQLITE_DONE) ? BD_ERR_NO_ENC : BD_ERR_SQL;
}

int marca_listar_todas(sqlite3 *db) {
    static const char *SQL_LISTAR =
        "SELECT m.id_marca, m.nombre, m.pais_origen, COUNT(mo.id_modelo) AS total_modelos "
        "FROM marcas m "
        "LEFT JOIN modelos mo ON mo.id_marca = m.id_marca AND mo.activo = 1 "
        "WHERE m.activa = 1 "
        "GROUP BY m.id_marca, m.nombre, m.pais_origen "
        "ORDER BY m.nombre ASC;";
    sqlite3_stmt *consulta = NULL;
    int resultado, total = 0;

    if (db == NULL) {
        return BD_ERR_PARAM;
    }

    resultado = sqlite3_prepare_v2(db, SQL_LISTAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    printf("\n%-4s | %-18s | %-18s | %s\n", "ID", "Marca", "Pais de origen", "Modelos");
    printf("---------------------------------------------------------------\n");
    while ((resultado = sqlite3_step(consulta)) == SQLITE_ROW) {
        printf("%-4d | %-18s | %-18s | %d\n",
               sqlite3_column_int(consulta, 0),
               (const char *)sqlite3_column_text(consulta, 1),
               (const char *)sqlite3_column_text(consulta, 2),
               sqlite3_column_int(consulta, 3));
        total++;
    }
    sqlite3_finalize(consulta);

    if (resultado != SQLITE_DONE) {
        return BD_ERR_SQL;
    }
    printf("Total de marcas: %d\n", total);
    return total;
}

int marca_buscar(sqlite3 *db, const char *filtro_texto) {
    static const char *SQL_BUSCAR =
        "SELECT m.id_marca, m.nombre, m.pais_origen, COUNT(mo.id_modelo) AS total_modelos "
        "FROM marcas m "
        "LEFT JOIN modelos mo ON mo.id_marca = m.id_marca AND mo.activo = 1 "
        "WHERE m.activa = 1 AND (m.nombre LIKE ? OR m.pais_origen LIKE ?) "
        "GROUP BY m.id_marca, m.nombre, m.pais_origen "
        "ORDER BY m.nombre ASC;";
    sqlite3_stmt *consulta = NULL;
    char patron[MAX_STR + 3];
    int resultado, total = 0;

    if (db == NULL || filtro_texto == NULL || filtro_texto[0] == '\0') {
        return BD_ERR_PARAM;
    }

    snprintf(patron, sizeof(patron), "%%%s%%", filtro_texto);
    resultado = sqlite3_prepare_v2(db, SQL_BUSCAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_text(consulta, 1, patron, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(consulta, 2, patron, -1, SQLITE_TRANSIENT);

    while ((resultado = sqlite3_step(consulta)) == SQLITE_ROW) {
        if (total == 0) {
            printf("\n%-4s | %-18s | %-18s | %s\n", "ID", "Marca", "Pais de origen", "Modelos");
            printf("---------------------------------------------------------------\n");
        }
        printf("%-4d | %-18s | %-18s | %d\n",
               sqlite3_column_int(consulta, 0),
               (const char *)sqlite3_column_text(consulta, 1),
               (const char *)sqlite3_column_text(consulta, 2),
               sqlite3_column_int(consulta, 3));
        total++;
    }
    sqlite3_finalize(consulta);

    if (resultado != SQLITE_DONE) {
        return BD_ERR_SQL;
    }
    if (total == 0) {
        printf("\n  No se encontraron marcas que coincidan con '%s'.\n", filtro_texto);
    }
    return total;
}

void marca_liberar_arreglos(
    int *ids,
    char **nombres,
    char **paises,
    int cantidad
) {
    int indice;
    if (nombres != NULL) {
        for (indice = 0; indice < cantidad; indice++) {
            free(nombres[indice]);
        }
        free(nombres);
    }
    if (paises != NULL) {
        for (indice = 0; indice < cantidad; indice++) {
            free(paises[indice]);
        }
        free(paises);
    }
    free(ids);
}

int marca_cargar_arreglos(
    sqlite3 *db,
    int **ids,
    char ***nombres,
    char ***paises,
    int *cantidad_out
) {
    static const char *SQL_CONTAR = "SELECT COUNT(*) FROM marcas WHERE activa = 1;";
    static const char *SQL_SELECCIONAR =
        "SELECT id_marca, nombre, pais_origen FROM marcas WHERE activa = 1 ORDER BY nombre ASC;";
    sqlite3_stmt *consulta = NULL;
    int resultado, total = 0, indice = 0;

    if (db == NULL || ids == NULL || nombres == NULL || paises == NULL || cantidad_out == NULL) {
        return BD_ERR_PARAM;
    }

    *ids = NULL;
    *nombres = NULL;
    *paises = NULL;
    *cantidad_out = 0;

    resultado = sqlite3_prepare_v2(db, SQL_CONTAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }
    if (sqlite3_step(consulta) == SQLITE_ROW) {
        total = sqlite3_column_int(consulta, 0);
    } else {
        sqlite3_finalize(consulta);
        return BD_ERR_SQL;
    }
    sqlite3_finalize(consulta);

    if (total <= 0) {
        return BD_OK;
    }

    *ids = (int *)calloc((size_t)total, sizeof(int));
    *nombres = (char **)calloc((size_t)total, sizeof(char *));
    *paises = (char **)calloc((size_t)total, sizeof(char *));
    if (!*ids || !*nombres || !*paises) {
        marca_liberar_arreglos(*ids, *nombres, *paises, total);
        *ids = NULL; *nombres = NULL; *paises = NULL;
        return BD_ERR_MEMORIA;
    }

    resultado = sqlite3_prepare_v2(db, SQL_SELECCIONAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        marca_liberar_arreglos(*ids, *nombres, *paises, total);
        *ids = NULL; *nombres = NULL; *paises = NULL;
        return BD_ERR_SQL;
    }

    while (indice < total && sqlite3_step(consulta) == SQLITE_ROW) {
        (*ids)[indice] = sqlite3_column_int(consulta, 0);
        (*nombres)[indice] = duplicar_cadena((const char *)sqlite3_column_text(consulta, 1));
        (*paises)[indice] = duplicar_cadena((const char *)sqlite3_column_text(consulta, 2));
        indice++;
    }
    sqlite3_finalize(consulta);

    *cantidad_out = indice;
    return BD_OK;
}

int modelo_registrar(
    sqlite3 *db,
    int id_marca,
    const char *nombre,
    const char *segmento,
    int anio_inicio,
    int anio_fin,
    int combustible_tipico,
    int transmision_tipica,
    float consumo_referencia,
    int *id_modelo_out
) {
    static const char *SQL_INSERTAR =
        "INSERT INTO modelos "
        "(id_marca, nombre, segmento, anio_inicio, anio_fin, "
        " combustible_tipico, transmision_tipica, consumo_referencia, activo) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, 1);";
    sqlite3_stmt *consulta = NULL;
    const char *segmento_final = (segmento != NULL && segmento[0] != '\0') ? segmento : "Sedan";
    int resultado;

    if (db == NULL || id_marca <= 0 || !texto_valido(nombre, TIPO_ALFANUM)) {
        return BD_ERR_PARAM;
    }
    if (segmento != NULL && segmento[0] != '\0' && !texto_valido(segmento, TIPO_LETRAS)) {
        return BD_ERR_PARAM;
    }
    if (anio_inicio < ANIO_MIN || anio_inicio > ANIO_MAX ||
        anio_fin < anio_inicio || anio_fin > ANIO_MAX) {
        return BD_ERR_PARAM;
    }
    if (combustible_tipico < COMB_GASOLINA || combustible_tipico > COMB_ELECTRICO) {
        return BD_ERR_PARAM;
    }
    if (transmision_tipica < TRANS_MANUAL || transmision_tipica > TRANS_AUTOMATICA) {
        return BD_ERR_PARAM;
    }
    if (consumo_referencia <= 0.0f) {
        return BD_ERR_PARAM;
    }

    resultado = sqlite3_prepare_v2(db, SQL_INSERTAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_int(consulta, 1, id_marca);
    sqlite3_bind_text(consulta, 2, nombre, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(consulta, 3, segmento_final, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(consulta, 4, anio_inicio);
    sqlite3_bind_int(consulta, 5, anio_fin);
    sqlite3_bind_int(consulta, 6, combustible_tipico);
    sqlite3_bind_int(consulta, 7, transmision_tipica);
    sqlite3_bind_double(consulta, 8, (double)consumo_referencia);

    if (sqlite3_step(consulta) != SQLITE_DONE) {
        sqlite3_finalize(consulta);
        return BD_ERR_SQL;
    }

    if (id_modelo_out != NULL) {
        *id_modelo_out = (int)sqlite3_last_insert_rowid(db);
    }

    sqlite3_finalize(consulta);
    return BD_OK;
}

int modelo_obtener_por_id(
    sqlite3 *db,
    int id_modelo,
    int *id_marca,
    char *nombre_marca, int tam_marca,
    char *nombre_modelo, int tam_modelo,
    char *segmento, int tam_segmento,
    int *anio_inicio,
    int *anio_fin,
    int *combustible_tipico,
    int *transmision_tipica,
    float *consumo_referencia
) {
    static const char *SQL_BUSCAR =
        "SELECT mo.id_marca, ma.nombre, mo.nombre, mo.segmento, "
        "       mo.anio_inicio, mo.anio_fin, mo.combustible_tipico, "
        "       mo.transmision_tipica, mo.consumo_referencia "
        "FROM modelos mo "
        "INNER JOIN marcas ma ON ma.id_marca = mo.id_marca "
        "WHERE mo.id_modelo = ?;";
    sqlite3_stmt *consulta = NULL;
    int resultado;

    if (db == NULL || id_modelo <= 0) {
        return BD_ERR_PARAM;
    }

    resultado = sqlite3_prepare_v2(db, SQL_BUSCAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_int(consulta, 1, id_modelo);
    resultado = sqlite3_step(consulta);
    if (resultado == SQLITE_ROW) {
        if (id_marca != NULL) *id_marca = sqlite3_column_int(consulta, 0);
        copiar_texto_seguro(nombre_marca, tam_marca, sqlite3_column_text(consulta, 1));
        copiar_texto_seguro(nombre_modelo, tam_modelo, sqlite3_column_text(consulta, 2));
        copiar_texto_seguro(segmento, tam_segmento, sqlite3_column_text(consulta, 3));
        if (anio_inicio != NULL) *anio_inicio = sqlite3_column_int(consulta, 4);
        if (anio_fin != NULL) *anio_fin = sqlite3_column_int(consulta, 5);
        if (combustible_tipico != NULL) *combustible_tipico = sqlite3_column_int(consulta, 6);
        if (transmision_tipica != NULL) *transmision_tipica = sqlite3_column_int(consulta, 7);
        if (consumo_referencia != NULL) *consumo_referencia = (float)sqlite3_column_double(consulta, 8);
        sqlite3_finalize(consulta);
        return BD_OK;
    }

    sqlite3_finalize(consulta);
    return (resultado == SQLITE_DONE) ? BD_ERR_NO_ENC : BD_ERR_SQL;
}

int modelo_buscar_por_marca_y_nombre(
    sqlite3 *db,
    int id_marca,
    const char *nombre_modelo,
    int *id_modelo_out,
    char *nombre_oficial, int tam_nombre
) {
    static const char *SQL_BUSCAR =
        "SELECT id_modelo, nombre FROM modelos "
        "WHERE id_marca = ? AND nombre = ? COLLATE NOCASE;";
    sqlite3_stmt *consulta = NULL;
    int resultado;

    if (db == NULL || id_marca <= 0 || nombre_modelo == NULL || nombre_modelo[0] == '\0') {
        return BD_ERR_PARAM;
    }

    resultado = sqlite3_prepare_v2(db, SQL_BUSCAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_int(consulta, 1, id_marca);
    sqlite3_bind_text(consulta, 2, nombre_modelo, -1, SQLITE_TRANSIENT);
    resultado = sqlite3_step(consulta);
    if (resultado == SQLITE_ROW) {
        if (id_modelo_out != NULL) {
            *id_modelo_out = sqlite3_column_int(consulta, 0);
        }
        copiar_texto_seguro(nombre_oficial, tam_nombre, sqlite3_column_text(consulta, 1));
        sqlite3_finalize(consulta);
        return BD_OK;
    }

    sqlite3_finalize(consulta);
    return (resultado == SQLITE_DONE) ? BD_ERR_NO_ENC : BD_ERR_SQL;
}

int modelo_listar_por_marca(sqlite3 *db, int id_marca) {
    static const char *SQL_LISTAR =
        "SELECT mo.id_modelo, ma.nombre, mo.nombre, mo.segmento, "
        "       mo.anio_inicio, mo.anio_fin, mo.combustible_tipico, "
        "       mo.transmision_tipica, mo.consumo_referencia "
        "FROM modelos mo "
        "INNER JOIN marcas ma ON ma.id_marca = mo.id_marca "
        "WHERE mo.activo = 1 AND mo.id_marca = ? "
        "ORDER BY mo.nombre ASC;";
    sqlite3_stmt *consulta = NULL;
    int resultado, total = 0;

    if (db == NULL || id_marca <= 0) {
        return BD_ERR_PARAM;
    }

    resultado = sqlite3_prepare_v2(db, SQL_LISTAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_int(consulta, 1, id_marca);
    while ((resultado = sqlite3_step(consulta)) == SQLITE_ROW) {
        if (total == 0) {
            printf("\nModelos de %s:\n", (const char *)sqlite3_column_text(consulta, 1));
            printf("%-4s | %-18s | %-12s | %-9s | %-10s | %-10s | %s\n",
                   "ID", "Modelo", "Segmento", "Anios", "Combust.", "Transm.", "Ref km/L");
            printf("----------------------------------------------------------------------------------------\n");
        }
        printf("%-4d | %-18s | %-12s | %4d-%4d | %-10s | %-10s | %.1f\n",
               sqlite3_column_int(consulta, 0),
               (const char *)sqlite3_column_text(consulta, 2),
               (const char *)sqlite3_column_text(consulta, 3),
               sqlite3_column_int(consulta, 4),
               sqlite3_column_int(consulta, 5),
               vehiculo_texto_combustible(sqlite3_column_int(consulta, 6)),
               vehiculo_texto_transmision(sqlite3_column_int(consulta, 7)),
               sqlite3_column_double(consulta, 8));
        total++;
    }
    sqlite3_finalize(consulta);

    if (resultado != SQLITE_DONE) {
        return BD_ERR_SQL;
    }
    if (total == 0) {
        printf("\n  No hay modelos registrados para la marca ID %d.\n", id_marca);
    }
    return total;
}

int modelo_buscar(sqlite3 *db, const char *filtro_texto, int filtro_combustible) {
    static const char *SQL_BUSCAR =
        "SELECT mo.id_modelo, ma.nombre, mo.nombre, mo.segmento, "
        "       mo.anio_inicio, mo.anio_fin, mo.combustible_tipico, "
        "       mo.transmision_tipica, mo.consumo_referencia "
        "FROM modelos mo "
        "INNER JOIN marcas ma ON ma.id_marca = mo.id_marca "
        "WHERE mo.activo = 1 "
        "  AND (? = '' OR ma.nombre LIKE ? OR mo.nombre LIKE ? OR mo.segmento LIKE ?) "
        "  AND (? = 0 OR mo.combustible_tipico = ?) "
        "ORDER BY ma.nombre ASC, mo.nombre ASC;";
    sqlite3_stmt *consulta = NULL;
    const char *texto = (filtro_texto != NULL) ? filtro_texto : "";
    char patron[MAX_STR + 3];
    int resultado, total = 0;

    if (db == NULL || filtro_combustible < 0 || filtro_combustible > COMB_ELECTRICO) {
        return BD_ERR_PARAM;
    }

    if (texto[0] != '\0') {
        snprintf(patron, sizeof(patron), "%%%s%%", texto);
    } else {
        patron[0] = '\0';
    }

    resultado = sqlite3_prepare_v2(db, SQL_BUSCAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }

    sqlite3_bind_text(consulta, 1, texto, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(consulta, 2, patron, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(consulta, 3, patron, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(consulta, 4, patron, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(consulta, 5, filtro_combustible);
    sqlite3_bind_int(consulta, 6, filtro_combustible);

    while ((resultado = sqlite3_step(consulta)) == SQLITE_ROW) {
        if (total == 0) {
            printf("\n%-4s | %-15s | %-16s | %-12s | %-9s | %-10s | %-10s | %s\n",
                   "ID", "Marca", "Modelo", "Segmento", "Anios", "Combust.", "Transm.", "km/L");
            printf("-----------------------------------------------------------------------------------------------------\n");
        }
        printf("%-4d | %-15s | %-16s | %-12s | %4d-%4d | %-10s | %-10s | %.1f\n",
               sqlite3_column_int(consulta, 0),
               (const char *)sqlite3_column_text(consulta, 1),
               (const char *)sqlite3_column_text(consulta, 2),
               (const char *)sqlite3_column_text(consulta, 3),
               sqlite3_column_int(consulta, 4),
               sqlite3_column_int(consulta, 5),
               vehiculo_texto_combustible(sqlite3_column_int(consulta, 6)),
               vehiculo_texto_transmision(sqlite3_column_int(consulta, 7)),
               sqlite3_column_double(consulta, 8));
        total++;
    }
    sqlite3_finalize(consulta);

    if (resultado != SQLITE_DONE) {
        return BD_ERR_SQL;
    }
    if (total == 0) {
        printf("\n  No se encontraron modelos con los criterios indicados.\n");
    } else {
        printf("Total de modelos encontrados: %d\n", total);
    }
    return total;
}

void modelo_liberar_arreglos(
    int *ids,
    char **nombres,
    char **segmentos,
    int *anios_inicio,
    int *anios_fin,
    int *combustibles,
    int *transmisiones,
    float *consumos,
    int cantidad
) {
    int indice;
    if (nombres != NULL) {
        for (indice = 0; indice < cantidad; indice++) {
            free(nombres[indice]);
        }
        free(nombres);
    }
    if (segmentos != NULL) {
        for (indice = 0; indice < cantidad; indice++) {
            free(segmentos[indice]);
        }
        free(segmentos);
    }
    free(ids);
    free(anios_inicio);
    free(anios_fin);
    free(combustibles);
    free(transmisiones);
    free(consumos);
}

int modelo_cargar_arreglos_por_marca(
    sqlite3 *db,
    int id_marca,
    int **ids,
    char ***nombres,
    char ***segmentos,
    int **anios_inicio,
    int **anios_fin,
    int **combustibles,
    int **transmisiones,
    float **consumos,
    int *cantidad_out
) {
    static const char *SQL_CONTAR =
        "SELECT COUNT(*) FROM modelos WHERE activo = 1 AND id_marca = ?;";
    static const char *SQL_SELECCIONAR =
        "SELECT id_modelo, nombre, segmento, anio_inicio, anio_fin, "
        "       combustible_tipico, transmision_tipica, consumo_referencia "
        "FROM modelos WHERE activo = 1 AND id_marca = ? ORDER BY nombre ASC;";
    sqlite3_stmt *consulta = NULL;
    int resultado, total = 0, indice = 0;

    if (db == NULL || id_marca <= 0 || ids == NULL || nombres == NULL ||
        segmentos == NULL || anios_inicio == NULL || anios_fin == NULL ||
        combustibles == NULL || transmisiones == NULL || consumos == NULL ||
        cantidad_out == NULL) {
        return BD_ERR_PARAM;
    }

    *ids = NULL;
    *nombres = NULL;
    *segmentos = NULL;
    *anios_inicio = NULL;
    *anios_fin = NULL;
    *combustibles = NULL;
    *transmisiones = NULL;
    *consumos = NULL;
    *cantidad_out = 0;

    resultado = sqlite3_prepare_v2(db, SQL_CONTAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        return BD_ERR_SQL;
    }
    sqlite3_bind_int(consulta, 1, id_marca);
    if (sqlite3_step(consulta) == SQLITE_ROW) {
        total = sqlite3_column_int(consulta, 0);
    } else {
        sqlite3_finalize(consulta);
        return BD_ERR_SQL;
    }
    sqlite3_finalize(consulta);

    if (total <= 0) {
        return BD_OK;
    }

    *ids = (int *)calloc((size_t)total, sizeof(int));
    *nombres = (char **)calloc((size_t)total, sizeof(char *));
    *segmentos = (char **)calloc((size_t)total, sizeof(char *));
    *anios_inicio = (int *)calloc((size_t)total, sizeof(int));
    *anios_fin = (int *)calloc((size_t)total, sizeof(int));
    *combustibles = (int *)calloc((size_t)total, sizeof(int));
    *transmisiones = (int *)calloc((size_t)total, sizeof(int));
    *consumos = (float *)calloc((size_t)total, sizeof(float));

    if (!*ids || !*nombres || !*segmentos || !*anios_inicio || !*anios_fin ||
        !*combustibles || !*transmisiones || !*consumos) {
        modelo_liberar_arreglos(*ids, *nombres, *segmentos, *anios_inicio, *anios_fin,
                                *combustibles, *transmisiones, *consumos, total);
        *ids = NULL; *nombres = NULL; *segmentos = NULL; *anios_inicio = NULL;
        *anios_fin = NULL; *combustibles = NULL; *transmisiones = NULL; *consumos = NULL;
        return BD_ERR_MEMORIA;
    }

    resultado = sqlite3_prepare_v2(db, SQL_SELECCIONAR, -1, &consulta, NULL);
    if (resultado != SQLITE_OK) {
        modelo_liberar_arreglos(*ids, *nombres, *segmentos, *anios_inicio, *anios_fin,
                                *combustibles, *transmisiones, *consumos, total);
        *ids = NULL; *nombres = NULL; *segmentos = NULL; *anios_inicio = NULL;
        *anios_fin = NULL; *combustibles = NULL; *transmisiones = NULL; *consumos = NULL;
        return BD_ERR_SQL;
    }
    sqlite3_bind_int(consulta, 1, id_marca);

    while (indice < total && sqlite3_step(consulta) == SQLITE_ROW) {
        (*ids)[indice] = sqlite3_column_int(consulta, 0);
        (*nombres)[indice] = duplicar_cadena((const char *)sqlite3_column_text(consulta, 1));
        (*segmentos)[indice] = duplicar_cadena((const char *)sqlite3_column_text(consulta, 2));
        (*anios_inicio)[indice] = sqlite3_column_int(consulta, 3);
        (*anios_fin)[indice] = sqlite3_column_int(consulta, 4);
        (*combustibles)[indice] = sqlite3_column_int(consulta, 5);
        (*transmisiones)[indice] = sqlite3_column_int(consulta, 6);
        (*consumos)[indice] = (float)sqlite3_column_double(consulta, 7);
        indice++;
    }
    sqlite3_finalize(consulta);

    *cantidad_out = indice;
    return BD_OK;
}

int marcas_modelos_asegurar(
    sqlite3 *db,
    const char *marca_entrada,
    const char *modelo_entrada,
    int anio,
    int combustible,
    int transmision,
    float consumo,
    int *id_marca_out,
    int *id_modelo_out,
    char *marca_canonica, int tam_marca,
    char *modelo_canonico, int tam_modelo
) {
    int id_marca = 0, id_modelo = 0, resultado;
    int anio_inicio = anio, anio_fin = ANIO_MAX;
    char nombre_marca_tmp[MAX_STR];
    char nombre_modelo_tmp[MAX_STR];

    if (db == NULL || !texto_valido(marca_entrada, TIPO_LETRAS) ||
        !texto_valido(modelo_entrada, TIPO_ALFANUM)) {
        return BD_ERR_PARAM;
    }

    if (anio_inicio < ANIO_MIN) anio_inicio = ANIO_MIN;
    if (anio_inicio > ANIO_MAX) anio_inicio = ANIO_MAX;
    if (anio_fin < anio_inicio) anio_fin = anio_inicio;

    resultado = marca_buscar_por_nombre(db, marca_entrada, &id_marca, nombre_marca_tmp, sizeof(nombre_marca_tmp));
    if (resultado == BD_ERR_NO_ENC) {
        resultado = marca_registrar(db, marca_entrada, "Desconocido", &id_marca);
        if (resultado != BD_OK) {
            return resultado;
        }
        copiar_texto_seguro(nombre_marca_tmp, sizeof(nombre_marca_tmp), (const unsigned char *)marca_entrada);
    }
    if (resultado != BD_OK) {
        return resultado;
    }

    resultado = modelo_buscar_por_marca_y_nombre(db, id_marca, modelo_entrada, &id_modelo, nombre_modelo_tmp, sizeof(nombre_modelo_tmp));
    if (resultado == BD_ERR_NO_ENC) {
        float consumo_ref = (consumo > 0.0f) ? consumo : 12.0f;
        resultado = modelo_registrar(db, id_marca, modelo_entrada, "General",
                                     anio_inicio, anio_fin, combustible, transmision,
                                     consumo_ref, &id_modelo);
        if (resultado != BD_OK) {
            return resultado;
        }
        copiar_texto_seguro(nombre_modelo_tmp, sizeof(nombre_modelo_tmp), (const unsigned char *)modelo_entrada);
    }
    if (resultado != BD_OK) {
        return resultado;
    }

    if (id_marca_out != NULL) *id_marca_out = id_marca;
    if (id_modelo_out != NULL) *id_modelo_out = id_modelo;
    copiar_texto_seguro(marca_canonica, tam_marca, (const unsigned char *)nombre_marca_tmp);
    copiar_texto_seguro(modelo_canonico, tam_modelo, (const unsigned char *)nombre_modelo_tmp);
    return BD_OK;
}

int marcas_modelos_seleccionar_consola(
    sqlite3 *db,
    char *marca_out, int tam_marca,
    char *modelo_out, int tam_modelo,
    int *combustible_sugerido,
    int *transmision_sugerida,
    float *consumo_sugerido
) {
    char pais[MAX_STR], segmento[MAX_STR];
    int id_marca = 0, id_modelo = 0, resultado, total_modelos;
    int anio_inicio = 0, anio_fin = 0;

    if (db == NULL || marca_out == NULL || modelo_out == NULL ||
        tam_marca <= 1 || tam_modelo <= 1) {
        return BD_ERR_PARAM;
    }

    if (combustible_sugerido != NULL) *combustible_sugerido = 0;
    if (transmision_sugerida != NULL) *transmision_sugerida = 0;
    if (consumo_sugerido != NULL) *consumo_sugerido = 0.0f;

    marca_listar_todas(db);
    id_marca = leer_entero_rango("Seleccione ID de marca (0 para ingresar nueva marca): ", 0, 1000000);

    if (id_marca == 0) {
        leer_texto_tipo("Nombre de la nueva marca: ", marca_out, tam_marca, TIPO_LETRAS);
        leer_texto_tipo("Pais de origen: ", pais, sizeof(pais), TIPO_LETRAS);
        resultado = marca_buscar_por_nombre(db, marca_out, &id_marca, marca_out, tam_marca);
        if (resultado != BD_OK) {
            marca_registrar(db, marca_out, pais, &id_marca);
        }
    } else {
        resultado = marca_obtener_por_id(db, id_marca, marca_out, tam_marca, pais, sizeof(pais));
        if (resultado != BD_OK) {
            printf("  [Aviso] ID de marca no encontrado. Ingrese la marca manualmente.\n");
            leer_texto_tipo("Marca: ", marca_out, tam_marca, TIPO_LETRAS);
            leer_texto_tipo("Modelo: ", modelo_out, tam_modelo, TIPO_ALFANUM);
            return BD_OK;
        }
    }

    total_modelos = modelo_listar_por_marca(db, id_marca);
    if (total_modelos <= 0) {
        leer_texto_tipo("Nombre del modelo: ", modelo_out, tam_modelo, TIPO_ALFANUM);
        return BD_OK;
    }

    id_modelo = leer_entero_rango("Seleccione ID de modelo (0 para ingresar nuevo modelo): ", 0, 1000000);
    if (id_modelo == 0) {
        leer_texto_tipo("Nombre del nuevo modelo: ", modelo_out, tam_modelo, TIPO_ALFANUM);
        return BD_OK;
    }

    resultado = modelo_obtener_por_id(
        db, id_modelo,
        NULL, NULL, 0,
        modelo_out, tam_modelo,
        segmento, sizeof(segmento),
        &anio_inicio, &anio_fin,
        combustible_sugerido, transmision_sugerida, consumo_sugerido
    );
    if (resultado != BD_OK) {
        printf("  [Aviso] ID de modelo no encontrado. Ingrese el modelo manualmente.\n");
        leer_texto_tipo("Modelo: ", modelo_out, tam_modelo, TIPO_ALFANUM);
        return BD_OK;
    }

    printf("  [Catalogo] %s %s (%s, %d-%d) | Ref: %s, %s, %.1f km/L\n",
           marca_out, modelo_out, segmento, anio_inicio, anio_fin,
           vehiculo_texto_combustible(combustible_sugerido ? *combustible_sugerido : COMB_GASOLINA),
           vehiculo_texto_transmision(transmision_sugerida ? *transmision_sugerida : TRANS_MANUAL),
           consumo_sugerido ? *consumo_sugerido : 12.0f);
    return BD_OK;
}

static void flujo_agregar_marca(sqlite3 *db) {
    char nombre[MAX_STR], pais[MAX_STR];
    int id_nuevo = 0, resultado;

    printf("\n--- Registrar Nueva Marca ---\n");
    leer_texto_tipo("Nombre de la marca: ", nombre, sizeof(nombre), TIPO_LETRAS);
    leer_texto_tipo("Pais de origen: ", pais, sizeof(pais), TIPO_LETRAS);

    resultado = marca_registrar(db, nombre, pais, &id_nuevo);
    if (resultado == BD_OK) {
        printf("  [OK] Marca '%s' registrada con ID %d.\n", nombre, id_nuevo);
    } else {
        printf("  [Error] No se pudo registrar la marca (puede ya existir).\n");
    }
}

static void flujo_agregar_modelo(sqlite3 *db) {
    char nombre[MAX_STR], segmento[MAX_STR];
    int id_marca, anio_inicio, anio_fin, combustible, transmision, id_nuevo = 0, resultado;
    float consumo;

    printf("\n--- Registrar Nuevo Modelo ---\n");
    marca_listar_todas(db);
    id_marca = leer_entero_rango("ID de la marca: ", 1, 1000000);
    leer_texto_tipo("Nombre del modelo: ", nombre, sizeof(nombre), TIPO_ALFANUM);
    leer_texto_tipo("Segmento (Sedan, Hatchback, SUV, Pickup, Todoterreno, Coupe): ", segmento, sizeof(segmento), TIPO_LETRAS);
    anio_inicio = leer_entero_rango("Anio inicio de produccion: ", ANIO_MIN, ANIO_MAX);
    anio_fin = leer_entero_rango("Anio fin de produccion: ", anio_inicio, ANIO_MAX);
    combustible = leer_entero_rango(
        "Combustible tipico (1=Gasolina, 2=Diesel, 3=Hibrido, 4=Electrico): ",
        COMB_GASOLINA, COMB_ELECTRICO);
    transmision = leer_entero_rango(
        "Transmision tipica (1=Manual, 2=Automatica): ",
        TRANS_MANUAL, TRANS_AUTOMATICA);
    consumo = leer_flotante_rango("Consumo de referencia (km/L): ", 0.5f, 150.0f);

    resultado = modelo_registrar(db, id_marca, nombre, segmento,
                                 anio_inicio, anio_fin, combustible, transmision,
                                 consumo, &id_nuevo);
    if (resultado == BD_OK) {
        printf("  [OK] Modelo '%s' registrado con ID %d.\n", nombre, id_nuevo);
    } else {
        printf("  [Error] No se pudo registrar el modelo (revise el ID de marca o duplicado).\n");
    }
}

static void flujo_importar_csv(sqlite3 *db) {
    char ruta[MAX_STR * 2];
    int nuevas_m = 0, nuevos_mo = 0, omitidas = 0, resultado;

    printf("\n--- Importar Catalogo de Carros (.csv) ---\n");
    printf("Archivo por defecto: %s\n", RUTA_CATALOGO_CSV);
    if (leer_confirmacion("Usar el catalogo por defecto?")) {
        snprintf(ruta, sizeof(ruta), "%s", RUTA_CATALOGO_CSV);
    } else {
        leer_cadena_segura("Ruta del archivo CSV: ", ruta, sizeof(ruta));
    }

    resultado = marcas_modelos_importar_csv(db, ruta, &nuevas_m, &nuevos_mo, &omitidas);
    if (resultado == BD_OK) {
        printf("  [OK] Importacion completada: %d marcas nuevas, %d modelos nuevos, %d filas omitidas.\n",
               nuevas_m, nuevos_mo, omitidas);
    } else {
        printf("  [Error] No se pudo importar '%s' (codigo %d).\n", ruta, resultado);
    }
}

void marcas_modelos_menu_gestion(sqlite3 *db) {
    int opcion, id_marca, combustible;
    char filtro[MAX_STR];

    if (db == NULL) {
        return;
    }

    do {
        printf("\n========================================\n");
        printf("     CATALOGO DE MARCAS Y MODELOS\n");
        printf("========================================\n");
        printf("1. Listar todas las marcas\n");
        printf("2. Ver modelos de una marca\n");
        printf("3. Buscar marca por nombre o pais\n");
        printf("4. Buscar modelos por texto / combustible\n");
        printf("5. Agregar nueva marca\n");
        printf("6. Agregar nuevo modelo a una marca\n");
        printf("7. Importar catalogo de carros (.csv)\n");
        printf("0. Volver\n");
        opcion = leer_entero_rango("Seleccione una opcion: ", 0, 7);

        if (opcion == 1) marca_listar_todas(db);
        if (opcion == 2) {
            marca_listar_todas(db);
            id_marca = leer_entero_rango("Ingrese el ID de la marca: ", 1, 1000000);
            modelo_listar_por_marca(db, id_marca);
        }
        if (opcion == 3) {
            leer_texto_tipo("Texto a buscar (marca o pais): ", filtro, sizeof(filtro), TIPO_LETRAS);
            marca_buscar(db, filtro);
        }
        if (opcion == 4) {
            if (leer_confirmacion("Filtrar por texto (marca, modelo o segmento)?")) {
                leer_texto_tipo("Texto a buscar: ", filtro, sizeof(filtro), TIPO_ALFANUM);
            } else {
                filtro[0] = '\0';
            }
            combustible = leer_entero_rango(
                "Combustible (0=Todos, 1=Gasolina, 2=Diesel, 3=Hibrido, 4=Electrico): ",
                0, COMB_ELECTRICO);
            modelo_buscar(db, filtro, combustible);
        }
        if (opcion == 5) flujo_agregar_marca(db);
        if (opcion == 6) flujo_agregar_modelo(db);
        if (opcion == 7) flujo_importar_csv(db);
    } while (opcion != 0);
}
