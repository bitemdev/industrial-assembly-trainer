# industrial-assembly-trainer

Desktop assembly training sim in Unreal Engine 5.8 (C++). The trainee assembles a small motor in a fixed order. Time, errors and score are shown and saved as JSON.

## Architecture

Source lives in `AssemblyTrainer/Source/AssemblyTrainer`.

| Class | Responsibility |
|---|---|
| `AAssemblyGameMode` | Session flow (Start, Running, Results), score, restart. Spawns the component tray if the level has none. |
| `UAssemblyProcedureSubsystem` | Loads the procedure table. Owns the current step, errors and timing. |
| `AssemblyValidation` | Pure placement rules, no world access. |
| `AAssemblyStation` | Holds the sockets and submits placements. Only the current step's socket answers cursor traces. |
| `UAssemblySocketComponent` | One placement target (3 cm radius), identified by `SocketId`. |
| `AAssemblyPart` | A part. Mesh, scale and mass come from its `DT_Components` row. |
| `AComponentTray` | Adopts the parts at start and returns rejected or cancelled ones. |
| `AAssemblyPlayerController` | Runtime Enhanced Input (no input assets) and mouse grab. |
| `AAssemblyHUD` | Canvas HUD: start screen, step prompt, error flash, results. |
| `SessionMetrics` | Writes the session JSON. |

Placement results:

| Result | When |
|---|---|
| `Ok` | The current step's part in its socket. |
| `WrongOrder` | A part and socket pair that belongs to a later step. |
| `WrongPart` | Another part in the active socket, or a part the procedure never uses. |
| `WrongPosition` | Any other socket mismatch. |

Only the current step's part can be picked up. Releasing it outside every socket returns it to the tray without recording an error.

Score: `100 - 5 * errors - 0.5 * seconds over each step's MaxSeconds`, clamped to 0..100.

## Content required

The repository holds code, config and CSV sources. It does not hold the map, meshes or data tables, so a fresh clone needs them:

| Asset | Content |
|---|---|
| `/Game/Meshes/DT_Components` | Data Table with row struct `AssemblyPartRow`, imported from `AssemblyTrainer/Data/parts.csv`. |
| `/Game/Meshes/SM_*` | Meshes named in the `MeshPath` column. |
| `/Game/Data/DT_Procedure_Motor` | Data Table with row struct `ProcedureStepRow`, imported from `AssemblyTrainer/Data/procedure_motor.csv`. |
| `/Game/Maps/Trainer` | Level with one `AssemblyStation`, a `PlayerStart` facing it, and eight `AssemblyPart` actors. |

For each `AssemblyPart`, set `Part Row` to `DT_Components` and a row name: one each of `motor_housing`, `shaft`, `gasket`, `cover`, and four of `bolt`. Place them away from the station; where they start is their tray position. No Blueprint subclass, `ComponentTray` actor or game mode setting is needed.

## Run in the Editor

Requires UE 5.8 and the Visual Studio C++ build tools.

1. Build from the repository root:

```powershell
& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" AssemblyTrainerEditor Win64 Development "-project=$PWD\AssemblyTrainer\AssemblyTrainer.uproject" -waitmutex
```

2. Open `AssemblyTrainer/AssemblyTrainer.uproject` and press Play.

| Input | Action |
|---|---|
| Left mouse or E | Start the session. Hold on a part to drag it, release to place it. |
| Esc | Put the held part back. In the Editor, Play in Standalone, because Esc stops Play In Editor. |
| R | Restart. |

## Run as a packaged build

Package from the repository root (or use Platforms > Windows > Package Project in the Editor):

```powershell
& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$PWD\AssemblyTrainer\AssemblyTrainer.uproject" -platform=Win64 -clientconfig=Development -build -cook -stage -pak -archive "-archivedirectory=$PWD\AssemblyTrainer\Saved\Packaged"
```

Then run `AssemblyTrainer\Saved\Packaged\Windows\AssemblyTrainer.exe`. The game starts in `/Game/Maps/Trainer`. Packaging has not been verified yet.

## Procedure table format

Row struct `ProcedureStepRow`. CSV source: `AssemblyTrainer/Data/procedure_motor.csv`.

| Column | Type | Meaning |
|---|---|---|
| `---` | name | Row name, e.g. `step_01`. |
| `StepIndex` | int | Order, 1..N without gaps or duplicates, otherwise the whole table is rejected. |
| `PartId` | name | Row name in `DT_Components`. |
| `TargetSocketId` | name | `SocketId` of a socket on the station. |
| `MaxSeconds` | float | Time allowed before the overtime penalty. |
| `InstructionText` | text | Prompt shown on the HUD. |

```csv
---,StepIndex,PartId,TargetSocketId,MaxSeconds,InstructionText
step_01,1,motor_housing,socket_housing,60,Place the motor housing on the station.
step_02,2,shaft,socket_shaft,60,Insert the shaft into the housing.
```

## Adding a procedure

`DT_Procedure_Motor` is the reference example.

1. Copy `procedure_motor.csv` and edit the steps.
2. Import it into `/Game/Data` as a Data Table with row struct `ProcedureStepRow`.
3. Select it in `AssemblyTrainer/Config/DefaultGame.ini` (the default is `DT_Procedure_Motor`):

```ini
[/Script/AssemblyTrainer.AssemblyProcedureSubsystem]
ProcedureTable=/Game/Data/DT_Procedure_Pump.DT_Procedure_Pump
```

4. For new parts, add rows to `DT_Components` and place an `AssemblyPart` for every step that uses one.
5. For new socket ids, add `AssemblySocket` components to the station and set `SocketId`, or add them in `AssemblyStation.cpp`. Existing ids: `socket_housing`, `socket_shaft`, `socket_gasket`, `socket_cover`, `socket_bolt_01` to `socket_bolt_04`.

## Metrics schema

A finished session is written to `Saved/Metrics/session_<yyyyMMdd-HHmmss>.json` (UTC start time). Full definition: [docs/metrics-schema.md](docs/metrics-schema.md).

| Field | Type | Meaning |
|---|---|---|
| `SessionId` | string | Random GUID. |
| `StartedUtc` | string | ISO 8601 UTC start time. |
| `TotalSeconds` | number | Start to last accepted placement. |
| `Score` | number | 0 to 100. |
| `Steps[]` | array | `StepIndex`, `Errors`, `Seconds` per completed step. |
| `Errors[]` | array | `StepIndex`, `Type` (`WrongPart`, `WrongPosition`, `WrongOrder`), `Timestamp`. |

## Sample session

`docs/sample_session.json` is pending a run.

## VR status

Not implemented. The project has desktop mouse and keyboard input only: no VR pawn, motion controller input or OpenXR setup. Nothing has been tested on a headset.
