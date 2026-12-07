#pragma once

#include <optional>
#include <random>
#include <string>
#include <vector>

#include "relay_support.hpp"

namespace relay {

inline constexpr int mazeSize = 7;
inline constexpr int mazeRooms = 9;
inline constexpr int mazePassages = 8;
inline constexpr int mazeFloorTiles = mazeRooms + mazePassages; // 17

struct Maze {
    std::vector<std::string> terrain; // '#' wall, '.' floor
    int visitedRooms = 0;
    int carvedPassages = 0;
    int reachableFloor = 0; // Floor tiles BFS reaches from room (1, 1).
};

// Carves a 7 x 7 maze with iterative (stack-based) randomized DFS.
// The caller owns the generator so one seeded engine serves every attempt.
Maze carveMaze(std::mt19937& rng);

// True when the maze has 9 visited rooms, 8 passages and 17 reachable floor tiles.
bool mazeIsValid(const Maze& maze);

// BFS distances over a terrain grid, exploring up, right, down, left.
// -1 marks a wall, the blocked cell, or a tile BFS cannot reach.
struct GridSearch {
    int rows = 0;
    int cols = 0;
    std::vector<int> distance;
    std::vector<Cell> parent;

    bool reached(Cell cell) const;
    int distanceTo(Cell cell) const;
    // Route from the search start to goal, including both ends.
    std::vector<Cell> routeTo(Cell goal) const;
    // Every reached tile, in row-major order.
    std::vector<Cell> reachedCells() const;
};

GridSearch searchGrid(const std::vector<std::string>& terrain, Cell start,
                      std::optional<Cell> blocked = std::nullopt);

} // namespace relay
