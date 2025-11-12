# TacticalView Architecture

## Overview

TacticalView is a high-performance real-time aircraft simulation system that integrates with TacView using shared memory IPC and the ACMI 2.2 protocol.

## System Components

### 1. Simulator Application

**Location**: `simulator/`

**Purpose**: Generates real-time aircraft, missile, and event data at 50 Hz

**Key Files**:
- `main.cpp` - Entry point, signal handling
- `aircraft_simulator.h/cpp` - Core simulation logic
- `CMakeLists.txt` - Build configuration

**Responsibilities**:
- Create and manage shared memory segment
- Simulate aircraft physics (position, velocity, orientation)
- Simulate missile trajectories
- Generate events (missile firing, hits, etc.)
- Update shared memory at 50 Hz

**Data Flow**:
```
Initialize → Create Shared Memory → Simulation Loop (50 Hz)
                                         ↓
                            Update Aircraft State
                            Update Missile State
                            Generate Events
                            Write to Shared Memory
```

### 2. TacView Wrapper Application

**Location**: `tacview_wrapper/`

**Purpose**: Bridge between shared memory and TacView via TCP/IP

**Key Files**:
- `main.cpp` - Entry point
- `tacview_server.h/cpp` - TCP server, client management
- `acmi_formatter.h/cpp` - ACMI 2.2 format conversion
- `CMakeLists.txt` - Build configuration

**Responsibilities**:
- Read shared memory (created by simulator)
- Implement TacView Real-Time Telemetry protocol
- Accept TCP connections from TacView clients (port 42674)
- Perform handshake (XtraLib.Stream.0 protocol)
- Convert simulation data to ACMI 2.2 format
- Stream data to connected clients at 50 Hz

**Data Flow**:
```
Initialize → Open Shared Memory → Start TCP Server (port 42674)
                                         ↓
                              Wait for TacView Connection
                                         ↓
                              Perform Handshake
                                         ↓
                              Broadcast Loop (50 Hz)
                                         ↓
                    Read Shared Memory → Format ACMI → Send to Clients
```

### 3. Shared Memory Protocol

**Location**: `include/shared_memory_protocol.h`

**Purpose**: Define common data structures for IPC

**Key Structures**:

```cpp
// Main container
struct SharedMemoryData {
    uint32_t magic;           // Verification
    uint32_t version;
    uint64_t timestamp_us;
    uint32_t frame_counter;
    bool simulation_running;

    AircraftState aircraft[32];
    MissileState missiles[64];
    EventBuffer event_buffer;
};

// Aircraft with full state
struct AircraftState {
    uint32_t id;
    Vector3D position;        // Lon/Lat/Alt
    Orientation orientation;  // Roll/Pitch/Yaw
    Vector3D velocity;
    float ias, tas, mach, aoa;
    RadarCone radar;
    // ... more fields
};

// Missile tracking
struct MissileState {
    uint32_t id;
    uint32_t source_aircraft_id;
    uint32_t target_aircraft_id;
    Vector3D position;
    float mach;
    float time_to_impact;
};

// Event system
struct Event {
    EventType type;
    uint64_t timestamp_us;
    uint32_t object_id_1;
    uint32_t object_id_2;
    char message[256];
};
```

## Communication Protocols

### Shared Memory IPC

**Platform**: Windows Named Memory Mapping / POSIX Shared Memory

**Segment Name**: `TacticalViewSharedMemory`

**Size**: ~256 KB (sizeof(SharedMemoryData))

**Access Pattern**:
- **Simulator**: Read/Write (creates segment)
- **Wrapper**: Read-only (opens existing segment)

**Synchronization**:
- Lock-free design
- Single writer (simulator)
- Single reader (wrapper)
- Atomic updates at frame boundaries

### TacView Real-Time Telemetry Protocol

**Transport**: TCP/IP

**Port**: 42674 (default TacView telemetry port)

**Protocol Version**: `Tacview.RealTimeTelemetry.0`

**Handshake Sequence**:

```
Server → Client:
  "XtraLib.Stream.0\n"
  "Tacview.RealTimeTelemetry.0\n"
  "TacticalView Server\n"
  "\n"
  "\0"

Client → Server:
  "XtraLib.Stream.0\n"
  "Tacview.RealTimeTelemetry.0\n"
  "<client_name>\n"
  "<password_hash_hex>\n"
  "\0"
```

**Data Format**: ACMI 2.2 (UTF-8 text)

**Update Rate**: 50 Hz (20ms interval)

## ACMI 2.2 Format

### Structure

```
FileType=text/acmi/tacview
FileVersion=2.2
0,ReferenceTime=<ISO8601>
0,Author=TacticalView Simulator
0,ReferenceLongitude=<lon>
0,ReferenceLatitude=<lat>

#<time_seconds>
<object_id>,<property>=<value>,<property>=<value>,...
<object_id>,<property>=<value>,...
-<removed_object_id>

#<time_seconds>
...
```

### Coordinate System

**Spherical Coordinates**:
- Longitude: degrees, positive East
- Latitude: degrees, positive North
- Altitude: meters above sea level

**Orientation (Euler angles)**:
- Roll: degrees, positive = right wing down
- Pitch: degrees, positive = nose up
- Yaw: degrees clockwise from true North (0-360)

**Format**: `T=lon|lat|alt|roll|pitch|yaw`

### Supported Properties

**Global (Object ID 0)**:
- `ReferenceTime` - UTC timestamp (ISO 8601)
- `ReferenceLongitude` / `ReferenceLatitude` - Map center
- `Author`, `Title`, `Category` - Metadata

**Aircraft**:
- `T` - Transform (position + orientation)
- `Name`, `CallSign` - Identification
- `Type` - Object type (Air+FixedWing+Fighter)
- `Coalition` - Allies/Enemies/Neutral
- `Color` - Display color
- `IAS`, `TAS`, `Mach` - Airspeed
- `AOA` - Angle of attack
- `Throttle`, `FuelWeight` - Engine/fuel
- `Afterburner`, `LandingGear`, `AirBrakes` - Flags
- `RadarMode`, `RadarAzimuth`, `RadarElevation` - Radar
- `RadarRange`, `RadarHorizontalBeamwidth` - Radar cone
- `LockedTarget` - Target ID

**Missiles**:
- `T` - Transform
- `Name` - Weapon name
- `Type` - Weapon+Missile
- `Parent` - Source aircraft ID
- `Mach` - Speed
- `LockedTarget` - Target ID

**Events**:
- `Event=Message|<id>|<id>|<text>` - Generic message
- `Event=Destroyed|<id>` - Destruction
- `Event=TakenOff|<id>` - Takeoff
- `Event=Landed|<id>` - Landing

## Threading Model

### Simulator

```
Main Thread
  ├─ Initialize shared memory
  ├─ Create scenario
  └─ Start simulation thread

Simulation Thread (50 Hz)
  ├─ Update aircraft physics
  ├─ Update missile trajectories
  ├─ Generate events
  └─ Write to shared memory
```

### TacView Wrapper

```
Main Thread
  ├─ Initialize shared memory reader
  ├─ Initialize TCP server
  └─ Wait for shutdown signal

Accept Thread
  ├─ Listen for connections
  ├─ Accept client socket
  ├─ Perform handshake
  └─ Add to client list

Broadcast Thread (50 Hz)
  ├─ Read shared memory
  ├─ Format ACMI data
  └─ Send to all clients
```

## Performance Characteristics

**Latency**:
- Shared memory: < 1 µs
- TCP localhost: < 1 ms
- End-to-end: ~20-40 ms (limited by 50 Hz update rate)

**Throughput**:
- Shared memory: ~256 KB @ 50 Hz = 12.8 MB/s
- ACMI text output: ~5-10 KB per frame = 250-500 KB/s
- TCP: negligible for local connection

**CPU Usage**:
- Simulator: < 0.5% (one core)
- Wrapper: < 0.5% (one core)
- Total: < 1% on modern systems

**Memory**:
- Shared memory: 256 KB
- Simulator: ~2 MB
- Wrapper: ~3 MB (includes TCP buffers)
- Total: < 6 MB

## Extensibility

### Adding New Aircraft Properties

1. Add field to `AircraftState` in `shared_memory_protocol.h`
2. Update aircraft in simulator (`aircraft_simulator.cpp`)
3. Format property in `acmi_formatter.cpp`

### Adding New Event Types

1. Add to `EventType` enum in `shared_memory_protocol.h`
2. Generate event in simulator (`addEvent()`)
3. Format event in `acmi_formatter.cpp` (`formatEvent()`)

### Integrating External Simulator

Replace `simulator/` with your own application:

```cpp
#include "shared_memory_protocol.h"

// Initialize
SharedMemoryWriter writer(SHARED_MEMORY_NAME);
writer.initialize();

// Update loop (50 Hz)
while (running) {
    auto* data = writer.getData();

    // Update from your sim
    data->aircraft[0].position = getAircraftPosition();
    data->aircraft[0].orientation = getAircraftOrientation();
    // ... more updates

    sleep(20ms);
}
```

### Custom TacView Properties

Extend `ACMIFormatter::formatAircraft()`:

```cpp
oss << ",CustomProperty=" << aircraft.custom_value;
```

## Error Handling

**Shared Memory**:
- Simulator: Creates segment, fails if already exists
- Wrapper: Opens segment, fails if doesn't exist
- Solution: Start simulator first

**TCP Connections**:
- Handshake failure: Client disconnected immediately
- Send failure: Client removed from list
- Socket errors: Logged, continue serving other clients

**Simulation**:
- Invalid data: Clamped or ignored
- Array overflow: Prevented by MAX_* constants
- Event buffer overflow: Ring buffer, oldest overwritten

## Security Considerations

**Shared Memory**:
- No authentication (local only)
- Read-only access for wrapper (principle of least privilege)
- Fixed size (no buffer overflow)

**TCP Server**:
- No password by default (for testing)
- Can add password via handshake (CRC-64-ECMA hash)
- Localhost only recommended for security
- Firewall: Block port 42674 from external networks

**ACMI Data**:
- Text format (human readable, no binary exploits)
- Escaped special characters (no injection)
- No user input (static scenario)

## Future Enhancements

- **Multi-aircraft groups**: Formations, squadrons
- **Ground units**: Tanks, SAMs, ships
- **Weather effects**: Wind, clouds, visibility
- **Multiplayer**: Multiple simulators → single wrapper
- **Recording**: Save ACMI files for replay
- **Compression**: GZIP compression for network efficiency
- **Authentication**: Secure connections with passwords
- **Web UI**: Browser-based monitoring dashboard

## References

- TacView documentation: https://www.tacview.net/documentation/
- ACMI format spec: https://www.tacview.net/documentation/acmi/en/
- Real-time telemetry: https://www.tacview.net/documentation/realtime/en/
