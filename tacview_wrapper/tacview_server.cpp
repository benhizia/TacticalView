#include "tacview_server.h"
#include "acmi_formatter.h"
#include <iostream>
#include <cstring>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#endif

namespace tactical {

// SharedMemoryReader implementation
SharedMemoryReader::SharedMemoryReader(const char* name)
    : data_(nullptr) {
#ifdef _WIN32
    file_mapping_ = nullptr;
#else
    shm_fd_ = -1;
#endif
}

SharedMemoryReader::~SharedMemoryReader() {
    shutdown();
}

bool SharedMemoryReader::initialize() {
#ifdef _WIN32
    file_mapping_ = OpenFileMappingA(FILE_MAP_READ, FALSE, SHARED_MEMORY_NAME);

    if (file_mapping_ == nullptr) {
        std::cerr << "Failed to open file mapping: " << GetLastError() << std::endl;
        return false;
    }

    data_ = static_cast<SharedMemoryData*>(
        MapViewOfFile(file_mapping_, FILE_MAP_READ, 0, 0, sizeof(SharedMemoryData))
    );

    if (data_ == nullptr) {
        std::cerr << "Failed to map view of file: " << GetLastError() << std::endl;
        CloseHandle(file_mapping_);
        file_mapping_ = nullptr;
        return false;
    }
#else
    shm_fd_ = shm_open(SHARED_MEMORY_NAME, O_RDONLY, 0666);
    if (shm_fd_ == -1) {
        std::cerr << "Failed to open shared memory: " << strerror(errno) << std::endl;
        return false;
    }

    data_ = static_cast<SharedMemoryData*>(
        mmap(nullptr, sizeof(SharedMemoryData), PROT_READ, MAP_SHARED, shm_fd_, 0)
    );

    if (data_ == MAP_FAILED) {
        std::cerr << "Failed to map shared memory: " << strerror(errno) << std::endl;
        close(shm_fd_);
        return false;
    }
#endif

    // Verify magic number
    if (data_->magic != SHARED_MEMORY_MAGIC) {
        std::cerr << "Invalid shared memory magic number" << std::endl;
        shutdown();
        return false;
    }

    return true;
}

void SharedMemoryReader::shutdown() {
#ifdef _WIN32
    if (data_ != nullptr) {
        UnmapViewOfFile(data_);
        data_ = nullptr;
    }
    if (file_mapping_ != nullptr) {
        CloseHandle(file_mapping_);
        file_mapping_ = nullptr;
    }
#else
    if (data_ != nullptr && data_ != MAP_FAILED) {
        munmap(data_, sizeof(SharedMemoryData));
        data_ = nullptr;
    }
    if (shm_fd_ != -1) {
        close(shm_fd_);
        shm_fd_ = -1;
    }
#endif
}

const SharedMemoryData* SharedMemoryReader::getData() const {
    return data_;
}

// TacViewClient implementation
TacViewClient::TacViewClient(SOCKET socket)
    : socket_(socket)
    , connected_(false) {
}

TacViewClient::~TacViewClient() {
    disconnect();
}

bool TacViewClient::performHandshake() {
    // Send handshake
    std::string handshake = "XtraLib.Stream.0\n";
    handshake += "Tacview.RealTimeTelemetry.0\n";
    handshake += "TacticalView Server\n";
    handshake += "\n";  // No password
    handshake += '\0';

    int sent = send(socket_, handshake.c_str(), static_cast<int>(handshake.length()), 0);
    if (sent == SOCKET_ERROR) {
        std::cerr << "Failed to send handshake" << std::endl;
        return false;
    }

    // Receive client handshake
    char buffer[1024];
    int received = recv(socket_, buffer, sizeof(buffer) - 1, 0);
    if (received <= 0) {
        std::cerr << "Failed to receive client handshake" << std::endl;
        return false;
    }

    buffer[received] = '\0';

    // Parse client name (3rd line)
    std::string response(buffer);
    size_t first_newline = response.find('\n');
    size_t second_newline = response.find('\n', first_newline + 1);
    if (second_newline != std::string::npos) {
        size_t third_newline = response.find('\n', second_newline + 1);
        if (third_newline != std::string::npos) {
            client_name_ = response.substr(second_newline + 1, third_newline - second_newline - 1);
        }
    }

    connected_ = true;
    std::cout << "Client connected: " << (client_name_.empty() ? "Unknown" : client_name_) << std::endl;

    return true;
}

bool TacViewClient::sendData(const std::string& data) {
    if (!connected_ || data.empty()) return false;

    int sent = send(socket_, data.c_str(), static_cast<int>(data.length()), 0);
    if (sent == SOCKET_ERROR) {
        std::cerr << "Failed to send data to client" << std::endl;
        connected_ = false;
        return false;
    }

    return true;
}

void TacViewClient::disconnect() {
    if (socket_ != INVALID_SOCKET) {
#ifdef _WIN32
        closesocket(socket_);
#else
        close(socket_);
#endif
        socket_ = INVALID_SOCKET;
    }
    connected_ = false;
}

// TacViewServer implementation
TacViewServer::TacViewServer(uint16_t port)
    : listen_socket_(INVALID_SOCKET)
    , port_(port)
    , running_(false)
    , shm_reader_(nullptr)
    , last_event_sequence_(0)
    , last_time_seconds_(0.0)
    , header_sent_(false) {
}

TacViewServer::~TacViewServer() {
    stop();
}

bool TacViewServer::initialize() {
#ifdef _WIN32
    WSADATA wsa_data;
    int result = WSAStartup(MAKEWORD(2, 2), &wsa_data);
    if (result != 0) {
        std::cerr << "WSAStartup failed: " << result << std::endl;
        return false;
    }
#endif

    if (!initializeSocket()) {
        cleanupSocket();
        return false;
    }

    std::cout << "TacView server initialized on port " << port_ << std::endl;
    return true;
}

bool TacViewServer::initializeSocket() {
    listen_socket_ = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listen_socket_ == INVALID_SOCKET) {
        std::cerr << "Failed to create socket" << std::endl;
        return false;
    }

    // Set socket options
    int opt = 1;
    setsockopt(listen_socket_, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));

    // Bind socket
    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port_);

    if (bind(listen_socket_, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        std::cerr << "Failed to bind socket to port " << port_ << std::endl;
        return false;
    }

    // Listen
    if (listen(listen_socket_, 5) == SOCKET_ERROR) {
        std::cerr << "Failed to listen on socket" << std::endl;
        return false;
    }

    return true;
}

void TacViewServer::cleanupSocket() {
    if (listen_socket_ != INVALID_SOCKET) {
#ifdef _WIN32
        closesocket(listen_socket_);
#else
        close(listen_socket_);
#endif
        listen_socket_ = INVALID_SOCKET;
    }

#ifdef _WIN32
    WSACleanup();
#endif
}

void TacViewServer::run() {
    running_ = true;
    accept_thread_ = std::thread(&TacViewServer::acceptLoop, this);
    broadcast_thread_ = std::thread(&TacViewServer::broadcastLoop, this);
}

void TacViewServer::stop() {
    if (running_) {
        running_ = false;

        // Close listen socket to unblock accept
        if (listen_socket_ != INVALID_SOCKET) {
#ifdef _WIN32
            closesocket(listen_socket_);
#else
            close(listen_socket_);
#endif
            listen_socket_ = INVALID_SOCKET;
        }

        if (accept_thread_.joinable()) {
            accept_thread_.join();
        }

        if (broadcast_thread_.joinable()) {
            broadcast_thread_.join();
        }

        // Disconnect all clients
        std::lock_guard<std::mutex> lock(clients_mutex_);
        clients_.clear();

        cleanupSocket();
    }
}

void TacViewServer::acceptLoop() {
    std::cout << "Accept loop started" << std::endl;

    while (running_) {
        sockaddr_in client_addr;
#ifdef _WIN32
        int addr_len = sizeof(client_addr);
#else
        socklen_t addr_len = sizeof(client_addr);
#endif

        SOCKET client_socket = accept(listen_socket_, (sockaddr*)&client_addr, &addr_len);

        if (client_socket == INVALID_SOCKET) {
            if (running_) {
                std::cerr << "Accept failed" << std::endl;
            }
            break;
        }

        // Create client and perform handshake
        auto client = std::make_unique<TacViewClient>(client_socket);

        if (client->performHandshake()) {
            std::lock_guard<std::mutex> lock(clients_mutex_);
            clients_.push_back(std::move(client));

            // Send header to new client
            if (shm_reader_ && shm_reader_->getData()) {
                const auto* data = shm_reader_->getData();
                std::string header = ACMIFormatter::formatHeader(*data);
                clients_.back()->sendData(header);
            }
        }
    }

    std::cout << "Accept loop stopped" << std::endl;
}

void TacViewServer::broadcastLoop() {
    std::cout << "Broadcast loop started" << std::endl;

    while (running_) {
        sendACMIData();
        std::this_thread::sleep_for(std::chrono::milliseconds(20)); // 50 Hz
    }

    std::cout << "Broadcast loop stopped" << std::endl;
}

void TacViewServer::sendACMIData() {
    if (!shm_reader_ || !shm_reader_->getData()) {
        return;
    }

    const auto* data = shm_reader_->getData();

    if (!data->simulation_running) {
        return;
    }

    std::lock_guard<std::mutex> lock(clients_mutex_);

    if (clients_.empty()) {
        return;
    }

    std::ostringstream oss;

    // Time frame
    double current_time = data->timestamp_us / 1000000.0;
    if (std::abs(current_time - last_time_seconds_) > 0.001) {
        oss << ACMIFormatter::formatTimeFrame(current_time);
        last_time_seconds_ = current_time;
    }

    // Aircraft updates
    for (uint32_t i = 0; i < data->aircraft_count; ++i) {
        const auto& aircraft = data->aircraft[i];
        if (aircraft.active) {
            oss << ACMIFormatter::formatAircraft(aircraft);
        }
    }

    // Missile updates
    for (uint32_t i = 0; i < data->missile_count; ++i) {
        const auto& missile = data->missiles[i];
        if (missile.active) {
            oss << ACMIFormatter::formatMissile(missile);
        }
    }

    // Events (new events only)
    const auto& event_buffer = data->event_buffer;
    if (event_buffer.sequence_number > last_event_sequence_) {
        uint32_t events_to_process = event_buffer.sequence_number - last_event_sequence_;
        events_to_process = std::min(events_to_process, static_cast<uint32_t>(MAX_EVENTS));

        for (uint32_t i = 0; i < events_to_process; ++i) {
            uint32_t index = (event_buffer.read_index + i) % MAX_EVENTS;
            const auto& event = event_buffer.events[index];
            oss << ACMIFormatter::formatEvent(event);
        }

        last_event_sequence_ = event_buffer.sequence_number;
    }

    std::string acmi_data = oss.str();

    if (!acmi_data.empty()) {
        // Broadcast to all clients
        for (auto it = clients_.begin(); it != clients_.end(); ) {
            if ((*it)->isConnected() && (*it)->sendData(acmi_data)) {
                ++it;
            } else {
                std::cout << "Client disconnected" << std::endl;
                it = clients_.erase(it);
            }
        }
    }
}

} // namespace tactical
