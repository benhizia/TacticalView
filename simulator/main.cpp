#include "aircraft_simulator.h"
#include <iostream>
#include <csignal>
#include <atomic>

std::atomic<bool> g_shutdown_requested(false);

void signalHandler(int signal) {
    std::cout << "\nShutdown requested (signal " << signal << ")" << std::endl;
    g_shutdown_requested = true;
}

int main(int argc, char* argv[]) {
    std::cout << "========================================" << std::endl;
    std::cout << "  TacticalView Aircraft Simulator" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << std::endl;

    // Install signal handlers
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);

    // Create and initialize simulator
    tactical::AircraftSimulator simulator;

    if (!simulator.initialize()) {
        std::cerr << "Failed to initialize simulator" << std::endl;
        return 1;
    }

    // Start simulation
    simulator.run();

    std::cout << "Simulation running. Press Ctrl+C to stop..." << std::endl;
    std::cout << std::endl;
    std::cout << "Scenario:" << std::endl;
    std::cout << "  - F-16C Viper (Friendly) vs MiG-29 Fulcrum (Enemy)" << std::endl;
    std::cout << "  - Missiles fire periodically" << std::endl;
    std::cout << "  - Radar tracking active" << std::endl;
    std::cout << std::endl;

    // Wait for shutdown signal
    while (!g_shutdown_requested) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    // Stop simulation
    std::cout << "Stopping simulator..." << std::endl;
    simulator.stop();

    std::cout << "Simulator stopped successfully" << std::endl;
    return 0;
}
