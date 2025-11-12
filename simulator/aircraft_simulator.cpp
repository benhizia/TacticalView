#include "aircraft_simulator.h"
#include <cstring>
#include <cmath>
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#endif

namespace tactical {

// SharedMemoryWriter implementation
SharedMemoryWriter::SharedMemoryWriter(const char* name)
    : data_(nullptr) {
#ifdef _WIN32
    file_mapping_ = nullptr;
#else
    shm_fd_ = -1;
#endif
}

SharedMemoryWriter::~SharedMemoryWriter() {
    shutdown();
}

bool SharedMemoryWriter::initialize() {
#ifdef _WIN32
    file_mapping_ = CreateFileMappingA(
        INVALID_HANDLE_VALUE,
        nullptr,
        PAGE_READWRITE,
        0,
        sizeof(SharedMemoryData),
        SHARED_MEMORY_NAME
    );

    if (file_mapping_ == nullptr) {
        std::cerr << "Failed to create file mapping: " << GetLastError() << std::endl;
        return false;
    }

    data_ = static_cast<SharedMemoryData*>(
        MapViewOfFile(file_mapping_, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(SharedMemoryData))
    );

    if (data_ == nullptr) {
        std::cerr << "Failed to map view of file: " << GetLastError() << std::endl;
        CloseHandle(file_mapping_);
        file_mapping_ = nullptr;
        return false;
    }
#else
    shm_fd_ = shm_open(SHARED_MEMORY_NAME, O_CREAT | O_RDWR, 0666);
    if (shm_fd_ == -1) {
        std::cerr << "Failed to create shared memory" << std::endl;
        return false;
    }

    if (ftruncate(shm_fd_, sizeof(SharedMemoryData)) == -1) {
        std::cerr << "Failed to set shared memory size" << std::endl;
        close(shm_fd_);
        return false;
    }

    data_ = static_cast<SharedMemoryData*>(
        mmap(nullptr, sizeof(SharedMemoryData), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd_, 0)
    );

    if (data_ == MAP_FAILED) {
        std::cerr << "Failed to map shared memory" << std::endl;
        close(shm_fd_);
        return false;
    }
#endif

    // Initialize shared memory
    std::memset(data_, 0, sizeof(SharedMemoryData));
    data_->magic = SHARED_MEMORY_MAGIC;
    data_->version = SHARED_MEMORY_VERSION;

    return true;
}

void SharedMemoryWriter::shutdown() {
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
        shm_unlink(SHARED_MEMORY_NAME);
        shm_fd_ = -1;
    }
#endif
}

SharedMemoryData* SharedMemoryWriter::getData() {
    return data_;
}

void SharedMemoryWriter::flush() {
    // On Windows, no explicit flush needed for memory-mapped files
    // On Linux, could use msync if needed
}

// AircraftSimulator implementation
AircraftSimulator::AircraftSimulator()
    : running_(false)
    , frame_counter_(0)
    , next_missile_id_(1000)
    , random_gen_(std::random_device{}())
    , random_dist_(-1.0f, 1.0f) {
}

AircraftSimulator::~AircraftSimulator() {
    stop();
}

bool AircraftSimulator::initialize() {
    shm_writer_ = std::make_unique<SharedMemoryWriter>(SHARED_MEMORY_NAME);

    if (!shm_writer_->initialize()) {
        std::cerr << "Failed to initialize shared memory" << std::endl;
        return false;
    }

    createTestScenario();

    std::cout << "Aircraft Simulator initialized successfully" << std::endl;
    std::cout << "Shared memory: " << SHARED_MEMORY_NAME << std::endl;
    std::cout << "Update rate: " << UPDATE_RATE_HZ << " Hz" << std::endl;

    return true;
}

void AircraftSimulator::run() {
    running_ = true;
    start_time_ = std::chrono::steady_clock::now();
    simulation_thread_ = std::thread(&AircraftSimulator::simulationLoop, this);
}

void AircraftSimulator::stop() {
    if (running_) {
        running_ = false;
        if (simulation_thread_.joinable()) {
            simulation_thread_.join();
        }
    }
}

void AircraftSimulator::simulationLoop() {
    using namespace std::chrono;

    auto next_frame_time = steady_clock::now();
    const auto frame_duration = microseconds(static_cast<int64_t>(1000000.0f / UPDATE_RATE_HZ));

    std::cout << "Simulation loop started" << std::endl;

    while (running_) {
        auto frame_start = steady_clock::now();

        // Update simulation
        updateAircraft(DT);
        updateMissiles(DT);
        generateEvents();

        // Update shared memory
        auto* data = shm_writer_->getData();
        if (data) {
            data->timestamp_us = duration_cast<microseconds>(
                frame_start - start_time_
            ).count();
            data->frame_counter = frame_counter_++;
            data->simulation_running = true;
        }

        // Sleep until next frame
        next_frame_time += frame_duration;
        std::this_thread::sleep_until(next_frame_time);
    }

    // Mark simulation as stopped
    auto* data = shm_writer_->getData();
    if (data) {
        data->simulation_running = false;
    }

    std::cout << "Simulation loop stopped" << std::endl;
}

void AircraftSimulator::createTestScenario() {
    auto* data = shm_writer_->getData();
    if (!data) return;

    // Set reference point (somewhere over Nevada)
    data->reference_longitude = -115.0;
    data->reference_latitude = 36.0;

    // Create friendly fighter
    auto& f16 = data->aircraft[0];
    f16.id = 1;
    f16.active = true;
    std::strcpy(f16.name, "F-16C Viper");
    std::strcpy(f16.callsign, "Viper 1-1");
    f16.type = AircraftType::FIGHTER;
    f16.coalition = Coalition::ALLIES;
    f16.position = {-115.0, 36.0, 5000.0};
    f16.orientation = {0.0f, 5.0f, 0.0f};
    f16.velocity = {200.0, 0.0, 0.0};
    f16.ias = 200.0f;
    f16.tas = 220.0f;
    f16.mach = 0.65f;
    f16.throttle = 0.8f;
    f16.fuel = 3000.0f;
    f16.health = 1.0f;
    f16.afterburner = false;
    f16.landing_gear = false;
    f16.airbrakes = false;
    f16.radar.active = true;
    f16.radar.aircraft_id = 1;
    f16.radar.azimuth = 0.0f;
    f16.radar.elevation = 0.0f;
    f16.radar.range = 100000.0f;
    f16.radar.horizontal_beamwidth = 60.0f;
    f16.radar.vertical_beamwidth = 60.0f;
    f16.radar.locked_target_id = 2;

    // Create enemy fighter
    auto& mig29 = data->aircraft[1];
    mig29.id = 2;
    mig29.active = true;
    std::strcpy(mig29.name, "MiG-29 Fulcrum");
    std::strcpy(mig29.callsign, "Bandit 1");
    mig29.type = AircraftType::FIGHTER;
    mig29.coalition = Coalition::ENEMIES;
    mig29.position = {-115.0, 36.2, 6000.0};
    mig29.orientation = {0.0f, 0.0f, 180.0f};
    mig29.velocity = {-180.0, 0.0, 0.0};
    mig29.ias = 180.0f;
    mig29.tas = 200.0f;
    mig29.mach = 0.59f;
    mig29.throttle = 0.75f;
    mig29.fuel = 2500.0f;
    mig29.health = 1.0f;
    mig29.afterburner = false;
    mig29.landing_gear = false;
    mig29.airbrakes = false;
    mig29.radar.active = true;
    mig29.radar.aircraft_id = 2;
    mig29.radar.azimuth = 0.0f;
    mig29.radar.elevation = 0.0f;
    mig29.radar.range = 80000.0f;
    mig29.radar.horizontal_beamwidth = 60.0f;
    mig29.radar.vertical_beamwidth = 60.0f;
    mig29.radar.locked_target_id = 1;

    data->aircraft_count = 2;
    data->missile_count = 0;

    std::cout << "Test scenario created with 2 aircraft" << std::endl;
}

void AircraftSimulator::updateAircraft(float dt) {
    auto* data = shm_writer_->getData();
    if (!data) return;

    const double DEG_TO_RAD = M_PI / 180.0;
    const double EARTH_RADIUS = 6371000.0; // meters

    for (uint32_t i = 0; i < data->aircraft_count; ++i) {
        auto& aircraft = data->aircraft[i];
        if (!aircraft.active) continue;

        // Simple physics: move aircraft along heading
        double heading_rad = aircraft.orientation.yaw * DEG_TO_RAD;
        double speed = aircraft.tas; // m/s

        // Calculate position change
        double dx = speed * std::sin(heading_rad) * dt;
        double dy = speed * std::cos(heading_rad) * dt;

        // Convert to lat/lon delta
        double lat_rad = aircraft.position.y * DEG_TO_RAD;
        double d_lat = (dy / EARTH_RADIUS) * (180.0 / M_PI);
        double d_lon = (dx / (EARTH_RADIUS * std::cos(lat_rad))) * (180.0 / M_PI);

        aircraft.position.x += d_lon;
        aircraft.position.y += d_lat;

        // Add some gentle maneuvering
        aircraft.orientation.roll = 5.0f * std::sin(frame_counter_ * 0.05f + i);
        aircraft.orientation.pitch = 2.0f * std::cos(frame_counter_ * 0.03f + i);

        // Update radar pointing (simulate scanning)
        aircraft.radar.azimuth = 20.0f * std::sin(frame_counter_ * 0.1f + i);
        aircraft.radar.elevation = 10.0f * std::cos(frame_counter_ * 0.08f + i);

        // Deplete fuel slowly
        aircraft.fuel -= 0.5f * dt;
    }
}

void AircraftSimulator::updateMissiles(float dt) {
    auto* data = shm_writer_->getData();
    if (!data) return;

    const double DEG_TO_RAD = M_PI / 180.0;
    const double EARTH_RADIUS = 6371000.0;

    for (uint32_t i = 0; i < data->missile_count; ++i) {
        auto& missile = data->missiles[i];
        if (!missile.active) continue;

        // Move missile
        double heading_rad = missile.orientation.yaw * DEG_TO_RAD;
        double pitch_rad = missile.orientation.pitch * DEG_TO_RAD;
        double speed = missile.mach * 340.0; // m/s (approximate)

        double horizontal_speed = speed * std::cos(pitch_rad);
        double dx = horizontal_speed * std::sin(heading_rad) * dt;
        double dy = horizontal_speed * std::cos(heading_rad) * dt;
        double dz = speed * std::sin(pitch_rad) * dt;

        double lat_rad = missile.position.y * DEG_TO_RAD;
        double d_lat = (dy / EARTH_RADIUS) * (180.0 / M_PI);
        double d_lon = (dx / (EARTH_RADIUS * std::cos(lat_rad))) * (180.0 / M_PI);

        missile.position.x += d_lon;
        missile.position.y += d_lat;
        missile.position.z += dz;

        // Update time to impact
        if (missile.time_to_impact > 0) {
            missile.time_to_impact -= dt;
            if (missile.time_to_impact <= 0) {
                missile.has_exploded = true;
                addEvent(EventType::MISSILE_HIT, missile.id, missile.target_aircraft_id, "Missile impact");
            }
        }

        // Remove expired missiles
        if (missile.has_exploded || missile.position.z < 0) {
            missile.active = false;
        }
    }
}

void AircraftSimulator::generateEvents() {
    // Fire missile every 10 seconds
    if (frame_counter_ % 500 == 100) {
        fireMissile(1, 2); // F-16 fires at MiG-29
    }

    if (frame_counter_ % 500 == 350) {
        fireMissile(2, 1); // MiG-29 fires at F-16
    }
}

void AircraftSimulator::fireMissile(uint32_t source_aircraft_id, uint32_t target_aircraft_id) {
    auto* data = shm_writer_->getData();
    if (!data || data->missile_count >= MAX_MISSILES) return;

    // Find source aircraft
    AircraftState* source = nullptr;
    for (uint32_t i = 0; i < data->aircraft_count; ++i) {
        if (data->aircraft[i].id == source_aircraft_id) {
            source = &data->aircraft[i];
            break;
        }
    }
    if (!source) return;

    // Create missile
    auto& missile = data->missiles[data->missile_count++];
    missile.id = next_missile_id_++;
    missile.active = true;
    std::strcpy(missile.name, "AIM-120 AMRAAM");
    missile.source_aircraft_id = source_aircraft_id;
    missile.target_aircraft_id = target_aircraft_id;
    missile.position = source->position;
    missile.orientation = source->orientation;
    missile.mach = 4.0f;
    missile.time_to_impact = 15.0f + random_dist_(random_gen_) * 5.0f;
    missile.has_exploded = false;

    char msg[256];
    std::snprintf(msg, sizeof(msg), "%s fires missile at target %u",
                  source->callsign, target_aircraft_id);
    addEvent(EventType::MISSILE_FIRED, source_aircraft_id, target_aircraft_id, msg);

    std::cout << msg << std::endl;
}

void AircraftSimulator::addEvent(EventType type, uint32_t obj1, uint32_t obj2, const char* message) {
    auto* data = shm_writer_->getData();
    if (!data) return;

    auto& buffer = data->event_buffer;
    auto& event = buffer.events[buffer.write_index];

    event.type = type;
    event.timestamp_us = data->timestamp_us;
    event.object_id_1 = obj1;
    event.object_id_2 = obj2;
    std::strncpy(event.message, message, sizeof(event.message) - 1);
    event.message[sizeof(event.message) - 1] = '\0';

    buffer.write_index = (buffer.write_index + 1) % MAX_EVENTS;
    buffer.sequence_number++;
}

} // namespace tactical
