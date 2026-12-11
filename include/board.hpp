#pragma once

#include <optional>
#include <string>
#include <vector>

#include "relay_support.hpp"

using namespace std;

namespace relay {

enum class Terrain { Wall, Floor, Plate, Gate, Switch, Core, Exit, Parking };

// Fixed tiles only. Robots and the cart move over this layer, so a plate,
// switch or exit stays visible after something leaves it.
class Board {
public:
    explicit Board(const Level& level);

    int rows() const { return rows_; }
    int cols() const { return cols_; }
    const Level& level() const { return level_; }

    bool inBounds(Cell cell) const;
    bool isWall(Cell cell) const;
    Terrain terrainAt(Cell cell) const;

private:
    Level level_;
    int rows_;
    int cols_;
    vector<Terrain> tiles_;
};

struct PathOptions {
    // Planning treats the gate as passable. Level generation blocks it to
    // check that the core cannot be reached without the Engineer.
    bool blockGate = false;
};

// BFS from start to goal, exploring up, right, down, left. The route omits
// the start tile, so start == goal gives an empty route (zero moves).
// Returns nullopt for a wall, an out-of-bounds goal or an unreachable goal.
optional<vector<Cell>> findPath(
    const Board& board, Cell start, Cell goal, PathOptions options = {});

// Manual notation: column letter then one-based row, so Cell{2, 0} is "A3".
string cellName(Cell cell);

} // namespace relay
