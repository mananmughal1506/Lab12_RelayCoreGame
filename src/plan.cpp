#include "plan.hpp"

#include <stdexcept>

namespace relay {

std::string robotName(RobotId robot) {
    switch (robot) {
    case RobotId::Engineer: return "Engineer";
    case RobotId::Scout: return "Scout";
    case RobotId::Runner: return "Runner";
    }
    throw std::invalid_argument("unknown robot");
}

Cell robotStart(const Level& level, RobotId robot) {
    switch (robot) {
    case RobotId::Engineer: return level.engineer;
    case RobotId::Scout: return level.scout;
    case RobotId::Runner: return level.runner;
    }
    throw std::invalid_argument("unknown robot");
}

std::vector<Command>& commandsFor(Plans& plans, RobotId robot) {
    switch (robot) {
    case RobotId::Engineer: return plans.engineer;
    case RobotId::Scout: return plans.scout;
    case RobotId::Runner: return plans.runner;
    }
    throw std::invalid_argument("unknown robot");
}

const std::vector<Command>& commandsFor(const Plans& plans, RobotId robot) {
    return commandsFor(const_cast<Plans&>(plans), robot);
}

std::string commandText(const Command& command) {
    return command ? "Move " + cellName(*command) : "Wait";
}

Planner::Planner(const Board& board) : board_(&board) {}

bool Planner::appendRoute(RobotId robot, Cell destination) {
    const auto route = findPath(*board_, plannedEnd(robot), destination);
    if (!route) return false;
    std::vector<Command>& list = commandsFor(plans_, robot);
    for (Cell step : *route) list.push_back(step);
    return true;
}

void Planner::appendWait(RobotId robot) {
    commandsFor(plans_, robot).push_back(std::nullopt);
}

void Planner::clear(RobotId robot) {
    commandsFor(plans_, robot).clear();
}

Cell Planner::plannedEnd(RobotId robot) const {
    const std::vector<Command>& list = commandsFor(plans_, robot);
    for (auto it = list.rbegin(); it != list.rend(); ++it) {
        if (*it) return **it;
    }
    return robotStart(board_->level(), robot);
}

const std::vector<Command>& Planner::commands(RobotId robot) const {
    return commandsFor(plans_, robot);
}

CommandQueues::CommandQueues(const Plans& plans) {
    for (RobotId robot : allRobots) {
        const std::vector<Command>& list = commandsFor(plans, robot);
        queues_[static_cast<size_t>(robot)] = std::deque<Command>(list.begin(), list.end());
    }
}

bool CommandQueues::empty(RobotId robot) const {
    return queues_[static_cast<size_t>(robot)].empty();
}

const Command& CommandQueues::front(RobotId robot) const {
    return queues_[static_cast<size_t>(robot)].front();
}

void CommandQueues::pop(RobotId robot) {
    queues_[static_cast<size_t>(robot)].pop_front();
}

size_t CommandQueues::size(RobotId robot) const {
    return queues_[static_cast<size_t>(robot)].size();
}

} // namespace relay
