// Task 3 checks: one simulation tick at a time.
#include <iostream>
#include <string>

#include "simulation.hpp"

using namespace relay;

namespace {

int failures = 0;

void expect(const std::string& name, bool condition) {
    if (!condition) ++failures;
    std::cout << (condition ? "[PASS] " : "[FAIL] ") << name << '\n';
}

Cell at(const std::string& name) {
    return Cell{std::stoi(name.substr(1)) - 1, name[0] - 'A'};
}

} // namespace

int main() {
    Simulation sim(trainingLevel());

    std::cout << "Initial state\n";
    expect("starts at tick 0, running, gate closed",
           sim.tick() == 0 && sim.outcome() == Outcome::Running && !sim.gateOpen());
    expect("cart starts on its parking tile E4", sim.cart() == at("E4"));

    std::cout << "\nReference plan, tick by tick\n";
    sim.start(trainingPlan());
    TickReport t1 = sim.stepTick();
    expect("tick 1: Engineer on B2 opens the gate", sim.robot(RobotId::Engineer) == at("B2") && t1.gateOpen);
    expect("tick 1: Scout on B4 freezes the cart at E4", sim.cartFrozen() && sim.cart() == at("E4"));
    expect("tick 1: Runner moves to B3", sim.robot(RobotId::Runner) == at("B3"));
    sim.stepTick();
    expect("tick 2: Runner enters the open gate at C3", sim.robot(RobotId::Runner) == at("C3"));
    sim.stepTick();
    expect("tick 3: Runner collects the core at D3", sim.robot(RobotId::Runner) == at("D3") && sim.coreCollected());
    TickReport t4 = sim.stepTick();
    expect("tick 4: Engineer returns to A2 and the gate closes",
           sim.robot(RobotId::Engineer) == at("A2") && !t4.gateOpen);
    expect("tick 4: Runner delivers at E3 and wins", sim.outcome() == Outcome::Won && sim.tick() == 4);
    sim.stepTick();
    expect("stepping after a win changes nothing", sim.tick() == 4 && sim.history().size() == 4);

    std::cout << "\nReset\n";
    sim.reset();
    expect("reset restores tick 0 and the starting board",
           sim.tick() == 0 && sim.robot(RobotId::Runner) == at("A3") && !sim.coreCollected() &&
               !sim.cartFrozen() && sim.history().empty());
    expect("reset clears the queues until the next start", !sim.nextCommand(RobotId::Runner));

    std::cout << "\nBlocked moves\n";
    Plans noGate = trainingPlan();
    noGate.engineer.clear();
    sim.start(noGate);
    sim.stepTick();
    TickReport blocked = sim.stepTick();
    const ActorEvent& runner = blocked.events[2];
    expect("closed gate blocks the Runner at C3",
           runner.action == Action::Blocked && runner.reason == "closed gate" && *runner.target == at("C3"));
    expect("blocked Move stays at the front of the queue",
           sim.nextCommand(RobotId::Runner) && **sim.nextCommand(RobotId::Runner) == at("C3"));
    for (int i = 0; i < 20; ++i) sim.stepTick();
    expect("unfinished run fails after tick 12", sim.outcome() == Outcome::Failed && sim.tick() == tickLimit);

    Plans leaveGate = trainingPlan();
    leaveGate.engineer = {at("B2"), std::nullopt, at("A2")};
    sim.start(leaveGate);
    for (int i = 0; i < 3; ++i) sim.stepTick();
    expect("a robot inside a closed gate may leave (Runner C3 -> D3 on tick 3)",
           !sim.gateOpen() && sim.robot(RobotId::Runner) == at("D3"));

    Plans clash;
    clash.engineer = {at("A3")};
    sim.start(clash);
    TickReport occupied = sim.stepTick();
    expect("occupied square blocks entry (Engineer into Runner at A3)",
           occupied.events[0].action == Action::Blocked && occupied.events[0].reason == "Runner");

    std::cout << "\nCart\n";
    Plans noScout = trainingPlan();
    noScout.scout.clear();
    sim.start(noScout);
    sim.stepTick();
    expect("moving cart alternates to the exit on tick 1", sim.cart() == at("E3"));
    sim.stepTick();
    expect("and back to parking on tick 2", sim.cart() == at("E4"));

    std::cout << "\nTrace output for the reference plan\n";
    sim.start(trainingPlan());
    while (!sim.finished()) std::cout << formatReport(sim.stepTick());

    std::cout << '\n' << (failures == 0 ? "All Task 3 checks passed." : "Some checks FAILED.") << '\n';
    return failures == 0 ? 0 : 1;
}
