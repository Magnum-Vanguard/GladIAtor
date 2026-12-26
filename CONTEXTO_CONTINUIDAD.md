# Gladiator — Contexto de continuidad

Estoy desarrollando Gladiator, un proyecto de simulación de combates donde múltiples gladiadores actúan autónomamente dentro de una arena.

Te adjunto `GLADIATOR_ROADMAP.md`, que contiene la visión técnica, las decisiones tomadas y el roadmap del proyecto. Léelo como documento de referencia antes de continuar.

## Estado actual

Estamos en la fase de aprendizaje y fundamentos matemáticos. Todavía no queremos desarrollar el juego como tal.

Hemos decidido:
- Utilizar una grilla hexagonal con coordenadas axiales (q, r).
- Mantener posiciones continuas para las entidades mediante coordenadas cartesianas.
- Utilizar los hexágonos como unidades de navegación y consultas espaciales.
- Separar conceptualmente World Engine, Agent Engine y Client.
- Mantener la simulación independiente del motor gráfico.

## Cómo quiero trabajar

- Prioriza la teoría antes que la implementación.
- Explica los fundamentos matemáticos, no solamente las fórmulas.
- Utiliza ejemplos relacionados con Gladiator.
- No des por entendidos conceptos que todavía no hemos estudiado.
- Compara alternativas y explica sus ventajas y desventajas.
- Utiliza TypeScript para los experimentos y ejercicios iniciales.
- Introduce código progresivamente, explicando qué hace cada parte.
- No avances a otra etapa hasta que hayamos comprendido y validado la actual.
- Si una decisión anterior necesita revisarse, discútela conmigo antes de cambiarla.
- Mantén actualizado el roadmap cuando tomemos decisiones importantes.

## Punto exacto donde continuar

Comenzaremos con la **Etapa 1: Geometría hexagonal**.

El primer tema será estudiar los hexágonos regulares, sus propiedades geométricas y las dos orientaciones posibles: pointy-top y flat-top.

Quiero entender cómo se construye matemáticamente una grilla hexagonal antes de trabajar con coordenadas axiales y transformaciones.

Continuemos desde aquí sin volver a explicar todo lo que ya está documentado.