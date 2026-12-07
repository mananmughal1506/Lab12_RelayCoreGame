#pragma once

#include <array>
#include <deque>
#include <string>
#include <vector>

#include "board.hpp"

namespace relay {

enum class RobotId { Engineer = 0, Scout = 1, Runner = 2 };
inline constexpr std::array<RobotId, 3> allRobots{RobotId::Engineer, RobotId::Scout, RobotId::Runner};

using Command = Plans::Command; // A Cell is one Move; std::nullopt is a Wait.

std::string robotName(RobotId robot);
Cell robotStart(const Level& level, RobotId robot);
std::vector<Command>& commandsFor(Plans& plans, RobotId robot);
const std::vector<Command>& commandsFor(const Plans& plans, RobotId robot);
std::string commandText(const Command& command);

// The editable command lists the player builds before a run.
class Planner {
public:
    explicit Planner(const Board& board);

    // Appends the BFS route from the robot's planned endpoint. A wall,
    // out-of-bounds or unreachable destination is rejected and the plan is
    // left unchanged. Choosing the current endpoint adds zero moves.
    bool appendRoute(RobotId robot, Cell destination);
    void appendWait(RobotId robot);
    void clear(RobotId robot);

    // Where the robot stands after its last planned Move. Waits do not move it.
    Cell plannedEnd(RobotId robot) const;
    const std::vector<Command>& commands(RobotId robot) const;
    const Plans& plans() const { return plans_; }
    void setPlans(const Plans& plans) { plans_ = plans; }

private:
    const Board* board_;
    Plans plans_;
};

// The three FIFO queues a run executes. They are built fresh from the plans
// at the start of every run, so running never consumes the editable lists.
class CommandQueues {
public:
    CommandQueues() = default;
    explicit CommandQueues(const Plans& plans);

    bool empty(RobotId robot) const;
    const Command& front(RobotId robot) const;
    void pop(RobotId robot);
    size_t size(RobotId robot) const;

private:
    std::array<std::deque<Command>, 3> queues_;
};

} // namespace relay
