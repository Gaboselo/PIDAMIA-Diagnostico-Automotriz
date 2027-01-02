# Documentación Técnica — Módulo de Gestión Automotriz y Procesamiento de Datos (Estudiante 1)

**Proyecto:** PIDAMIA — Plataforma Inteligente para Diagnóstico Automotriz mediante Inteligencia Artificial (Thor Engine)  
**Autor (Estudiante 1):** Samuel (`IngSamuel67`)  
**Ramas de desarrollo:** `feature/gestion-datos` (capa base) e `feature/integracion-thor-sqlite` (integración completa con Thor Engine)  
**Lenguaje y motor de persistencia:** C estándar (C11/C17) + SQLite 3 (`sqlite3.h`, `-lsqlite3`, `-lm`)

---

## 1. Alcance y Responsabilidades (Estudiante 1)

De acuerdo con las especificaciones del proyecto PIDAMIA y los contratos de integración ([`docs/CONTRATO_IA.md`](CONTRATO_IA.md) e `include/datos_app.h`), la capa de Gestión de Datos implementa los **5 módulos de Estudiante 1**, la persistencia relacional completa en SQLite 3 (9 tablas), el catálogo global de carros en CSV, el motor de validaciones ASCII unificadas, el respaldo seguro en caliente y el adaptador real de datos para la interfaz gráfica **Thor Engine** (Raylib):

| Módulo / Componente | Archivos implementados | Responsabilidad principal |
|---|---|---|
| **Base de Datos, Seguridad y Respaldo** | `include/bd.h`, `src/bd.c` | Conexión SQLite (`PRAGMA foreign_keys = ON`), esquema de **9 tablas**, migración segura, índices, hash de claves (`bd_hash_clave`), siembra de `sintomas` (`0..18`), `fallas` (`0..14`) y `usuarios` demo, guardado transaccional de diagnósticos con las 15 probabilidades y respaldo/restauración validada con `sqlite3_backup`. |
| **Catálogo Global de Carros** | `include/marcas_modelos.h`, `src/marcas_modelos.c`, `catalogos/carros_mundo.csv` | Semilla interna de **24 marcas / 175 modelos** + importador en C estándar de `catalogos/carros_mundo.csv` (carga automática al iniciar) alcanzando **77 marcas** y **808 modelos** reales (**100% carros particulares, SUVs, todoterrenos y pickups personales**; cero camiones de carga ni motos). |
| **Módulo 1 — Vehículos** | `include/vehiculos.h`, `src/vehiculos.c` | Registro y edición asistida por catálogo, soporte de dueño y placa única normalizada, eliminación lógica (`activo = 0`), reactivación, búsquedas parametrizadas, carga en 10 arreglos paralelos dinámicos y menú de consola. |
| **Módulo 2 — Síntomas e Historial** | `include/sintomas.h`, `src/sintomas.c` | Catálogo alineado `0..18`, clasificación por categoría, búsqueda rápida, captura del vector binario `sintomas[NUM_SINTOMAS]` e historial por vehículo o síntoma. |
| **Módulo 3 — Base de Conocimiento** | `src/bd.c`, `src/sintomas.c` | Repositorio SQLite de las **15 fallas** (`0..14`) con causas probables, soluciones técnicas, costos aproximados en USD y gravedad base. |
| **Módulo 4 — Estadísticas** | `include/estadisticas.h`, `src/estadisticas.c` | Promedios, desviaciones estándar poblacionales, frecuencias, porcentajes, fallas frecuentes, síntomas más reportados, marcas con más incidencias, **componentes/sistemas más afectados** y tendencias mensuales. |
| **Módulo 5 — Reportes** | `include/reportes.h`, `src/reportes.c` | Generación de **Reporte Técnico** y **Reporte Estadístico** exportables a `.txt` y `.csv` (escapado RFC-4180). |
| **Validaciones ASCII y Consola** | `include/config.h`, `include/validaciones.h`, `src/validaciones.c`, `include/consola_datos.h`, `src/consola_datos.c` | Motor unificado `leer()` tecla por tecla con `<conio.h>` en Windows (y respaldo `fgets` en Linux) con 6 modos ASCII (`TIPO_ENTERO..TIPO_TEXTO`), `texto_valido()`, validaciones defensivas en toda la capa y consola completa de administración/reportes/respaldos. |
| **Adaptador UI Thor Engine** | `src/datos_app.c` (implementa `include/datos_app.h`) | Conecta las 17 funciones del contrato gráfico de Raylib con `pidamia.db`, autenticación por hash, roles Cliente/Mecánico, estados de diagnóstico (`0..2`), notas y Top 5 real de probabilidades. |

---

## 2. Restricciones Técnicas y Arquitectura por Capas

Toda la capa de Gestión de Datos cumple estrictamente las restricciones del proyecto:

- **Prohibido:** `struct`, `union`, listas enlazadas, pilas, colas, árboles, bibliotecas externas de IA y frameworks de Machine Learning.
- **Estilo estricto del código:** cero bloques `else if` (solo `if` independientes o `if / else`), nombres claros de variables y funciones modulares.
- **Tecnologías utilizadas:** Lenguaje C estándar, arreglos paralelos (estáticos y dinámicos con `malloc`/`calloc`/`free`), punteros, archivos de texto (`.txt`/`.csv`), `<conio.h>` condicional (`#ifdef _WIN32`) y SQLite 3 exclusivamente en la capa de datos.
- **Separación estricta de capas:**
  - El **Motor de IA** y la **Interfaz Raylib** (Estudiante 2) **nunca incluyen `sqlite3.h`** ni acceden directamente a `pidamia.db`.
  - La **Capa de Datos** (Estudiante 1) **no modifica** `include/constante.h`, `include/diagnostico.h`, `src/diagnostico.c`, `src/recomendaciones.c`, `include/ui_raylib.h`, `src/ui_raylib.c`, `include/pantallas.h`, `src/pantallas.c`, `include/datos_app.h`, `src/main.c`, `docs/CONTRATO_IA.md`, `data/` ni `tests/`.
  - La base de datos se crea por defecto en `pidamia.db` (raíz de ejecución) para no interferir con la carpeta `data/` del motor de IA.

```mermaid
flowchart LR
    U["Usuario (Thor Engine / Consola)"] --> UI["src/main.c + pantallas.c (Raylib - Est. 2)"]
    U --> CON["src/consola_datos.c (Consola Datos)"]
    UI --> DAPP["src/datos_app.c (Contrato datos_app.h)"]
    UI --> IA["include/diagnostico.h (Motor IA - Est. 2)"]
    DAPP --> VEH["vehiculos.c + marcas_modelos.c"]
    CON --> VEH
    CON --> SINT["sintomas.c"]
    CON --> EST["estadisticas.c"]
    CON --> REP["reportes.c"]
    VEH --> BD["bd.c (SQLite 3 + PRAGMA foreign_keys = ON)"]
    SINT --> BD
    EST --> BD
    REP --> BD
    CSV["catalogos/carros_mundo.csv"] --> VEH
    BD --> DB["pidamia.db (9 tablas)"]
    BD --> BKP["pidamia_backup_*.db (sqlite3_backup)"]
    REP --> OUT["Reportes .txt / .csv"]
    IA --> DATA["data/ (reglas, dataset, pesos_rn.bin)"]
```

---

## 3. Diseño de la Base de Datos SQLite (`pidamia.db`)

Al abrir cualquier conexión con `bd_abrir(...)` (y tras restaurar un respaldo validado con `bd_restaurar_respaldo(...)`), se ejecuta obligatoriamente:

```sql
PRAGMA foreign_keys = ON;
```

### 3.1 Diagrama Entidad-Relación (9 Tablas)

```mermaid
erDiagram
    USUARIOS ||--o{ VEHICULOS : posee
    MARCAS ||--o{ MODELOS : contiene
    MARCAS ||--o{ VEHICULOS : clasifica
    MODELOS ||--o{ VEHICULOS : especifica
    VEHICULOS ||--o{ DIAGNOSTICOS : recibe
    FALLAS ||--o{ DIAGNOSTICOS : falla_principal
    DIAGNOSTICOS ||--o{ DIAGNOSTICO_SINTOMAS : registra
    SINTOMAS ||--o{ DIAGNOSTICO_SINTOMAS : aparece_en
    DIAGNOSTICOS ||--o{ DIAGNOSTICO_FALLAS : calcula
    FALLAS ||--o{ DIAGNOSTICO_FALLAS : probabilidad

    USUARIOS {
        INTEGER id_usuario PK
        TEXT usuario UK
        TEXT clave
        TEXT nombre
        INTEGER rol
        INTEGER activo
    }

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
        INTEGER id_dueno FK
        INTEGER id_marca FK
        INTEGER id_modelo FK
        TEXT marca
        TEXT modelo
        INTEGER anio
        TEXT placa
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
        INTEGER estado
        TEXT nota
    }

    DIAGNOSTICO_SINTOMAS {
        INTEGER id_diagnostico PK,FK
        INTEGER id_sintoma PK,FK
    }

    DIAGNOSTICO_FALLAS {
        INTEGER id_diagnostico PK,FK
        INTEGER id_falla PK,FK
        REAL probabilidad
    }
```

### 3.2 Estrategia de Claves Primarias, Integridad e Índices

- **IDs `AUTOINCREMENT` (`usuarios`, `marcas`, `modelos`, `vehiculos`, `diagnosticos`):** diferencian registros que compartan atributos, permiten baja lógica sin perder historial y optimizan los `JOIN`.
- **IDs fijos sin `AUTOINCREMENT` (`sintomas`: `0..18`, `fallas`: `0..14`):** garantizan alineación 1 a 1 con `SINT_*` y `FALLA_*` de `include/constante.h` y los arreglos del motor de IA.
- **Placas normalizadas con índice único parcial:** `idx_vehiculos_placa_activa` garantiza unicidad en `vehiculos(placa)` solo cuando `activo = 1`, permitiendo reutilizar la placa si el vehículo anterior fue dado de baja lógica.
- **Claves con hash en C estándar (`bd_hash_clave`):** ninguna contraseña se guarda en texto plano; se almacena un digest con sal (`h1:<32 hex>`, combinando FNV-1a 64-bit y djb2).
- **Normalización `COLLATE NOCASE`:** evita duplicados en `usuarios.usuario`, `marcas.nombre` y `(modelos.id_marca, modelos.nombre)`.
- **Migración automática segura:** `bd_inicializar_esquema` inspecciona `PRAGMA table_info(...)` y agrega columnas nuevas (`id_marca`, `id_modelo`, `id_dueno`, `placa`, `estado`, `nota`) con `ALTER TABLE` sobre bases previas sin pérdida de datos.
- **Índices creados (9):** `idx_modelos_marca`, `idx_vehiculos_activo_marca`, `idx_vehiculos_fk_marca_modelo`, `idx_vehiculos_dueno`, `idx_vehiculos_placa_activa` (único parcial), `idx_diag_vehiculo_fecha`, `idx_diag_falla`, `idx_diagsint_sintoma` e `idx_diagfallas_falla`.

### 3.3 Códigos Numéricos y Unidades Acordadas

| Concepto | Constantes | Valores |
|---|---|---|
| **Rol de usuario** (`datos_app.h`) | `ROL_CLIENTE`, `ROL_MECANICO` | `1` = Cliente, `2` = Mecánico |
| **Tipo de combustible** (`config.h`) | `COMB_GASOLINA..COMB_ELECTRICO` | `1` = Gasolina, `2` = Diésel, `3` = Híbrido, `4` = Eléctrico |
| **Tipo de transmisión** | `config.h` (SQLite) / `datos_app.h` (UI) | SQLite: `1` Manual, `2` Automática (`datos_app.c` traduce `0 <-> 1` y `1 <-> 2`) |
| **Estado general** (`config.h`) | `EST_EXCELENTE..EST_DEFICIENTE` | `1` = Excelente, `2` = Bueno, `3` = Regular, `4` = Deficiente |
| **Estado de diagnóstico** (`datos_app.h`) | `EST_PENDIENTE`, `EST_EN_REVISION`, `EST_REPARADO` | `0` = Pendiente, `1` = En revisión, `2` = Reparado |
| **Gravedad** (`constante.h`) | `GRAVEDAD_BAJA..GRAVEDAD_CRITICA` | `1` = Baja, `2` = Media, `3` = Alta, `4` = Crítica |
| **Año y unidades** | `config.h` / `CONTRATO_IA.md` | Año `1950..2030`, consumo en **`km/L`**, costos en **`USD`**, kilometraje en **`km`**, probabilidad en **`0.0..1.0`** |

---

## 4. Detalle Técnico por Módulo

### 4.1 Capa de Base de Datos y Respaldo (`include/bd.h`, `src/bd.c`)

Códigos de retorno: `BD_OK (0)`, `BD_ERR_ABRIR (-1)`, `BD_ERR_SQL (-2)`, `BD_ERR_PARAM (-3)`, `BD_ERR_NO_ENC (-4)`, `BD_ERR_MEMORIA (-5)`.

| Función | Propósito |
|---|---|
| `bd_abrir` / `bd_cerrar` | Abre `pidamia.db` (o ruta personalizada), activa `PRAGMA foreign_keys = ON` y cierra limpiamente. |
| `bd_inicializar_esquema` | Crea las 9 tablas, restricciones `CHECK`/`FOREIGN KEY`, los 9 índices y ejecuta migraciones seguras. |
| `bd_sembrar_sintomas` / `bd_sembrar_fallas` | Carga idempotente (`INSERT OR IGNORE` en transacción) de los 19 síntomas (`0..18`) y 15 fallas (`0..14`). |
| `bd_hash_clave` / `bd_sembrar_usuarios_demo` | Calcula el hash con sal en C estándar y siembra las cuentas demo `cliente`/`1234` y `mecanico`/`1234`. |
| `bd_guardar_diagnostico` / `bd_guardar_diagnostico_completo` | Valida rangos y vector binario `sintomas[19]` e inserta en transacción el diagnóstico, los síntomas activos y (en la versión completa) las 15 probabilidades en `diagnostico_fallas`, más `estado` y `nota`. |
| `bd_cambiar_estado_diagnostico` | Actualiza `diagnosticos.estado` (`0..2`) validando rango y existencia del registro. |
| `bd_obtener_falla` / `bd_obtener_sintoma` | Recuperan por ID (validado `0..14` y `0..18`) los datos de catálogo en búferes del llamador. |
| `bd_generar_nombre_respaldo` | Genera `pidamia_backup_YYYYMMDD_HHMMSS.db` mediante `strftime` de SQLite (evitando `struct tm`). |
| `bd_crear_respaldo` / `bd_restaurar_respaldo` | Respaldo en caliente con `sqlite3_backup_*`. Antes de restaurar, `respaldo_esquema_valido` verifica que el archivo origen contenga las tablas PIDAMIA reales, impidiendo sobrescribir `pidamia.db` con archivos corruptos o ajenos. |

---

### 4.2 Catálogo Global de Carros (`include/marcas_modelos.h`, `src/marcas_modelos.c`, `catalogos/carros_mundo.csv`)

- **Criterio del profesor (100% carros particulares):** se depuraron los 6 modelos comerciales/utilitarios de la semilla inicial (`F-350`, `Panel L300`, `Kangoo`, `Fiorino`, `Partner`, `Sprinter`) reemplazándolos por automóviles particulares (`Mustang`, `Eclipse Cross`, `Symbol`, `500`, `308`, `Clase A`). El catálogo completo abarca sedanes, hatchbacks, coupés, convertibles, deportivos, wagons, minivans familiares, crossovers, SUVs, todoterrenos y pickups personales (cero camiones de carga ni motos).
- **Siembra interna + Importador CSV en C estándar:**
  - `marcas_modelos_sembrar`: 24 marcas y 175 modelos base en arreglos paralelos.
  - `marcas_modelos_importar_csv(db, ruta_csv, &marcas_nuevas, &modelos_nuevos, &filas_omitidas)`: lee `catalogos/carros_mundo.csv` (807 registros globales con Audi, Ford, Toyota, Chevrolet, BMW, Mercedes-Benz, Volkswagen, Porsche, Ferrari, Lamborghini, Subaru, Volvo, etc.) en una única transacción `BEGIN IMMEDIATE..COMMIT`, valida los 9 campos con `texto_valido()` y rangos de año/combustible/transmisión/consumo, omite filas malformadas sin abortar la carga y resulta en **77 marcas** y **808 modelos** activos (100% idempotente).
  - Se invoca automáticamente al iniciar `datos_inicializar()` y `consola_datos_ejecutar()`, y manualmente desde la **opción 7** de `marcas_modelos_menu_gestion`.

---

### 4.3 Validaciones Unificadas ASCII (`include/validaciones.h`, `src/validaciones.c`)

Se implementó la arquitectura de validación unificada propuesta por el estudiante: una función central `leer(char destino[], int max, int tipo, const char *mensaje)` con filtrado tecla por tecla mediante `<conio.h>` (`getch()`) en Windows (`#ifdef _WIN32`) y respaldo seguro por `fgets` en Linux, más `texto_valido(texto, tipo)` reutilizado en consola, importación CSV, capa SQLite y `datos_app.c`.

| Modo | Constante | Caracteres ASCII permitidos | Uso principal |
|---|---|---|---|
| `1` | `TIPO_ENTERO` | Dígitos `0..9` y `-` opcional al inicio | Opciones de menú, IDs, años, códigos |
| `2` | `TIPO_LETRAS` | Letras `A-Z`, `a-z`, espacio, `-` y `.` | Marcas, países, segmentos, nombres propios |
| `3` | `TIPO_SN` | Solo `S`, `s`, `N`, `n` (1 carácter) | Confirmaciones (`leer_confirmacion`) |
| `4` | `TIPO_DECIMAL` | Dígitos `0..9` y un único punto `.` | Kilometraje, consumo (`km/L`) |
| `5` | `TIPO_ALFANUM` | Letras, dígitos, espacio, `-` y `.` | Modelos (`F-150`, `911`, `ID.4`), placas |
| `6` | `TIPO_TEXTO` | ASCII imprimible `32..126` sin `\| < > : " ? *` | Rutas de reportes/respaldos, descripciones, notas |

- En Windows bloquea teclas especiales (`0`/`224`) sin limpiar la pantalla ni perder tablas visibles, soporta retroceso (`8`) con borrado visual `\b \b`, impide enviar campos vacíos con Enter (`13`) y controla longitud máxima `max`.
- Validaciones defensivas adicionales en todos los módulos: verificación de punteros `NULL`, rangos de dominio (`ANIO_MIN..ANIO_MAX`, `COMB_*`, `TRANS_*`, `EST_*`, `0..18`, `0..14`, `1..4`, `prob 0..1`, `costo_max >= costo_min`, `anio_min <= anio_max`) y verificación de esquema antes de restaurar respaldos.

---

### 4.4 Módulos 1 al 5 y Adaptador Thor Engine (`vehiculos.c`, `sintomas.c`, `estadisticas.c`, `reportes.c`, `datos_app.c`)

- **Módulo 1 (`vehiculos.h/.c`):** `vehiculo_registrar`, `vehiculo_registrar_con_placa_y_dueno`, `vehiculo_obtener_por_id`, `vehiculo_editar`, `vehiculo_actualizar_uso`, `vehiculo_eliminar_logico`, `vehiculo_reactivar`, `vehiculo_existe_placa_activa`, `vehiculo_buscar`, `vehiculo_listar_activos` y carga en 10 arreglos paralelos dinámicos (`vehiculo_cargar_arreglos` / `vehiculo_liberar_arreglos`).
- **Módulos 2 y 3 (`sintomas.h/.c`):** catálogo `0..18` por categorías, búsqueda rápida, captura de `int sintomas[19]`, historial por vehículo o síntoma, ficha detallada de diagnóstico y consulta de la base de conocimiento (`0..14`).
- **Módulo 4 (`estadisticas.h/.c`):** medias y desviaciones estándar poblacionales ($\sigma = \sqrt{\frac{1}{N}\sum_{i=1}^{N}(x_i - \mu)^2}$) de kilometraje, consumo, probabilidad, gravedad y costos USD; frecuencias de fallas, síntomas y gravedad; incidencias por marca; **componentes/sistemas más afectados**; y tendencias históricas mensuales (`YYYY-MM`).
- **Módulo 5 (`reportes.h/.c`):** exportación `.txt` y `.csv` (RFC-4180) del reporte técnico individual y del reporte estadístico general.
- **Adaptador Thor Engine (`src/datos_app.c`):** implementa las 17 funciones de `include/datos_app.h` sobre `pidamia.db`, sin incluir `config.h` (evitando colisión con `TRANS_MANUAL`), traduciendo transmisión `0/1 <-> 1/2` y sembrando los 3 carros demo únicamente si `SELECT COUNT(*) FROM vehiculos` es `0` (incluyendo inactivos, para no reaparecer si el usuario los borra).

---

## 5. Compilación y Ejecución

### 5.1 Windows (VS Code + MSYS2 UCRT64 — Thor Engine + Motor IA + SQLite)

1. Instalar dependencias en MSYS2 UCRT64 (una sola vez):
   ```bash
   pacman -S mingw-w64-ucrt-x86_64-sqlite3 mingw-w64-ucrt-x86_64-raylib
   ```
2. Compilar la aplicación completa (incluyendo `.vscode/tasks.json` actualizado con `-lsqlite3`):
   ```bash
   gcc -Wall -Wextra -Iinclude src/*.c -o pidamia.exe -lraylib -lopengl32 -lgdi32 -lwinmm -lsqlite3 -lm
   ```
3. Ejecutar desde la raíz del repositorio (donde residen `data/` y `catalogos/carros_mundo.csv`):
   ```bash
   ./pidamia.exe
   ```

---

## 6. Verificación y Matriz de Cumplimiento (Estudiante 1 — 100%)

### 6.1 Pruebas ejecutadas y aprobadas

- **Compilación estricta (`-Wall -Wextra -Werror`):** los 9 archivos `.c` de Estudiante 1 (más verificación explícita con `-D_WIN32` de la rama `<conio.h>` de `src/validaciones.c`) compilan con **0 errores y 0 advertencias**.
- **Validaciones ASCII y defensivas:** pruebas positivas y negativas de los 6 modos de `texto_valido()`, rechazo de entradas inválidas en `vehiculos.c`, `marcas_modelos.c`, `bd.c`, `sintomas.c`, `estadisticas.c`, `reportes.c` y `datos_app.c`, y bloqueo de restauración ante archivos de respaldo corruptos o sin esquema PIDAMIA.
- **Catálogo global de carros:** 0 modelos utilitarios/carga en la semilla interna; importación limpia de `catalogos/carros_mundo.csv` con **0 filas omitidas**, logrando **77 marcas** y **808 modelos** activos; tolerancia verificada ante CSV con filas corruptas y re-importación 100% idempotente.
- **Integración end-to-end con Motor IA real y contrato Thor Engine:** login por hash (`cliente`/`1234`, `mecanico`/`1234`), registro de usuarios/vehículos con placas normalizadas, ejecución real de `ia_diagnosticar(...)`, persistencia de las 15 probabilidades + `estado` + `nota`, cambio de estado desde perfil Mecánico, baja lógica con liberación de placa y no-reaparición de carros demo al reiniciar.
- **Auditoría de reglas:** **0 `struct`** en código fuente, **0 `else if`** en toda la capa de Estudiante 1 y **0 cambios** en archivos protegidos de Estudiante 2.

### 6.2 Trazabilidad de Entregables (PDF pág. 16)

- [x] Módulo 1 — Gestión de vehículos y catálogo global de carros (`vehiculos.h/.c`, `marcas_modelos.h/.c`, `catalogos/carros_mundo.csv`)
- [x] Módulo 2 — Registro de síntomas e historial (`sintomas.h/.c`)
- [x] Módulo 3 — Base de conocimiento automotriz en SQLite (`bd.h/.c`, `sintomas.c`)
- [x] Módulo 4 — Procesamiento estadístico y tendencias (`estadisticas.h/.c`)
- [x] Módulo 5 — Generador de reportes `.txt` y `.csv` (`reportes.h/.c`)
- [x] Respaldo y restauración validada de base de datos (`bd_crear_respaldo`, `bd_restaurar_respaldo`)
- [x] Motor unificado de validaciones ASCII (`validaciones.h/.c`) y validaciones defensivas en toda la capa
- [x] Integración SQLite con Thor Engine (`datos_app.c`, `consola_datos.h/.c`, esquema de 9 tablas)
- [x] Documentación técnica completa (`docs/MODULO_GESTION_DATOS.md` y `docs/MODULO_GESTION_DATOS.pdf`)
