#pragma once

#include <cstdint>
#include <array>

namespace tactical {

// Maximum sizes for arrays
constexpr size_t MAX_AIRCRAFT = 32;
constexpr size_t MAX_MISSILES = 64;
constexpr size_t MAX_RADAR_CONTACTS = 32;
constexpr size_t MAX_NAME_LENGTH = 64;

// Event types
enum class EventType : uint8_t {
    NONE = 0,
    MISSILE_FIRED = 1,
    MISSILE_HIT = 2,
    MISSILE_MISS = 3,
    RADAR_LOCK = 4,
    RADAR_UNLOCK = 5,
    AIRCRAFT_DESTROYED = 6,
    TAKEOFF = 7,
    LANDING = 8
};

// Coalition types
enum class Coalition : uint8_t {
    NEUTRAL = 0,
    ALLIES = 1,
    ENEMIES = 2
};

// Aircraft type
enum class AircraftType : uint8_t {
    FIGHTER = 0,
    BOMBER = 1,
    TRANSPORT = 2,
    HELICOPTER = 3,
    UAV = 4
};

// Vector3D for position and velocity
struct Vector3D {
    double x;  // Longitude (degrees)
    double y;  // Latitude (degrees)
    double z;  // Altitude (meters)
};

// Orientation (Euler angles in degrees)
struct Orientation {
    float roll;   // Roll angle (positive = right wing down)
    float pitch;  // Pitch angle (positive = nose up)
    float yaw;    // Yaw/heading angle (degrees from true north, clockwise)
};

// Radar cone data
struct RadarCone {
    uint32_t aircraft_id;
    bool active;
    float azimuth;              // Degrees
    float elevation;            // Degrees
    float range;                // Meters
    float horizontal_beamwidth; // Degrees
    float vertical_beamwidth;   // Degrees
    uint32_t locked_target_id;  // 0 if no lock
};

// Aircraft state
struct AircraftState {
    uint32_t id;
    bool active;
    char name[MAX_NAME_LENGTH];
    char callsign[MAX_NAME_LENGTH];
    AircraftType type;
    Coalition coalition;

    Vector3D position;
    Orientation orientation;
    Vector3D velocity;  // m/s in local frame (u, v, w)

    float ias;          // Indicated airspeed (m/s)
    float tas;          // True airspeed (m/s)
    float mach;         // Mach number
    float aoa;          // Angle of attack (degrees)
    float throttle;     // 0.0 to 1.0
    float fuel;         // Fuel weight (kg)
    float health;       // 0.0 to 1.0

    bool afterburner;
    bool landing_gear;
    bool airbrakes;

    RadarCone radar;
};

// Missile state
struct MissileState {
    uint32_t id;
    bool active;
    char name[MAX_NAME_LENGTH];

    uint32_t source_aircraft_id;
    uint32_t target_aircraft_id;

    Vector3D position;
    Orientation orientation;
    Vector3D velocity;

    float mach;
    float time_to_impact;  // Seconds, -1 if unknown
    bool has_exploded;
};

// Event data
struct Event {
    EventType type;
    uint64_t timestamp_us;  // Microseconds since epoch
    uint32_t object_id_1;
    uint32_t object_id_2;
    char message[256];
};

// Ring buffer for events
constexpr size_t MAX_EVENTS = 128;

struct EventBuffer {
    std::array<Event, MAX_EVENTS> events;
    uint32_t write_index;
    uint32_t read_index;
    uint32_t sequence_number;
};

// Main shared memory structure
struct SharedMemoryData {
    // Header
    uint32_t magic;           // 0x54415654 ("TAVT")
    uint32_t version;         // Protocol version
    uint64_t timestamp_us;    // Simulation time (microseconds)
    uint32_t frame_counter;
    bool simulation_running;

    // Reference point for coordinate system
    double reference_longitude;
    double reference_latitude;

    // Aircraft data
    std::array<AircraftState, MAX_AIRCRAFT> aircraft;
    uint32_t aircraft_count;

    // Missile data
    std::array<MissileState, MAX_MISSILES> missiles;
    uint32_t missile_count;

    // Event buffer
    EventBuffer event_buffer;

    // Padding for future expansion
    uint8_t reserved[1024];
};

// Constants
constexpr uint32_t SHARED_MEMORY_MAGIC = 0x54415654;
constexpr uint32_t SHARED_MEMORY_VERSION = 1;
constexpr const char* SHARED_MEMORY_NAME = "TacticalViewSharedMemory";

} // namespace tactical
