# Task 4 - Fixed mission traces

Full console output: [task4_trace_output.txt](task4_trace_output.txt), produced by `build\Debug\mission_trace.exe`.

## 1. Successful plan

| Robot | Commands |
|---|---|
| Engineer | B2 -> Wait -> Wait -> A2 |
| Scout | B4 |
| Runner | B3 -> C3 -> D3 -> E3 |

| Tick | Predicted | Observed in trace |
|---|---|---|
| 1 | Engineer opens gate at B2, Scout freezes cart at E4, Runner to B3 | Same |
| 2 | Engineer waits, cart stays at E4, Runner enters gate at C3 | Same |
| 3 | Engineer waits, cart stays, Runner collects core at D3 | Same |
| 4 | Engineer returns to A2 (gate closes), Runner delivers at E3 | Same, result Won on tick 4 |

## 2. Broken plan (both Engineer waits removed)

Engineer: B2 -> A2. Scout and Runner unchanged.

- **Prediction:** first blocked tick is **tick 2**, and **Move C3** stays at the front of the Runner's queue (blocked by the closed gate).
- **Observed:** `Tick 2 | Runner at B3 | C3 blocked by closed gate | Move retained`. The Runner retries C3 every tick, the Engineer's queue is empty at A2, so the gate never reopens and the run fails after tick 12.

## 3. Repaired plan (fewest Engineer waits)

The trace program searches 0, 1, 2, ... inserted waits. Zero waits never wins; the smallest number that wins is **one wait**:

- `B2 -> Wait -> A2` (used for the repaired trace, wins on tick 4)
- `Wait -> B2 -> A2` (also wins on tick 4)

### Why a shorter plan fails

The gate is open only while the Engineer stands on the plate, and each tick the Engineer acts before the Runner. With no waits, the Engineer is on B2 only at the end of tick 1. On tick 2 it leaves B2 first, closing the gate, and only then does the Runner try to enter C3, so the move is blocked. The Runner needs the gate open at its turn on tick 2, which means the Engineer must still be on the plate during tick 2: that takes one Wait.

A second Wait is not needed. On tick 3 the Engineer may leave and close the gate, because a robot already inside a closed gate may leave: the Runner steps from C3 to D3 regardless. So the original plan's two waits are one more than necessary, and one wait is the minimum.

## 4. Additional checks

Each starts from the successful plan.

| Change | Expected | Observed |
|---|---|---|
| Clear the Scout plan | Moving cart blocks E3 on tick 4; Runner retries and wins on tick 5 | `Tick 4 \| Runner at D3 \| E3 blocked by cart`, Won on tick 5 |
| Delay the Scout by one tick | Switch freezes the cart on E3; no delivery before the deadline | Cart frozen at E3 on tick 2, Runner blocked from tick 4, Failed after tick 12 |
| Append waypoint C2 | Wall destination rejected; existing commands intact | Rejected; Runner plan still B3 -> C3 -> D3 -> E3 |
| Reset and repeat | Both runs produce the same events and outcome | Identical traces, both Won on tick 4 |
