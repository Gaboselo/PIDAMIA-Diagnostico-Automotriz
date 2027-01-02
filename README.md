# Thor Engine (PIDAMIA) — Plataforma Inteligente para Diagnóstico Automotriz

**Thor Engine** es la aplicación de escritorio del proyecto **PIDAMIA** (*Plataforma Inteligente para Diagnóstico Automotriz mediante Inteligencia Artificial*), desarrollada íntegramente en **Lenguaje C estándar**, con interfaz gráfica en **Raylib**, motor híbrido de **Inteligencia Artificial** en C puro y persistencia relacional en **SQLite 3**.

---

## Características principales

- **Interfaz gráfica Thor Engine (Raylib):** dos perfiles diferenciados (**Cliente** y **Mecánico**), registro/gestión de vehículos con selector conectado al catálogo global SQLite, selección libre de síntomas, panel técnico con Top 5 de fallas, horas de taller, costos estimados en USD y guía para el mecánico.
- **Motor de IA híbrido (Estudiante 2 — sin librerías externas de ML):** combina Sistema Experto, Motor Probabilístico (Bayes), Clasificadores, Red Neuronal entrenada (`data/`), Chatbot de detección de síntomas y motor de recomendaciones/costos.
- **Capa de Gestión de Datos SQLite 3 (Estudiante 1):**
  - Base de datos relacional (`pidamia.db`) de **9 tablas** con `PRAGMA foreign_keys = ON`, migración automática segura, claves protegidas con hash en C estándar y baja lógica de vehículos con liberación de placa.
  - **Catálogo global de carros particulares** (`catalogos/carros_mundo.csv`): **77 marcas** y **808 modelos** reales (sedanes, hatchbacks, coupés, deportivos, SUVs, todoterrenos y pickups personales), cargado automáticamente al iniciar.
  - **Estadísticas, reportes y respaldos:** resumen estadístico, Top fallas/marcas, exportación de reportes técnicos y estadísticos a `.txt` y `.csv`, y respaldo/restauración en caliente mediante `sqlite3_backup`.
  - **Validaciones ASCII unificadas** (`validaciones.h/.c`) y consola administrativa preservada (`src/consola_datos.c`).

---

## Requisitos en Windows (MSYS2 UCRT64)

1. Instalar [MSYS2](https://www.msys2.org/) y abrir la terminal **MSYS2 UCRT64**.
2. Instalar el compilador GCC, **Raylib** y **SQLite 3**:
   ```bash
   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-raylib mingw-w64-ucrt-x86_64-sqlite3
   ```

---

## Compilación y ejecución

Desde la raíz del repositorio (asegurándote de que existan las carpetas `data/` y `catalogos/`):

```bash
gcc -Wall -Wextra -Iinclude src/*.c -o pidamia.exe -lraylib -lopengl32 -lgdi32 -lwinmm -lsqlite3 -lm
```

Ejecutar la aplicación:

```bash
./pidamia.exe
```

> En el primer arranque se crea automáticamente `pidamia.db` con el esquema completo, los catálogos de síntomas (`0..18`), fallas (`0..14`), marcas/modelos globales y las cuentas demo.

---

## Perfiles demo

| Perfil | Usuario | Contraseña | Acceso |
|---|---|---|---|
| **Cliente** | `cliente` | `1234` | Gestiona sus propios vehículos, registra síntomas/notas y consulta sus diagnósticos. |
| **Mecánico** | `mecanico` | `1234` | Visualiza todos los vehículos, Top 5 de probabilidades, guía técnica y actualiza estados (`Pendiente`, `En revisión`, `Reparado`). |

*(Las contraseñas se almacenan en `pidamia.db` mediante hash con sal en C estándar, nunca en texto plano).*

---

## Pruebas automatizadas

### Pruebas de la capa de datos SQLite (`tests/tests_datos.c`)
Usa bases de datos temporales que se eliminan automáticamente al terminar (no modifica `pidamia.db`):

```bash
gcc -Wall -Wextra -Iinclude tests/tests_datos.c \
    src/validaciones.c src/bd.c src/marcas_modelos.c src/vehiculos.c \
    src/sintomas.c src/estadisticas.c src/reportes.c src/datos_app.c \
    -o test_datos -lsqlite3 -lm
./test_datos
```

### Pruebas del motor de IA (`tests/tests_ia.c`)

```bash
gcc -Wall -Wextra -Iinclude tests/tests_ia.c \
    src/diagnostico.c src/sistema_experto.c src/probabilidades.c \
    src/clasificadores.c src/red_neuronal.c src/chatbot.c src/recomendaciones.c \
    -o test_ia -lm
./test_ia
```

---

## Estructura del proyecto

```text
├── include/               # Contratos y cabeceras (constante.h, diagnostico.h, datos_app.h, bd.h, ...)
├── src/                   # Implementación modular (UI Raylib, Motor IA, Capa de Datos SQLite)
├── catalogos/             # Catálogo global de carros particulares (carros_mundo.csv)
├── data/                  # Dataset, reglas y pesos del motor de IA
├── tests/                 # Pruebas automatizadas (tests_ia.c y tests_datos.c)
└── docs/                  # CONTRATO_IA.md, PLAN_FRONTEND.md y MODULO_GESTION_DATOS.md/.pdf
```

---

## Reglas técnicas del proyecto

- **Cero `struct` propios**, cero listas enlazadas, pilas, colas o árboles (solo tipos primitivos, arreglos paralelos, matrices, punteros y memoria dinámica).
- **Separación estricta de capas:** `sqlite3.h` se mantiene aislado únicamente en la capa de datos; ni el motor de IA ni la interfaz gráfica acceden directamente a SQLite.
- **Unidades estandarizadas:** consumo en `km/L`, costos en `USD`, kilometraje en `km`, gravedad en escala `1..4`.
