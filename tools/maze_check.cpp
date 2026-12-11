// Task 5: carve a seeded maze with iterative DFS and verify its counts.
// Usage: maze_check [seed]   (asks for the seed when none is given)
#include <iostream>
#include <random>
#include <string>

#include "maze.hpp"

using namespace std;

using namespace relay;

namespace {

int failures = 0;

void check(const string& name, bool condition) {
    if (!condition) ++failures;
    cout << (condition ? "[PASS] " : "[FAIL] ") << name << '\n';
}

void printMaze(const Maze& maze) {
    cout << "    ";
    for (int col = 0; col < mazeSize; ++col) cout << col << ' ';
    cout << '\n';
    for (int row = 0; row < mazeSize; ++row) {
        cout << "  " << row << ' ';
        for (char tile : maze.terrain[row]) cout << tile << ' ';
        cout << '\n';
    }
}

bool borderIntact(const Maze& maze) {
    for (int i = 0; i < mazeSize; ++i) {
        if (maze.terrain[0][i] != '#' || maze.terrain[mazeSize - 1][i] != '#' || maze.terrain[i][0] != '#' ||
            maze.terrain[i][mazeSize - 1] != '#') {
            return false;
        }
    }
    return true;
}

} // namespace

int main(int argc, char** argv) {
    unsigned long seed = 0;
    try {
        if (argc > 1) {
            seed = stoul(argv[1]);
        } else {
            cout << "Enter a seed: ";
            string text;
            getline(cin, text);
            seed = stoul(text);
        }
    } catch (const exception&) {
        cerr << "The seed must be a non-negative whole number.\n";
        return 2;
    }

    mt19937 rng(static_cast<mt19937::result_type>(seed));
    const Maze maze = carveMaze(rng);

    cout << "Seed " << seed << ", 7 x 7 maze ('#' wall, '.' floor):\n";
    printMaze(maze);
    cout << "\nVisited rooms:     " << maze.visitedRooms << " (expected " << mazeRooms << ")\n"
              << "Carved passages:   " << maze.carvedPassages << " (expected " << mazePassages << ")\n"
              << "Reachable floor:   " << maze.reachableFloor << " (expected " << mazeFloorTiles << ")\n\n";

    check("9 visited rooms, 8 carved passages, 17 floor tiles reachable by BFS", mazeIsValid(maze));
    check("outer border is intact", borderIntact(maze));

    mt19937 again(static_cast<mt19937::result_type>(seed));
    check("same seed generates an identical layout", carveMaze(again).terrain == maze.terrain);

    // One engine reused across attempts, as the generator does: every maze must still be valid.
    mt19937 shared(static_cast<mt19937::result_type>(seed));
    bool allValid = true;
    for (int attempt = 0; attempt < 1000; ++attempt) {
        const Maze next = carveMaze(shared);
        allValid = allValid && mazeIsValid(next) && borderIntact(next);
    }
    check("1000 further mazes from the same engine are all valid", allValid);

    cout << '\n' << (failures == 0 ? "All Task 5 checks passed." : "Some checks FAILED.") << '\n';
    return failures == 0 ? 0 : 1;
}
