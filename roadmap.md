# Roadmap: Industrial Assembly Trainer (UE5, desktop core, VR optional)

No es oneshot seguro: el repo solo tiene README vacío. Faltan el proyecto UE5, los assets (binarios) y varios pasos que solo se hacen en el Editor.

Convenciones: Unreal 5.x (la última estable en el Launcher). Lógica en C++; procedimientos en Data Tables importadas desde CSV. Unidades: metros en Blender, 1 uu = 1 cm en Unreal (el FBX se importa en cm).

Cada paso indica: Agente (archivos), Editor (solo Editor), Modelo.

---

## Paso 0. Modelos Blender (tú)

Hasta que lleguen, usa primitivas con estas medidas (metros, Z arriba, origen en la base central salvo indicado):

| Pieza | Malla | Medidas (m) | Masa (kg) | Origen |
|---|---|---|---|---|
| Carcasa (motor_housing) | Caja | 0.20 x 0.15 x 0.10 | 2.00 | Base central |
| Eje (shaft) | Cilindro | Ø 0.02 x 0.12 | 0.50 | Base central |
| Tapa (cover) | Caja | 0.14 x 0.14 x 0.01 | 0.40 | Centro inferior |
| Junta (gasket) | Caja | 0.14 x 0.14 x 0.002 | 0.02 | Centro inferior |
| Perno x4 (bolt_01..04) | Cilindro | Ø 0.006 x 0.02 | 0.02 | Base central |

Blender paso a paso (cuando modeles):
1. Scene > Units: Metric, Unit Scale 1.0, Length Meters.
2. Modela a escala real, una pieza por archivo.
3. Origen: Object > Set Origin > Origin to 3D cursor, con el cursor en la base central (Shift+S).
4. Aplica escalas: Ctrl+A > All Transforms.
5. File > Export > FBX (.fbx): Scale 1.00, Apply Scalings: FBX Units Scale, Forward -Y, Up Z, Apply Transform activado, Mesh only, sin cámaras ni luces.
6. Nombra los archivos igual que la columna "Pieza" en minúsculas (motor_housing.fbx, bolt_01.fbx...).
7. Carpeta: Content/Import/ (fuera del repo de código hasta que se importen).

Agente: ninguno. Editor: ninguno. Modelo: no aplica.
TEST NOW: abre un FBX en Blender y confirma que mide 0.20 m (Dimensions) y que el origen está en la base.

---

## Paso 1. Crear proyecto UE5

Editor: File > New Project > Games > Blank, C++, Desktop, Starting Content off. Nombre AssemblyTrainer, dentro del repo. Compila el módulo.
Agente: .gitignore para UE (Binaries, Intermediate, Saved, DerivedDataCache) si falta.
Modelo: Haiku 5.5, reasoning low.
TEST NOW: el proyecto abre sin errores y compila el módulo C++ vacío.

## Paso 2. Enhanced Input y mapeo de escritorio

Agente: clase de controlador de jugador en C++ con un método por acción (Interact, Cancel, Restart). Sin lógica de juego.
Editor: crea IA_Interact (bool), IA_Cancel (bool), IA_Restart (bool) y IMC_Desktop con ratón (click izquierdo), E, Esc, R. Asigna el IMC en el controlador.
Modelo: Sonnet 5.5, reasoning medium.
TEST NOW: en Play, pulsa E, Esc y R y ve los logs de cada acción.

## Paso 3. Placeholders y Data Table de piezas

Agente: CSV parts.csv (columnas: PartId, DisplayName, MassKg, TrayOrder). Struct FAssemblyPartRow con esas columnas. Clase AAssemblyPart (StaticMesh, masa, estado: InTray/Held/Placed).
Editor: importa parts.csv a DataTable con FAssemblyPartRow. Importa primitivas o FBX del paso 0 y crea BP_AssemblyPart (BP de AAssemblyPart con malla asignada).
Modelo: Sonnet 5.5, reasoning medium.
TEST NOW: el DataTable tiene 5 filas y cada BP_AssemblyPart muestra la malla con la masa correcta.

## Paso 4. Procedimiento como Data Table

Agente: procedure_motor.csv (columnas: StepIndex, PartId, TargetSocketId, MaxSeconds, InstructionText). Struct FProcedureStepRow. Clase AAssemblyProcedureSubsystem (UGameInstanceSubsystem) que carga la tabla y expone el paso actual.
Editor: importa procedure_motor.csv a DataTable DT_ProcedureMotor con FProcedureStepRow. Asigna la tabla en el subsistema (BP o propiedad por defecto).
Modelo: Opus 5.5, reasoning high (define el formato que usa todo lo demás).
TEST NOW: log al inicio de Play muestra "Step 1 of 6: ..." y cambiar la CSV y reimportar cambia el texto sin tocar código.

## Paso 5. Estación de montaje y validación

Agente: AAssemblyStation (un socket por paso, esfera de detección). Lógica pura en C++: ValidatePlacement(part, step) devuelve Ok, WrongPart, WrongPosition, WrongOrder. Los errores se registran en una lista de sesión.
Editor: coloca BP_AssemblyStation en el nivel. Ajusta el radio del socket y su posición relativa a la carcasa.
Modelo: Opus 5.5, reasoning high.
TEST NOW: pon el eje antes que la carcasa y observa WrongOrder en el log; pon la tapa en otro socket y observa WrongPosition.

## Paso 6. Bloqueo secuencial

Agente: el subsistema avanza al siguiente paso solo con Ok. Cuando se completa el último, dispara OnProcedureComplete.
Editor: ninguno.
Modelo: Sonnet 5.5, reasoning medium.
TEST NOW: no se puede colocar el paso 2 hasta completar el paso 1.

## Paso 7. Bandeja y recogida

Agente: AComponentTray con la lista de PartIds. Agarre desde el ratón (trazo a la pieza, la sigue, suelta).
Editor: coloca BP_ComponentTray y las piezas. Mesh y colisiones de la bandeja con Simple Collision.
Modelo: Sonnet 5.5, reasoning medium.
TEST NOW: solo se puede agarrar la pieza del paso actual; soltar fuera de estación la devuelve a la bandeja.

## Paso 8. Feedback visual: resalte, flecha y prompt

Agente: el subsistema marca el socket objetivo (CustomDepth stencil) y expone la dirección a la flecha. El texto sale de InstructionText.
Editor: crea el material de contorno (post-process o outline material), la flecha (malla o Widget) y el widget UMG de prompt. Asigna en el HUD. Son binarios: no fiable sin Editor.
Modelo: Sonnet 5.5, reasoning medium.
TEST NOW: el socket del paso actual brilla y la flecha apunta a él; el prompt muestra el texto del paso.

## Paso 9. Log de errores y HUD de tiempo

Agente: contador de tiempo de sesión y errores por paso, expuestos al HUD.
Editor: añade el contador al widget de prompt.
Modelo: Sonnet 5.5, reasoning low.
TEST NOW: el tiempo corre desde el inicio y el contador de errores sube al fallar.

## Paso 10. Pantalla de resultados y reinicio

Agente: cálculo de puntuación (base 100 menos penalización por error y por tiempo sobre MaxSeconds). Estado de sesión: Start, Running, Results.
Editor: widget de resultados (tiempo, errores por paso, puntuación) y botones Restart y Quit. Solo menú de start, restart y results.
Modelo: Sonnet 5.5, reasoning medium.
TEST NOW: al completar, aparece Results con tiempo, errores y score; R reinicia la sesión.

## Paso 11. Exportación de métricas JSON

Agente: SessionMetrics.h/.cpp con schema fijo (SessionId, StartedUtc, TotalSeconds, Score, Steps[{StepIndex, Errors, Seconds}], Errors[{StepIndex, Type, Timestamp}]). Escribe en Saved/Metrics/session_<fecha>.json con FJsonObject. Documenta el schema en docs/metrics-schema.md.
Editor: ninguno.
Modelo: Opus 5.5, reasoning medium (contrato de datos).
TEST NOW: tras una sesión aparece el JSON y coincide con docs/metrics-schema.md.

## Paso 12. Sesión completa en menos de 15 min

Editor: prueba de sesión completa con tiempos reales; ajusta MaxSeconds en el CSV si hace falta.
Agente: ninguno salvo ajustes de CSV.
Modelo: Haiku 5.5, reasoning low.
TEST NOW: completa la sesión de principio a fin en menos de 15 minutos y el JSON se genera.

## Paso 13. Build Windows (escritorio)

Editor: Platforms > Windows > Packaging > Package Project. Esto no es fiable desde el agente: necesita Editor y UAT locales. Si falla, el error queda en el log de UAT.
Agente: ninguno.
Modelo: no aplica.
TEST NOW: el .exe arranca desde Packaged/ y completa una sesión.

## Paso 14. README y sample JSON

Agente: README con arquitectura, formato de procedimiento (CSV y struct), cómo añadir un procedimiento nuevo, schema de métricas, estado VR. Guarda samples/session_sample.json de una sesión real.
Editor: ninguno.
Modelo: Haiku 5.5, reasoning low.
TEST NOW: un tercero añade un procedimiento de prueba solo editando CSV y reimportando.

## Paso 15. VR opcional (no probado, 1 día máx.)

Agente: capa de entrada XR en C++ (grab y place con motion controllers) reutilizando las funciones de validación del paso 5. Sin rediseño.
Editor: activa OpenXR y el plugin XR Interaction del VR Template; configura los mapeos de mando; prueba solo en Play con simulador si hay alguno. En el README: "VR implementado, no probado en hardware". Lo que habría que verificar en hardware: agarre, precisión de colocación en socket, comodidad y perfil de rendimiento.
Modelo: Opus 5.5, reasoning high.
TEST NOW: en Play sin headset, el modo VR no rompe el escritorio; con headset (cuando lo tengas) se verifica lo listado en el README.

---

Notas de riesgo:
- Multiplayer: no aplica.
- Save compatibility: no aplica (solo métricas JSON; el schema se versiona en docs/metrics-schema.md).
- Rendimiento: el CustomDepth y el post-process pueden costar en VR; medir en el paso 8 y 15.
- Determinismo: validación en C++ sin dependencia de frame; el timer usa tiempo de sesión, no Tick por frame.
- Lo que no es fiable sin Editor: pasos 1, 2, 3 (BP y DataTable import), 5 (colocación), 7, 8, 10, 13, 15.
