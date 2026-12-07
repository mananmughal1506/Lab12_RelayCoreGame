#include "maze.hpp"

#include <array>
#include <queue>
#include <stack>

namespace relay {

namespace {

constexpr std::array<Cell, 4> directions{{{-1, 0}, {0, 1}, {1, 0}, {0, -1}}}; // up, right, down, left

bool isRoom(Cell cell) {
    // Rooms sit on odd rows and columns strictly inside the border.
    return cell.row >= 1 && cell.row <= mazeSize - 2 && cell.col >= 1 && cell.col <= mazeSize - 2 &&
           cell.row % 2 == 1 && cell.col % 2 == 1;
}

} // namespace

Maze carveMaze(std::mt19937& rng) {
    Maze maze;
    maze.terrain.assign(mazeSize, std::string(mazeSize, '#'));
    std::vector<std::vector<bool>> visited(mazeSize, std::vector<bool>(mazeSize, false));

    const auto carve = [&maze](Cell cell) { maze.terrain[cell.row][cell.col] = '.'; };

    const Cell first{1, 1};
    carve(first);
    visited[first.row][first.col] = true;
    maze.visitedRooms = 1;
    std::stack<Cell> stack;
    stack.push(first);

    while (!stack.empty()) {
        const Cell current = stack.top();
        std::vector<Cell> candidates;
        for (Cell step : directions) {
            const Cell next{current.row + 2 * step.row, current.col + 2 * step.col};
            if (isRoom(next) && !visited[next.row][next.col]) candidates.push_back(next);
        }
        if (candidates.empty()) {
            stack.pop();
            continue;
        }
        std::uniform_int_distribution<size_t> pick(0, candidates.size() - 1);
        const Cell next = candidates[pick(rng)];
        carve(Cell{(current.row + next.row) / 2, (current.col + next.col) / 2}); // the wall between
        carve(next);
        visited[next.row][next.col] = true;
        ++maze.visitedRooms;
        ++maze.carvedPassages;
        stack.push(next);
    }

    maze.reachableFloor = static_cast<int>(searchGrid(maze.terrain, first).reachedCells().size());
    return maze;
}

bool mazeIsValid(const Maze& maze) {
    return maze.visitedRooms == mazeRooms && maze.carvedPassages == mazePassages &&
           maze.reachableFloor == mazeFloorTiles;
}

bool GridSearch::reached(Cell cell) const {
    return distanceTo(cell) >= 0;
}

int GridSearch::distanceTo(Cell cell) const {
    if (cell.row < 0 || cell.row >= rows || cell.col < 0 || cell.col >= cols) return -1;
    return distance[static_cast<size_t>(cell.row) * cols + cell.col];
}

std::vector<Cell> GridSearch::routeTo(Cell goal) const {
    if (!reached(goal)) return {};
    std::vector<Cell> route;
    for (Cell cell = goal; cell.row >= 0; cell = parent[static_cast<size_t>(cell.row) * cols + cell.col]) {
        route.push_back(cell);
    }
    return std::vector<Cell>(route.rbegin(), route.rend());
}

std::vector<Cell> GridSearch::reachedCells() const {
    std::vector<Cell> cells;
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            if (reached(Cell{row, col})) cells.push_back(Cell{row, col});
        }
    }
    return cells;
}

GridSearch searchGrid(const std::vector<std::string>& terrain, Cell start, std::optional<Cell> blocked) {
    GridSearch search;
    search.rows = static_cast<int>(terrain.size());
    search.cols = search.rows == 0 ? 0 : static_cast<int>(terrain.front().size());
    const size_t cellCount = static_cast<size_t>(search.rows) * search.cols;
    search.distance.assign(cellCount, -1);
    search.parent.assign(cellCount, Cell{-1, -1});

    const auto open = [&](Cell cell) {
        return cell.row >= 0 && cell.row < search.rows && cell.col >= 0 && cell.col < search.cols &&
               terrain[cell.row][cell.col] != '#' && !(blocked && cell == *blocked);
    };
    const auto index = [&](Cell cell) { return static_cast<size_t>(cell.row) * search.cols + cell.col; };
    if (!open(start)) return search;

    std::queue<Cell> frontier;
    frontier.push(start);
    search.distance[index(start)] = 0;
    while (!frontier.empty()) {
        const Cell current = frontier.front();
        frontier.pop();
        for (Cell step : directions) {
            const Cell next{current.row + step.row, current.col + step.col};
            if (!open(next) || search.distance[index(next)] >= 0) continue;
            search.distance[index(next)] = search.distance[index(current)] + 1;
            search.parent[index(next)] = current;
            frontier.push(next);
        }
    }
    return search;
}

} // namespace relay
