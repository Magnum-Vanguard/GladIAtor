# GLADIATOR
## Documento de diseño técnico y roadmap

**Versión:** 0.1 — Diseño conceptual inicial  
**Estado:** En definición  
**Objetivo del documento:** centralizar la visión técnica, las decisiones de diseño y el orden de aprendizaje y desarrollo de Gladiator.

---

# 1. Visión del proyecto

Gladiator es una simulación de combate en arena donde múltiples gladiadores actúan de manera autónoma. Cada gladiador percibe una parte limitada del mundo, interpreta la información disponible y toma decisiones según sus capacidades y objetivos.

El entrenador no controla directamente cada movimiento. Observa la arena desde una perspectiva externa, dispone de una visión global y puede enviar señales o instrucciones a sus gladiadores.

La arena es un mundo espacial simulado que contiene superficies, plataformas, desniveles, estructuras y entidades. El cliente representa visualmente ese mundo en 3D, mientras que los servicios de simulación mantienen y procesan su estado.

**Principio central:** Gladiator no es un tablero de hexágonos con personajes encima. Es un mundo simulado en el que la grilla hexagonal organiza la navegación y las consultas espaciales, mientras que la geometría y las posiciones de las entidades pueden ser continuas.

## 1.1 Objetivos de diseño

- Simular múltiples entidades autónomas en una arena compartida.
- Mantener una separación clara entre el mundo real, la percepción de cada entidad y su conocimiento.
- Utilizar una estructura espacial hexagonal como unidad de navegación y cálculo discreto.
- Permitir posiciones continuas para las entidades.
- Mantener los cálculos de simulación eficientes para aproximarse a una experiencia en tiempo real.
- Separar la simulación, la toma de decisiones y la representación visual.
- Evitar depender de un motor gráfico para resolver la lógica matemática del mundo.

## 1.2 Alcance visual y físico

La experiencia se inspira conceptualmente en enfrentamientos de arena como los de Beyblade: el entrenador observa el combate desde fuera y puede mover libremente la cámara.

El cliente es tridimensional y representa plataformas, alturas, estructuras, personajes, animaciones y efectos.

Esto **no implica** que la simulación necesite reproducir física realista al nivel de un juego de acción como Call of Duty. El realismo físico todavía no está definido. Se prioriza una simulación geométricamente coherente, eficiente y con reglas consistentes.

---

# 2. Principios fundamentales

Estos principios orientan las decisiones futuras.

## 2.1 Separación de responsabilidades

Cada subsistema debe tener una responsabilidad clara:

- El mundo define qué existe y dónde está.
- La percepción determina qué información puede obtener una entidad.
- El agente interpreta esa información y decide qué hacer.
- La simulación valida y ejecuta las consecuencias de las acciones.
- El cliente representa visualmente el estado y ofrece herramientas al entrenador.

## 2.2 El mundo es la fuente de verdad

El estado completo de la arena debe existir en la simulación autoritativa. Los clientes y agentes reciben vistas o datos derivados según sus permisos y necesidades.

El entrenador puede observar la arena completa. Un gladiador solo debe recibir la información que sus sentidos le permiten percibir.

## 2.3 No confundir posición, celda y conocimiento

Son conceptos distintos:

- **Posición:** ubicación geométrica exacta de una entidad.
- **Celda:** región de la grilla hexagonal asociada a esa posición.
- **Percepción:** información que la entidad obtiene del entorno.
- **Conocimiento:** información que conserva, recuerda o infiere a partir de sus percepciones.

Por ejemplo, un gladiador puede dejar de ver a un enemigo y conservar su última posición conocida. Esa posición recordada no equivale a la posición real actual del enemigo.

## 2.4 Independencia del motor gráfico

La geometría, las coordenadas, las distancias, la navegación y las reglas de simulación deben poder probarse sin Godot, Unity u otro motor gráfico.

El motor gráfico será responsable de representar los resultados, no de definir la lógica fundamental del mundo.

---

# 3. Arquitectura conceptual

La arquitectura propuesta separa tres responsabilidades principales. La separación en procesos, servicios o microservicios todavía debe validarse mediante pruebas de rendimiento y necesidades de comunicación.

## 3.1 World Engine — simulación del mundo

Responsabilidad: mantener y actualizar el estado autoritativo de la arena.

Responsabilidades previstas:

- Estado completo de la arena.
- Grilla hexagonal y coordenadas.
- Superficies, elevaciones y estructuras.
- Posiciones y orientación de las entidades.
- Reglas de movimiento y navegación.
- Consultas espaciales.
- Colisiones y restricciones geométricas.
- Cálculo de percepción visual y auditiva.
- Validación y aplicación de acciones.
- Producción de información para los agentes y clientes.

El World Engine no decide qué estrategia debería seguir un gladiador. Determina qué ocurre en el mundo y qué información puede percibir cada entidad.

## 3.2 Agent Engine — toma de decisiones

Responsabilidad: decidir el comportamiento de cada gladiador a partir de la información que recibe.

Responsabilidades previstas:

- Recibir observaciones o estados percibidos.
- Mantener o consultar el estado interno del agente.
- Evaluar objetivos y alternativas.
- Seleccionar acciones.
- Enviar intenciones o instrucciones al World Engine.

La tecnología de inteligencia todavía está abierta. Las alternativas por estudiar incluyen:

- Sistema de reglas y prioridades.
- Sistema de pesos o puntuación de acciones.
- Máquinas de estados y árboles de comportamiento.
- Planificación y búsqueda.
- Machine Learning.
- Modelos LLM.

No se ha decidido cuál se utilizará. Tampoco se ha decidido si cada agente será un proceso independiente, una instancia lógica dentro de un servicio o si habrá una arquitectura híbrida.

**Restricción conceptual:** el Agent Engine no debe acceder a información global que el gladiador no haya percibido, salvo que una mecánica explícita lo permita.

## 3.3 Client — visualización y entrenador

Responsabilidad: representar la arena y proporcionar la interfaz de observación y control indirecto.

Responsabilidades previstas:

- Renderizado 3D de la arena.
- Representación de plataformas, estructuras y gladiadores.
- Cámara libre controlada por el entrenador.
- Zoom y nivel de detalle visual (LOD).
- Animaciones, efectos e interfaz.
- Visualización global de la arena.
- Envío de señales o instrucciones del entrenador.

El cliente no debe ser la autoridad sobre el estado de la simulación. Puede interpolar o suavizar visualmente los estados recibidos, pero no decidir el resultado real de un movimiento o combate.

## 3.4 Flujo conceptual de información

1. El World Engine actualiza el mundo.
2. El World Engine calcula qué puede percibir cada gladiador.
3. El Agent Engine recibe la observación correspondiente.
4. El agente evalúa la situación y propone una acción.
5. El World Engine valida la acción y aplica sus consecuencias.
6. El cliente recibe los datos necesarios para representar la arena.
7. El entrenador puede enviar señales mediante el cliente.

Este flujo es conceptual. El protocolo, la frecuencia de actualización, la sincronización y el transporte de mensajes quedan pendientes.

## 3.5 Rendimiento y tiempo de simulación

El objetivo es que la simulación se sienta en tiempo real y que el coste de los cálculos sea controlable.

Principios por investigar:

- Evitar cálculos repetidos cuando el estado no ha cambiado.
- Limitar consultas a regiones relevantes.
- Utilizar estructuras de datos adecuadas para cada tipo de consulta.
- Separar la frecuencia de actualización del mundo de la frecuencia de decisión de los agentes.
- Medir el coste de cada subsistema antes de optimizar prematuramente.
- Evaluar C para el núcleo matemático y de simulación si las mediciones justifican su uso.

No se ha definido todavía un objetivo de FPS, frecuencia de simulación, latencia máxima ni cantidad máxima de gladiadores.

---

# 4. Modelo espacial de la arena

## 4.1 Grilla hexagonal

La estructura discreta principal será una grilla hexagonal regular con coordenadas axiales `(q, r)`.

Cada celda tiene seis vecinas a igual distancia entre centros. Esto evita la diferencia de coste geométrico entre movimientos ortogonales y diagonales típica de una grilla cuadrada.

Las coordenadas cúbicas `(q, r, s)`, sujetas a `q + r + s = 0`, podrán utilizarse para facilitar determinadas operaciones, como distancia y redondeo.

La grilla se utilizará como unidad para:

- Identificación de celdas.
- Vecindad.
- Distancia discreta o cantidad de pasos.
- Navegación y consultas espaciales.
- Organización de información del mundo.

La orientación de la grilla —pointy-top o flat-top—, el tamaño de las celdas y la convención de ejes todavía deben fijarse.

## 4.2 Posiciones continuas

Las entidades no estarán restringidas al centro ni a los vértices de una celda.

Su posición será continua. Conceptualmente se utilizará `(x, y, z)` en coordenadas cartesianas, donde:

- `x` e `y` describen la posición horizontal.
- `z` describe la altura.

La convención definitiva de ejes debe documentarse antes de implementar. Algunos motores gráficos utilizan `Y` como eje vertical; eso no obliga a que la matemática interna adopte la misma convención, siempre que las transformaciones estén bien definidas.

La celda asociada a una posición continua se obtiene mediante una transformación cartesiana-a-axial y un procedimiento de redondeo hexagonal.

**Importante:** dos entidades pueden estar en la misma celda y encontrarse a una distancia física considerable. También pueden estar en celdas distintas y estar físicamente muy cerca.

## 4.3 Elevación y superficies

La arena se compondrá de superficies o plataformas independientes.

Una posición horizontal no determina por sí sola una altura única. Pueden existir plataformas a distintas alturas y superficies que no estén conectadas.

Conceptos diferenciados:

- **Elevación:** altura de una superficie.
- **Desnivel:** diferencia de altura entre superficies.
- **Rampa:** conexión inclinada entre superficies.
- **Escalera:** conexión mediante escalones.
- **Muro:** estructura que puede bloquear movimiento y/o visión.

La representación exacta de superficies, capas y conexiones todavía debe diseñarse.

## 4.4 Estructuras geométricas

Los muros y otros elementos no serán propiedades absolutas de una celda.

Se representarán como objetos geométricos independientes de la grilla, con propiedades posibles como:

- Posición.
- Orientación.
- Longitud.
- Altura.
- Grosor.
- Material.
- Propiedades de colisión.
- Propiedades de oclusión visual y acústica.

Esto permite representar muros parciales, puertas, ventanas, esquinas y aberturas.

La forma matemática concreta de representar cada estructura queda pendiente.

---

# 5. Roadmap de fundamentos matemáticos y espaciales

El objetivo de esta fase es construir una base matemática independiente del motor gráfico y suficientemente sólida para implementar el núcleo espacial del World Engine.

Cada etapa debe producir conocimiento verificable y un pequeño resultado experimental.

## Etapa 1 — Geometría hexagonal

**Objetivo:** comprender la geometría de una grilla hexagonal regular.

Temas:

- Hexágonos regulares: lados, ángulos, apotema y radio.
- Orientación pointy-top y flat-top.
- Centros y vértices.
- Distancia entre centros.
- Vectores de desplazamiento entre vecinos.
- Coordenadas axiales y sus seis direcciones.
- Relación entre coordenadas axiales y geometría física.

Entregable:

- Definición matemática de la grilla.
- Convención de orientación y escala.
- Representación experimental de una grilla y sus seis vecinos.

Criterio de finalización:

- Poder explicar por qué los seis vecinos tienen igual distancia.
- Calcular la posición geométrica de una celda a partir de `(q, r)`.

## Etapa 2 — Sistemas de coordenadas y transformaciones

**Objetivo:** convertir entre la grilla axial y el espacio cartesiano.

Temas:

- Sistemas de coordenadas.
- Vectores y bases.
- Transformaciones lineales.
- Matrices de transformación.
- Transformación axial-a-cartesiana.
- Transformación cartesiana-a-axial.
- Escala y orientación de la grilla.

Entregable:

- Función de conversión axial-a-cartesiana.
- Función de conversión cartesiana-a-axial, inicialmente sin resolver los límites mediante redondeo.
- Pruebas de transformación e inversa.

Criterio de finalización:

- Convertir una celda a su centro cartesiano.
- Recuperar las coordenadas axiales correspondientes a posiciones de prueba.

## Etapa 3 — Coordenadas fraccionarias y redondeo hexagonal

**Objetivo:** identificar correctamente la celda que contiene una posición continua.

Temas:

- Coordenadas axiales fraccionarias.
- Coordenadas cúbicas.
- Restricción `q + r + s = 0`.
- Redondeo de coordenadas cúbicas.
- Error de redondeo y corrección de la coordenada con mayor diferencia.
- Casos de borde y empate entre celdas.

Entregable:

- Función robusta de conversión de posición cartesiana a celda axial.
- Pruebas en centros, interiores, bordes y vértices de hexágonos.

Criterio de finalización:

- Identificar de manera consistente la celda correspondiente a posiciones de prueba.
- Definir una regla determinista para puntos exactamente sobre límites.

## Etapa 4 — Distancias y métricas

**Objetivo:** distinguir y calcular distancias según el problema que se quiere resolver.

Temas:

- Distancia euclidiana entre puntos.
- Magnitud de vectores.
- Distancia hexagonal entre celdas.
- Distancia entre puntos continuos mediante coordenadas cartesianas.
- Distancia horizontal y diferencia de altura.
- Coste de navegación.
- Diferencia entre distancia geométrica y distancia de recorrido.

Entregable:

- Funciones de distancia entre puntos.
- Función de distancia hexagonal entre celdas.
- Pruebas que comparen las distintas métricas.

Criterio de finalización:

- Elegir correctamente una métrica para cada consulta.
- Explicar por qué la distancia en pasos hexagonales no equivale necesariamente a la distancia física.

## Etapa 5 — Vecindades y consultas espaciales

**Objetivo:** consultar eficientemente las regiones de la grilla.

Temas:

- Seis direcciones axiales.
- Celdas vecinas.
- Anillos hexagonales.
- Regiones dentro de un radio.
- Rangos de coordenadas.
- Consultas por posición y por celda.
- Introducción a navegación y conectividad.

Entregable:

- Funciones para obtener vecinos, anillos y regiones.
- Pruebas de consultas alrededor de posiciones y celdas.

Criterio de finalización:

- Obtener las celdas de una región sin recorrer innecesariamente toda la grilla.
- Diferenciar vecindad topológica de proximidad física.

## Etapa 6 — Estructuras de datos espaciales

**Objetivo:** comprender cómo acelerar consultas sobre entidades y geometría.

Temas por estudiar:

- Búsqueda lineal como referencia.
- Spatial hashing.
- Quadtrees.
- Octrees.
- Bounding Volume Hierarchies (BVH).
- Particionamiento espacial.
- Costes de memoria, actualización y consulta.

Entregable:

- Comparación conceptual y experimental de estructuras.
- Selección justificada de las estructuras que realmente necesite Gladiator.

Criterio de finalización:

- Identificar qué tipo de consulta acelera cada estructura.
- Elegir una estructura según datos medidos, no por popularidad.

---

# 6. Roadmap posterior: del espacio a la simulación

Estas etapas representan la dirección posterior del proyecto. No están especificadas al mismo nivel que las etapas matemáticas anteriores y requieren diseño adicional.

## Etapa 7 — Modelo completo de la arena

- Superficies y plataformas.
- Elevaciones y conexiones.
- Muros y estructuras geométricas.
- Materiales y propiedades.
- Representación de obstáculos.
- Relaciones entre grilla, superficies y geometría.

**Resultado esperado:** un modelo de arena que pueda consultarse sin motor gráfico.

## Etapa 8 — Entidades y movimiento

- Modelo espacial de los gladiadores.
- Posición, orientación y dimensiones.
- Velocidad y aceleración, si corresponden.
- Movimiento continuo.
- Restricciones de desplazamiento.
- Colisiones.
- Rampas, escaleras, saltos y caídas, si se incluyen.
- Navegación entre superficies.

**Resultado esperado:** entidades que puedan desplazarse por la arena respetando sus reglas.

## Etapa 9 — Percepción

### Visión

- Orientación y campo visual.
- Geometría del campo de visión.
- Línea de visión (Line of Sight).
- Oclusión por estructuras.
- Altura y posición de los ojos.
- Precisión o calidad de percepción según región visual.
- Diferencia entre detección e identificación.

### Audición

- Distancia y propagación.
- Atenuación.
- Obstáculos y materiales.
- Dirección aproximada de una fuente, si corresponde.

**Resultado esperado:** observaciones individuales que reflejen las capacidades y limitaciones sensoriales de cada gladiador.

## Etapa 10 — Conocimiento y memoria del agente

- Registro de observaciones.
- Última posición conocida de entidades.
- Antigüedad y confianza de la información.
- Memoria de eventos.
- Diferencia entre hechos percibidos e inferencias.

**Resultado esperado:** un agente que no dependa únicamente de la observación instantánea.

## Etapa 11 — Inteligencia y toma de decisiones

Tecnología por decidir.

Alternativas a evaluar:

- Reglas y prioridades.
- Puntuación mediante pesos.
- Máquinas de estados.
- Árboles de comportamiento.
- Planificación.
- Machine Learning.
- LLM.

Criterios de evaluación:

- Latencia.
- Coste computacional.
- Determinismo y reproducibilidad.
- Capacidad de adaptación.
- Facilidad de entrenamiento y depuración.
- Calidad del comportamiento emergente.

**Resultado esperado:** gladiadores que seleccionen acciones autónomamente a partir de sus observaciones, memoria y objetivos.

## Etapa 12 — Integración y arquitectura distribuida

- Límites definitivos entre World Engine, Agent Engine y Client.
- Procesos, servicios o microservicios.
- Protocolos de comunicación.
- Frecuencias de actualización.
- Sincronización y orden de eventos.
- Validación de acciones.
- Gestión de errores y desconexiones.
- Escalabilidad y pruebas de carga.

**Resultado esperado:** simulación integrada, consistente y con rendimiento medido.

## Etapa 13 — Cliente 3D y experiencia del entrenador

- Representación de la arena.
- Conversión de coordenadas del mundo a coordenadas del motor gráfico.
- Renderizado de entidades y estructuras.
- Cámara libre.
- Zoom y LOD.
- Interfaz de observación.
- Señales e instrucciones del entrenador.
- Interpolación visual de estados recibidos.

**Resultado esperado:** una experiencia visual que represente fielmente el estado de la simulación y permita observar e influir indirectamente en los gladiadores.

---

# 7. Decisiones tomadas y aspectos pendientes

## 7.1 Decisiones actuales

| Área | Decisión |
|---|---|
| Concepto | Combates de gladiadores autónomos |
| Entrenador | Observa globalmente y envía señales |
| Arena | Mundo espacial simulado |
| Grilla | Hexagonal regular |
| Coordenadas discretas | Axiales `(q, r)` |
| Coordenadas continuas | Cartesianas `(x, y, z)` |
| Movimiento | Continuo, no restringido al centro de las celdas |
| Uso de hexágonos | Unidad de navegación y cálculos discretos |
| Altura | Independiente de la grilla horizontal |
| Superficies | Capas/plataformas independientes |
| Estructuras | Objetos geométricos independientes de las celdas |
| Percepción | Individual y limitada |
| Servidor de mundo | Simulación autoritativa |
| Inteligencia | Separada conceptualmente de la simulación |
| Cliente | Visualización 3D y herramientas del entrenador |
| H3 | No se implementará inicialmente |
| Zoom | Responsabilidad visual del cliente; LOD por estudiar |

## 7.2 Decisiones pendientes

- Orientación de la grilla: pointy-top o flat-top.
- Tamaño físico de los hexágonos.
- Convención definitiva de ejes y unidades.
- Modelo exacto de superficies y elevaciones.
- Representación matemática de muros y otras estructuras.
- Reglas de colisión y movimiento.
- Modelo de navegación y coste de terreno.
- Modelo de visión y audición.
- Tecnología del Agent Engine.
- Si los agentes se ejecutarán como procesos o instancias dentro de un servicio.
- Lenguaje y tecnología definitiva del World Engine.
- Protocolo de comunicación entre componentes.
- Frecuencia de simulación y frecuencia de decisión.
- Objetivos cuantitativos de rendimiento y escalabilidad.

---

# 8. Metodología de trabajo

Para evitar construir sobre conceptos que todavía no entendemos, cada tema seguirá este ciclo:

1. **Investigar:** estudiar los fundamentos matemáticos o técnicos.
2. **Explicar:** documentar los conceptos con ejemplos.
3. **Evaluar:** identificar cómo se aplican a Gladiator y qué alternativas existen.
4. **Decidir:** registrar la decisión y sus razones, o dejarla explícitamente pendiente.
5. **Experimentar:** implementar una prueba pequeña e independiente.
6. **Validar:** comprobar resultados mediante casos de prueba.
7. **Integrar:** incorporar el concepto al modelo del proyecto cuando esté suficientemente entendido.

## 8.1 Criterios para cerrar una etapa

Una etapa no se considera terminada solamente porque existe código.

Debe existir:

- Comprensión de los conceptos.
- Decisiones documentadas.
- Implementación experimental cuando corresponda.
- Pruebas que validen los resultados.
- Registro de limitaciones y preguntas pendientes.

## 8.2 Registro de decisiones técnicas

Las decisiones importantes deberían registrarse con:

- **Contexto:** qué problema estamos resolviendo.
- **Alternativas:** qué opciones consideramos.
- **Decisión:** qué opción elegimos.
- **Justificación:** por qué la elegimos.
- **Consecuencias:** qué ventajas, costes o limitaciones introduce.
- **Estado:** propuesta, aceptada, reemplazada o pendiente.

Esto permitirá modificar decisiones sin perder el razonamiento que llevó a ellas.

---

# 9. Primer objetivo concreto

El primer hito de Gladiator será construir un **núcleo geométrico hexagonal independiente del motor gráfico**.

Al terminar las primeras etapas deberá ser posible:

1. Definir una grilla hexagonal regular.
2. Obtener los seis vecinos de una celda.
3. Convertir coordenadas axiales a cartesianas.
4. Convertir posiciones cartesianas a coordenadas axiales.
5. Determinar la celda de una posición continua.
6. Calcular distancias hexagonales y euclidianas.
7. Consultar anillos y regiones de celdas.

Este núcleo será la primera base matemática del World Engine.

**No se comenzará implementando inteligencia artificial, percepción avanzada ni renderizado 3D.** Primero se validará el modelo espacial sobre el que dependerán esos sistemas.

---

# 10. Glosario inicial

| Término | Significado |
|---|---|
| Axial coordinates | Sistema de coordenadas hexagonales `(q, r)` |
| Cube coordinates | Representación hexagonal `(q, r, s)` con suma cero |
| Cartesian coordinates | Coordenadas geométricas continuas |
| Cell / hex | Celda de la grilla hexagonal |
| Elevation | Altura de una superficie |
| Line of Sight (LoS) | Existencia de una trayectoria visual sin oclusión |
| Spatial query | Consulta de entidades u objetos por región |
| Spatial hashing | Organización espacial mediante celdas y hashing |
| BVH | Jerarquía de volúmenes delimitadores |
| LOD | Level of Detail; nivel de detalle visual |
| World Engine | Subsistema de simulación del mundo |
| Agent Engine | Subsistema de toma de decisiones |
| Client | Aplicación de visualización e interacción del entrenador |

---

**Nota de mantenimiento:** este documento representa el estado conceptual del proyecto en su versión 0.1. Debe actualizarse cuando se tomen nuevas decisiones, se descarten alternativas o se validen experimentalmente los modelos propuestos.
