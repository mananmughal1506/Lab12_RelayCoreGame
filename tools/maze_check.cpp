// Task 5: carve a seeded maze with iterative DFS and verify its counts.
// Usage: maze_check [seed]   (asks for the seed when none is given)
#include <iostream>
#include <random>
#include <string>

#include "maze.hpp"

using namespace relay;

namespace {

int failures = 0;

void check(const std::string& name, bool condition) {
    if (!condition) ++failures;
    std::cout << (condition ? "[PASS] " : "[FAIL] ") << name << '\n';
}

void printMaze(const Maze& maze) {
    std::cout << "    ";
    for (int col = 0; col < mazeSize; ++col) std::cout << col << ' ';
    std::cout << '\n';
    for (int row = 0; row < mazeSize; ++row) {
        std::cout << "  " << row << ' ';
        for (char tile : maze.terrain[row]) std::cout << tile << ' ';
        std::cout << '\n';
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
            seed = std::stoul(argv[1]);
        } else {
            std::cout << "Enter a seed: ";
            std::string text;
            std::getline(std::cin, text);
            seed = std::stoul(text);
        }
    } catch (const std::exception&) {
        std::cerr << "The seed must be a non-negative whole number.\n";
        return 2;
    }

    std::mt19937 rng(static_cast<std::mt19937::result_type>(seed));
    const Maze maze = carveMaze(rng);

    std::cout << "Seed " << seed << ", 7 x 7 maze ('#' wall, '.' floor):\n";
    printMaze(maze);
    std::cout << "\nVisited rooms:     " << maze.visitedRooms << " (expected " << mazeRooms << ")\n"
              << "Carved passages:   " << maze.carvedPassages << " (expected " << mazePassages << ")\n"
              << "Reachable floor:   " << maze.reachableFloor << " (expected " << mazeFloorTiles << ")\n\n";

    check("9 visited rooms, 8 carved passages, 17 floor tiles reachable by BFS", mazeIsValid(maze));
    check("outer border is intact", borderIntact(maze));

    std::mt19937 again(static_cast<std::mt19937::result_type>(seed));
    check("same seed generates an identical layout", carveMaze(again).terrain == maze.terrain);

    // One engine reused across attempts, as the generator does: every maze must still be valid.
    std::mt19937 shared(static_cast<std::mt19937::result_type>(seed));
    bool allValid = true;
    for (int attempt = 0; attempt < 1000; ++attempt) {
        const Maze next = carveMaze(shared);
        allValid = allValid && mazeIsValid(next) && borderIntact(next);
    }
    check("1000 further mazes from the same engine are all valid", allValid);

    std::cout << '\n' << (failures == 0 ? "All Task 5 checks passed." : "Some checks FAILED.") << '\n';
    return failures == 0 ? 0 : 1;
}
