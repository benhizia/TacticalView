#pragma once

#include "shared_memory_protocol.h"
#include <memory>
#include <atomic>
#include <thread>
#include <vector>
#include <mutex>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#define SOCKET int
#define INVALID_SOCKET -1
#define SOCKET_ERROR -1
#endif

namespace tactical {

class SharedMemoryReader {
public:
    SharedMemoryReader(const char* name);
    ~SharedMemoryReader();

    bool initialize();
    void shutdown();

    const SharedMemoryData* getData() const;

private:
#ifdef _WIN32
    void* file_mapping_;
#else
    int shm_fd_;
#endif
    SharedMemoryData* data_;
};

class TacViewClient {
public:
    TacViewClient(SOCKET socket);
    ~TacViewClient();

    bool performHandshake();
    bool sendData(const std::string& data);
    bool isConnected() const { return connected_; }
    void disconnect();

private:
    SOCKET socket_;
    bool connected_;
    std::string client_name_;
};

class TacViewServer {
public:
    TacViewServer(uint16_t port = 42674);
    ~TacViewServer();

    bool initialize();
    void run();
    void stop();

    void setSharedMemory(SharedMemoryReader* reader) { shm_reader_ = reader; }

private:
    void acceptLoop();
    void broadcastLoop();
    void sendACMIData();

    bool initializeSocket();
    void cleanupSocket();

    SOCKET listen_socket_;
    uint16_t port_;
    std::atomic<bool> running_;

    std::thread accept_thread_;
    std::thread broadcast_thread_;

    std::vector<std::unique_ptr<TacViewClient>> clients_;
    std::mutex clients_mutex_;

    SharedMemoryReader* shm_reader_;

    // Tracking state
    uint32_t last_event_sequence_;
    double last_time_seconds_;
    bool header_sent_;
};

} // namespace tactical
