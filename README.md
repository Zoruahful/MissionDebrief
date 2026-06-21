# Mission Debrief Pipeline

Mission Debrief Pipeline is a UE 5.8 C++ gameplay systems demo planned around after-action review, event log processing, and report-style mission feedback. It is the third portfolio project in the mission systems series.

- **Status:** Project shell created
- **Engine:** Unreal Engine 5.8
- **Language:** C++
- **Focus:** Mission event processing, debrief UI, runtime reporting, reusable plugin integration

## Goal

This project will turn scenario runtime events into a readable debrief experience. The intended demo is a compact review station where the player/operator can inspect objective progress, warnings, timing, and final outcome data from a mission run.

## Planned Demo Flow

1. Start or load a short mission event sequence.
2. Review completed objectives on a timeline.
3. Inspect warnings and notable runtime events.
4. Generate a final debrief summary.
5. Reset or replay the review sequence.

## Engineering Direction

- **Runtime event intake:** Consume mission runtime event data from `MissionScenarioRuntime`.
- **Debrief state model:** Convert raw events into objective status, warning counts, elapsed time, and final outcome.
- **Review UI:** Present a readable after-action panel instead of only in-world markers.
- **Report generation:** Show a structured completion summary suitable for diagnostics, training, or gameplay review.
- **Standalone host project:** Keep this as its own UE project while reusing the shared plugin.

## Project Structure

| Path | Purpose |
| --- | --- |
| `MissionDebrief.uproject` | UE 5.8 host project. |
| `Source/MissionDebrief` | Host project C++ module. |
| `Plugins/MissionScenarioRuntime/Source/MissionScenarioRuntime` | Reusable mission runtime plugin. |
| `Config` | Project, input, map, and packaged-window defaults. |

## How to Run

Requirements:

- Unreal Engine 5.8
- Visual Studio 2022 with C++ game development tools
- Git LFS enabled before cloning

Open:

```text
MissionDebrief.uproject
```

Build target:

```powershell
& 'Path\To\UE_5.8\Engine\Build\BatchFiles\Build.bat' MissionDebriefEditor Win64 Development 'Path\To\MissionDebrief\MissionDebrief.uproject' -WaitMutex -FromMsBuild
```

## Scope

This repository starts as a clean standalone host project. The first implementation slice should create the playable debrief review scene and connect it to mission runtime event data.
