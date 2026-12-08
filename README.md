# Especificación de Arquitectura Técnica: Proyecto gladIAtor

## 1. Descripción General y Propósito

gladIAtor es un simulador táctico de combate entre agentes autónomos ambientado en un Coliseo Romano. Su objetivo central es modelar y observar la toma de decisiones de inteligencias artificiales bajo presión extrema, donde cada agente opera con información incompleta, recursos limitados y consecuencias permanentes.

A diferencia de los videojuegos tradicionales que priorizan la física tridimensional continua sobre el cliente, el proyecto desacopla estrictamente la lógica de simulación de su representación visual. Toda la realidad física, sensorial y cognitiva se ejecuta en un motor determinista de alto rendimiento escrito en C/C++ bajo un modelo de servidor autoritativo, delegando a la aplicación cliente únicamente el renderizado 3D y el envío de intervenciones puntuales del usuario.

## 2. Arquitectura Cognitiva y Ciclo de Decisión

Los gladiadores no poseen conocimiento global del escenario ni siguen rutinas rígidas preprogramadas. Su comportamiento emerge de un ciclo continuo compuesto por tres etapas: Percepción → Procesamiento Interno → Decisión Táctica.

**Genética determinista:** Cada agente se instancia a partir de una semilla numérica que define su potencial base, capacidades físicas, tiempos de reacción y predisposición conductual.

**Personalidad genética:** Cada gladiador nace con una personalidad inicial determinada por su semilla genética. Esta establece predisposiciones psicológicas y conductuales, como agresividad, cautela, impulsividad, valentía o tolerancia al riesgo. Estas características influyen en cómo interpreta los estímulos y selecciona sus acciones, sin determinar completamente su comportamiento.

**Evolución de la personalidad:** La personalidad no es estática. Las experiencias acumuladas durante los combates, las victorias, derrotas, heridas y situaciones traumáticas pueden modificar gradualmente las tendencias conductuales del gladiador. De esta manera, dos agentes con una genética similar pueden desarrollar personalidades completamente distintas como consecuencia de sus experiencias individuales.

**Apodo emergente (reputación conductual):** Cada gladiador posee un nombre propio desde su creación, pero puede desarrollar un apodo a medida que participa en combates. Este surge del análisis de sus patrones de comportamiento a lo largo del tiempo y no se asigna de forma aleatoria. Por ejemplo, un gladiador llamado Maximus podría recibir el apodo «El Berserker» si demuestra reiteradamente una conducta extremadamente agresiva, incluso bajo condiciones desfavorables. El apodo representa su reputación dentro de la arena y puede consolidarse como una característica permanente de su identidad.

**Percepción multisensorial limitada:** Los agentes están restringidos a estímulos locales. Captan información visual mediante conos de visión con obstrucción por línea de vista (raycasting) y estímulos radiales —como ruido de pasos, choques de armas, rastros o gritos— atenuados por la distancia.

**Pizarra de estímulos (Blackboard):** Estructura de memoria activa donde el agente consolida en tiempo real los datos percibidos en su entorno inmediato (ubicación relativa de amenazas, cobertura cercana, intensidad de ruido y estado propio).

**Memoria empírica de traumas:** Los eventos críticos vividos en combates anteriores (heridas graves, emboscadas o acorralamientos) se almacenan de forma persistente. Al evaluar una amenaza, los traumas alteran la ponderación del riesgo, generando respuestas diferenciadas entre gladiadores con genética similar.

**Intervención en vivo del instructor:** El usuario no controla directamente al personaje, sino que asume el rol de instructor desde el borde de la arena. Sus indicaciones se inyectan como pulsos acústicos sujetos a atenuación espacial; si la orden alcanza al gladiador, entra en su pizarra de estímulos y compite contra su nivel de pánico y sus traumas antes de influir en la acción final.

## 3. Modelo Espacial: Lógica 2.5D sobre Grilla Hexagonal Jerárquica

Para soportar múltiples simulaciones simultáneas con bajo consumo de cómputo, el servidor prescinde de un motor de colisiones 3D convencional y representa la arena mediante una grilla hexagonal plana multinivel (lógica 2.5D), inspirada en el principio de subdivisión jerárquica de índices espaciales como H3, pero implementada de forma nativa sobre un plano euclidiano sin proyección esférica.

### 3.1 Justificación Geométrica y Organización en Memoria

Frente a una matriz cuadrada tradicional —donde los desplazamientos diagonales presentan una distorsión de √2 ≈ 1.414 respecto a los movimientos ortogonales—, la topología hexagonal garantiza equidistancia exacta hacia los seis vecinos adyacentes y aproxima propagaciones circulares de manera natural.

Para maximizar el rendimiento del procesador y preservar la localidad de caché (Cache Locality), la grilla se almacena en memoria como un arreglo unidimensional contiguo indexado mediante coordenadas axiales (q, r) y evaluado en cálculos de distancia o líneas de visión mediante proyección a coordenadas cúbicas (q, r, s).

### 3.2 Capas de Resolución y Mecánicas Avanzadas

**Nivel fino (Física y combate):** Almacena el estado de ocupación de cada celda, presencia de obstáculos, trazas locales y un valor escalar de elevación (heightmap). Esta altura permite resolver bloqueos de línea de visión, ventaja de terreno y diferencias de nivel sin renderizar un eje vertical completo.

**Niveles macro (Hexágonos anidados):** Agrupan conjuntos de celdas finas en sectores de mayor escala para propagar ondas de sonido, registrar densidad de combate por zona y acelerar el cálculo de rutas estratégicas sin exigir recorridos exhaustivos celda por celda en cada ciclo.

**Balística paramétrica:** Los proyectiles (como flechas) se modelan como entidades vectoriales cuya trayectoria parabólica se evalúa matemáticamente en cada paso de tiempo, contrastando su altura instantánea contra la elevación registrada en la celda hexagonal sobre la que transitan.

**Jerarquía de espacios para estructuras móviles:** Elementos desplazables complejos (por ejemplo, plataformas o embarcaciones) operan como sub-espacios locales independientes anclados a una entidad padre. Los agentes situados sobre ellos resuelven su lógica dentro del espacio local, mientras que su posición global se obtiene componiendo las coordenadas relativas con la posición y rotación de la estructura contenedora.

## 4. Arquitectura de Red, Bucle de Simulación y Cliente

El sistema implementa una arquitectura Cliente-Servidor Autoritativa. El servidor posee la única fuente de verdad sobre el estado de la arena; cualquier intento de alteración en el lado del cliente es descartado automáticamente.

### 4.1 Bucle de Simulación y Desacople de Frecuencias

El motor opera mediante un reloj de pasos discretos (ticks) configurado entre 10 y 20 Hz (ventanas de 50 a 100 ms por ciclo). En cada tick, el servidor sigue una secuencia estricta: lectura de entradas de red → avance de la simulación física y lógica → despacho de cambios de estado → espera hasta el siguiente intervalo.

Internamente, el costo computacional se optimiza separando la cadencia de actualización por subsistema:

- Física, desplazamientos, proyectiles y recepción de gritos: 10–20 Hz.
- Percepción sensorial (raycasting, propagación acústica) y toma de decisiones de IA: 4–5 Hz (cada 200–250 ms), emulando tiempos de reacción orgánicos y reduciendo la carga de CPU.

### 4.2 Comunicación y Renderizado Pasivo

Dado que el tráfico entrante desde el cliente consiste principalmente en eventos esporádicos y críticos (gritos del instructor) bajo combates con límite de tiempo, la transmisión se sostiene sobre conexiones persistentes TCP o WebSockets, evitando la complejidad de reconstrucción de paquetes perdidos propia de UDP.

Los estados se serializan en paquetes binarios compactos y se transmiten aplicando compresión delta (enviando únicamente las entidades cuyo estado varió respecto al ciclo anterior). Por su parte, la interfaz cliente (motor 3D) actúa como un visor pasivo que traduce coordenadas hexagonales y elevaciones al espacio tridimensional, aplicando interpolación entre estados consecutivos para renderizar animaciones fluidas a 60 FPS o más sin acoplarse a la frecuencia del servidor.

## 5. Infraestructura, Portabilidad e Integridad Competitiva

El servidor de simulación se compila como un ejecutable sin interfaz gráfica (headless) orientado a entornos Linux (desplegable en contenedores Docker), aprovechando su bajo consumo de memoria base y sus mecanismos nativos de multiplexación de red para atender múltiples conexiones concurrentes.

### 5.1 Unificación de Modos: Entrenamiento Local vs. Arena Online

Para ofrecer un modo de práctica offline y un entorno competitivo online con muerte permanente sin duplicar código, el motor se divide en un núcleo portable de simulación (independiente del sistema operativo) y una capa delgada de plataforma y red.

**Modo Local (Sandbox):** La aplicación cliente levanta una instancia del servidor en segundo plano dentro del mismo equipo conectándose vía localhost (127.0.0.1), utilizando almacenamiento local para pruebas y entrenamiento.

**Modo Online (Competitivo):** El cliente se conecta a la infraestructura remota. Para garantizar la integridad anti-trampas, existe una separación estricta de datos: los gladiadores entrenados localmente no pueden importarse al entorno competitivo. Todos los luchadores que participan en combates online nacen, entrenan, acumulan traumas y mueren exclusivamente bajo el control de los servidores remotos.

### 5.2 Concurrencia y Separación de Servicios

Dentro del entorno de producción, un único proceso en C gestiona múltiples arenas simultáneas distribuidas en un grupo fijo de hilos de trabajo (alineado a los núcleos físicos del procesador), manteniendo la memoria de cada combate aislada para evitar contención y bloqueos. El acceso a disco queda estrictamente excluido del bucle de tiempo real mediante una arquitectura de tres componentes:

| Componente | Tecnología / Naturaleza | Responsabilidad Principal | Momento de Operación |
|---|---|---|---|
| Servicio de Lobby y API | Servicio web (HTTP/REST) | Autenticación, gestión de escuelas, emparejamiento y consulta de historiales. | Entre combates (fuera de tiempo real). |
| Motor de Simulación | Binario headless en C/C++ sobre Linux | Ejecución en RAM de grillas hexagonales, física 2.5D, IA, temporizadores y sockets en vivo. | Exclusivamente durante combates activos. |
| Capa de Persistencia | Base de datos relacional (ej. PostgreSQL) | Almacenamiento definitivo de genéticas, personalidades, apodos, historiales, traumas acumulados y bajas. | Lectura única al iniciar la arena y escritura atómica al finalizar. |

## 6. Hoja de Ruta de Implementación

El desarrollo del sistema está estructurado en cinco fases incrementales orientadas a validar primero la lógica pura antes de introducir dependencias gráficas o de red:

**Fase 1 — Núcleo Espacial en Consola:** Implementación en C puro de la grilla hexagonal en memoria contigua, bucle de tiempo fijo (metrónomo), manejo básico de elevaciones y validación de colisiones mediante salida textual.

**Fase 2 — Capa de Transporte:** Incorporación de sockets persistentes en entorno local, definición del protocolo binario de estados y pruebas de emisión con compresión delta.

**Fase 3 — Cliente Visual Mínimo:** Conexión de un visor 3D pasivo capaz de interpretar el flujo de bytes del servidor, posicionar entidades según coordenadas hexagonales y ejecutar interpolación visual.

**Fase 4 — Mecánicas Espaciales Avanzadas:** Integración de niveles macro para propagación acústica (gritos del instructor y ruido de combate), balística parabólica y espacios locales móviles.

**Fase 5 — Integración Cognitiva y Despliegue:** Migración completa del sistema de conos de visión, pizarras de estímulos, genética determinista, personalidades evolutivas, reputación conductual y persistencia de traumas, seguida de la integración con la API de lobby, base de datos y despliegue en contenedores Linux.