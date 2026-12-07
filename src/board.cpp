#include "board.hpp"

#include <array>
#include <queue>
#include <stdexcept>

namespace relay {

Board::Board(const Level& level)
    : level_(level),
      rows_(static_cast<int>(level.terrain.size())),
      cols_(level.terrain.empty() ? 0 : static_cast<int>(level.terrain.front().size())) {
    if (rows_ == 0 || cols_ == 0) throw std::invalid_argument("level terrain is empty");
    for (const std::string& row : level.terrain) {
        if (static_cast<int>(row.size()) != cols_) {
            throw std::invalid_argument("level terrain rows differ in length");
        }
    }

    tiles_.reserve(static_cast<size_t>(rows_) * cols_);
    for (const std::string& row : level.terrain) {
        for (char symbol : row) {
            tiles_.push_back(symbol == '#' ? Terrain::Wall : Terrain::Floor);
        }
    }

    const auto mark = [this](Cell cell, Terrain terrain) {
        if (!inBounds(cell) || isWall(cell)) {
            throw std::invalid_argument("objective " + cellName(cell) + " is not on a floor tile");
        }
        tiles_[static_cast<size_t>(cell.row) * cols_ + cell.col] = terrain;
    };
    mark(level.plate, Terrain::Plate);
    mark(level.gate, Terrain::Gate);
    mark(level.switchTile, Terrain::Switch);
    mark(level.core, Terrain::Core);
    mark(level.exit, Terrain::Exit);
    mark(level.cartParking, Terrain::Parking);
}

bool Board::inBounds(Cell cell) const {
    return cell.row >= 0 && cell.row < rows_ && cell.col >= 0 && cell.col < cols_;
}

bool Board::isWall(Cell cell) const {
    return terrainAt(cell) == Terrain::Wall;
}

Terrain Board::terrainAt(Cell cell) const {
    if (!inBounds(cell)) return Terrain::Wall;
    return tiles_[static_cast<size_t>(cell.row) * cols_ + cell.col];
}

std::optional<std::vector<Cell>> findPath(
    const Board& board, Cell start, Cell goal, PathOptions options) {
    const auto blocked = [&](Cell cell) {
        return board.isWall(cell) || (options.blockGate && cell == board.level().gate);
    };
    if (!board.inBounds(start) || !board.inBounds(goal) || blocked(goal)) return std::nullopt;
    if (start == goal) return std::vector<Cell>{};

    const int cols = board.cols();
    const auto index = [cols](Cell cell) { return static_cast<size_t>(cell.row) * cols + cell.col; };
    const size_t cellCount = static_cast<size_t>(board.rows()) * cols;
    std::vector<bool> visited(cellCount, false);
    std::vector<Cell> parent(cellCount, Cell{-1, -1});

    // Up, right, down, left.
    constexpr std::array<Cell, 4> directions{{{-1, 0}, {0, 1}, {1, 0}, {0, -1}}};

    std::queue<Cell> frontier;
    frontier.push(start);
    visited[index(start)] = true;
    bool found = false;
    while (!frontier.empty() && !found) {
        const Cell current = frontier.front();
        frontier.pop();
        for (Cell step : directions) {
            const Cell next{current.row + step.row, current.col + step.col};
            if (!board.inBounds(next) || visited[index(next)] || blocked(next)) continue;
            visited[index(next)] = true;
            parent[index(next)] = current;
            if (next == goal) {
                found = true;
                break;
            }
            frontier.push(next);
        }
    }
    if (!found) return std::nullopt;

    std::vector<Cell> route;
    for (Cell cell = goal; !(cell == start); cell = parent[index(cell)]) {
        route.push_back(cell);
    }
    return std::vector<Cell>(route.rbegin(), route.rend());
}

std::string cellName(Cell cell) {
    return std::string(1, static_cast<char>('A' + cell.col)) + std::to_string(cell.row + 1);
}

} // namespace relay
