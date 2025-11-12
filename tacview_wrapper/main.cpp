#include "tacview_server.h"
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
    std::cout << "  TacticalView TacView Wrapper" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << std::endl;

    // Parse command line arguments
    uint16_t port = 42674; // Default TacView port
    if (argc > 1) {
        port = static_cast<uint16_t>(std::atoi(argv[1]));
    }

    // Install signal handlers
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);

    // Create shared memory reader
    tactical::SharedMemoryReader shm_reader(tactical::SHARED_MEMORY_NAME);

    std::cout << "Connecting to shared memory: " << tactical::SHARED_MEMORY_NAME << std::endl;

    if (!shm_reader.initialize()) {
        std::cerr << "Failed to initialize shared memory reader" << std::endl;
        std::cerr << "Make sure the simulator is running first!" << std::endl;
        return 1;
    }

    std::cout << "Shared memory connected successfully" << std::endl;

    // Verify data
    const auto* data = shm_reader.getData();
    if (data) {
        std::cout << "Shared memory version: " << data->version << std::endl;
        std::cout << "Simulation running: " << (data->simulation_running ? "Yes" : "No") << std::endl;
    }

    // Create and initialize TacView server
    tactical::TacViewServer server(port);
    server.setSharedMemory(&shm_reader);

    if (!server.initialize()) {
        std::cerr << "Failed to initialize TacView server" << std::endl;
        return 1;
    }

    // Start server
    server.run();

    std::cout << std::endl;
    std::cout << "TacView server running on port " << port << std::endl;
    std::cout << "Connect TacView to: localhost:" << port << std::endl;
    std::cout << std::endl;
    std::cout << "Instructions:" << std::endl;
    std::cout << "  1. Open TacView" << std::endl;
    std::cout << "  2. Go to File -> Connect to Remote Host..." << std::endl;
    std::cout << "  3. Enter hostname: localhost" << std::endl;
    std::cout << "  4. Enter port: " << port << std::endl;
    std::cout << "  5. Click Connect" << std::endl;
    std::cout << std::endl;
    std::cout << "Press Ctrl+C to stop..." << std::endl;

    // Wait for shutdown signal
    while (!g_shutdown_requested) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    // Stop server
    std::cout << "Stopping server..." << std::endl;
    server.stop();

    std::cout << "Server stopped successfully" << std::endl;
    return 0;
}
