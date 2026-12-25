# Session metrics schema

Version 2. Written by `SessionMetrics::Write` when a session reaches Results.
File: `Saved/Metrics/session_<yyyyMMdd-HHmmss>.json` (UTC start time of the session). Encoding: UTF-8 without BOM.

Any change to field names, types or meaning must bump the version above.

```json
{
  "SessionId": "3f2b8c1e-9d4a-4c7e-8a51-0b6d2e9f7a13",
  "StartedUtc": "2026-12-21T10:15:30.000Z",
  "Mode": "Training",
  "TotalSeconds": 312.4,
  "Score": 85,
  "Steps": [
    { "StepIndex": 1, "Errors": 0, "Seconds": 21.7 }
  ],
  "Errors": [
    { "StepIndex": 2, "Type": "WrongOrder", "Timestamp": "2026-12-21T10:16:02.113Z" }
  ]
}
```

| Field | Type | Meaning |
|---|---|---|
| `SessionId` | string | Random GUID, lowercase with hyphens. |
| `StartedUtc` | string | ISO 8601 UTC time the session started. |
| `Mode` | string | `Training` (guided, errors reported at once) or `Exam` (no guidance, errors reported at the end). |
| `TotalSeconds` | number | Seconds from start to the last accepted placement, without time spent paused. |
| `Score` | number | 0 to 100. Base score minus a penalty per error and per second over a step's `MaxSeconds`. |
| `Steps` | array | One entry per completed step, in step order. |
| `Steps[].StepIndex` | integer | `StepIndex` from the procedure table (1-based). |
| `Steps[].Errors` | integer | Rejected placements while this step was active. |
| `Steps[].Seconds` | number | Seconds this step was active. |
| `Errors` | array | Every rejected placement, in order. |
| `Errors[].StepIndex` | integer | Step that was active when the error happened. |
| `Errors[].Type` | string | `WrongPart`, `WrongPosition` or `WrongOrder`. |
| `Errors[].Timestamp` | string | ISO 8601 UTC time of the error. |
