#include <stdio.h>
#include <string.h>
#include "constante.h"
#include "diagnostico.h"
#include "config.h"
#include "validaciones.h"
#include "bd.h"
#include "marcas_modelos.h"
#include "vehiculos.h"
#include "sintomas.h"
#include "estadisticas.h"
#include "reportes.h"

/* Stub opcional SOLO para pruebas aisladas con -DPIDAMIA_STUB_IA */
#ifdef PIDAMIA_STUB_IA
int ia_inicializar(const char *ruta_data) {
    (void)ruta_data;
    return IA_OK;
}

int ia_diagnosticar(
    const int sintomas[NUM_SINTOMAS],
    float kilometraje,
    int mantenimiento_al_dia,
    float consumo,
    float prob_fallas[NUM_FALLAS],
    int ranking_fallas[NUM_FALLAS],
    int *gravedad_final,
    float *costo_min_est,
    float *costo_max_est,
    char recomendacion[MAX_RECOMENDACION]
) {
    int indice;
    (void)kilometraje;
    (void)mantenimiento_al_dia;
    (void)consumo;

    for (indice = 0; indice < NUM_FALLAS; indice++) {
        prob_fallas[indice] = 1.0f / (float)NUM_FALLAS;
        ranking_fallas[indice] = indice;
    }
    if (sintomas[SINT_RECALENTAMIENTO] || sintomas[SINT_HUMO_BLANCO]) {
        ranking_fallas[0] = FALLA_EMPAQUE_CULATA;
        ranking_fallas[FALLA_EMPAQUE_CULATA] = 0;
        prob_fallas[FALLA_EMPAQUE_CULATA] = 0.80f;
        *gravedad_final = GRAVEDAD_CRITICA;
        *costo_min_est = 250.0f;
        *costo_max_est = 900.0f;
    } else {
        prob_fallas[0] = 0.65f;
        *gravedad_final = GRAVEDAD_MEDIA;
        *costo_min_est = 80.0f;
        *costo_max_est = 320.0f;
    }
    snprintf(recomendacion, MAX_RECOMENDACION,
             "Diagnostico de prueba (stub IA). Integre feature-motor-ia para inferencia real.");
    return IA_OK;
}

int ia_chatbot_detectar_sintomas(const char *texto_usuario, int sintomas[NUM_SINTOMAS]) {
    (void)texto_usuario;
    (void)sintomas;
    return 0;
}

int ia_chatbot_siguiente_sintoma(
    const int sintomas[NUM_SINTOMAS],
    const int ya_preguntado[NUM_SINTOMAS],
    const float prob_fallas[NUM_FALLAS]
) {
    (void)sintomas;
    (void)ya_preguntado;
    (void)prob_fallas;
    return -1;
}

void ia_liberar(void) {}
#endif

static int contar_sintomas_activos(const int sintomas[NUM_SINTOMAS]) {
    int indice, contador = 0;
    for (indice = 0; indice < NUM_SINTOMAS; indice++) {
        if (sintomas[indice] == 1) {
            contador++;
        }
    }
    return contador;
}

static void mostrar_resultado_diagnostico(
    sqlite3 *db,
    int id_diagnostico,
    const char *marca,
    const char *modelo,
    int anio,
    const float prob_fallas[NUM_FALLAS],
    const int ranking_fallas[NUM_FALLAS],
    int gravedad_final,
    float costo_min_est,
    float costo_max_est,
    const char recomendacion[MAX_RECOMENDACION]
) {
    char nombre_falla[MAX_TEXTO_CORTO];
    char causas[256];
    char soluciones[256];
    float costo_min_catalogo = 0.0f, costo_max_catalogo = 0.0f;
    int gravedad_catalogo = 0, indice, id_falla, limite;

    printf("\n============================================================\n");
    printf("          RESULTADO DEL DIAGNOSTICO AUTOMOTRIZ\n");
    printf("============================================================\n");
    if (id_diagnostico > 0) {
        printf("ID Diagnostico guardado: #%d\n", id_diagnostico);
    }
    printf("Vehiculo:                %s %s (%d)\n", marca, modelo, anio);

    id_falla = ranking_fallas[0];
    if (bd_obtener_falla(db, id_falla, nombre_falla, sizeof(nombre_falla),
                         causas, sizeof(causas), soluciones, sizeof(soluciones),
                         &costo_min_catalogo, &costo_max_catalogo, &gravedad_catalogo) == BD_OK) {
        printf("Falla principal:         [%d] %s\n", id_falla, nombre_falla);
        printf("Probabilidad estimada:   %.2f%%\n", prob_fallas[id_falla] * 100.0f);
        printf("Gravedad final:          %s (%d/4)\n",
               sintomas_texto_gravedad(gravedad_final), gravedad_final);
        printf("Costo estimado (USD):    $%.2f - $%.2f USD\n", costo_min_est, costo_max_est);
        printf("Causas probables:        %s\n", causas);
        printf("Soluciones sugeridas:    %s\n", soluciones);
    } else {
        printf("Falla principal ID:      %d (Prob: %.2f%%)\n",
               id_falla, prob_fallas[id_falla] * 100.0f);
        printf("Gravedad final:          %s (%d/4)\n",
               sintomas_texto_gravedad(gravedad_final), gravedad_final);
        printf("Costo estimado (USD):    $%.2f - $%.2f USD\n", costo_min_est, costo_max_est);
    }
    printf("Recomendacion IA:        %s\n", recomendacion);

    limite = (NUM_FALLAS < 3) ? NUM_FALLAS : 3;
    printf("\nTop %d fallas candidatas:\n", limite);
    for (indice = 0; indice < limite; indice++) {
        id_falla = ranking_fallas[indice];
        if (bd_obtener_falla(db, id_falla, nombre_falla, sizeof(nombre_falla),
                             NULL, 0, NULL, 0, NULL, NULL, NULL) == BD_OK) {
            printf("  %d) [%2d] %-30s -> %6.2f%%\n",
                   indice + 1, id_falla, nombre_falla, prob_fallas[id_falla] * 100.0f);
        }
    }
    printf("============================================================\n");
}

static void flujo_nuevo_diagnostico(sqlite3 *db, int *ia_disponible) {
    char marca[MAX_STR], modelo[MAX_STR];
    char texto_libre[MAX_DESC];
    char nombre_sintoma[MAX_TEXTO_CORTO], categoria_sintoma[MAX_TEXTO_CORTO], desc_sintoma[MAX_DESC];
    char recomendacion[MAX_RECOMENDACION];
    char ruta_reporte[MAX_DESC];
    int sintomas[NUM_SINTOMAS];
    int ya_preguntado[NUM_SINTOMAS];
    int ranking_fallas[NUM_FALLAS];
    float prob_fallas[NUM_FALLAS];
    int id_vehiculo, anio = 0, combustible = 0, transmision = 0, estado = 0, mantenimiento = 0, activo = 0;
    float kilometraje = 0.0f, consumo = 0.0f, costo_min = 0.0f, costo_max = 0.0f;
    int gravedad = GRAVEDAD_BAJA;
    int modo_captura, detectados, activos, resultado, indice, siguiente, ronda, id_diagnostico = 0, formato;

    if (!(*ia_disponible)) {
        if (ia_inicializar("data") == IA_OK) {
            *ia_disponible = 1;
        } else {
            printf("\n  [Aviso] El motor de IA no pudo inicializarse desde 'data/'.\n");
            printf("  Verifique que los archivos de datos del motor de IA esten disponibles.\n");
            return;
        }
    }

    if (vehiculo_listar_activos(db) <= 0) {
        printf("\n  [Aviso] Debe registrar al menos un vehiculo activo antes de diagnosticar.\n");
        return;
    }

    id_vehiculo = leer_entero_rango("\nSeleccione el ID del vehiculo a diagnosticar: ", 1, 1000000);
    resultado = vehiculo_obtener_por_id(db, id_vehiculo,
                                        marca, sizeof(marca), modelo, sizeof(modelo),
                                        &anio, &kilometraje, &combustible, &transmision,
                                        &estado, &consumo, &mantenimiento, &activo);
    if (resultado != BD_OK || activo == 0) {
        printf("  [Error] El vehiculo indicado no existe o esta inactivo.\n");
        return;
    }

    printf("\nVehiculo seleccionado: %s %s (%d) | %.1f km | %.2f km/L | Mant. al dia: %s\n",
           marca, modelo, anio, kilometraje, consumo, mantenimiento ? "Si" : "No");

    memset(sintomas, 0, sizeof(sintomas));
    memset(ya_preguntado, 0, sizeof(ya_preguntado));

    printf("\nModo de ingreso de sintomas:\n");
    printf("1. Seleccionar del catalogo numerado (0..18)\n");
    printf("2. Describir falla en texto libre (asistente chatbot) + ajuste manual\n");
    modo_captura = leer_entero_rango("Seleccione modo: ", 1, 2);

    if (modo_captura == 2) {
        leer_cadena_segura("Describa lo que presenta su vehiculo: ", texto_libre, sizeof(texto_libre));
        detectados = ia_chatbot_detectar_sintomas(texto_libre, sintomas);
        if (detectados > 0) {
            printf("  [Chatbot] Se detectaron %d sintoma(s) automaticamente:\n", detectados);
            for (indice = 0; indice < NUM_SINTOMAS; indice++) {
                if (sintomas[indice] == 1) {
                    ya_preguntado[indice] = 1;
                    if (bd_obtener_sintoma(db, indice, nombre_sintoma, sizeof(nombre_sintoma),
                                           categoria_sintoma, sizeof(categoria_sintoma),
                                           desc_sintoma, sizeof(desc_sintoma)) == BD_OK) {
                        printf("    - [%d] %s\n", indice, nombre_sintoma);
                    }
                }
            }
        } else {
            printf("  [Chatbot] No se detectaron palabras clave automaticas; seleccione del catalogo.\n");
        }

        if (contar_sintomas_activos(sintomas) == 0 ||
            leer_confirmacion("Desea seleccionar o ajustar sintomas manualmente?")) {
            sintomas_capturar_vector(db, sintomas);
            for (indice = 0; indice < NUM_SINTOMAS; indice++) {
                if (sintomas[indice] == 1) {
                    ya_preguntado[indice] = 1;
                }
            }
        }
    } else {
        sintomas_capturar_vector(db, sintomas);
        for (indice = 0; indice < NUM_SINTOMAS; indice++) {
            if (sintomas[indice] == 1) {
                ya_preguntado[indice] = 1;
            }
        }
    }

    activos = contar_sintomas_activos(sintomas);
    if (activos <= 0) {
        printf("\n  [Aviso] No se selecciono ningun sintoma. Diagnostico cancelado.\n");
        return;
    }

    resultado = ia_diagnosticar(
        sintomas, kilometraje, mantenimiento, consumo,
        prob_fallas, ranking_fallas,
        &gravedad, &costo_min, &costo_max, recomendacion
    );
    if (resultado != IA_OK) {
        printf("\n  [Error] El motor de IA retorno codigo de error %d.\n", resultado);
        return;
    }

    /* Ciclo opcional de preguntas de desempate del chatbot (max 3 preguntas) */
    if (modo_captura == 2) {
        for (ronda = 0; ronda < 3; ronda++) {
            siguiente = ia_chatbot_siguiente_sintoma(sintomas, ya_preguntado, prob_fallas);
            if (siguiente < 0 || siguiente >= NUM_SINTOMAS) {
                break;
            }
            ya_preguntado[siguiente] = 1;
            if (bd_obtener_sintoma(db, siguiente, nombre_sintoma, sizeof(nombre_sintoma),
                                   categoria_sintoma, sizeof(categoria_sintoma),
                                   desc_sintoma, sizeof(desc_sintoma)) == BD_OK) {
                char pregunta[MAX_DESC];
                snprintf(pregunta, sizeof(pregunta),
                         "El vehiculo tambien presenta '%s'?", nombre_sintoma);
                if (leer_confirmacion(pregunta)) {
                    sintomas[siguiente] = 1;
                    ia_diagnosticar(
                        sintomas, kilometraje, mantenimiento, consumo,
                        prob_fallas, ranking_fallas,
                        &gravedad, &costo_min, &costo_max, recomendacion
                    );
                }
            }
        }
    }

    resultado = bd_guardar_diagnostico(
        db,
        id_vehiculo,
        NULL,
        sintomas,
        ranking_fallas[0],
        prob_fallas[ranking_fallas[0]],
        gravedad,
        costo_min,
        costo_max,
        recomendacion,
        &id_diagnostico
    );

    if (resultado != BD_OK) {
        printf("\n  [Advertencia] Se calculo el diagnostico pero fallo el guardado en SQLite (%d).\n", resultado);
    }

    mostrar_resultado_diagnostico(
        db, id_diagnostico, marca, modelo, anio,
        prob_fallas, ranking_fallas,
        gravedad, costo_min, costo_max, recomendacion
    );

    if (id_diagnostico > 0 && leer_confirmacion("Desea exportar el reporte tecnico ahora?")) {
        formato = leer_entero_rango("Formato (1 = TXT, 2 = CSV): ", 1, 2);
        if (formato == 1) {
            snprintf(ruta_reporte, sizeof(ruta_reporte), "reporte_diagnostico_%d.txt", id_diagnostico);
            if (reporte_tecnico_txt(db, id_diagnostico, ruta_reporte) == BD_OK) {
                printf("  [OK] Reporte guardado en '%s'\n", ruta_reporte);
            }
        } else {
            snprintf(ruta_reporte, sizeof(ruta_reporte), "reporte_diagnostico_%d.csv", id_diagnostico);
            if (reporte_tecnico_csv(db, id_diagnostico, ruta_reporte) == BD_OK) {
                printf("  [OK] Reporte guardado en '%s'\n", ruta_reporte);
            }
        }
    }
}

static void flujo_respaldo_bd(sqlite3 *db) {
    char ruta[MAX_DESC];
    int opcion, resultado;

    do {
        printf("\n========================================\n");
        printf("  RESPALDO Y RESTAURACION DE SQLITE\n");
        printf("========================================\n");
        printf("1. Crear respaldo automatico (con fecha y hora)\n");
        printf("2. Crear respaldo en ruta personalizada\n");
        printf("3. Restaurar base de datos desde un respaldo\n");
        printf("0. Volver\n");
        opcion = leer_entero_rango("Seleccione una opcion: ", 0, 3);

        if (opcion == 1) {
            resultado = bd_generar_nombre_respaldo(db, ruta, sizeof(ruta));
            if (resultado == BD_OK) {
                resultado = bd_crear_respaldo(db, ruta);
            }
            if (resultado == BD_OK) {
                printf("  [OK] Respaldo creado en '%s'.\n", ruta);
            } else {
                printf("  [Error] No se pudo crear el respaldo (codigo %d).\n", resultado);
            }
        }
        if (opcion == 2) {
            leer_cadena_segura("Ruta del respaldo (ej. copia_pidamia.db): ", ruta, sizeof(ruta));
            resultado = bd_crear_respaldo(db, ruta);
            if (resultado == BD_OK) {
                printf("  [OK] Respaldo creado en '%s'.\n", ruta);
            } else {
                printf("  [Error] No se pudo crear el respaldo (codigo %d).\n", resultado);
            }
        }
        if (opcion == 3) {
            leer_cadena_segura("Ruta del archivo de respaldo a restaurar: ", ruta, sizeof(ruta));
            if (leer_confirmacion("Esto reemplazara los datos actuales en memoria/disco. Continuar?")) {
                resultado = bd_restaurar_respaldo(ruta, db);
                if (resultado == BD_OK) {
                    printf("  [OK] Base de datos restaurada desde '%s'.\n", ruta);
                } else {
                    printf("  [Error] No se pudo restaurar el respaldo (codigo %d).\n", resultado);
                }
            }
        }
    } while (opcion != 0);
}

int main(void) {
    sqlite3 *db = NULL;
    int ia_disponible = 0;
    int opcion;

    if (bd_abrir(RUTA_BD_DEFAULT, &db) != BD_OK) {
        fprintf(stderr, "Error critico: no se pudo abrir la base de datos '%s'.\n", RUTA_BD_DEFAULT);
        return 1;
    }

    if (bd_inicializar_esquema(db) != BD_OK ||
        bd_sembrar_sintomas(db) != BD_OK ||
        bd_sembrar_fallas(db) != BD_OK ||
        marcas_modelos_sembrar(db) != BD_OK) {
        fprintf(stderr, "Error critico: no se pudo inicializar el esquema o catalogos SQLite.\n");
        bd_cerrar(db);
        return 1;
    }

    if (ia_inicializar("data") == IA_OK) {
        ia_disponible = 1;
    } else {
        printf("[Aviso] Motor de IA pendiente de datos en 'data/'. Gestion SQLite activa.\n");
    }

    do {
        printf("\n============================================================\n");
        printf("   PIDAMIA - DIAGNOSTICO AUTOMOTRIZ INTELIGENTE (SQLite)\n");
        printf("============================================================\n");
        printf("1. Gestion de vehiculos\n");
        printf("2. Realizar diagnostico automotriz\n");
        printf("3. Sintomas, base de conocimiento e historial\n");
        printf("4. Estadisticas y tendencias\n");
        printf("5. Exportacion de reportes (.txt / .csv)\n");
        printf("6. Respaldo y restauracion de base de datos\n");
        printf("0. Salir\n");
        opcion = leer_entero_rango("Seleccione una opcion: ", 0, 6);

        if (opcion == 1) vehiculo_menu_gestion(db);
        if (opcion == 2) flujo_nuevo_diagnostico(db, &ia_disponible);
        if (opcion == 3) sintomas_menu_gestion(db);
        if (opcion == 4) estadisticas_menu_gestion(db);
        if (opcion == 5) reportes_menu_gestion(db);
        if (opcion == 6) flujo_respaldo_bd(db);
        if (opcion == 0) printf("\nCerrando sistema PIDAMIA...\n");
    } while (opcion != 0);

    if (ia_disponible) {
        ia_liberar();
    }
    bd_cerrar(db);
    return 0;
}
