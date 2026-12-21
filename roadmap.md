# Roadmap: Industrial Assembly Trainer (UE5)

No es oneshot: Data Tables, materiales, FBX, mapa y GameMode requieren el Editor.
Motor: Unreal Engine 5, última versión estable instalada (no LTS).
Lógica en C++. Procedimiento en Data Table importada desde CSV.
Unidades: UE usa cm (1 uu = 1 cm). Medidas en m abajo, convertir ×100 en UE.
El agente, si no tiene UE instalado, no compila ni prueba: compilas tú (Ctrl+Alt+F11, Live Coding) tras cada paso C++.

## Decisiones (tomadas)
- Componentes: Housing, Shaft, Gasket, Cover, Bolt×4 (5 tipos, 8 piezas).
- Masas (solo HUD, ficticias): Housing 2.5 kg, Shaft 0.4 kg, Gasket 0.02 kg, Cover 0.8 kg, Bolt 0.01 kg.
- Tray en HUD 2D (menos riesgo sin Editor). Colocar = clic en el ghost del paso activo.
- Sin física ni tolerancia: posición correcta = slot correcto.
- Score = max(0, 100 − 5 × errores).
- VR va al final y es opcional.

## Procedimiento (cm, origen = centro de bounding box, Z arriba, mesa en Z=0)
| Paso | Componente | Centro del slot (cm) | Dimensiones (m) |
|---|---|---|---|
| 1 | Housing | (0, 0, 6) | 0.30 × 0.20 × 0.12 |
| 2 | Gasket | (0, 0, 12.5) | 0.28 × 0.18 × 0.01 |
| 3 | Shaft | (0, 0, 8) | cilindro Ø0.02 × 0.16 |
| 4 | Cover | (0, 0, 14) | 0.30 × 0.20 × 0.02 |
| 5 | Bolt | (12, 7, 16.5) | cilindro Ø0.012 × 0.03 |
| 6 | Bolt | (−12, 7, 16.5) | igual |
| 7 | Bolt | (−12, −7, 16.5) | igual |
| 8 | Bolt | (12, −7, 16.5) | igual |

Reglas de error (solo al escoger pieza y al colocar):
- Pick pieza = paso activo → en mano.
- Pick pieza de paso posterior → WrongOrder.
- Pick cualquier otra pieza → WrongPart.
- Con pieza en mano, clic en ghost activo → éxito, avanza.
- Con pieza en mano, clic en otro punto del workbench → WrongPosition (la pieza sigue en mano).
- Pieza y ghost sin colisión salvo el ghost activo (caja Visibility = bounds + 1 cm).

## Datos (CSV → Data Table)
DT_Components (Name = ComponentId; row struct FTableRowBase):
| Name | DisplayName | MeshPath | MeshScale | MassKg | TrayCount |
|---|---|---|---|---|---|
| Housing | Housing | /Engine/BasicShapes/Cube.Cube | (X=0.3,Y=0.2,Z=0.12) | 2.5 | 1 |
| Gasket | Gasket | /Engine/BasicShapes/Cube.Cube | (X=0.28,Y=0.18,Z=0.01) | 0.02 | 1 |
| Shaft | Shaft | /Engine/BasicShapes/Cylinder.Cylinder | (X=0.02,Y=0.02,Z=0.16) | 0.4 | 1 |
| Cover | Cover | /Engine/BasicShapes/Cube.Cube | (X=0.3,Y=0.2,Z=0.02) | 0.8 | 1 |
| Bolt | Bolt | /Engine/BasicShapes/Cylinder.Cylinder | (X=0.012,Y=0.012,Z=0.03) | 0.01 | 4 |

DT_Procedure_MotorHousing (Name = Step1…Step8; row struct FTableRowBase):
Columns: StepIndex, ComponentId, SlotLocation (FVector, cm), PromptText.
Filas: Step1 Housing (0,0,6); Step2 Gasket (0,0,12.5); Step3 Shaft (0,0,8); Step4 Cover (0,0,14); Step5 Bolt (12,7,16.5); Step6 Bolt (−12,7,16.5); Step7 Bolt (−12,−7,16.5); Step8 Bolt (12,−7,16.5). PromptText: frase corta por paso.

Cambiar a FBX después: solo editar MeshPath y MeshScale (1,1,1) en DT_Components. Sin código.

## Blender (tú): FBX por objeto
General: Blender 4.x. Scene Properties > Units: Metric, Unit Scale 1.0 (sin atajo). 1 unidad = 1 m.
Origen = centro del bounding box. Cubo y cilindro por defecto ya lo cumplen. No muevas vértices.
Atajos: Shift+A añadir · N panel (Item > Dimensions) · F9 ajustar última operación · F2 renombrar · Ctrl+A aplicar · Ctrl+N archivo nuevo.

1. Ctrl+N, borra la escena si hay algo.
2. Shift+A > Mesh > Cube (o Cylinder).
   - Cubo: N > Item > Dimensions X/Y/Z en metros (ver tabla).
   - Cilindro: F9 tras crearlo → Radius = Ø/2, Depth = altura (Shaft r 0.01 h 0.16; Bolt r 0.006 h 0.03). Vértices: 16 para Shaft y Bolt.
3. Ctrl+A > All Transforms.
4. F2 → nombre: Housing, Gasket, Shaft, Cover, Bolt.
5. File > Export > FBX (.fbx). Include: Selected Objects ✓. Transform: Scale 1.00, Apply Scalings: FBX All, Forward −Z, Up Y. Geometry: Apply Modifiers ✓, Apply Unit ✓.
6. Guardar como Art/FBX/SM_<Nombre>.fbx: SM_Housing, SM_Gasket, SM_Shaft, SM_Cover, SM_Bolt (Bolt se usa 4 veces).
7. Opcional: agujeros con Boolean. No obligatorio.

## Pasos

### P0 · Setup (tú, Editor)
- Editor: New Project → Games → Blank → C++ → sin Starter Content. Nombre: AssemblyTrainer.
- Editor: Edit > Plugins: Enhanced Input activo. Project Settings > Input: Default Player Input Class = EnhancedPlayerInput; Default Input Component = EnhancedInputComponent.
- Modelo: ninguno (manual).
- TEST NOW: Play arranca sin errores en Output Log.

### P1 · Tipos y datos
- Agente: Build.cs (Json, JsonUtilities, EnhancedInput). FComponentRow (ComponentId FName, DisplayName FText, MeshPath TSoftObjectPtr<UStaticMesh>, MeshScale FVector, MassKg float, TrayCount int32) y FStepRow (StepIndex int32, ComponentId FName, SlotLocation FVector, PromptText FText), ambos FTableRowBase. Data/DT_Components.csv y Data/DT_Procedure_MotorHousing.csv con las tablas de arriba.
- Editor: Content/Data: crear DataTable por cada struct; abrir y Import (CSV) con cada CSV.
- Modelo: Haiku 5.5 · medium.
- TEST NOW: DT_Components = 5 filas, DT_Procedure = 8 filas, sin warnings de importación.

### P2 · Lógica pura (sin actores)
- Agente: FProcedureRunner (C++ puro): paso activo, pieza en mano, contadores por paso y tipo, lista de errores con tiempo, reglas de error de arriba. Sin dependencias de UE salvo FPlatformTime.
- Editor: compilar.
- Modelo: Opus 5.5 · high (las reglas son el núcleo).
- TEST NOW: compila sin errores ni warnings.

### P3 · Escena y ghost (material en Editor primero)
- Editor: /Game/Materials/M_Ghost: Blend Mode Translucent. Base Color = Vector "Color". Emissive = Color × Scalar "Glow". Opacity = Scalar "Alpha". Guardar.
- Editor: mapa vacío /Game/Maps/Trainer. Project Settings > Maps & Modes > Default GameMode = AssemblyGameMode (tras P3).
- Agente: AssemblyGameMode: carga DT por ConstructorHelpers (/Game/Data/...). Mesa (cubo 120×80×2 cm en Z=−1). Cámara fija. Ghost por paso con MID de M_Ghost (Alpha 0.15; paso activo Alpha 0.5 y Glow pulsando). Colisión solo en el ghost activo. Flecha (cono /Engine/BasicShapes/Cone) encima del ghost activo, con bobbing.
- Modelo: Sonnet 5.5 · high.
- TEST NOW: Play muestra mesa, ghost 1 pulsando y flecha encima.

### P4 · Input, tray y colocación
- Agente: AssemblyPlayerController. Enhanced Input en runtime (UInputAction + UInputMappingContext creados en C++, sin .uasset): LMB, Enter, R. Tray 2D en HUD con TrayCount restante. Pick y Place según reglas. Al colocar: pieza real sin colisión, ghost verde y se oculta, siguiente ghost activo. Tras el último paso → Completed.
- Editor: si el mapping runtime no responde, crear IA_Click (bool) e IMC_Trainer (LMB) en Content/Input.
- Modelo: Opus 5.5 · high (API Enhanced Input en runtime).
- TEST NOW: pick Housing → clic en ghost 1 → pieza aparece y el ghost 2 se activa.

### P5 · Feedback y pantallas
- Agente: AssemblyHUD: texto de paso (PromptText), flash rojo 1 s en error, pantalla de inicio (Enter o clic), pantalla de resultados (tiempo total, errores por paso, score).
- Modelo: Sonnet 5.5 · medium.
- TEST NOW: pick Gasket en paso 1 → flash rojo; completar todo → pantalla de resultados.

### P6 · Métricas y reinicio
- Agente: UMetricsExporter (FJsonObject) escribe Saved/Metrics/session_<GUID>.json según el schema. Al completar: completed=true. R con sesión en curso: exporta completed=false y reinicia.
- Schema: schemaVersion 1, sessionId, procedureId "MotorHousing", startedUtc, endedUtc, completed, totalTimeSeconds, totalErrors, score, steps[{index, componentId, timeSeconds, wrongPart, wrongPosition, wrongOrder}], errors[{tSeconds, step, type, componentId}].
- Modelo: Sonnet 5.5 · high (schema exacto).
- TEST NOW: sesión completa → JSON en Saved/Metrics con las claves del schema y totalErrors = errores mostrados.

### P7 · Validación desktop (tú)
- Editor: Play completo, 8 pasos, sin warnings en Output Log.
- Tú: 1 sesión completa, cronómetro < 15 min.
- TEST NOW: sesión completa sin errores en consola.

### P8 · FBX reales (tú + Editor)
- Tú: modelar y exportar según la sección Blender.
- Editor: importar a /Game/Meshes. Import Uniform Scale 1. En DT_Components: MeshPath → /Game/Meshes/SM_<Nombre>, MeshScale → (1,1,1). Reimport DT.
- Agente: nada (si cambian medidas, solo CSV).
- Modelo: Haiku 5.5 · low (solo CSV).
- TEST NOW: SM_Housing en Static Mesh Editor = 30 × 20 × 12 cm. Si da 3 cm, la escala del FBX está mal.

### P9 · Build Windows (Editor)
- Editor: Project Settings > Maps & Modes: Game Default Map = Trainer. Platforms > Windows > Package Project → Development.
- No fiable sin Editor. Requiere Visual Studio y Windows SDK.
- TEST NOW: el .exe arranca y completa una sesión.

### P10 · Muestra JSON y README
- Tú: una sesión en Editor. Copiar Saved/Metrics/session_*.json → docs/sample_session.json.
- Agente: README.md: arquitectura (clases y responsabilidades), cómo correr (Editor y .exe), formato de las dos DT y cómo añadir procedimiento, schema de métricas, estado VR.
- Modelo: Sonnet 5.5 · medium.
- TEST NOW: claves del README = claves de sample_session.json.

### P11 · VR (opcional, no probado en headset)
- Editor: Edit > Plugins: OpenXR y Motion Controller activos. Project Settings > XR Plugin > OpenXR habilitado.
- Agente: AXRPawn (cámara + 2 MotionController). Grip = pick, trigger = place con rayo. Tray en mundo: 5 pedestales desde DT_Components. Haptics con SetHapticsByValue en pick y place. GameMode elige pawn VR si hay HMD.
- Modelo: Opus 5.5 · high.
- TEST NOW (escritorio): Play sin HMD completa la sesión igual (regresión).
- README, estado VR: implementado, no probado en hardware. Verificar en headset: grip pick, trigger place, haptics, mano visible.
