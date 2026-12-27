# Motor de IA - Documentacion tecnica (Modulos 6 al 10)

Todo esta en C puro, sin `struct`, sin estructuras dinamicas enlazadas y sin librerias externas de IA.
Los datos se guardan en arreglos paralelos. Unidades: consumo en km/L, costos en USD.

## Flujo general de `ia_diagnosticar`

1. Se validan los parametros (punteros, km >= 0, sintomas 0/1, mantenimiento 0/1).
2. **Sistema experto** -> certeza por falla y gravedad minima.
3. **Probabilidades** (Bayes sobre el dataset) -> se combinan con la certeza del sistema experto.
4. **Red neuronal** -> probabilidad por falla y nivel de riesgo.
5. **Mejor clasificador** (Naive Bayes) -> voto por una falla.
6. Mezcla final: 55% probabilidades+reglas, 35% red neuronal, 10% voto del clasificador; se normaliza para que sume 1.
7. Se ordena el ranking, se calcula la gravedad (maximo entre la evaluacion de recomendaciones, las reglas y la red), los costos y el mensaje.

## Modulo 6 - Sistema experto (`sistema_experto.c`)
- Reglas en `data/reglas.txt` (110 reglas). Formato: `falla_id peso gravedad_min num_sintomas s1..s4`.
- Se cargan en memoria dinamica (`realloc`) y se liberan con `se_liberar()`.
- Una regla se activa si todos sus sintomas estan presentes; las certezas de una misma falla se acumulan.

## Modulo 7 - Probabilidades (`probabilidades.c`)
- Lee `data/dataset.csv` (450 casos) y cuenta frecuencias.
- P(falla) y P(sintoma | falla) con suavizado de Laplace; posterior normalizado.
- Prioridad de reparacion = probabilidad x peso de gravedad.

## Modulo 8 - Red neuronal (`red_neuronal.c`)
- MLP 22-20-19 hecho desde cero: sigmoide en la capa oculta y dos grupos softmax (15 fallas + 4 riesgos).
- Entrenamiento con backpropagation, 60 epocas, tasa 0.03.
- Pesos en `data/pesos_rn.bin`; si no existe, `ia_inicializar` entrena y lo crea.
- Precision en prueba: fallas 81.1%, riesgo 73.3%.

## Modulo 9 - Clasificadores (`clasificadores.c`)
- Division 80% entrenamiento / 20% prueba (360 / 90).
- Naive Bayes 84.4% (mejor), KNN k=5 81.1%, Perceptron 77.8%.

## Modulo 10 - Recomendaciones (`recomendaciones.c`)
- Nombres, gravedad base, costos min/max en USD y mensajes por falla.
- La gravedad sube con kilometraje alto y mantenimiento atrasado.

## Pruebas
```
gcc -Wall -Wextra -Iinclude src/recomendaciones.c src/sistema_experto.c src/probabilidades.c src/clasificadores.c src/red_neuronal.c src/diagnostico.c tests/tests_ia.c -o tests/tests_ia.exe -lm
tests/tests_ia.exe   (ejecutar desde la raiz del proyecto)
```

## Pendiente
- Chatbot (`ia_chatbot_detectar_sintomas` y `ia_chatbot_siguiente_sintoma`): por ahora devuelven 0 y -1.
