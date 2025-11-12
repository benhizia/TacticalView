#pragma once

#include "shared_memory_protocol.h"
#include <memory>
#include <atomic>
#include <thread>
#include <chrono>
#include <random>

namespace tactical {

class SharedMemoryWriter {
public:
    SharedMemoryWriter(const char* name);
    ~SharedMemoryWriter();

    bool initialize();
    void shutdown();

    SharedMemoryData* getData();
    void flush();

private:
#ifdef _WIN32
    void* file_mapping_;
#else
    int shm_fd_;
#endif
    SharedMemoryData* data_;
};

class AircraftSimulator {
public:
    AircraftSimulator();
    ~AircraftSimulator();

    bool initialize();
    void run();
    void stop();

private:
    void simulationLoop();
    void updateAircraft(float dt);
    void updateMissiles(float dt);
    void generateEvents();

    void createTestScenario();
    void fireMissile(uint32_t source_aircraft_id, uint32_t target_aircraft_id);
    void addEvent(EventType type, uint32_t obj1, uint32_t obj2, const char* message);

    std::unique_ptr<SharedMemoryWriter> shm_writer_;
    std::atomic<bool> running_;
    std::thread simulation_thread_;

    std::mt19937 random_gen_;
    std::uniform_real_distribution<float> random_dist_;

    // Simulation state
    std::chrono::steady_clock::time_point start_time_;
    uint32_t frame_counter_;
    uint32_t next_missile_id_;

    // Timing
    static constexpr float UPDATE_RATE_HZ = 50.0f;
    static constexpr float DT = 1.0f / UPDATE_RATE_HZ;
};

} // namespace tactical
