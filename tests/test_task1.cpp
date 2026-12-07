// Task 1 checks: board representation and BFS routing.
#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include "board.hpp"

using namespace relay;

namespace {

int failures = 0;

std::string describe(const std::optional<std::vector<Cell>>& route) {
    if (!route) return "rejected";
    if (route->empty()) return "(no moves)";
    std::string text;
    for (Cell cell : *route) text += (text.empty() ? "" : ", ") + cellName(cell);
    return text;
}

void expectRoute(const std::string& name, const std::optional<std::vector<Cell>>& actual,
                 const std::string& expected) {
    const std::string got = describe(actual);
    const bool pass = got == expected;
    if (!pass) ++failures;
    std::cout << (pass ? "[PASS] " : "[FAIL] ") << name << ": " << got;
    if (!pass) std::cout << " (expected " << expected << ")";
    std::cout << '\n';
}

void expectTrue(const std::string& name, bool condition) {
    if (!condition) ++failures;
    std::cout << (condition ? "[PASS] " : "[FAIL] ") << name << '\n';
}

Cell at(const std::string& name) {
    return Cell{std::stoi(name.substr(1)) - 1, name[0] - 'A'};
}

// A 7x7 board with one sealed room, to test map size and unreachable goals.
Level sevenBySeven() {
    return {
        {"#######", "#.....#", "#.###.#", "#.#.#.#", "#.###.#", "#.....#", "#######"},
        {1, 1}, {5, 1}, {1, 5},
        {1, 2}, {1, 3}, {5, 2},
        {5, 3}, {5, 5}, {5, 4}
    };
}

} // namespace

int main() {
    const Board training(trainingLevel());

    std::cout << "Board representation\n";
    expectTrue("training board is 5 x 5", training.rows() == 5 && training.cols() == 5);
    expectTrue("plate, gate, switch, core, exit stored as terrain",
               training.terrainAt(at("B2")) == Terrain::Plate &&
               training.terrainAt(at("C3")) == Terrain::Gate &&
               training.terrainAt(at("B4")) == Terrain::Switch &&
               training.terrainAt(at("D3")) == Terrain::Core &&
               training.terrainAt(at("E3")) == Terrain::Exit &&
               training.terrainAt(at("E4")) == Terrain::Parking);
    expectTrue("robot start tiles are plain floor",
               training.terrainAt(at("A2")) == Terrain::Floor &&
               training.terrainAt(at("A3")) == Terrain::Floor &&
               training.terrainAt(at("A4")) == Terrain::Floor);
    expectTrue("C2 is a wall and F3 is out of bounds",
               training.isWall(at("C2")) && !training.inBounds(Cell{2, 5}));

    std::cout << "\nBFS routing\n";
    expectRoute("checkpoint A3 -> E3 through the closed gate",
                findPath(training, at("A3"), at("E3")), "B3, C3, D3, E3");
    expectRoute("up is explored before right (A3 -> B2)",
                findPath(training, at("A3"), at("B2")), "A2, B2");
    expectRoute("Scout A4 -> B4", findPath(training, at("A4"), at("B4")), "B4");
    expectRoute("Engineer A2 -> B2", findPath(training, at("A2"), at("B2")), "B2");
    expectRoute("current endpoint adds zero moves",
                findPath(training, at("A3"), at("A3")), "(no moves)");
    expectRoute("wall destination C2 is rejected",
                findPath(training, at("A3"), at("C2")), "rejected");
    expectRoute("out-of-bounds destination is rejected",
                findPath(training, at("A3"), Cell{2, 5}), "rejected");
    expectRoute("robot tiles do not block planning (A2 -> A4)",
                findPath(training, at("A2"), at("A4")), "A3, A4");
    expectRoute("blocked gate cuts off the core",
                findPath(training, at("A3"), at("D3"), PathOptions{true}), "rejected");

    std::cout << "\n7 x 7 board\n";
    const Board seven(sevenBySeven());
    expectTrue("generated-size board is 7 x 7", seven.rows() == 7 && seven.cols() == 7);
    expectRoute("route along the ring B2 -> F6",
                findPath(seven, at("B2"), at("F6")), "C2, D2, E2, F2, F3, F4, F5, F6");
    expectRoute("sealed room D4 is unreachable",
                findPath(seven, at("B2"), at("D4")), "rejected");

    std::cout << '\n' << (failures == 0 ? "All Task 1 checks passed." : "Some checks FAILED.") << '\n';
    return failures == 0 ? 0 : 1;
}
