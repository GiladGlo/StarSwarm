#pragma once
#include <cstddef>
#include <vector>

struct Game;

// Optional screenshot/profile harness. Inactive during normal play and bot runs.
// Call setup after asset loading, prepareFrame before update, recordFrame after
// drawing, and finishFrame last so screenshot readback never enters the timings.
class SelfTest {
public:
    SelfTest(int argc, char** argv);
    bool enabled() const { return active; }
    bool profiling() const { return profile; }
    void setup(Game& game);
    void prepareFrame(Game& game, float& dt);
    void recordFrame(const Game& game, double startedAt);
    bool finishFrame(); // captures the requested frame and signals normal exit
    void writeReport();

private:
    int argc;
    char** argv;
    bool active;
    bool profile;
    int frame = 0;
    int shotFrame;
    std::vector<double> frameMs;
    std::size_t peakEnemies = 0, peakShots = 0, peakParticles = 0;
};
