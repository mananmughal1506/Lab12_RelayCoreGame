#pragma once

#include <string>
#include <vector>

#include "plan.hpp"

using namespace std;

namespace relay {

inline constexpr int maxGenerationAttempts = 100;

struct GenerationResult {
    bool success = false;
    unsigned seed = 0;
    int attempt = 0;      // Accepted attempt number, or the attempts used on failure.
    Level level;          // The generated level, or the fixed training map on failure.
    Plans plans;          // The winning replay's plans (with Scout waits), empty on failure.
    int deliveryTick = 0; // Tick on which the winning replay delivered.
    string message;
    vector<string> log; // One line per rejected attempt, for the console.
};

// Generates a 7 x 7 mission from one seeded engine, retrying failed placements
// and replays up to 100 attempts in total. forceReject rejects every replay so
// the exhaustion branch can be tested.
GenerationResult generateLevel(unsigned seed, bool forceReject = false);

} // namespace relay
