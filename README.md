# Forja Pixel del Castor

Pixel Studio 1.1 es un editor de escritorio para modelar, animar y crear sprites pixel art con acabados artesanales. Este repositorio contiene el código fuente, los ejemplos editables y los recursos de icono; no incluye el bundle compilado ni carpetas de build.

Para compilarlo se necesita CMake 3.21+, C++20, Qt 6 (Widgets, Concurrent y Test) y Assimp. Los pasos de compilación y comprobación están al final de este documento.

## Probar el castor

1. Pulsa **Probar estilos de pixel art**. Verás el modelo 3D, el acabado automático Bosque y el resultado de **Animal ilustrado**, con la misma cámara y el mismo fotograma. Pulsa **Reproducir** para ver la caminata. En una pantalla pequeña puedes pulsar **Ampliar** o seleccionar **Sprite** para dedicar el espacio al resultado.
2. Abre **Pixel Art → Propiedades → Estilo del Sprite**. Arrastra **Nivel de estilización** de 0 a 100 para pasar del acabado automático al completo. La vista 3D conserva la malla y la textura originales.
3. Elige la cámara antes de retocar. **Frontal ¾** favorece la cara. **Lateral ¾** muestra más cola y separa los pies. **Top-down suave** inclina la vista para un mapa. **Isométrico orgánico** usa un giro de 45 grados. Los ajustes de pose son temporales y se aplican al sprite. Para cambiar el movimiento usa Rigging o Animación.
4. Pulsa **Retocar este cuadro…** y elige una zona. Prueba uno de los tres colores sugeridos o usa **Mayús + clic** para tomar una muestra. El lápiz traza líneas de un píxel. **Borrar** deja transparencia y **Restaurar** retira el retoque para revelar el resultado generado. **Cmd+Z** deshace un trazo. Vuelve a **Pintar el modelo 3D** para aplicar cambios a su textura.
5. Guarda con **Cmd+S**. En **Exportación** elige **Vista previa y exportación…** para comprobar la hoja final.

Los retoques se guardan encima de cada fotograma, por animación, dirección y resolución. Siguen ahí al regenerar, cambiar de estilo o reabrir el proyecto. Las coordenadas son fijas. Si mueves el modelo, cambias el zoom o modificas la inclinación, revisa su alineación. Para que una marca acompañe a la piel en otras poses usa pintura 3D.

## Elegir el acabado

| Estilo | Uso recomendado |
|---|---|
| Artesanal suave | Personajes con luz cálida y bordes discretos |
| RPG dibujado a mano | Contraste fuerte y sombras rojizas para fondos cargados |
| Animal ilustrado | Rostros expresivos, pelaje, dientes y patas. Es el inicial en proyectos nuevos |
| Top-down pintado | Dos tonos con separación clara a distancia. Combínalo con la cámara Top-down suave |
| Contorno suave | Silueta con menor contraste y luces rosadas |
| Sombras por bloques | Dos tonos, masas grandes y textura mínima |

**Forma y sombras** ajusta el peso de la luz 3D, la simplificación de volumen, los bloques, los tonos y la limpieza de silueta. **Acabado artesanal** controla la limpieza de grupos de píxeles, las marcas de detalle, la irregularidad y la saturación de cada nivel. Baja **Variación de tono** a cero para desactivar el desplazamiento adicional entre luz y sombra.

**Contorno** ofrece fuerte, suave, parcial o sin contorno. Ajusta el grosor exterior y la separación interior por separado. Elige **Color…** para fijar el color o activa **Color según la luz** para usar los colores del material. La sombra de suelo es opcional.

El acabado utiliza las piezas visibles, su profundidad y la textura. Ajusta las proporciones de la proyección, ordena las sombras en dos o tres tonos por material, agrupa regiones conectadas y añade líneas y acentos. La variación se calcula a partir de la posición en cada pieza para que volver al mismo cuadro reproduzca los mismos píxeles. Las líneas, los brillos puntuales y los retoques pueden añadir colores.

En mallas importadas, las reglas de anatomía usan nombres de pieza, por ejemplo **Cabeza**, **Ojo I**, **Oreja D**, **Mejilla I**, **Nariz**, **Pecho**, **Brazo D**, **Mano I**, **Pie D** o **Cola**. Una malla sin separar recibe el tratamiento general. El editor no identifica por sí solo todos los rasgos en una malla única. Los movimientos rápidos o la oclusión parcial pueden requerir retoques.

## Archivos de ejemplo

- **Comparacion.png** y **Castor.gif** muestran las tres vistas. **Acabados.png** reúne las seis variantes.
- **Samples/Artesanal** incluye seis carpetas con el proyecto editable, la hoja Walk.png y sus datos Walk.json. Cada hoja contiene ocho direcciones de ocho fotogramas a 64 × 64.
- **Estilos anteriores** mantiene Original, Bosque y Tierra. Los proyectos de versiones anteriores conservan su estilo. Los archivos **Estilos.gif**, **Samples/Bosque** y **Samples/Tierra** corresponden a la versión 0.9.

## Rigging en tres pasos

Pulsa **Probar rig y caminata** al iniciar. También puedes abrir **Samples/Castor-Rig.ps3d** y elegir **Rigging**. El selector de modo aparece arriba a la izquierda del visor. Para ver la caminata, elige **Posar personaje** y pulsa Espacio. El ejemplo usa ocho cuadros y ocho direcciones. La imagen de referencia está en **Samples/Paso.png**.

### 1. Editar esqueleto

- Para corregir un hombro, busca **Hombro I** en el panel izquierdo y arrastra el círculo que comparte con el brazo. Los puntos conectados se ajustan juntos. Mayús añade puntos. Activa **Simetría** para ajustar el lado opuesto. Las parejas se reconocen por los sufijos « I» y « D» en sus nombres.
- Para mover todos los huesos sin tocar la malla, abre **Editar articulaciones → Ajustar solo el esqueleto** en Propiedades. Para llevarte también la geometría, elige **Mover personaje completo**. Usa las flechas o el punto blanco para mover, los anillos para girar y el centro de Escala para cambiar el tamaño uniformemente. **Cambiar punto de origen** mueve el centro de giro y escala. **Listo** vuelve a la edición de articulaciones.
- **Dibujar hueso** permite trazar un segmento nuevo. Empieza en una punta para extender una cadena. **Separar articulación** conserva el padre y permite desplazar el inicio. **Sin padre** elimina también la dependencia. El árbol permite ocultar y bloquear huesos. Usa el botón derecho para orbitar, la rueda para acercar y F para centrar.
- **Crear esqueleto** ofrece el castor, siete plantillas y un asistente. En el asistente, marca la posición frontal y luego la profundidad en la vista lateral. Puedes omitir puntos. Esc cancela el proceso. La plantilla Castor original usa las proporciones y los nombres del ejemplo. Las otras se dimensionan a partir de los extremos de la malla y necesitan vinculación.
- Antes de alterar un esqueleto animado, guarda una copia del proyecto. **Conservar copia del rig** guarda una versión dentro del archivo. Al generar otra estructura o eliminar un hueso se reemplaza esa copia. **Adaptar animaciones de la copia** transfiere claves entre nombres coincidentes, conserva giros relativos y ajusta desplazamientos según la longitud. Revisa las poses si cambiaron los padres, ejes o proporciones.

### 2. Vincular modelo

Selecciona un hueso, pulsa **Vincular pieza**, elige las piezas visibles y confirma. También puedes seleccionar varias filas de la lista y arrastrarlas sobre un hueso del árbol. El turquesa identifica vínculos rígidos y el naranja la selección pendiente. La vinculación rígida reemplaza los pesos existentes de esa pieza. Cada pieza recibe una única transformación del rig.

En **Avanzado → Pesos de la malla** elige la pieza y asigna pesos automáticos. Selecciona el hueso en el árbol y activa **Pintar pesos**. El color muestra la influencia de ese hueso, desde azul hasta rojo. Mayús elimina influencia. La brocha opera sobre vértices proyectados, incluidos los del fondo. La copia de pesos requiere igual número y orden de vértices. La simetría busca los vértices más próximos al reflejo en X. La deformación usa mezcla lineal de matrices.

### 3. Posar personaje

Crea una animación nueva para partir del reposo. Las acciones originales como Walk conservan su movimiento de piezas y se combinan con las poses del rig. Al editar el esqueleto la malla se muestra en reposo.

1. Elige el primer cuadro y pulsa **Guardar pose en este cuadro**.
2. Elige otro cuadro y arrastra una mano en **Arrastrar extremidad completa**. Para girar solo un hueso usa **Controlar cada hueso** y arrastra su punta. Los círculos verdes señalan controles. Ajusta el giro máximo y la longitud de cadena en **Límites de movimiento**.
3. **Grabar poses** crea claves al transformar. Si lo desactivas, los cambios quedan como ajustes del cuadro hasta que los fijes. Usa **Fijar solo la selección** para registrar parte del esqueleto. La línea de tiempo muestra claves de huesos en este modo y de piezas en Animación.
4. Pulsa Espacio para reproducir. **Lado a lado** muestra el sprite actualizado. Para reutilizar una pose, guárdala en la biblioteca y selecciónala en la barra inferior. Para generar el atlas usa **Exportación**.

Cada arrastre constituye un paso de historial. Esc cancela, Cmd+Z deshace y Cmd+Mayús+Z rehace. Guarda con Cmd+S.

## Contorno

En **Pixel Art → Propiedades → Contorno**, marca o desmarca **Todo el modelo**. El botón **Color…** de esa fila cambia el contorno general sin modificar la paleta. El resultado se ve en la vista pixelada y en la exportación.

Selecciona una pieza en Escena. En la fila que lleva su nombre puedes ocultar su contorno o darle un color propio. Pulsa **Usar color del modelo** para volver al color general. El interruptor general oculta todos los contornos sin borrar las preferencias de cada pieza. Los grupos y las piezas bloqueadas no se editan individualmente desde este panel.

En los estilos anteriores, desde **Filtro Pixel Art → Color y contorno** puedes cambiar el grosor (1 a 4 píxeles) y activar los bordes internos. Los ajustes se guardan con el proyecto y se pueden deshacer con Cmd+Z.

## Rendimiento de Pixel Art

El visor conserva la última proyección y actualiza el color de las piezas modificadas. Si el proyecto usa pintura antigua sobre triángulos, vuelve a calcular la vista al editar esas piezas. Las miniaturas se crean al abrir Estilos.

Al girar, desplazar, acercar o reproducir, el visor de pintura 3D adapta la resolución hasta un máximo de 512 × 512. Al detenerte recupera los 1024 × 1024 para pintar. La vista pixelada y la exportación conservan la resolución del proyecto.

Para repetir la prueba después de compilar en Release, ejecuta lo siguiente desde la carpeta del proyecto.

```sh
cmake --build build --target Benchmark -j 2
QT_QPA_PLATFORM=offscreen ./build/Benchmark
```

La prueba usa el castor en vista lado a lado, en una ventana de 1220 × 790. Mide el tiempo medio por evento para 20 movimientos del cursor, 20 movimientos del pincel, un final de trazo, 24 cambios de cuadro y 20 movimientos del lápiz. No mide los FPS de la pantalla.

Medianas de tres ejecuciones locales con el castor. Los tiempos dependen del equipo, la escena y el tamaño del visor.

| Operación | 0.5 | 0.6 |
|---|---:|---:|
| Mover el cursor | 57,7 ms | 1,8 ms |
| Pintar durante el arrastre | 61,6 ms | 6,4 ms |
| Soltar el primer trazo | 141,6 ms | 36,2 ms |
| Cambiar de cuadro | 66,2 ms | 12,0 ms |

## Pintar en el modelo

En Pixel Art el pincel empieza activo. Elige un color y arrastra sobre el modelo de la izquierda. Cada trazo afecta únicamente a la primera pieza que tocas. Ajusta el radio y la opacidad. Gira con el botón derecho o con Alt y arrastre. Mayús y clic toma el color de la superficie. Borrar revela la capa inferior. Cmd+Z deshace un trazo y Escape cancela el que estés haciendo.

La imagen derecha muestra el resultado con sombreado y filtro. Si la paleta limita demasiado el color, desmarca Usar paleta. La pintura nueva se guarda en capas de textura por pieza y se renderiza en todos los cuadros. El nivel de detalle depende de la malla y puede mostrar pequeñas discontinuidades al ampliar mucho. No se necesita desplegar UV. Los retoques antiguos se aplican encima.

## Guía de pintura

1. Abre **Samples/Castor-Pintado.ps3d** y entra en **Pixel Art**. El archivo contiene marcas de prueba en la cabeza, las mejillas y la cola. Para empezar sin marcas, elige el castor del menú Inicio.
2. Usa el selector superior **Lado a lado** para pintar en 3D y comprobar el resultado. Elige **Pintura pixelada** si quieres pintar directamente sobre la versión pixelada. En **3D y textura** se edita la misma textura desde las dos vistas. La rueda acerca la textura y el botón derecho la desplaza.
3. El primer trazo crea una capa. **Nueva** añade otra y **Sombras** crea una con fusión Multiplicar. Para el borrador elige la capa cuyo contenido quieras quitar. El menú de capa permite ordenar, bloquear, duplicar, renombrar y combinar. Al combinar se incluye el color del material y se aplanan las capas. La máscara se pinta en negro y se restaura con el borrador.
4. El selector de pinceles incluye lápiz de un texel, sombra, luz, tramado, relleno, reemplazo, tela, madera y clonado. Para clonar usa Mayús y clic en el origen 3D antes de pintar. Cada eje de simetría tiene un botón. X empareja piezas con los sufijos I y D, como las mejillas. El resto de reflejos se calcula sobre las coordenadas de la proyección esférica. Puede no coincidir en geometría asimétrica o con otras proyecciones.
5. En **Textura** cambia el tamaño de la textura de la pieza entre 8 y 1024 y exporta un PNG con sus capas y color de fondo. **Filtro Pixel Art** cambia el tamaño del sprite final. Cambiar la proyección UV reinterpreta los píxeles existentes. Usa Cmd+Z para volver. Los retoques del modo 2D por fotograma se aplican al sprite al final.
6. Atajos de pintura B pincel, P lápiz, E borrador, G relleno, I cuentagotas, X intercambiar colores, F enfocar radio y corchetes para ajustarlo. Cmd+S conserva el proyecto. El editor avanzado permite limitar el color a la paleta y pintar solo la pieza seleccionada.

## Estado de las herramientas de textura

La aplicación usa profundidad y coordenadas baricéntricas del rasterizador de CPU. Calcula las UV en coordenadas locales y consulta la textura sin suavizado. El atlas automático separa triángulos y la proyección esférica se adapta al castor. El relleno de cara opera sobre la parte visible del triángulo. Las mallas importadas reciben un atlas generado. Las texturas heredadas de 0.4 se conservan como base en el render 3D pero no están horneadas en el PNG plano. Evita cambiar la topología de una malla ya pintada con atlas automático.

Faltan edición manual de islas y costuras, compensación avanzada de bordes, simetría geométrica general, trazado de rayos y texturas en GPU, presión de tableta, atajos configurables, selección y portapapeles de regiones 2D, figuras, máscaras por orientación y algunas herramientas de patrones. El historial de Qt comparte imágenes intactas y copia la capa modificada, sin limitar la copia a rectángulos.

## Historial y navegación

Abre **Ventana → Historial** o pulsa Historial en la barra superior. Cada arrastre confirmado registra una operación. **Cmd+Z** deshace y **Cmd+Mayús+Z** rehace. En Windows y Linux usa Ctrl en lugar de Cmd. Escape cancela el arrastre del manipulador. Al cambiar una pieza después de deshacer, se descarta la rama de rehacer. Guardar fija el punto limpio del documento.

Los comandos de QUndoStack registran el estado previo y posterior con contenedores de Qt que comparten los datos hasta su modificación. Se guarda la selección, el cuadro y la jerarquía, con identificadores UUID persistentes para las piezas. No hay una copia nueva en cada evento del ratón. La navegación actúa sobre la cámara compartida por la vista y la salida. Los pasos de rueda se agrupan en ráfagas de 350 ms.

En **Ver** activa cuadrícula, normales, alámbrico, giro local y ajuste por incrementos. Usa Mayús y el botón derecho para desplazar la cámara. En Transformación, arrastra un número horizontalmente, mantén Mayús para mayor precisión o haz doble clic para restablecer el eje. Los campos de posición son locales. Para aplicar una transformación a un conjunto usa un grupo.

En **Pixel Art → Reproductor de sprites** puedes reproducir 1, 4, 8 o 16 ángulos. Usa un fondo de color o importa una textura. Las simulaciones de terreno son colores planos.

Las primitivas disponibles son cubo, esfera, cilindro, cápsula, plano, cono y toroide. Subdividir divide cada triángulo en cuatro. Reflejar X invierte la geometría local. No se incluyen extrusión, bisel, unión y separación topológica, control por pesos, perspectiva, sombras de contacto ni movimiento por tiradores planos. La configuración de salida está en Exportación y la comprobación de la hoja en un diálogo separado.

## Tu primera animación

1. Abre PixelStudio.app. Si Finder no lo inicia, ejecuta Abrir.command en la misma carpeta. Elige **Aprender con el castor** o abre Samples/Saludo.ps3d para ver una animación editable.
2. En **Modelado**, haz clic sobre la frente. Pulsa **G** y arrastra una flecha de color para mover la cabeza en un eje. El punto blanco permite moverla libremente en el plano de la pantalla. Con **R** arrastra un anillo. Con **S** arrastra el centro para escalar uniformemente o un extremo para cambiar un eje. Para editar el color usa **Color de la pieza** o **Materiales**.
3. En **Animación**, pulsa **Crear animación**, escribe un nombre y elige 12 fotogramas. Selecciona la cabeza y pulsa **I** en el primer cuadro para guardar su postura inicial. Con **Grabar poses** activo, elige el cuadro 6, pulsa R y gira la cabeza. Pulsa **Cerrar ciclo** para copiar la postura inicial al último cuadro. Usa **Espacio** para reproducir. La posición entre claves se calcula automáticamente.
4. En **Pixel Art**, elige un estilo y una resolución. Usa **Lado a lado** para comparar. Para pintar un solo cuadro, elige Retocar un fotograma 2D y dibuja a la derecha. **Borrador** deja transparencia y **Restaurar** recupera el render. Los retoques se guardan por animación, cuadro, dirección y resolución. Cambiar zoom o inclinación no desplaza esos retoques.
5. En **Exportación**, reproduce las ocho vistas y pulsa cualquiera para ampliarla. Vuelve a pulsar para ver todas. Comprueba el número de direcciones de salida, la transparencia y la distribución. **Vista previa y exportación** genera la hoja real en una carpeta temporal. Al confirmar, elige una carpeta y espera el aviso de finalización. El programa crea una subcarpeta fechada con el PNG, el JSON y, si lo seleccionaste, los fotogramas individuales.
6. Guarda el proyecto con **Cmd+S**. Para conservar un ejemplo sin cambios, usa **Guardar como**.

## Controles

- Botón derecho o Alt y arrastre para orbitar. Rueda o desplazamiento del trackpad para zoom. F centra la selección. El cubo cambia entre frente, lateral y arriba. Reencuadrar recupera la cámara inicial.
- V selecciona. G mueve. R gira. S escala. I o K fija una pose. Tab alterna selección y vértices. Cmd+K abre la búsqueda. Cmd+Z y Cmd+Mayús+Z recorren un historial de hasta 120 cambios.
- El árbol permite buscar, renombrar con doble clic, ocultar, bloquear, arrastrar sobre otra pieza y agrupar desde el menú contextual. Mayús permite seleccionar varias piezas para aplicar color o guardar poses. El manipulador actúa sobre la pieza principal.
- Haz doble clic en una pista para alternar una clave. Arrastra los rombos para moverlos. Mayús añade rombos a la selección. Con la pista enfocada usa Cmd+C, Cmd+V, D para duplicar un cuadro adelante o Delete para eliminar. Al mover claves sobre otras se sustituyen las de destino.
- En Modelado se edita la base o se desplaza la pista completa si ya tiene claves. Con la grabación desactivada se actualizan las claves existentes y los cambios fuera de una clave desplazan toda la pista. Elige Animación y activa **Grabar poses** para crear claves independientes.
- El modo avanzado añade edición de vértices, aristas y triángulos por proximidad, precisión numérica, parentesco, controles de cámara, colores, curva de interpolación e IK. El control de curvas afecta a todas las pistas del proyecto.
- Haz doble clic en un color para modificarlo. El contorno tiene su propio selector de color. Se pueden guardar paletas completas como variantes, generar tonos y extraer colores frecuentes de imágenes o importar archivos GPL de GIMP.

## Alcance y limitaciones

El rig utiliza cadenas de hasta doce huesos, con un límite angular global por articulación. La resolución iterativa puede dejar distancia al objetivo si está fuera de alcance. Los cilindros son una representación gráfica. Los pesos se guardan por índice de vértice. Después de cambiar la topología vuelve a asignarlos. La importación de modelos no importa rigs ni animaciones externas.

El renderizador de CPU usa triángulos y profundidad. El visor 3D muestra el material con la textura pintada y sin cuantización ni contorno. El filtro usa resolución cuadrada de 32 a 512 píxeles, cámara ortográfica compartida y una paleta común. El tamaño máximo de la hoja es de 64 millones de píxeles. Las filas predeterminadas son direcciones desde el giro inicial, con pasos de 360° divididos por la cantidad de vistas. La brújula muestra siempre ocho ángulos cardinales. El origen del JSON es el centro de la celda y las coordenadas parten de la esquina superior izquierda.

Quedan pendientes edición de islas UV, dimensiones rectangulares, estabilización temporal adaptativa, curvas por canal, agrupación de subconjuntos dentro de una paleta, ejecución por GPU y distribución independiente. Las pruebas automatizadas sin pantalla no cubren cada gesto, cada formato de Assimp ni un monitor Retina físico.

## Compilación y comprobaciones

Se necesitan CMake 3.21+, compilador C++20, Qt 6 Widgets, Concurrent, Test y Assimp. Se enlaza Assimp directamente porque su configuración CMake local referenciaba un SDK retirado.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 3
ctest --test-dir build --output-on-failure
open build/PixelStudio.app
```

- Walk recorre la interfaz, clips, poses, historial, pintura, recarga de proyectos y exportación de hojas transparentes y opacas en dos distribuciones.
- Geometry comprueba el castor, cinco movimientos, guardado, lectura, importación OBJ y una hoja de ocho direcciones sin cuadros vacíos ni bordes cortados en Walk.
- Handles envía eventos de ratón al visor para seleccionar la cabeza y arrastrar los controles de movimiento, rotación y escala.

Qt Base 6.11.1 ofrece LGPL-3.0 según la fórmula local. Assimp incluye la licencia BSD de tres cláusulas y avisos en ASSIMP-LICENSE.txt. Antes de redistribuir binarios revisa las obligaciones de las bibliotecas de destino.

- History simula eventos de teclado y arrastre en la ventana Qt. Compara la escena después de mover la cabeza, rotar un brazo, escalar la cola, recorrer tres operaciones en ambos sentidos, recuperar una pieza con hijos y revertir una clave. También verifica cancelación, clic sin movimiento y descarte de la rama de rehacer.

- Rig verifica el movimiento del rig, el hombro, la cola, los pesos, las poses, el historial mediante teclado, la reproducción y la exportación tras volver a abrir el proyecto.

- SpriteLooks prueba los botones de estilo y la compatibilidad con proyectos anteriores. Compara los 128 fotogramas exportados de Bosque y Tierra con el render de cada vista y verifica la transparencia, el contorno, la paleta y las coordenadas de textura entre 32 y 512 píxeles.

- Illustration verifica los seis estilos, el guardado, los cuatro ángulos, los retoques, la restauración y la coincidencia de los 384 fotogramas con las seis hojas exportadas. También prueba una esfera sin nombres de anatomía.
