#include <stdio.h>
#include <assert.h>

#include "constante.h"
#include "recomendaciones.h"
#include "sistema_experto.h"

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
        int gbase = rec_gravedad_base(i);

        assert(gbase >= GRAVEDAD_BAJA && gbase <= GRAVEDAD_CRITICA);
        assert(cmin > 0.0f && cmax >= cmin);

        printf(
            "  [%2d] %-30s | Grav: %-7s | $%.0f - $%.0f USD\n",
            i,
            rec_nombre_falla(i),
            rec_nombre_gravedad(gbase),
            cmin,
            cmax);
    }

    /* Prueba de indices invalidos */
    assert(rec_gravedad_base(-1) == 0);
    assert(rec_gravedad_base(NUM_FALLAS) == 0);
    assert(rec_costo_min_usd(99) < 0.0f);
    assert(rec_generar_mensaje(-1, GRAVEDAD_BAJA, 0.5f, msg) == -1);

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

int main(void)
{
    probar_recomendaciones();
    probar_sistema_experto();
    return 0;
}
