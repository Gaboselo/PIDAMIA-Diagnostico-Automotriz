# Contrato de Integracion — Motor de IA y Gestion de Datos (PIDAMIA)

Este documento define el acuerdo tecnico entre **Estudiante 1 (Gestion de Datos / SQLite)** y **Estudiante 2 (Motor de IA / Sistema Experto)** para trabajar en paralelo sin bloqueos ni conflictos en Git.

> **Restriccion del proyecto:** No se permite usar `struct`, listas enlazadas, pilas, colas, arboles ni librerias externas de IA/ML. Toda la comunicacion usa tipos primitivos y arreglos paralelos.

---

## 1. Separacion de capas

- El **Motor de IA** **no** incluye `sqlite3.h` ni accede directamente a la base de datos.
- La **Capa de Datos (SQLite)** lee los datos del vehiculo y los sintomas, invoca las funciones de `include/diagnostico.h`, y guarda los resultados en SQLite.

---

## 2. IDs compartidos (`include/constante.h`)

Ningun modulo debe cambiar estos numeros sin acordarlo entre ambos:

- **Sintomas:** `0` a `18` (`NUM_SINTOMAS = 19`)
- **Fallas:** `0` a `14` (`NUM_FALLAS = 15`)
- **Niveles de gravedad:**
  - `1` = `GRAVEDAD_BAJA`
  - `2` = `GRAVEDAD_MEDIA`
  - `3` = `GRAVEDAD_ALTA`
  - `4` = `GRAVEDAD_CRITICA`

> Nota: Asegurar que `include/constante.h` y `include/diagnostico.h` esten integrados en `main` para que ambos trabajen con la misma version.

---

## 3. Unidades acordadas

- **Consumo (`consumo`):** `km/L`.
- **Costos (`costo_min_est`, `costo_max_est`):** `USD`.

> Nota: Las funciones de chatbot en `diagnostico.h` quedan como funcionalidad secundaria; por ahora `ia_chatbot_detectar_sintomas` devuelve 0 y `ia_chatbot_siguiente_sintoma` devuelve -1.

**Codigos de retorno:** `IA_OK` (0), `IA_ERR_PARAMETRO` (-1), `IA_ERR_ARCHIVO` (-2), `IA_ERR_NO_INICIALIZADO` (-3).
Detalles internos del motor en `docs/MOTOR_IA.md`. El motor ya esta listo para integrarse (diagnostico completo funcionando).

---

## 4. Flujo de uso desde la aplicacion principal

1. Al iniciar el programa:
   ```c
   ia_inicializar("data");
   ```
2. Al diagnosticar un vehiculo:
   - Llenar `int sintomas[NUM_SINTOMAS]` (`1` = presente, `0` = ausente).
   - (Opcional) Si el usuario escribe en texto libre en el chatbot:
     ```c
     ia_chatbot_detectar_sintomas(texto, sintomas);
     ```
   - Ejecutar diagnostico:
     ```c
     float prob_fallas[NUM_FALLAS];
     int ranking_fallas[NUM_FALLAS];
     int gravedad = 0;
     float costo_min = 0.0f, costo_max = 0.0f;
     char recomendacion[MAX_RECOMENDACION];

     ia_diagnosticar(
         sintomas, kilometraje, mantenimiento_al_dia, consumo,
         prob_fallas, ranking_fallas,
         &gravedad, &costo_min, &costo_max, recomendacion
     );
     ```
   - (Opcional) En el ciclo de preguntas del chatbot, pedir el siguiente sintoma util:
     ```c
     int sig = ia_chatbot_siguiente_sintoma(sintomas, ya_preguntado, prob_fallas);
     ```
3. Guardar en SQLite el resultado principal:
   - `id_vehiculo`
   - `fecha`
   - `ranking_fallas[0]` (indice de falla principal)
   - `prob_fallas[ranking_fallas[0]]` (probabilidad `0.0..1.0`)
   - `gravedad` (`1..4`)
   - `costo_min`, `costo_max`
   - `recomendacion`
4. Al salir del programa:
   ```c
   ia_liberar();
   ```

---

## 5. Propiedad de archivos y ramas

- **`feature/gestion-datos` (Estudiante 1):**
  - `include/vehiculos.h`, `src/vehiculos.c`
  - Modulos de SQLite, historial, estadisticas, reportes y menu en `src/main.c`
- **`feature-motor-ia` (Estudiante 2):**
  - `include/diagnostico.h`, `src/diagnostico.c`
  - `include/recomendaciones.h`, `src/recomendaciones.c`
  - `include/sistema_experto.h`, `src/sistema_experto.c`
  - `include/probabilidades.h`, `src/probabilidades.c`
  - `include/clasificadores.h`, `src/clasificadores.c`
  - `include/red_neuronal.h`, `src/red_neuronal.c`
  - `include/chatbot.h`, `src/chatbot.c`
  - `data/` y `tests/`
