#include "generator.hpp"

#include <optional>
#include <random>

#include "maze.hpp"
#include "simulation.hpp"

namespace relay {

namespace {

// Farthest reached tile; ties go to the smallest row, then the smallest column.
Cell farthestTile(const GridSearch& search) {
    Cell best{-1, -1};
    int bestDistance = -1;
    for (Cell cell : search.reachedCells()) { // row-major, so the first maximum wins ties
        if (search.distanceTo(cell) > bestDistance) {
            bestDistance = search.distanceTo(cell);
            best = cell;
        }
    }
    return best;
}

std::vector<Command> asMoves(const std::vector<Cell>& route) {
    return std::vector<Command>(route.begin(), route.end());
}

} // namespace

GenerationResult generateLevel(unsigned seed, bool forceReject) {
    GenerationResult result;
    result.seed = seed;
    std::mt19937 rng(seed); // One engine, reused across every attempt.

    // A separate simulation for replay trials, so the player's board is untouched.
    std::optional<Simulation> trial;
    ReplayHooks hooks;
    hooks.start = [&trial](const Level& level, const Plans& plans) {
        trial.emplace(level);
        trial->start(plans);
    };
    hooks.step = [&trial]() {
        trial->stepTick();
        switch (trial->outcome()) {
        case Outcome::Won: return ReplayResult::Delivered;
        case Outcome::Failed: return ReplayResult::Failed;
        default: return ReplayResult::Running;
        }
    };

    int attempt = 0;
    const auto reject = [&](const std::string& why) {
        result.log.push_back("Attempt " + std::to_string(attempt) + ": " + why);
    };

    while (attempt < maxGenerationAttempts) {
        ++attempt;
        const Maze maze = carveMaze(rng);
        if (!mazeIsValid(maze)) {
            reject("maze failed the 9 / 8 / 17 check");
            continue;
        }

        // Runner in a random room; the farthest tile from it is a dead end.
        std::vector<Cell> rooms;
        for (int row = 1; row < mazeSize; row += 2) {
            for (int col = 1; col < mazeSize; col += 2) rooms.push_back(Cell{row, col});
        }
        std::uniform_int_distribution<size_t> pickRoom(0, rooms.size() - 1);
        const Cell runner = rooms[pickRoom(rng)];
        const GridSearch fromRunner = searchGrid(maze.terrain, runner);
        std::vector<Cell> route = fromRunner.routeTo(farthestTile(fromRunner)); // includes the start

        // The dead end parks the cart; the tile before it is the exit.
        const Cell parking = route.back();
        route.pop_back();
        const int moves = static_cast<int>(route.size()) - 1;
        if (moves < 4) {
            reject("Runner route is " + std::to_string(moves) + " moves, shorter than 4");
            continue;
        }
        const Cell exit = route.back();
        const Cell gate = route[static_cast<size_t>(moves / 2)];
        const Cell core = route[static_cast<size_t>(moves / 2 + 1)];

        const GridSearch gateBlocked = searchGrid(maze.terrain, runner, gate);
        if (gateBlocked.reached(core)) {
            reject("core is reachable with the gate closed");
            continue;
        }

        const std::vector<SupportPlacement> placements = supportPlacements(gateBlocked.reachedCells(), route);
        if (placements.empty()) {
            reject("fewer than four free tiles for the support robots");
            continue;
        }

        bool accepted = false;
        bool firstPlacement = true;
        for (const SupportPlacement& place : placements) {
            if (!firstPlacement) {
                if (attempt >= maxGenerationAttempts) break;
                ++attempt; // Each further placement tried counts as one attempt.
            }
            firstPlacement = false;

            const Level level{maze.terrain, place.engineer, place.scout, runner, place.plate, gate,
                              place.switchTile, core, exit, parking};
            const GridSearch engineerSearch = searchGrid(maze.terrain, place.engineer, gate);
            const GridSearch scoutSearch = searchGrid(maze.terrain, place.scout, gate);
            if (!engineerSearch.reached(place.plate) || !scoutSearch.reached(place.switchTile)) {
                reject("a support robot cannot reach its objective with the gate closed");
                continue;
            }

            // Direct routes exclude each robot's start tile.
            std::vector<Cell> toPlate = engineerSearch.routeTo(place.plate);
            std::vector<Cell> toSwitch = scoutSearch.routeTo(place.switchTile);
            const Plans direct{asMoves({toPlate.begin() + 1, toPlate.end()}),
                               asMoves({toSwitch.begin() + 1, toSwitch.end()}),
                               asMoves({route.begin() + 1, route.end()})};

            const std::optional<WinningReplay> replay = validateReplay(level, direct, hooks);
            if (!replay || forceReject) {
                reject(forceReject ? "replay rejected (forced)" : "no Scout delay delivers by tick 12");
                continue;
            }

            result.success = true;
            result.attempt = attempt;
            result.level = level;
            result.plans = replay->plans;
            result.deliveryTick = replay->deliveryTick;
            result.message = "Seed " + std::to_string(seed) + " accepted on attempt " + std::to_string(attempt) +
                             ", delivery on tick " + std::to_string(replay->deliveryTick);
            accepted = true;
            break;
        }
        if (accepted) return result;
    }

    result.success = false;
    result.attempt = attempt;
    result.level = trainingLevel();
    result.message = "Generation failed after " + std::to_string(maxGenerationAttempts) +
                     " attempts for seed " + std::to_string(seed) + ". Loading the fixed map instead.";
    return result;
}

} // namespace relay
