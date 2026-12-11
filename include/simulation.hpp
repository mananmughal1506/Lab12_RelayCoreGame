#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

#include "plan.hpp"

using namespace std;

namespace relay {

enum class Outcome { Running, Won, Failed };

enum class Actor { Engineer, Scout, Runner, Cart };

enum class Action {
    Moved,   // Move was legal and removed from the queue.
    Blocked, // Move was illegal, kept at the front for retry.
    Waited,  // Wait consumed one tick.
    Idle,    // Queue empty, or the cart is frozen.
};

struct ActorEvent {
    Actor actor;
    Action action;
    Cell from;
    optional<Cell> target; // Attempted destination for a Move.
    string reason;         // Why a Move was blocked.
    string effect;         // Tile effect such as "opens gate".
};

struct TickReport {
    int tick = 0;
    vector<ActorEvent> events;
    array<Cell, 3> robots{};
    Cell cart{};
    bool gateOpen = false;
    bool cartFrozen = false;
    bool coreCollected = false;
    Outcome outcome = Outcome::Running;
};

string actorName(Actor actor);
string outcomeText(Outcome outcome);
// One line per actor, then the gate, core and result, for the console trace.
string formatReport(const TickReport& report);

// The shared mission rules. Both the console checks and the raylib window
// drive this class, so it never draws or reads input.
class Simulation {
public:
    explicit Simulation(const Level& level);

    // Restores the initial level and tick 0, then copies the plans into
    // fresh queues. Call it at the start of every run.
    void start(const Plans& plans);
    // Restores the initial level and tick 0 and clears the run history and
    // queues. Editable plans live in the Planner, so they are untouched.
    void reset();

    // Advances one tick: Engineer, Scout, Runner, then the cart. Does nothing
    // once the mission has been won or has failed.
    TickReport stepTick();

    const Board& board() const { return board_; }
    int tick() const { return tick_; }
    Outcome outcome() const { return outcome_; }
    bool finished() const { return outcome_ != Outcome::Running; }
    Cell robot(RobotId robot) const { return robots_[static_cast<size_t>(robot)]; }
    Cell cart() const { return cart_; }
    bool gateOpen() const;
    bool cartFrozen() const { return cartFrozen_; }
    bool coreCollected() const { return coreCollected_; }
    // The command the robot will try next tick, or nothing if its queue is empty.
    optional<Command> nextCommand(RobotId robot) const;
    const vector<TickReport>& history() const { return history_; }

private:
    ActorEvent stepRobot(RobotId robot);
    ActorEvent stepCart();
    string blockReason(RobotId mover, Cell from, Cell target) const;
    optional<string> occupant(Cell cell, optional<RobotId> ignore) const;
    TickReport snapshot(vector<ActorEvent> events) const;

    Board board_;
    int tick_ = 0;
    Outcome outcome_ = Outcome::Running;
    array<Cell, 3> robots_{};
    Cell cart_{};
    bool cartFrozen_ = false;
    bool coreCollected_ = false;
    CommandQueues queues_;
    vector<TickReport> history_;
};

} // namespace relay
