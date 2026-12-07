// Task 4: traces for the fixed training mission.
// Prints the successful plan, the broken plan with the Engineer waits removed,
// the minimum repair found by search, and the additional checks.
#include <iostream>
#include <string>
#include <vector>

#include "simulation.hpp"

using namespace relay;

namespace {

int failures = 0;

Cell at(const std::string& name) {
    return Cell{std::stoi(name.substr(1)) - 1, name[0] - 'A'};
}

std::string planText(const std::vector<Command>& list) {
    std::string text;
    for (const Command& command : list) text += (text.empty() ? "" : " -> ") + (command ? cellName(*command) : "Wait");
    return text.empty() ? "(no commands)" : text;
}

void printPlans(const Plans& plans) {
    for (RobotId robot : allRobots) {
        std::cout << "  " << robotName(robot) << ": " << planText(commandsFor(plans, robot)) << '\n';
    }
}

// Runs a plan to the end and returns the whole console trace.
std::string runTrace(Simulation& sim, const Plans& plans) {
    sim.start(plans);
    std::string trace;
    while (!sim.finished()) trace += formatReport(sim.stepTick());
    return trace;
}

void check(const std::string& change, const std::string& expected, const std::string& observed, bool pass) {
    if (!pass) ++failures;
    std::cout << (pass ? "[PASS] " : "[FAIL] ") << change << "\n       Expected: " << expected
              << "\n       Observed: " << observed << '\n';
}

void heading(const std::string& title) {
    std::cout << "\n==== " << title << " ====\n";
}

// Every Engineer plan made by inserting exactly `waits` waits into base.
void insertWaits(const std::vector<Command>& base, size_t next, int waits, std::vector<Command>& current,
                 std::vector<std::vector<Command>>& out) {
    if (next == base.size()) {
        std::vector<Command> plan = current;
        plan.insert(plan.end(), waits, std::nullopt);
        out.push_back(plan);
        return;
    }
    for (int before = waits; before >= 0; --before) {
        const size_t mark = current.size();
        current.insert(current.end(), before, std::nullopt);
        current.push_back(base[next]);
        insertWaits(base, next + 1, waits - before, current, out);
        current.resize(mark);
    }
}

// Tries k = 0, 1, 2, ... inserted Engineer waits and returns every winning
// plan for the smallest k that wins.
std::vector<Plans> fewestWaitRepairs(Simulation& sim, const Plans& broken, int& waitsUsed) {
    for (int waits = 0; waits <= tickLimit; ++waits) {
        std::vector<std::vector<Command>> engineerPlans;
        std::vector<Command> scratch;
        insertWaits(broken.engineer, 0, waits, scratch, engineerPlans);
        std::vector<Plans> winners;
        for (const std::vector<Command>& engineer : engineerPlans) {
            Plans candidate = broken;
            candidate.engineer = engineer;
            runTrace(sim, candidate);
            if (sim.outcome() == Outcome::Won) winners.push_back(candidate);
        }
        if (!winners.empty()) {
            waitsUsed = waits;
            return winners;
        }
    }
    waitsUsed = -1;
    return {};
}

} // namespace

int main() {
    Simulation sim(trainingLevel());
    const Board& board = sim.board();

    heading("1. Successful plan");
    const Plans success = trainingPlan();
    printPlans(success);
    const std::string successTrace = runTrace(sim, success);
    std::cout << successTrace;
    check("Reference plan", "Runner delivers at E3 on tick 4", outcomeText(sim.outcome()) + " on tick " +
                                                                    std::to_string(sim.tick()),
          sim.outcome() == Outcome::Won && sim.tick() == 4);

    heading("2. Broken plan: both Engineer waits removed");
    Plans broken = success;
    broken.engineer = {at("B2"), at("A2")};
    printPlans(broken);
    std::cout << runTrace(sim, broken);
    int firstBlockedTick = 0;
    std::string frontCommand;
    for (const TickReport& report : sim.history()) {
        const ActorEvent& runner = report.events[static_cast<size_t>(RobotId::Runner)];
        if (runner.action == Action::Blocked) {
            firstBlockedTick = report.tick;
            frontCommand = "Move " + cellName(*runner.target) + " (blocked by " + runner.reason + ")";
            break;
        }
    }
    check("Prediction: first blocked tick and Runner queue front",
          "tick 2, Move C3 (blocked by closed gate)",
          "tick " + std::to_string(firstBlockedTick) + ", " + frontCommand,
          firstBlockedTick == 2 && frontCommand == "Move C3 (blocked by closed gate)");
    check("Broken plan result", "Failed after tick 12",
          outcomeText(sim.outcome()) + " after tick " + std::to_string(sim.tick()),
          sim.outcome() == Outcome::Failed && sim.tick() == tickLimit);

    heading("3. Repaired plan: fewest Engineer waits");
    int waitsUsed = 0;
    const std::vector<Plans> repairs = fewestWaitRepairs(sim, broken, waitsUsed);
    std::cout << "Searched 0, 1, 2, ... inserted Engineer waits. Winning plans with " << waitsUsed
              << " wait(s):\n";
    bool waitBetweenWins = false;
    for (const Plans& plans : repairs) {
        std::cout << "  Engineer: " << planText(plans.engineer) << '\n';
        waitBetweenWins = waitBetweenWins || planText(plans.engineer) == "B2 -> Wait -> A2";
    }
    Plans repaired = broken;
    repaired.engineer = {at("B2"), std::nullopt, at("A2")};
    std::cout << "Repaired plan used for the trace:\n";
    printPlans(repaired);
    std::cout << runTrace(sim, repaired);
    check("Fewest waits that restore success", "1 wait (B2 -> Wait -> A2), win on tick 4",
          std::to_string(waitsUsed) + " wait(s), B2 -> Wait -> A2 " +
              (waitBetweenWins ? "is one of the winners" : "does not win") + ", " +
              outcomeText(sim.outcome()) + " on tick " + std::to_string(sim.tick()),
          waitsUsed == 1 && waitBetweenWins && sim.outcome() == Outcome::Won && sim.tick() == 4);

    heading("4. Additional checks (each starts from the successful plan)");

    Plans noScout = success;
    noScout.scout.clear();
    std::cout << "-- Clear the Scout plan\n" << runTrace(sim, noScout);
    const ActorEvent& tick4Runner = sim.history().at(3).events[static_cast<size_t>(RobotId::Runner)];
    const bool cartBlocked = tick4Runner.action == Action::Blocked && tick4Runner.reason == "cart" &&
                             *tick4Runner.target == at("E3");
    check("Clear the Scout plan", "moving cart blocks E3 on tick 4, Runner retries and wins on tick 5",
          std::string(cartBlocked ? "cart blocks E3 on tick 4" : "cart did not block E3 on tick 4") + ", " +
              outcomeText(sim.outcome()) + " on tick " + std::to_string(sim.tick()),
          cartBlocked && sim.outcome() == Outcome::Won && sim.tick() == 5);

    Plans lateScout = success;
    lateScout.scout.insert(lateScout.scout.begin(), std::nullopt);
    std::cout << "-- Delay the Scout by one tick\n" << runTrace(sim, lateScout);
    check("Delay the Scout by one tick", "switch freezes the cart on E3, no delivery before the deadline",
          "cart frozen at " + cellName(sim.cart()) + ", " + outcomeText(sim.outcome()) + " after tick " +
              std::to_string(sim.tick()),
          sim.cartFrozen() && sim.cart() == at("E3") && sim.outcome() == Outcome::Failed);

    Planner planner(board);
    planner.setPlans(success);
    const bool accepted = planner.appendRoute(RobotId::Runner, at("C2"));
    const bool intact = planText(planner.commands(RobotId::Runner)) == planText(success.runner);
    std::cout << "-- Append waypoint C2\n  Runner plan after: " << planText(planner.commands(RobotId::Runner))
              << '\n';
    check("Append waypoint C2", "wall destination rejected, existing commands intact",
          std::string(accepted ? "accepted" : "rejected") + ", " + (intact ? "commands intact" : "commands changed"),
          !accepted && intact);

    const std::string firstRun = runTrace(sim, success);
    const Outcome firstOutcome = sim.outcome();
    sim.reset();
    const std::string secondRun = runTrace(sim, success);
    std::cout << "-- Reset and repeat\n  run 1 and run 2 traces compared line by line\n";
    check("Reset and repeat", "both runs produce the same events and outcome",
          firstRun == secondRun && firstOutcome == sim.outcome() ? "identical traces, both " + outcomeText(firstOutcome)
                                                                 : "traces differ",
          firstRun == secondRun && firstOutcome == sim.outcome());

    std::cout << '\n' << (failures == 0 ? "All Task 4 checks passed." : "Some checks FAILED.") << '\n';
    return failures == 0 ? 0 : 1;
}
