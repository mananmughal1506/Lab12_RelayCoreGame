// Task 6: generate a mission from a seed, place its objectives and verify a winning replay.
// Usage: generate_level [seed] [--force-reject]   (asks for the seed when none is given)
#include <iostream>
#include <string>

#include "generator.hpp"
#include "maze.hpp"
#include "simulation.hpp"

using namespace std;

using namespace relay;

namespace {

int failures = 0;

void check(const string& name, bool condition) {
    if (!condition) ++failures;
    cout << (condition ? "[PASS] " : "[FAIL] ") << name << '\n';
}

char symbolAt(const Level& level, Cell cell) {
    if (cell == level.engineer) return 'E';
    if (cell == level.scout) return 'S';
    if (cell == level.runner) return 'R';
    if (cell == level.plate) return 'P';
    if (cell == level.gate) return 'G';
    if (cell == level.switchTile) return 'W';
    if (cell == level.core) return 'C';
    if (cell == level.exit) return 'X';
    if (cell == level.cartParking) return 'K';
    return level.terrain[cell.row][cell.col];
}

void printLevel(const Level& level) {
    const int rows = static_cast<int>(level.terrain.size());
    const int cols = static_cast<int>(level.terrain.front().size());
    cout << "    ";
    for (int col = 0; col < cols; ++col) cout << static_cast<char>('A' + col) << ' ';
    cout << '\n';
    for (int row = 0; row < rows; ++row) {
        cout << "  " << row + 1 << ' ';
        for (int col = 0; col < cols; ++col) cout << symbolAt(level, Cell{row, col}) << ' ';
        cout << '\n';
    }
    cout << "  E Engineer  S Scout  R Runner  P plate  G gate  W switch  C core  X exit  K cart parking\n";
}

string planText(const vector<Command>& list) {
    string text;
    for (const Command& command : list) text += (text.empty() ? "" : " -> ") + (command ? cellName(*command) : "Wait");
    return text.empty() ? "(stays)" : text;
}

bool sameLevel(const Level& a, const Level& b) {
    return a.terrain == b.terrain && a.engineer == b.engineer && a.scout == b.scout && a.runner == b.runner &&
           a.plate == b.plate && a.gate == b.gate && a.switchTile == b.switchTile && a.core == b.core &&
           a.exit == b.exit && a.cartParking == b.cartParking;
}

} // namespace

int main(int argc, char** argv) {
    unsigned seed = 0;
    bool forceReject = false;
    bool haveSeed = false;
    try {
        for (int i = 1; i < argc; ++i) {
            const string arg = argv[i];
            if (arg == "--force-reject") {
                forceReject = true;
            } else {
                seed = static_cast<unsigned>(stoul(arg));
                haveSeed = true;
            }
        }
        if (!haveSeed) {
            cout << "Enter a seed: ";
            string text;
            getline(cin, text);
            seed = static_cast<unsigned>(stoul(text));
        }
    } catch (const exception&) {
        cerr << "The seed must be a non-negative whole number.\n";
        return 2;
    }

    if (forceReject) {
        cout << "==== Forced rejection: every replay is rejected ====\n";
        const GenerationResult result = generateLevel(seed, true);
        cout << "Last rejected attempts:\n";
        for (size_t i = result.log.size() >= 3 ? result.log.size() - 3 : 0; i < result.log.size(); ++i) {
            cout << "  " << result.log[i] << '\n';
        }
        cout << result.message << "\n\nFixed map loaded:\n";
        printLevel(result.level);
        Simulation sim(result.level);
        sim.start(trainingPlan());
        while (!sim.finished()) sim.stepTick();
        cout << '\n';
        check("generation reports failure after 100 attempts",
              !result.success && result.attempt == maxGenerationAttempts);
        check("the fixed map is loaded and still runs (reference plan wins on tick 4)",
              sameLevel(result.level, trainingLevel()) && sim.outcome() == Outcome::Won && sim.tick() == 4);
        cout << '\n' << (failures == 0 ? "Fallback branch works." : "Some checks FAILED.") << '\n';
        return failures == 0 ? 0 : 1;
    }

    const GenerationResult result = generateLevel(seed);
    cout << "Seed: " << result.seed << "\nAccepted attempt: " << result.attempt << '\n';
    for (const string& line : result.log) cout << "  rejected: " << line << '\n';
    if (!result.success) {
        cout << result.message << '\n';
        return 1;
    }

    const Level& level = result.level;
    cout << '\n';
    printLevel(level);

    const GridSearch fromRunner = searchGrid(level.terrain, level.runner);
    const vector<Cell> route = fromRunner.routeTo(level.exit);
    const int moves = static_cast<int>(route.size()) - 1;
    cout << "\nRunner route (" << moves << " moves): ";
    for (size_t i = 0; i < route.size(); ++i) cout << (i ? " -> " : "") << cellName(route[i]);
    cout << "\nGate at index " << moves / 2 << " (" << cellName(level.gate) << "), core at index "
              << moves / 2 + 1 << " (" << cellName(level.core) << ")\n";

    cout << "\nWinning replay plans:\n";
    cout << "  Engineer: " << planText(result.plans.engineer) << '\n';
    cout << "  Scout:    " << planText(result.plans.scout) << '\n';
    cout << "  Runner:   " << planText(result.plans.runner) << "\n\nReplay trace:\n";

    Simulation sim(level);
    sim.start(result.plans);
    while (!sim.finished()) cout << formatReport(sim.stepTick());
    cout << '\n' << result.message << "\n\n";

    const GridSearch gateBlocked = searchGrid(level.terrain, level.runner, level.gate);
    check("Runner route is at least 4 moves", moves >= 4);
    check("cart parking is a dead end next to the exit",
          searchGrid(level.terrain, level.cartParking).distanceTo(level.exit) == 1);
    check("core is unreachable with the gate closed", !gateBlocked.reached(level.core));
    check("Engineer reaches the plate and Scout reaches the switch with the gate closed",
          searchGrid(level.terrain, level.engineer, level.gate).reached(level.plate) &&
              searchGrid(level.terrain, level.scout, level.gate).reached(level.switchTile));
    check("replay delivers by tick 12", sim.outcome() == Outcome::Won && sim.tick() <= tickLimit &&
                                            sim.tick() == result.deliveryTick);
    const GenerationResult again = generateLevel(seed);
    check("same seed gives the identical layout and attempt number",
          again.success && sameLevel(again.level, level) && again.attempt == result.attempt);

    cout << '\n' << (failures == 0 ? "All Task 6 checks passed." : "Some checks FAILED.") << '\n';
    return failures == 0 ? 0 : 1;
}
