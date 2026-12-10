# Task 10 - Playtest both levels

## Playtest

- **Tester:** Mahad Mukhtar (self-test; no outside tester available)
- **Date:** 10 December 2026

Steps the tester followed:

1. Started on the fixed map with the broken plan (**Broken plan** button: Engineer B2 -> A2, no waits).
2. Pressed **Run**. The failed move was spotted on tick 2: the Runner stopped at B3, C3 was framed red with "BLOCKED: closed gate", and the top line read "Tick 2 | Runner at B3 | C3 blocked by closed gate | Move retained".
3. Pressed **Reset**, edited the Engineer plan (Clear plan, then B2, Wait, A2).
4. Pressed **Run** again. Result: mission complete, core delivered on tick 4.

**Observation (what helped or confused them):** The red frame on C3 with the "BLOCKED: closed gate" label, plus the message line at the top, made the failed move easy to find at tick 2. After Reset the plans were kept, so only the Engineer's plan needed editing instead of rebuilding all three. Editing is locked while a run is in progress and only works after pressing Reset, which the window explains with "Press Reset to edit the plan."

## Demonstrations

| Demonstration | What was done | Result |
|---|---|---|
| Pause and step | Paused at tick 1 for 5 seconds, then pressed Step once | Tick stayed at 1, then became 2 |
| Compare two runs | Ran the reference plan (Engineer B2 -> Wait -> A2, Scout B4, Runner B3 -> C3 -> D3 -> E3) in `mission_trace.exe` and stepped through the same plan in the window | Positions, queue fronts and outcome matched tick by tick; both won on tick 4 |
| Change map size | Generated seed 2026, selected the Runner, planned a route to B6 near the edge | The highlighted route ended on B6 and matched the clicks |
| Repeat a seed | Seed 2026, pressed Replay plan and Run, then Reset and Run again | Same outcome on tick 7 both times |

## Screenshots for the report

- [x] Generated mission win (seed 2026, delivered on tick 7)
- [ ] Any extra screenshots from the demonstrations: none taken
