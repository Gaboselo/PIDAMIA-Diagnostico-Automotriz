# Plan de Frontend (Raylib) y Division de Trabajo

Interfaz grafica en Raylib con dos perfiles: **Cliente** y **Mecanico**.
Se mantiene la regla del proyecto: arreglos paralelos, sin `else if`, sin `struct` propios.

---

## 1. Roles de usuario

- `ROL_CLIENTE = 1`: registra sus carros (marca, modelo, anio, placa unica, km, mantenimiento al dia, consumo km/L), marca sintomas sin limite (minimo 1) y ve fallas, gravedad, recomendacion y costo estimado + mano de obra (USD).
- `ROL_MECANICO = 2`: ve todos los carros registrados sin volver a cargar datos, filtra/busca por placa, revisa diagnostico tecnico (top 3-5 fallas, probabilidades, guia tecnica de taller, horas y desglose repuestos/mano de obra), cambia estado del diagnostico y tambien puede agregar carros.

Al principio se trabaja con **2 perfiles de prueba** (uno cliente y uno mecanico) mientras se conecta el registro/login real con SQLite.

---

## 2. Division de trabajo

### Gabo (Interfaz en Raylib + Motor IA)
- `include/ui_raylib.h` / `src/ui_raylib.c`: helpers graficos (botones, campos de texto, checkboxes, barras de probabilidad, semaforo de gravedad).
- `include/pantallas.h` / `src/pantallas.c`: pantallas y navegacion entre ellas:
  - `PANT_LOGIN` (incluye acceso rapido a perfil de prueba cliente y mecanico; luego se conecta a registro/login real).
  - `PANT_CLIENTE_CARROS` (lista de carros del cliente).
  - `PANT_FORM_CARRO` (alta de carro con placa normalizada).
  - `PANT_SINTOMAS` (19 sintomas agrupados por categoria, seleccion libre).
  - `PANT_RESULTADO` (vista simple para cliente).
  - `PANT_MECANICO_PANEL` (todos los carros, buscador por placa, filtro por gravedad).
  - `PANT_MECANICO_DETALLE` (vista tecnica completa + cambio de estado).
- `include/recomendaciones.h` / `src/recomendaciones.c`: ya ampliado con mano de obra (min/max USD), horas estimadas, guia tecnica para mecanico y ajuste referencial por anio.
- `src/main.c`: bucle principal de Raylib (acordar edicion con Samuel al integrar).
- Pendiente opcional: integrar Paso 8 (chatbot) como pestana dentro de `PANT_SINTOMAS`.

### Samuel (Base de datos SQLite + Usuarios + Validaciones)
- Tablas SQLite:
  - `usuarios` (`id`, `usuario` UNIQUE, `clave`, `nombre`, `rol`)
  - `vehiculos` (`id`, `id_dueno`, `marca`, `modelo`, `anio`, `placa` UNIQUE, `kilometraje`, `mantenimiento_al_dia`, `consumo`)
  - `diagnosticos` (`id`, `id_vehiculo`, `fecha`, `sintomas`, `falla_principal`, `probabilidad`, `gravedad`, `costo_min`, `costo_max`, `estado`, `nota`)
- Modulo de datos/repos (`include/datos_app.h` / `src/datos_app.c`) que exponga funciones simples con arreglos paralelos para la UI:
  - Usuarios: `datos_login`, `datos_registrar_usuario`, `datos_cargar_usuarios_demo`
  - Vehiculos: `datos_agregar_vehiculo` (valida placa no repetida), `datos_listar_por_dueno`, `datos_listar_todos`
  - Diagnosticos: `datos_guardar_diagnostico`, `datos_obtener_ultimo_diagnostico`, `datos_cambiar_estado`
- Reutilizar `include/config.h` e `include/validaciones.h` (ya en `feature/gestion-datos`).
- Nota: no guardar claves en texto plano al pasar a la version final.

---

## 3. Contrato entre UI y BD (para trabajar en paralelo)

Mientras Samuel termina SQLite, Gabo usa un stub temporal en `src/datos_temp.c` con **las mismas firmas** de `include/datos_app.h` usando arreglos paralelos en memoria (con 1 cliente de prueba, 1 mecanico de prueba y un par de carros demo).

Cuando ambos esten listos, solo se cambia `datos_temp.c` por el `datos_app.c` conectado a SQLite, sin tocar las pantallas.

---

## 4. Estados del diagnostico

- `EST_PENDIENTE = 0`
- `EST_EN_REVISION = 1`
- `EST_REPARADO = 2`

---

## 5. Compilacion con Raylib (MSYS2 UCRT64)

```bash
gcc -Wall -Wextra -Iinclude src/*.c -o pidamia.exe -lraylib -lopengl32 -lgdi32 -lwinmm -lm
```
*(Si se agrega SQLite al enlazar, sumar `-lsqlite3`.)*
