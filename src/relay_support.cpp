#include "relay_support.hpp"

#include <algorithm>

using namespace std;

namespace relay {

Level trainingLevel() {
    return {
        {"#####", "..###", ".....", "..##.", "#####"},
        {1, 0}, {3, 0}, {2, 0}, // Engineer, Scout, Runner
        {1, 1}, {2, 2}, {3, 1}, // Plate, gate, switch
        {2, 3}, {2, 4}, {3, 4}  // Core, exit, parking
    };
}

Plans trainingPlan() {
    return {
        {Cell{1, 1}, nullopt, nullopt, Cell{1, 0}},
        {Cell{3, 1}},
        {Cell{2, 1}, Cell{2, 2}, Cell{2, 3}, Cell{2, 4}}
    };
}

vector<SupportPlacement> supportPlacements(
    const vector<Cell>& reachable, const vector<Cell>& runnerRoute) {
    vector<Cell> candidates;
    for (Cell cell : reachable) {
        if (find(runnerRoute.begin(), runnerRoute.end(), cell) == runnerRoute.end()) {
            candidates.push_back(cell);
        }
    }
    sort(candidates.begin(), candidates.end(), [](Cell a, Cell b) {
        return a.row == b.row ? a.col < b.col : a.row < b.row;
    });
    candidates.erase(unique(candidates.begin(), candidates.end()), candidates.end());

    vector<SupportPlacement> placements;
    for (Cell engineer : candidates) {
        for (Cell plate : candidates) {
            if (plate == engineer) continue;
            for (Cell scout : candidates) {
                if (scout == engineer || scout == plate) continue;
                for (Cell switchTile : candidates) {
                    if (switchTile == engineer || switchTile == plate || switchTile == scout) continue;
                    placements.push_back({engineer, plate, scout, switchTile});
                }
            }
        }
    }
    return placements;
}

optional<WinningReplay> validateReplay(
    const Level& level, const Plans& directRoutes, const ReplayHooks& replay) {
    for (int delay = 0; delay < tickLimit; ++delay) {
        Plans candidate = directRoutes;
        candidate.scout.insert(candidate.scout.begin(), delay, nullopt);
        replay.start(level, candidate);
        for (int tick = 1; tick <= tickLimit; ++tick) {
            const ReplayResult result = replay.step();
            if (result == ReplayResult::Delivered) return WinningReplay{candidate, tick};
            if (result == ReplayResult::Failed) break;
        }
    }
    return nullopt;
}

} // namespace relay
