# Documentación Técnica — Módulo de Gestión Automotriz y Procesamiento de Datos (Estudiante 1)

**Proyecto:** PIDAMIA — Plataforma Inteligente para Diagnóstico Automotriz mediante Inteligencia Artificial  
**Autor (Estudiante 1):** Samuel (`IngSamuel67`)  
**Rama de desarrollo:** `feature/gestion-datos`  
**Lenguaje y motor de persistencia:** C estándar (C11/C17) + SQLite 3 (`sqlite3.h`, `-lsqlite3`, `-lm`)

---

## 1. Alcance y Responsabilidades (Estudiante 1)

De acuerdo con las especificaciones del proyecto PIDAMIA y el contrato de integración ([`docs/CONTRATO_IA.md`](CONTRATO_IA.md)), la capa de Gestión de Datos implementa los **5 módulos de Estudiante 1**, la persistencia relacional en SQLite, el catálogo de marcas/modelos, el respaldo seguro de la base de datos y el punto de entrada de la aplicación (`src/main.c`):

| Módulo del PDF | Archivos implementados | Responsabilidad principal |
|---|---|---|
| **Base de Datos y Respaldo** | `include/bd.h`, `src/bd.c` | Conexión SQLite (`PRAGMA foreign_keys = ON`), esquema, índices, siembra de catálogos `0..18` y `0..14`, guardado transaccional de diagnósticos y respaldo/restauración con `sqlite3_backup`. |
| **Catálogo de Marcas y Modelos** | `include/marcas_modelos.h`, `src/marcas_modelos.c` | Catálogo relacional pre-cargado de **24 marcas** y **175 modelos** (Venezuela/LatAm), CRUD, búsquedas, arreglos paralelos dinámicos y vinculación automática por clave foránea con `vehiculos`. |
| **Módulo 1 — Vehículos** | `include/vehiculos.h`, `src/vehiculos.c` | Registro y edición asistida por catálogo, eliminación lógica (`activo = 0`), reactivación, búsquedas parametrizadas, carga en arreglos paralelos dinámicos y menú de consola. |
| **Módulo 2 — Síntomas e Historial** | `include/sintomas.h`, `src/sintomas.c` | Catálogo alineado `0..18`, clasificación por categoría, búsqueda rápida, captura del vector binario `sintomas[NUM_SINTOMAS]` e historial por vehículo o síntoma. |
| **Módulo 3 — Base de Conocimiento** | `src/bd.c`, `src/sintomas.c` | Repositorio SQLite de las **15 fallas** (`0..14`) con causas probables, soluciones técnicas, costos aproximados en USD y gravedad base. |
| **Módulo 4 — Estadísticas** | `include/estadisticas.h`, `src/estadisticas.c` | Promedios, desviaciones estándar poblacionales, frecuencias, porcentajes, fallas frecuentes, síntomas más reportados, marcas con más incidencias, **componentes/sistemas más afectados** y tendencias mensuales. |
| **Módulo 5 — Reportes** | `include/reportes.h`, `src/reportes.c` | Generación de **Reporte Técnico** y **Reporte Estadístico** exportables a `.txt` y `.csv` (escapado RFC-4180). |
| **Configuración, Consola y Orquestación** | `include/config.h`, `include/validaciones.h`, `src/validaciones.c`, `src/main.c` | Constantes locales, lectura segura en consola y menú principal integrado con el contrato `include/diagnostico.h`. |

---

## 2. Restricciones Técnicas y Arquitectura por Capas

Toda la capa de Gestión de Datos cumple estrictamente las restricciones del proyecto:

- **Prohibido:** `struct`, listas enlazadas, pilas, colas, árboles, bibliotecas externas de IA y frameworks de Machine Learning.
- **Tecnologías utilizadas:** Lenguaje C estándar, arreglos paralelos (estáticos y dinámicos con `malloc`/`calloc`/`free`), punteros, archivos de texto (`.txt`/`.csv`), programación modular y SQLite 3 exclusivamente en la capa de datos.
- **Separación de capas:**
  - El **Motor de IA** (Estudiante 2) **nunca incluye `sqlite3.h`** ni accede a `pidamia.db`.
  - La **Capa de Datos** (Estudiante 1) **no modifica** `include/constante.h`, `include/diagnostico.h`, `docs/CONTRATO_IA.md`, los módulos de IA, `data/` ni `tests/`.
  - La base de datos se crea por defecto en `pidamia.db` (raíz de ejecución) para no interferir con la carpeta `data/` del motor de IA.

```mermaid
flowchart LR
    U["Usuario (Consola)"] --> MAIN["src/main.c (Menu Principal)"]
    MAIN --> VEH["vehiculos.c + marcas_modelos.c"]
    MAIN --> SINT["sintomas.c"]
    MAIN --> EST["estadisticas.c"]
    MAIN --> REP["reportes.c"]
    MAIN --> IA["include/diagnostico.h (Motor IA - Estudiante 2)"]
    VEH --> BD["bd.c (SQLite 3 + PRAGMA foreign_keys = ON)"]
    SINT --> BD
    EST --> BD
    REP --> BD
    BD --> DB["pidamia.db"]
    BD --> BKP["pidamia_backup_*.db (sqlite3_backup)"]
    REP --> OUT["Reportes .txt / .csv"]
    IA --> DATA["data/ (reglas.txt, dataset.csv, pesos_rn.bin)"]
```

---

## 3. Diseño de la Base de Datos SQLite (`pidamia.db`)

Al abrir cualquier conexión con `bd_abrir(...)` (y tras restaurar un respaldo con `bd_restaurar_respaldo(...)`), se ejecuta obligatoriamente:

```sql
PRAGMA foreign_keys = ON;
```

### 3.1 Diagrama Entidad-Relación

```mermaid
erDiagram
    MARCAS ||--o{ MODELOS : contiene
    MARCAS ||--o{ VEHICULOS : clasifica
    MODELOS ||--o{ VEHICULOS : especifica
    VEHICULOS ||--o{ DIAGNOSTICOS : recibe
    FALLAS ||--o{ DIAGNOSTICOS : diagnostica
    DIAGNOSTICOS ||--o{ DIAGNOSTICO_SINTOMAS : registra
    SINTOMAS ||--o{ DIAGNOSTICO_SINTOMAS : aparece_en

    MARCAS {
        INTEGER id_marca PK
        TEXT nombre UK
        TEXT pais_origen
        INTEGER activa
    }

    MODELOS {
        INTEGER id_modelo PK
        INTEGER id_marca FK
        TEXT nombre
        TEXT segmento
        INTEGER anio_inicio
        INTEGER anio_fin
        INTEGER combustible_tipico
        INTEGER transmision_tipica
        REAL consumo_referencia
        INTEGER activo
    }

    VEHICULOS {
        INTEGER id_vehiculo PK
        INTEGER id_marca FK
        INTEGER id_modelo FK
        TEXT marca
        TEXT modelo
        INTEGER anio
        REAL kilometraje
        INTEGER tipo_combustible
        INTEGER tipo_transmision
        INTEGER estado_general
        REAL consumo
        INTEGER mantenimiento_al_dia
        INTEGER activo
        TEXT fecha_registro
    }

    SINTOMAS {
        INTEGER id_sintoma PK
        TEXT nombre UK
        TEXT categoria
        TEXT descripcion
    }

    FALLAS {
        INTEGER id_falla PK
        TEXT nombre UK
        TEXT causas
        TEXT soluciones
        REAL costo_min_usd
        REAL costo_max_usd
        INTEGER gravedad_base
    }

    DIAGNOSTICOS {
        INTEGER id_diagnostico PK
        INTEGER id_vehiculo FK
        TEXT fecha
        INTEGER id_falla_principal FK
        REAL prob_principal
        INTEGER gravedad_final
        REAL costo_min_est
        REAL costo_max_est
        TEXT recomendacion
    }

    DIAGNOSTICO_SINTOMAS {
        INTEGER id_diagnostico PK,FK
        INTEGER id_sintoma PK,FK
    }
```

### 3.2 Estrategia de Claves Primarias, Integridad e Índices

- **IDs `AUTOINCREMENT` (`marcas`, `modelos`, `vehiculos`, `diagnosticos`):** diferencian registros que compartan atributos (por ejemplo, dos Toyota Corolla 2020 de clientes distintos), permiten edición/baja lógica sin perder historial y optimizan los `JOIN`.
- **IDs fijos sin `AUTOINCREMENT` (`sintomas`: `0..18`, `fallas`: `0..14`):** garantizan alineación 1 a 1 con las constantes `SINT_*` y `FALLA_*` definidas en `include/constante.h` y con los arreglos `sintomas[NUM_SINTOMAS]` y `prob_fallas[NUM_FALLAS]` del motor de IA.
- **Normalización case-insensitive (`COLLATE NOCASE`):** `marcas.nombre` y el par `(modelos.id_marca, modelos.nombre)` evitan duplicados como `"toyota"` vs. `"Toyota"`. La función `marcas_modelos_asegurar(...)` resuelve o crea automáticamente la marca/modelo al registrar o editar un vehículo y almacena tanto las claves foráneas (`id_marca`, `id_modelo`) como los nombres canónicos.
- **Eliminación lógica:** los vehículos nunca se borran físicamente (`UPDATE vehiculos SET activo = 0`), preservando la integridad referencial con `diagnosticos` y manteniendo exactas las estadísticas históricas.
- **Migración automática segura:** `bd_inicializar_esquema` inspecciona `PRAGMA table_info(vehiculos)` y, si detecta una base de datos previa sin `id_marca` o `id_modelo`, agrega las columnas con `ALTER TABLE` sin pérdida de datos.
- **Índices creados:**
  - `idx_modelos_marca` sobre `modelos(id_marca, nombre)`
  - `idx_vehiculos_activo_marca` sobre `vehiculos(activo, marca, modelo)`
  - `idx_vehiculos_fk_marca_modelo` sobre `vehiculos(id_marca, id_modelo)`
  - `idx_diag_vehiculo_fecha` sobre `diagnosticos(id_vehiculo, fecha)`
  - `idx_diag_falla` sobre `diagnosticos(id_falla_principal)`
  - `idx_diagsint_sintoma` sobre `diagnostico_sintomas(id_sintoma)`

### 3.3 Códigos Numéricos y Unidades Acordadas

| Concepto | Constantes | Valores |
|---|---|---|
| **Tipo de combustible** (`config.h`) | `COMB_GASOLINA`, `COMB_DIESEL`, `COMB_HIBRIDO`, `COMB_ELECTRICO` | `1` = Gasolina, `2` = Diésel, `3` = Híbrido, `4` = Eléctrico |
| **Tipo de transmisión** (`config.h`) | `TRANS_MANUAL`, `TRANS_AUTOMATICA` | `1` = Manual, `2` = Automática |
| **Estado general** (`config.h`) | `EST_EXCELENTE`, `EST_BUENO`, `EST_REGULAR`, `EST_DEFICIENTE` | `1` = Excelente, `2` = Bueno, `3` = Regular, `4` = Deficiente |
| **Gravedad** (`constante.h`) | `GRAVEDAD_BAJA..GRAVEDAD_CRITICA` | `1` = Baja, `2` = Media, `3` = Alta, `4` = Crítica |
| **Mantenimiento al día / Activo** | — | `1` = Sí / Activo, `0` = No / Inactivo |
| **Unidades del contrato** | `CONTRATO_IA.md` | Consumo en **`km/L`**, costos en **`USD`**, kilometraje en **`km`**, probabilidad en **`0.0..1.0`** |

---

## 4. Detalle Técnico por Módulo

### 4.1 Capa de Base de Datos y Respaldo (`include/bd.h`, `src/bd.c`)

Códigos de retorno: `BD_OK (0)`, `BD_ERR_ABRIR (-1)`, `BD_ERR_SQL (-2)`, `BD_ERR_PARAM (-3)`, `BD_ERR_NO_ENC (-4)`, `BD_ERR_MEMORIA (-5)`.

| Función | Propósito |
|---|---|
| `bd_abrir` / `bd_cerrar` | Abre `pidamia.db` (o ruta personalizada), activa `PRAGMA foreign_keys = ON` y cierra la conexión limpiamente. |
| `bd_inicializar_esquema` | Crea las 7 tablas, restricciones `CHECK`/`FOREIGN KEY`, índices y migración de columnas si aplica. |
| `bd_sembrar_sintomas` | Carga idempotente (`INSERT OR IGNORE` en transacción) de los 19 síntomas (`0..18`) con su categoría y descripción usando arreglos paralelos. |
| `bd_sembrar_fallas` | Carga idempotente en transacción de las 15 fallas (`0..14`) con causas, soluciones, costos `min/max` en USD y gravedad base. |
| `bd_guardar_diagnostico` | Inserta el diagnóstico principal en `diagnosticos` y cada síntoma activo (`sintomas[i] == 1`) en `diagnostico_sintomas` dentro de una sola transacción (`BEGIN IMMEDIATE` / `COMMIT` / `ROLLBACK`). |
| `bd_obtener_falla` / `bd_obtener_sintoma` | Recuperan por ID la información de catálogo en búferes de texto pasados por el llamador (sin `struct`). |
| `bd_generar_nombre_respaldo` | Genera un nombre único con fecha y hora (`pidamia_backup_YYYYMMDD_HHMMSS.db`) mediante `strftime` de SQLite (evitando `struct tm`). |
| `bd_crear_respaldo` / `bd_restaurar_respaldo` | Copian la base de datos de forma segura en caliente utilizando la API nativa `sqlite3_backup_init`, `sqlite3_backup_step` y `sqlite3_backup_finish`. |

---

### 4.2 Catálogo de Marcas y Modelos (`include/marcas_modelos.h`, `src/marcas_modelos.c`)

- **Siembra inicial (`marcas_modelos_sembrar`):** carga en una transacción **24 marcas** (Toyota, Chevrolet, Ford, Hyundai, Kia, Mitsubishi, Nissan, Honda, Mazda, Jeep, Volkswagen, Renault, Fiat, Chery, Suzuki, Dodge, Peugeot, JAC, Daihatsu, BMW, Mercedes-Benz, Changan, BYD y Tesla) y **175 modelos** con segmento, años de producción, combustible típico, transmisión típica y consumo de referencia (`km/L`), utilizando exclusivamente arreglos paralelos.
- **Operaciones de marcas:** `marca_registrar`, `marca_obtener_por_id`, `marca_buscar_por_nombre`, `marca_listar_todas`, `marca_buscar`, `marca_cargar_arreglos` y `marca_liberar_arreglos`.
- **Operaciones de modelos:** `modelo_registrar`, `modelo_obtener_por_id`, `modelo_buscar_por_marca_y_nombre`, `modelo_listar_por_marca`, `modelo_buscar`, `modelo_cargar_arreglos_por_marca` y `modelo_liberar_arreglos`.
- **Integración con vehículos:**
  - `marcas_modelos_asegurar`: normaliza y garantiza la existencia de la marca y el modelo en SQLite antes de insertar o editar un vehículo.
  - `marcas_modelos_seleccionar_consola`: flujo guiado en consola que permite elegir marca/modelo del catálogo y reutilizar los valores sugeridos de combustible, transmisión y consumo (`km/L`).
  - `marcas_modelos_menu_gestion`: submenú para listar, buscar y ampliar el catálogo.

---

### 4.3 Módulo 1 — Gestión de Vehículos (`include/vehiculos.h`, `src/vehiculos.c`)

| Función | Descripción |
|---|---|
| `vehiculo_registrar` | Resuelve/crea la marca y modelo vía `marcas_modelos_asegurar`, inserta el registro con `activo = 1` y devuelve el `id_vehiculo` generado. |
| `vehiculo_obtener_por_id` | Obtiene todos los atributos del vehículo en punteros/arreglos primitivos para edición o diagnóstico. |
| `vehiculo_editar` | Actualiza los datos y recalcula los vínculos `id_marca`/`id_modelo`. |
| `vehiculo_eliminar_logico` / `vehiculo_reactivar` | Cambian `activo` entre `0` y `1` sin borrar el historial de diagnósticos. |
| `vehiculo_listar_activos` / `vehiculo_buscar` | Búsquedas parametrizadas por marca/modelo (`LIKE`), rango de años, tipo de combustible y estado activo/inactivo. |
| `vehiculo_cargar_arreglos` / `vehiculo_liberar_arreglos` | Cargan todos los vehículos en **10 arreglos paralelos dinámicos** (`calloc`/`malloc`) y liberan toda la memoria sin fugas. |
| `vehiculo_texto_combustible`, `vehiculo_texto_transmision`, `vehiculo_texto_estado` | Conversión de códigos enteros a etiquetas legibles para consola y reportes. |
| `vehiculo_menu_gestion` | Menú interactivo con 7 opciones (CRUD, búsqueda, baja lógica, reactivación y acceso al catálogo de marcas/modelos). |

---

### 4.4 Módulos 2 y 3 — Síntomas, Base de Conocimiento e Historial (`include/sintomas.h`, `src/sintomas.c`)

| Función | Descripción |
|---|---|
| `sintomas_listar_todos` | Muestra los 19 síntomas (`0..18`) con ID, nombre, categoría y descripción. |
| `sintomas_listar_categorias` / `sintomas_listar_por_categoria` | Agrupa los síntomas por sistema/categoría y filtra por coincidencia. |
| `sintomas_buscar` | Búsqueda rápida parametrizada en nombre, categoría y descripción. |
| `sintomas_capturar_vector` | Captura interactiva del arreglo binario `int sintomas[NUM_SINTOMAS]` (permite activar y desactivar síntomas antes de finalizar con `-1`). |
| `sintomas_historial_vehiculo` / `sintomas_historial_por_sintoma` | Consultan el historial cronológico de diagnósticos filtrable por vehículo o por un síntoma específico. |
| `sintomas_mostrar_detalle_diagnostico` | Muestra ficha completa del diagnóstico (vehículo, falla, causas, soluciones, probabilidad, gravedad, costos, recomendación y síntomas reportados). |
| `fallas_listar_catalogo` / `fallas_mostrar_detalle` | Consultan la base de conocimiento automotriz (`0..14`) almacenada en SQLite. |
| `sintomas_texto_gravedad` / `sintomas_menu_gestion` | Traduce gravedad `1..4` y expone el submenú de 9 opciones. |

---

### 4.5 Módulo 4 — Estadísticas y Tendencias (`include/estadisticas.h`, `src/estadisticas.c`)

Todos los cálculos estadísticos se realizan combinando agregaciones SQLite con memoria dinámica en C (`malloc` + `sqrt` de `math.h`) para calcular promedios y **desviaciones estándar poblacionales** ($\sigma = \sqrt{\frac{1}{N}\sum_{i=1}^{N}(x_i - \mu)^2}$):

| Función | Métricas generadas |
|---|---|
| `estadisticas_resumen_general` | Total de vehículos activos y diagnósticos; promedio y desviación estándar de kilometraje (`km`), consumo (`km/L`), probabilidad (`%`), gravedad (`1..4`) y costo medio estimado (`USD`). |
| `estadisticas_frecuencia_fallas` | Conteo y porcentaje de cada falla en arreglos paralelos de tamaño `NUM_FALLAS` (`15`). |
| `estadisticas_frecuencia_sintomas` | Conteo y porcentaje de cada síntoma en arreglos paralelos de tamaño `NUM_SINTOMAS` (`19`). |
| `estadisticas_frecuencia_gravedad` | Distribución absoluta y porcentual por nivel de gravedad (`1..4`). |
| `estadisticas_mostrar_resumen` | Imprime el resumen general y la distribución por gravedad. |
| `estadisticas_mostrar_fallas_frecuentes` | Ranking descendente de fallas más diagnosticadas con porcentaje. |
| `estadisticas_mostrar_sintomas_mas_reportados` | Ranking descendente de síntomas más frecuentes con categoría y porcentaje. |
| `estadisticas_mostrar_marcas_incidencias` | Marcas con mayor número de diagnósticos, porcentaje, gravedad promedio y costo medio USD. |
| `estadisticas_mostrar_tendencias_mensuales` | Evolución histórica agrupada por mes (`YYYY-MM`): volumen de diagnósticos, costo medio y gravedad promedio. |
| `estadisticas_mostrar_componentes_afectados` | Agrupación por `sintomas.categoria` (sistema/componente afectado) con reportes, porcentaje, gravedad promedio y costo medio USD. |
| `estadisticas_menu_gestion` | Submenú interactivo con las 6 vistas estadísticas. |

---

### 4.6 Módulo 5 — Generador de Reportes (`include/reportes.h`, `src/reportes.c`)

| Función | Formato y contenido |
|---|---|
| `reporte_tecnico_txt` | Informe legible con datos del vehículo, falla principal, probabilidad, gravedad, costos estimados en USD, causas probables, soluciones sugeridas, recomendación de IA y lista de síntomas reportados. |
| `reporte_tecnico_csv` | Fila CSV con encabezados y campos entrecomillados según RFC-4180 (`escribir_csv_texto`), incluyendo la lista de síntomas concatenada. |
| `reporte_estadistico_txt` | Informe completo con resumen general (promedios y desviaciones estándar), distribución de gravedad, fallas frecuentes, síntomas reportados, marcas con más incidencias, componentes/sistemas más afectados y tendencias mensuales. |
| `reporte_estadistico_csv` | Tabla normalizada (`seccion,clave,cantidad,porcentaje,promedio,desviacion_estandar`) lista para abrir en Excel/Calc o graficar. |
| `reportes_menu_gestion` | Submenú interactivo para exportar los 4 tipos de archivo. |

---

## 5. Integración con el Motor de IA (`src/main.c`)

`src/main.c` orquesta el inicio de SQLite, la siembra idempotente de los 3 catálogos (`sintomas`, `fallas`, `marcas`/`modelos`), la inicialización del motor de IA (`ia_inicializar("data")`) y el menú principal de 6 opciones:

```mermaid
sequenceDiagram
    participant U as Usuario
    participant M as main.c
    participant V as vehiculos.c / sintomas.c
    participant IA as diagnostico.h (Motor IA)
    participant BD as bd.c (SQLite)

    M->>BD: bd_abrir + bd_inicializar_esquema + sembrar catalogos
    M->>IA: ia_inicializar("data")
    U->>M: Selecciona opcion 2 (Nuevo diagnostico)
    M->>V: vehiculo_obtener_por_id(id_vehiculo)
    V-->>M: kilometraje, mantenimiento_al_dia, consumo
    M->>V: Captura vector sintomas[19] (catalogo o chatbot)
    opt Modo texto libre (chatbot)
        M->>IA: ia_chatbot_detectar_sintomas(texto, sintomas)
    end
    M->>IA: ia_diagnosticar(sintomas, km, mant, consumo, ...)
    IA-->>M: prob_fallas[15], ranking_fallas[15], gravedad, costos, recomendacion
    opt Preguntas de desempate (hasta 3 rondas)
        M->>IA: ia_chatbot_siguiente_sintoma(sintomas, ya_preguntado, prob_fallas)
    end
    M->>BD: bd_guardar_diagnostico(id_vehiculo, sintomas, ranking[0], prob[ranking[0]], ...)
    M->>U: Muestra resultado, Top 3 de fallas y ofrece exportar .txt/.csv
    U->>M: Selecciona opcion 0 (Salir)
    M->>IA: ia_liberar()
    M->>BD: bd_cerrar(db)
```

> **Modo de prueba aislada (`-DPIDAMIA_STUB_IA`):** mientras se desarrolla en la rama `feature/gestion-datos` antes de unir `feature-motor-ia`, `src/main.c` permite compilar opcionalmente con `-DPIDAMIA_STUB_IA` para probar toda la capa de datos sin depender de `src/diagnostico.c`. En la compilación integrada final **no se define esta macro** y se enlaza directamente contra el motor real de Estudiante 2.

---

## 6. Compilación y Ejecución

### 6.1 Windows (VS Code + MSYS2 UCRT64)

El archivo `.vscode/tasks.json` ya está configurado con `-Iinclude`, `-lm` y `-lsqlite3`.

1. Instalar SQLite en la terminal de MSYS2 UCRT64 (si no está instalado):
   ```bash
   pacman -S mingw-w64-ucrt-x86_64-sqlite3
   ```
2. Compilar en VS Code con **`Ctrl + Shift + B`** (cuando la rama ya incluya el motor de IA integrado), o manualmente desde la terminal:
   ```bash
   # Compilacion integrada (con motor IA de Gabo)
   gcc -Wall -Wextra -Iinclude src/*.c -o pidamia.exe -lm -lsqlite3

   # Compilacion aislada de la capa de datos (sin motor IA aun)
   gcc -Wall -Wextra -DPIDAMIA_STUB_IA -Iinclude src/*.c -o pidamia.exe -lm -lsqlite3
   ```
3. Ejecutar:
   ```bash
   ./pidamia.exe
   ```

### 6.2 Linux (GCC + libsqlite3-dev)

```bash
# Compilacion integrada
gcc -Wall -Wextra -Iinclude src/*.c -o pidamia -lm -lsqlite3

# Compilacion aislada de prueba
gcc -Wall -Wextra -DPIDAMIA_STUB_IA -Iinclude src/*.c -o pidamia -lm -lsqlite3

./pidamia
```

---

## 7. Verificación y Matriz de Cumplimiento

### 7.1 Pruebas ejecutadas

- **Compilación estricta (`-Wall -Wextra -Werror -lm -lsqlite3`):** 0 errores, 0 advertencias.
- **Pruebas unitarias de capa de datos:** creación de esquema, idempotencia de siembra (19 síntomas, 15 fallas, 24 marcas, 175 modelos), CRUD y baja lógica/reactivación de vehículos, normalización case-insensitive de marcas/modelos, migración de bases de datos previas sin `id_marca`/`id_modelo`, integridad referencial con `PRAGMA foreign_keys = ON`, estadísticas (medias, desviaciones estándar, frecuencias, marcas, componentes afectados y tendencias mensuales), exportación `.txt`/`.csv` y respaldo/restauración con `sqlite3_backup`.
- **Prueba de integración end-to-end con `feature-motor-ia`:** ejecución completa enlazada contra el motor real de Estudiante 2 (registro de vehículo desde catálogo → selección de síntomas `0` y `4` → predicción real del motor de IA → persistencia en SQLite → reporte técnico `.txt` y estadísticas).
- **Auditoría de restricciones:** verificación automática con `grep` confirmando **cero `struct`** en código fuente y **cero modificaciones** sobre los archivos de Estudiante 2.

### 7.2 Trazabilidad de Entregables (Estudiante 1 — PDF pág. 16)

- [x] Módulo de vehículos (`include/vehiculos.h`, `src/vehiculos.c`, `include/marcas_modelos.h`, `src/marcas_modelos.c`)
- [x] Módulo de síntomas e historial (`include/sintomas.h`, `src/sintomas.c`)
- [x] Base de conocimiento automotriz en SQLite (`include/bd.h`, `src/bd.c`)
- [x] Procesamiento estadístico y tendencias (`include/estadisticas.h`, `src/estadisticas.c`)
- [x] Generador de reportes `.txt` y `.csv` (`include/reportes.h`, `src/reportes.c`)
- [x] Respaldo y restauración de base de datos (`bd_crear_respaldo`, `bd_restaurar_respaldo`)
- [x] Documentación técnica de todos los módulos (`docs/MODULO_GESTION_DATOS.md`)
- [ ] Fase final pendiente (acordada): blindaje de validaciones defensivas finales y carga de dataset de demostración para la defensa.
