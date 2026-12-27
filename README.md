# industrial-assembly-trainer

Desktop assembly training sim in Unreal Engine 5.8 (C++). The trainee assembles a small motor in a fixed order. Time, errors and score are shown and saved as JSON.

**Download:** [Windows build](https://github.com/bitemdev/industrial-assembly-trainer/releases/latest). Unzip and run `AssemblyTrainer.exe` (Windows 10 or 11 64-bit, DirectX 12). The downloaded build saves session files under `%LOCALAPPDATA%\AssemblyTrainer\Saved\Metrics`.

Two modes are chosen on the start screen:

| Mode | During the session | At the end |
|---|---|---|
| Training | Step prompt, progress, time, error count, pulsing target highlight, arrow, snapping and immediate error feedback. | Score, time, errors and per-step table. |
| Exam | Progress and time only. | Score, time, errors and per-step table. |

The interface shows no control hints; the keys are listed under [Run in the Editor](#run-in-the-editor).

## Architecture

Source lives in `AssemblyTrainer/Source/AssemblyTrainer`.

| Class | Responsibility |
|---|---|
| `AAssemblyGameMode` | Session flow (Start, Running, Results), score, restart and return to the menu. Builds the scene before play starts. |
| `AssemblySceneSetup` | Spawns what the level lacks: station, parts, tray, workshop set, lights and camera. |
| `AssemblyMaterials` | Runtime material instances of `BasicShapeMaterial` and `M_Ghost`. |
| `UAssemblyProcedureSubsystem` | Loads the procedure table. Owns the mode, current step, errors, timing and pause. |
| `AssemblyValidation` | Pure placement rules, no world access. |
| `AAssemblyStation` | Creates the sockets named by the procedure table and submits placements. In Training, shows a pulsing ghost of the expected part in the current step's socket and snaps that part to it. |
| `UAssemblySocketComponent` | One placement target (6 cm radius, measured horizontally), identified by `SocketId`. |
| `AAssemblyPart` | A part. Mesh, scale and mass come from its `DT_Components` row. |
| `AComponentTray` | Adopts the parts at start, returns rejected or cancelled ones and names its slots. |
| `AAssemblyPlayerController` | Runtime Enhanced Input (no input assets), mouse grab and hover, menu actions. |
| `AAssemblyHUD`, `SAssemblyScreens` | Slate interface built in C++: start, HUD, pause, results, slot labels and target arrow. Styles are in `AssemblyUIStyle.h`. |
| `SessionMetrics` | Writes the session JSON. |

### Placing parts

Any waiting part can be picked up at any step. Placed parts stay where they are.

| Release | Outcome |
|---|---|
| On the part's own tray spot, or a click without dragging | Cancelled, no error. |
| Over a socket | Judged as in the table below. |
| Anywhere else | `WrongPosition`. |

| Result | When |
|---|---|
| `Ok` | The current step's part over its socket. |
| `WrongOrder` | A part and socket pair that belongs to a later step. |
| `WrongPart` | Another part over the active socket. |
| `WrongPosition` | Any other socket mismatch, or away from every socket. |

A part that is not accepted returns to the tray. While dragging, a part slides over whatever is under the cursor, and only its horizontal position counts.

In Training, the current step's part snaps into place while still held once it is within 10 cm of its target, and releasing confirms it. Other parts never snap, and nothing snaps in Exam.

Score: `100 - 5 * errors - 0.5 * seconds over each step's MaxSeconds`, clamped to 0..100.

## Content

A fresh clone holds everything the project needs to run; no asset has to be imported or created.

| Asset in `AssemblyTrainer/Content` | Content |
|---|---|
| `Data/DT_Procedure_Motor` | Procedure table. CSV source: `AssemblyTrainer/Data/procedure_motor.csv`. |
| `Data/DT_Components` | Parts table. CSV source: `AssemblyTrainer/Data/parts.csv`. |
| `Meshes/SM_*` | Part meshes and their FBX sources. |
| `Art/FBX` | Imported material of the housing mesh and its FBX source. |
| `Materials/M_Ghost` | Translucent highlight. Every other surface is an instance of the engine's `BasicShapeMaterial`. |
| `Maps/TrainingRoom` | Empty level. |

The map needs no actors. At startup the game spawns the station, one part per procedure step, the component tray, a workshop set, lights and a camera. An actor already placed in the level is used instead of spawning another one, and a level with static meshes of its own gets no workshop set.

## Run in the Editor

Requires UE 5.8 and the Visual Studio C++ build tools.

1. Build from the repository root:

```powershell
& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" AssemblyTrainerEditor Win64 Development "-project=$PWD\AssemblyTrainer\AssemblyTrainer.uproject" -waitmutex
```

2. Open `AssemblyTrainer/AssemblyTrainer.uproject` and press Play.

| Input | Action |
|---|---|
| 1, 2 | Start Training or Exam (or click the button). |
| Left mouse or E | Hold on a part to drag it, release to place it. |
| Esc or P | Put the held part back, otherwise pause or resume. Esc stops Play In Editor, so use P there. |
| R | Start over, from the pause and results screens. |
| M | Main menu, from the pause and results screens. |

## Run as a packaged build

Package from the repository root (or use Platforms > Windows > Package Project in the Editor):

```powershell
& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$PWD\AssemblyTrainer\AssemblyTrainer.uproject" -platform=Win64 -clientconfig=Development -build -cook -stage -pak -archive "-archivedirectory=$PWD\AssemblyTrainer\Saved\Packaged"
```

Then run `AssemblyTrainer\Saved\Packaged\Windows\AssemblyTrainer.exe`. The game starts in `/Game/Maps/TrainingRoom`. Session files are written under `AssemblyTrainer\Saved\Metrics` inside the build folder.

## Procedure table format

Row struct `ProcedureStepRow`. CSV source: `AssemblyTrainer/Data/procedure_motor.csv`.

| Column | Type | Meaning |
|---|---|---|
| `---` | name | Row name, e.g. `step_01`. |
| `StepIndex` | int | Order, 1..N without gaps or duplicates, otherwise the whole table is rejected. |
| `PartId` | name | Row name in `DT_Components`. |
| `TargetSocketId` | name | Name of the placement target. Any name; the station creates it. |
| `SocketLocation` | vector | Base of the placed part in cm, relative to the station: X away from the camera, Y right, Z up from the bench. Rows sharing a `TargetSocketId` use the first one. |
| `MaxSeconds` | float | Time allowed before the overtime penalty. |
| `InstructionText` | text | Prompt shown on the HUD. |

```csv
---,StepIndex,PartId,TargetSocketId,SocketLocation,MaxSeconds,InstructionText
step_01,1,motor_housing,socket_housing,"(X=0,Y=0,Z=0)",60,Place the motor housing on the station.
step_02,2,shaft,socket_shaft,"(X=0,Y=0,Z=0)",60,Insert the shaft into the housing.
```

## Parts table format

Row struct `AssemblyPartRow`, one row per kind of part. CSV source: `AssemblyTrainer/Data/parts.csv`.

| Column | Type | Meaning |
|---|---|---|
| `---` | name | Row name, the `PartId` used by procedures. |
| `PartId` | name | Same as the row name. |
| `DisplayName` | text | Caption in the tray. |
| `MassKg` | float | Mass of the part. |
| `TrayOrder` | int | Order in which parts claim tray compartments. |
| `MeshPath` | asset path | Static mesh. Its pivot must be centred. |
| `MeshScale` | vector | Scale applied to the mesh. |

## Adding a procedure

A procedure is data only; `DT_Procedure_Motor` is the reference example. No code changes are needed.

1. Copy `procedure_motor.csv` and edit the steps.
2. Import it into `/Game/Data` as a Data Table with row struct `ProcedureStepRow`.
3. Select it in `AssemblyTrainer/Config/DefaultGame.ini` (the default is `DT_Procedure_Motor`), then package again for a build:

```ini
[/Script/AssemblyTrainer.AssemblyProcedureSubsystem]
ProcedureTable=/Game/Data/DT_Procedure_Pump.DT_Procedure_Pump
```

4. For new parts, import their meshes into `/Game/Meshes` and add rows to `DT_Components`.

A Development build that already contains several tables can also switch between them from the command line (PowerShell):

```powershell
.\AssemblyTrainer.exe "-ini:Game:[/Script/AssemblyTrainer.AssemblyProcedureSubsystem]:ProcedureTable=/Game/Data/DT_Procedure_Pump.DT_Procedure_Pump"
```

The log line `Procedure table '...': N steps.` confirms which table was loaded.

Limits:

- The tray has three large compartments (two up to 40 x 24 cm, one up to 36 x 24 cm), one up to 20 x 10 cm and four up to 10 x 8 cm. Parts that fit none wait in a row behind the station.
- Each step spawns one part.
- Colours are listed by `PartId` in `AssemblyPart.cpp`; other parts are grey.

## Metrics schema

A finished session is written to `Saved/Metrics/session_<yyyyMMdd-HHmmss>.json` (UTC start time). Full definition: [docs/metrics-schema.md](docs/metrics-schema.md).

| Field | Type | Meaning |
|---|---|---|
| `SessionId` | string | Random GUID. |
| `StartedUtc` | string | ISO 8601 UTC start time. |
| `Mode` | string | `Training` or `Exam`. |
| `TotalSeconds` | number | Start to last accepted placement, without pauses. |
| `Score` | number | 0 to 100. |
| `Steps[]` | array | `StepIndex`, `Errors`, `Seconds` per completed step. |
| `Errors[]` | array | `StepIndex`, `Type` (`WrongPart`, `WrongPosition`, `WrongOrder`), `Timestamp`. |

## Sample session

[docs/sample_session.json](docs/sample_session.json) is a Training session with one `WrongOrder` error, recorded by the packaged build.

## VR status

Not implemented. The project has desktop mouse and keyboard input only: no VR pawn, motion controller input or OpenXR setup. Nothing has been tested on a headset.
