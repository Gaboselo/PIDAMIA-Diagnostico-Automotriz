#include <stdio.h>
#include <assert.h>

#include "constante.h"
#include "diagnostico.h"
#include "recomendaciones.h"
#include "sistema_experto.h"
#include "probabilidades.h"
#include "clasificadores.h"
#include "red_neuronal.h"

static void probar_recomendaciones(void)
{
    int i;
    char msg[MAX_RECOMENDACION];

    printf("=== Prueba Paso 1: Modulo de Recomendaciones ===\n\n");

    printf("Catalogo de sintomas (%d):\n", NUM_SINTOMAS);
    for (i = 0; i < NUM_SINTOMAS; i++)
    {
        printf("  [%2d] %s\n", i, rec_nombre_sintoma(i));
    }

    printf("\nCatalogo de fallas (%d) y costos estimados (USD):\n", NUM_FALLAS);
    for (i = 0; i < NUM_FALLAS; i++)
    {
        float cmin = rec_costo_min_usd(i);
        float cmax = rec_costo_max_usd(i);
        float mmin = rec_mano_obra_min_usd(i);
        float mmax = rec_mano_obra_max_usd(i);
        float hrs = rec_horas_estimadas(i);
        int gbase = rec_gravedad_base(i);
        const char *tec = rec_texto_mecanico(i);

        assert(gbase >= GRAVEDAD_BAJA && gbase <= GRAVEDAD_CRITICA);
        assert(cmin > 0.0f && cmax >= cmin);
        assert(mmin > 0.0f && mmax >= mmin);
        assert(mmin <= cmin && mmax <= cmax);
        assert(hrs > 0.0f);
        assert(tec != NULL && tec[0] != '\0');

        printf(
            "  [%2d] %-30s | Grav: %-7s | Total: $%.0f-$%.0f | MO: $%.0f-$%.0f (%.1fh)\n",
            i,
            rec_nombre_falla(i),
            rec_nombre_gravedad(gbase),
            cmin,
            cmax,
            mmin,
            mmax,
            hrs);
    }

    /* Prueba de indices invalidos */
    assert(rec_gravedad_base(-1) == 0);
    assert(rec_gravedad_base(NUM_FALLAS) == 0);
    assert(rec_costo_min_usd(99) < 0.0f);
    assert(rec_mano_obra_min_usd(-1) < 0.0f);
    assert(rec_mano_obra_max_usd(NUM_FALLAS) < 0.0f);
    assert(rec_horas_estimadas(99) < 0.0f);
    assert(rec_generar_mensaje(-1, GRAVEDAD_BAJA, 0.5f, msg) == -1);

    /* Prueba de ajuste de costo por anio */
    assert(rec_ajustar_costo_anio(100.0f, 2023) > 100.0f);
    assert(rec_ajustar_costo_anio(100.0f, 2012) == 100.0f);
    assert(rec_ajustar_costo_anio(100.0f, 2000) < 100.0f);

    /* Prueba de escalamiento de gravedad por alto kilometraje sin mantenimiento */
    {
        int g_enfriamiento = rec_evaluar_gravedad(
            FALLA_SISTEMA_ENFRIAMIENTO, 0.80f, 180000.0f, 0);
        assert(g_enfriamiento == GRAVEDAD_CRITICA);
        assert(rec_generar_mensaje(FALLA_SISTEMA_ENFRIAMIENTO, g_enfriamiento, 0.80f, msg) == 0);
        printf("\nEjemplo critico (enfriamiento, 180000 km, sin mant.):\n  %s\n", msg);
    }

    {
        int g_frenos = rec_evaluar_gravedad(FALLA_SISTEMA_FRENOS, 0.90f, 45000.0f, 1);
        assert(g_frenos == GRAVEDAD_CRITICA);
        assert(rec_generar_mensaje(FALLA_SISTEMA_FRENOS, g_frenos, 0.90f, msg) == 0);
        printf("\nEjemplo critico (frenos):\n  %s\n", msg);
    }

    {
        int g_bujias = rec_evaluar_gravedad(FALLA_ENCENDIDO_BUJIAS, 0.60f, 60000.0f, 1);
        assert(g_bujias == GRAVEDAD_MEDIA);
        assert(rec_generar_mensaje(FALLA_ENCENDIDO_BUJIAS, g_bujias, 0.60f, msg) == 0);
        printf("\nEjemplo medio (bujias):\n  %s\n", msg);
    }

    printf("\n[OK] Todas las pruebas de recomendaciones pasaron correctamente.\n");
}

static void probar_sistema_experto(void)
{
    int sint[NUM_SINTOMAS] = {0};
    float cert[NUM_FALLAS];
    int gmin[NUM_FALLAS];
    int n, i, mejor;

    printf("\n=== Prueba Paso 2b: Sistema Experto ===\n");

    n = se_cargar_reglas("data/reglas.txt");
    printf("Reglas cargadas: %d\n", n);
    assert(n >= 100);
    assert(se_cargar_reglas("no_existe.txt") == -1);

    /* Caso 1: recalentamiento + humo blanco + luces -> culata */
    sint[SINT_HUMO_BLANCO] = 1;
    sint[SINT_RECALENTAMIENTO] = 1;
    sint[SINT_LUCES_ENCENDIDAS] = 1;
    n = se_cargar_reglas("data/reglas.txt");
    n = se_inferir(sint, cert, gmin);
    assert(n > 0);
    mejor = 0;
    for (i = 1; i < NUM_FALLAS; i++)
    {
        if (cert[i] > cert[mejor])
        {
            mejor = i;
        }
    }
    printf("Caso 1 -> %s (%.2f), gravedad min %d, reglas activas %d\n",
           rec_nombre_falla(mejor), cert[mejor], gmin[mejor], n);
    assert(mejor == FALLA_EMPAQUE_CULATA);
    assert(gmin[mejor] == GRAVEDAD_CRITICA);

    /* Caso 2: frenos suaves -> frenos */
    for (i = 0; i < NUM_SINTOMAS; i++)
    {
        sint[i] = 0;
    }
    sint[SINT_FRENOS_SUAVES] = 1;
    se_inferir(sint, cert, gmin);
    printf("Caso 2 -> frenos: %.2f\n", cert[FALLA_SISTEMA_FRENOS]);
    assert(cert[FALLA_SISTEMA_FRENOS] > 0.8f);

    /* Caso 3: sin sintomas -> nada se activa */
    for (i = 0; i < NUM_SINTOMAS; i++)
    {
        sint[i] = 0;
    }
    n = se_inferir(sint, cert, gmin);
    assert(n == 0);

    se_liberar();
    assert(se_num_reglas() == 0);
    printf("[OK] Pruebas del sistema experto correctas.\n");
}

static void probar_probabilidades(void)
{
    int sint[NUM_SINTOMAS] = {0};
    float p_datos[NUM_FALLAS];
    float cert[NUM_FALLAS];
    float p_final[NUM_FALLAS];
    float prio[NUM_FALLAS];
    int gmin[NUM_FALLAS];
    int grav[NUM_FALLAS];
    int ranking[NUM_FALLAS];
    int n, i;
    float suma = 0.0f;
    float conf;

    printf("\n=== Prueba Paso 3b: Motor de Probabilidades ===\n");

    n = prob_cargar_dataset("data/dataset.csv");
    printf("Casos cargados en dataset: %d\n", n);
    assert(n == 450);
    assert(prob_cargar_dataset("no_existe.csv") == -1);

    /* Caso: humo negro + perdida de potencia + corcobeo -> inyeccion */
    sint[SINT_HUMO_NEGRO] = 1;
    sint[SINT_PERDIDA_POTENCIA] = 1;
    sint[SINT_CORCOBEO] = 1;

    assert(prob_calcular(sint, p_datos) == 0);
    for (i = 0; i < NUM_FALLAS; i++)
    {
        suma += p_datos[i];
    }
    assert(suma > 0.99f && suma < 1.01f);

    /* Combinar con sistema experto y sacar prioridad de reparacion */
    assert(se_cargar_reglas("data/reglas.txt") >= 100);
    assert(se_inferir(sint, cert, gmin) > 0);
    assert(prob_combinar_certeza(p_datos, cert, p_final) == 0);

    for (i = 0; i < NUM_FALLAS; i++)
    {
        grav[i] = rec_gravedad_base(i);
        if (gmin[i] > grav[i])
        {
            grav[i] = gmin[i];
        }
    }

    assert(prob_prioridad_reparacion(p_final, grav, prio, ranking) == 0);
    conf = prob_nivel_confianza(p_final);

    printf("Top 3 fallas (confianza %.1f%%):\n", conf * 100.0f);
    for (i = 0; i < 3; i++)
    {
        int id = ranking[i];
        printf("  %d) %-28s | prob: %5.1f%% | prio: %.2f\n",
               i + 1, rec_nombre_falla(id), p_final[id] * 100.0f, prio[id]);
    }
    assert(ranking[0] == FALLA_SISTEMA_INYECCION);
    assert(conf > 0.5f);

    se_liberar();
    printf("[OK] Pruebas de probabilidades correctas.\n");
}

static void probar_clasificadores(void)
{
    int sint[NUM_SINTOMAS] = {0};
    int mejor, pred;

    printf("\n=== Prueba Paso 4: Clasificadores ===\n\n");
    assert(clf_cargar_dataset("data/dataset.csv") >= 400);
    assert(clf_entrenar_todos() == 0);
    mejor = clf_comparar();
    assert(mejor >= 0 && mejor < NUM_CLASIFICADORES);
    assert(clf_precision(mejor) > 0.5f);

    sint[SINT_HUMO_NEGRO] = 1;
    sint[SINT_PERDIDA_POTENCIA] = 1;
    pred = clf_predecir(mejor, sint);
    printf("Prediccion con humo negro + perdida de potencia: %s\n", rec_nombre_falla(pred));
    assert(pred >= 0 && pred < NUM_FALLAS);
    printf("[OK] Pruebas de clasificadores correctas.\n");
}

static void probar_red_neuronal(void)
{
    int sint[NUM_SINTOMAS] = {0};
    float prob[NUM_FALLAS];
    float prob2[NUM_FALLAS];
    float pf, pr;
    int falla, falla2, riesgo, riesgo2;

    printf("\n=== Prueba Paso 5: Red Neuronal (MLP) ===\n\n");
    assert(rn_cargar_dataset("data/dataset.csv") >= 400);
    assert(rn_entrenar(RN_EPOCAS, RN_TASA) == 0);

    pf = rn_precision_fallas();
    pr = rn_precision_riesgo();
    printf("Red %d-%d-%d | precision fallas: %.1f%% | precision riesgo: %.1f%%\n",
           RN_ENTRADAS, RN_OCULTAS, RN_SALIDAS, pf * 100.0f, pr * 100.0f);
    assert(pf > 0.6f);

    sint[SINT_HUMO_BLANCO] = 1;
    sint[SINT_RECALENTAMIENTO] = 1;
    falla = rn_predecir(sint, 150000.0f, 0, 9.5f, prob, &riesgo);
    printf("Humo blanco + recalentamiento -> %s (%.1f%%), riesgo %d\n",
           rec_nombre_falla(falla), prob[falla] * 100.0f, riesgo);
    assert(falla >= 0 && falla < NUM_FALLAS);
    assert(riesgo >= 1 && riesgo <= 4);

    /* guardar, recargar y comprobar que predice igual */
    assert(rn_guardar_pesos("data/pesos_rn.bin") == 0);
    assert(rn_cargar_pesos("data/pesos_rn.bin") == 0);
    falla2 = rn_predecir(sint, 150000.0f, 0, 9.5f, prob2, &riesgo2);
    assert(falla2 == falla && riesgo2 == riesgo);
    assert(prob2[falla] == prob[falla]);
    printf("[OK] Pruebas de red neuronal correctas.\n");
}

static void probar_diagnostico(void)
{
    int sint[NUM_SINTOMAS] = {0};
    float prob[NUM_FALLAS];
    int ranking[NUM_FALLAS];
    int grav = 0;
    float cmin = 0.0f, cmax = 0.0f;
    char msg[MAX_RECOMENDACION];
    float suma;
    int i;

    printf("\n=== Prueba Paso 6: Motor Integrado (diagnostico.c) ===\n\n");

    /* antes de inicializar debe fallar */
    assert(ia_diagnosticar(sint, 50000.0f, 1, 12.0f, prob, ranking, &grav, &cmin, &cmax, msg) == IA_ERR_NO_INICIALIZADO);
    assert(ia_inicializar(NULL) == IA_ERR_PARAMETRO);
    assert(ia_inicializar("carpeta_inexistente") == IA_ERR_ARCHIVO);

    /* inicializar bien */
    assert(ia_inicializar("data") == IA_OK);

    /* parametros invalidos */
    assert(ia_diagnosticar(NULL, 50000.0f, 1, 12.0f, prob, ranking, &grav, &cmin, &cmax, msg) == IA_ERR_PARAMETRO);
    assert(ia_diagnosticar(sint, -10.0f, 1, 12.0f, prob, ranking, &grav, &cmin, &cmax, msg) == IA_ERR_PARAMETRO);
    assert(ia_diagnosticar(sint, 50000.0f, 2, 12.0f, prob, ranking, &grav, &cmin, &cmax, msg) == IA_ERR_PARAMETRO);
    sint[0] = 3;
    assert(ia_diagnosticar(sint, 50000.0f, 1, 12.0f, prob, ranking, &grav, &cmin, &cmax, msg) == IA_ERR_PARAMETRO);
    sint[0] = 0;

    /* Caso 1: empaque de culata */
    sint[SINT_HUMO_BLANCO] = 1;
    sint[SINT_RECALENTAMIENTO] = 1;
    sint[SINT_LUCES_ENCENDIDAS] = 1;
    assert(ia_diagnosticar(sint, 165000.0f, 0, 9.0f, prob, ranking, &grav, &cmin, &cmax, msg) == IA_OK);

    suma = 0.0f;
    for (i = 0; i < NUM_FALLAS; i++)
    {
        suma += prob[i];
        if (i > 0)
        {
            assert(prob[ranking[i - 1]] >= prob[ranking[i]]);
        }
    }
    assert(suma > 0.99f && suma < 1.01f);
    assert(ranking[0] == FALLA_EMPAQUE_CULATA);
    assert(grav == GRAVEDAD_CRITICA);
    assert(cmin > 0.0f && cmax >= cmin);
    assert(msg[0] != '\0');

    printf("Caso 1 -> %s (%.1f%%) | Grav: %s | $%.0f-$%.0f USD\n  %s\n",
           rec_nombre_falla(ranking[0]), prob[ranking[0]] * 100.0f,
           rec_nombre_gravedad(grav), cmin, cmax, msg);

    /* Caso 2: sistema de frenos */
    for (i = 0; i < NUM_SINTOMAS; i++)
    {
        sint[i] = 0;
    }
    sint[SINT_FRENOS_SUAVES] = 1;
    sint[SINT_VIBRACION_CARRO] = 1;
    assert(ia_diagnosticar(sint, 70000.0f, 1, 12.5f, prob, ranking, &grav, &cmin, &cmax, msg) == IA_OK);
    assert(ranking[0] == FALLA_SISTEMA_FRENOS);
    assert(grav == GRAVEDAD_CRITICA);
    printf("Caso 2 -> %s (%.1f%%) | Grav: %s | $%.0f-$%.0f USD\n",
           rec_nombre_falla(ranking[0]), prob[ranking[0]] * 100.0f,
           rec_nombre_gravedad(grav), cmin, cmax);

    /* Caso 3: inyeccion */
    for (i = 0; i < NUM_SINTOMAS; i++)
    {
        sint[i] = 0;
    }
    sint[SINT_HUMO_NEGRO] = 1;
    sint[SINT_PERDIDA_POTENCIA] = 1;
    sint[SINT_CORCOBEO] = 1;
    assert(ia_diagnosticar(sint, 110000.0f, 0, 8.5f, prob, ranking, &grav, &cmin, &cmax, msg) == IA_OK);
    assert(ranking[0] == FALLA_SISTEMA_INYECCION);
    printf("Caso 3 -> %s (%.1f%%) | Grav: %s | $%.0f-$%.0f USD\n",
           rec_nombre_falla(ranking[0]), prob[ranking[0]] * 100.0f,
           rec_nombre_gravedad(grav), cmin, cmax);

    /* liberar y comprobar que ya no esta inicializado */
    ia_liberar();
    assert(ia_diagnosticar(sint, 50000.0f, 1, 12.0f, prob, ranking, &grav, &cmin, &cmax, msg) == IA_ERR_NO_INICIALIZADO);
    printf("[OK] Pruebas de integracion correctas.\n");
}

int main(void)
{
    probar_recomendaciones();
    probar_sistema_experto();
    probar_probabilidades();
    probar_clasificadores();
    probar_red_neuronal();
    probar_diagnostico();
    return 0;
}
