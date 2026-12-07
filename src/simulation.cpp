#include "simulation.hpp"

#include <cstdlib>
#include <sstream>

namespace relay {

std::string actorName(Actor actor) {
    switch (actor) {
    case Actor::Engineer: return "Engineer";
    case Actor::Scout: return "Scout";
    case Actor::Runner: return "Runner";
    case Actor::Cart: return "Cart";
    }
    return "?";
}

std::string outcomeText(Outcome outcome) {
    switch (outcome) {
    case Outcome::Running: return "Running";
    case Outcome::Won: return "Won";
    case Outcome::Failed: return "Failed";
    }
    return "?";
}

std::string formatReport(const TickReport& report) {
    std::ostringstream out;
    for (const ActorEvent& event : report.events) {
        const bool cart = event.actor == Actor::Cart; // The cart has no command queue.
        out << "Tick " << report.tick << " | " << actorName(event.actor) << " at " << cellName(event.from)
            << " | ";
        switch (event.action) {
        case Action::Moved:
            out << "moves to " << cellName(*event.target);
            if (!event.effect.empty()) out << ", " << event.effect;
            if (!cart) out << " | Move removed";
            break;
        case Action::Blocked:
            out << cellName(*event.target) << " blocked by " << event.reason
                << (cart ? " | stays" : " | Move retained");
            break;
        case Action::Waited:
            out << "waits | Wait removed";
            break;
        case Action::Idle:
            out << (event.actor == Actor::Cart ? "frozen, stays" : "queue empty, stays");
            break;
        }
        out << '\n';
    }
    out << "Tick " << report.tick << " | Gate " << (report.gateOpen ? "open" : "closed") << " | Core "
        << (report.coreCollected ? "carried by Runner" : "not collected") << " | Cart at "
        << cellName(report.cart) << (report.cartFrozen ? " (frozen)" : " (moving)") << " | Result "
        << outcomeText(report.outcome) << '\n';
    return out.str();
}

Simulation::Simulation(const Level& level) : board_(level) {
    reset();
}

void Simulation::reset() {
    const Level& level = board_.level();
    tick_ = 0;
    outcome_ = Outcome::Running;
    robots_ = {level.engineer, level.scout, level.runner};
    cart_ = level.cartParking;
    cartFrozen_ = false;
    coreCollected_ = false;
    queues_ = CommandQueues();
    history_.clear();
}

void Simulation::start(const Plans& plans) {
    reset();
    queues_ = CommandQueues(plans);
}

bool Simulation::gateOpen() const {
    return robot(RobotId::Engineer) == board_.level().plate;
}

std::optional<Command> Simulation::nextCommand(RobotId robot) const {
    if (queues_.empty(robot)) return std::nullopt;
    return queues_.front(robot);
}

TickReport Simulation::stepTick() {
    if (finished()) return history_.empty() ? snapshot({}) : history_.back();

    ++tick_;
    std::vector<ActorEvent> events;
    for (RobotId robot : allRobots) {
        events.push_back(stepRobot(robot));
        if (outcome_ == Outcome::Won) break; // The Runner delivered; nothing else moves.
    }
    if (outcome_ != Outcome::Won) {
        events.push_back(stepCart());
        if (tick_ >= tickLimit) outcome_ = Outcome::Failed;
    }

    TickReport report = snapshot(std::move(events));
    history_.push_back(report);
    return report;
}

ActorEvent Simulation::stepRobot(RobotId robot) {
    const Cell from = this->robot(robot);
    ActorEvent event{static_cast<Actor>(robot), Action::Idle, from, std::nullopt, "", ""};
    if (queues_.empty(robot)) return event;

    const Command command = queues_.front(robot);
    if (!command) {
        queues_.pop(robot);
        event.action = Action::Waited;
        return event;
    }

    const Cell target = *command;
    event.target = target;
    const std::string reason = blockReason(robot, from, target);
    if (!reason.empty()) {
        event.action = Action::Blocked;
        event.reason = reason;
        return event;
    }

    const bool gateWasOpen = gateOpen();
    queues_.pop(robot);
    robots_[static_cast<size_t>(robot)] = target;
    event.action = Action::Moved;

    const Level& level = board_.level();
    if (robot == RobotId::Engineer && gateOpen() != gateWasOpen) {
        event.effect = gateOpen() ? "opens gate" : "closes gate";
    } else if (robot == RobotId::Scout && target == level.switchTile && !cartFrozen_) {
        cartFrozen_ = true;
        event.effect = "freezes cart at " + cellName(cart_);
    } else if (robot == RobotId::Runner && target == level.core && !coreCollected_) {
        coreCollected_ = true;
        event.effect = "collects core";
    }
    if (robot == RobotId::Runner && target == level.exit && coreCollected_) {
        outcome_ = Outcome::Won;
        event.effect = "delivers core";
    }
    return event;
}

ActorEvent Simulation::stepCart() {
    ActorEvent event{Actor::Cart, Action::Idle, cart_, std::nullopt, "", ""};
    if (cartFrozen_) return event;

    const Level& level = board_.level();
    const Cell target = cart_ == level.cartParking ? level.exit : level.cartParking;
    event.target = target;
    if (const auto who = occupant(target, std::nullopt)) {
        event.action = Action::Blocked;
        event.reason = *who;
        return event;
    }
    cart_ = target;
    event.action = Action::Moved;
    return event;
}

std::string Simulation::blockReason(RobotId mover, Cell from, Cell target) const {
    if (!board_.inBounds(target)) return "board edge";
    if (board_.isWall(target)) return "wall";
    if (std::abs(target.row - from.row) + std::abs(target.col - from.col) != 1) return "distance (not adjacent)";
    if (target == board_.level().gate && !gateOpen()) return "closed gate";
    if (const auto who = occupant(target, mover)) return *who;
    return "";
}

std::optional<std::string> Simulation::occupant(Cell cell, std::optional<RobotId> ignore) const {
    for (RobotId other : allRobots) {
        if (ignore && other == *ignore) continue;
        if (robot(other) == cell) return robotName(other);
    }
    if (cart_ == cell) return std::string("cart");
    return std::nullopt;
}

TickReport Simulation::snapshot(std::vector<ActorEvent> events) const {
    TickReport report;
    report.tick = tick_;
    report.events = std::move(events);
    report.robots = robots_;
    report.cart = cart_;
    report.gateOpen = gateOpen();
    report.cartFrozen = cartFrozen_;
    report.coreCollected = coreCollected_;
    report.outcome = outcome_;
    return report;
}

} // namespace relay
