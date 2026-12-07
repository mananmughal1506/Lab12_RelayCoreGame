// Task 2 checks: editable command lists and FIFO queues.
#include <iostream>
#include <string>
#include <vector>

#include "plan.hpp"

using namespace relay;

namespace {

int failures = 0;

void expect(const std::string& name, bool condition, const std::string& detail = "") {
    if (!condition) ++failures;
    std::cout << (condition ? "[PASS] " : "[FAIL] ") << name;
    if (!detail.empty()) std::cout << ": " << detail;
    std::cout << '\n';
}

std::string listText(const std::vector<Command>& list) {
    std::string text;
    for (const Command& command : list) text += (text.empty() ? "" : ", ") + commandText(command);
    return text.empty() ? "(empty)" : text;
}

Cell at(const std::string& name) {
    return Cell{std::stoi(name.substr(1)) - 1, name[0] - 'A'};
}

} // namespace

int main() {
    const Board board(trainingLevel());

    std::cout << "Editable command lists\n";
    Planner planner(board);
    expect("Engineer starts with no commands at A2",
           planner.commands(RobotId::Engineer).empty() && planner.plannedEnd(RobotId::Engineer) == at("A2"));

    planner.appendRoute(RobotId::Engineer, at("B2"));
    planner.appendWait(RobotId::Engineer);
    planner.appendWait(RobotId::Engineer);
    expect("waits keep the planned endpoint at B2", planner.plannedEnd(RobotId::Engineer) == at("B2"));
    planner.appendRoute(RobotId::Engineer, at("A2"));
    const std::string engineer = listText(planner.commands(RobotId::Engineer));
    expect("Engineer plan B2, Wait, Wait, A2", engineer == "Move B2, Wait, Wait, Move A2", engineer);

    planner.appendRoute(RobotId::Runner, at("B3"));
    planner.appendRoute(RobotId::Runner, at("E3"));
    const std::string runner = listText(planner.commands(RobotId::Runner));
    expect("second route appends from the last planned position",
           runner == "Move B3, Move C3, Move D3, Move E3", runner);

    const bool wallAccepted = planner.appendRoute(RobotId::Runner, at("C2"));
    expect("wall waypoint C2 is rejected and the plan is unchanged",
           !wallAccepted && listText(planner.commands(RobotId::Runner)) == runner);
    const bool outsideAccepted = planner.appendRoute(RobotId::Runner, Cell{9, 9});
    expect("out-of-bounds waypoint is rejected and the plan is unchanged",
           !outsideAccepted && listText(planner.commands(RobotId::Runner)) == runner);
    const bool sameAccepted = planner.appendRoute(RobotId::Runner, at("E3"));
    expect("selecting the current endpoint adds zero moves",
           sameAccepted && listText(planner.commands(RobotId::Runner)) == runner);

    planner.appendRoute(RobotId::Scout, at("B4"));
    planner.clear(RobotId::Scout);
    expect("Clear Plan empties only the selected robot",
           planner.commands(RobotId::Scout).empty() && !planner.commands(RobotId::Runner).empty() &&
               !planner.commands(RobotId::Engineer).empty());
    expect("cleared robot plans again from its start", planner.plannedEnd(RobotId::Scout) == at("A4"));

    std::cout << "\nFIFO queues\n";
    planner.appendRoute(RobotId::Scout, at("B4"));
    CommandQueues queues(planner.plans());
    expect("queues copy each list", queues.size(RobotId::Engineer) == 4 && queues.size(RobotId::Scout) == 1 &&
                                        queues.size(RobotId::Runner) == 4);
    expect("front of the Engineer queue is Move B2", commandText(queues.front(RobotId::Engineer)) == "Move B2");
    queues.pop(RobotId::Engineer);
    expect("removal is first in, first out", commandText(queues.front(RobotId::Engineer)) == "Wait");
    expect("running the queues leaves the editable list intact", planner.commands(RobotId::Engineer).size() == 4);
    queues.pop(RobotId::Scout);
    expect("an exhausted queue reports empty", queues.empty(RobotId::Scout));

    CommandQueues rebuilt(planner.plans());
    expect("rebuilding restores the full queues",
           rebuilt.size(RobotId::Engineer) == 4 && rebuilt.size(RobotId::Scout) == 1);

    std::cout << '\n' << (failures == 0 ? "All Task 2 checks passed." : "Some checks FAILED.") << '\n';
    return failures == 0 ? 0 : 1;
}
