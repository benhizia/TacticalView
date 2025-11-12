# TacticalView - TacView SDK Integration

A complete C++17 system for real-time aircraft simulation with TacView integration using shared memory IPC.

## Architecture

```
┌─────────────────┐     Shared Memory      ┌──────────────────┐     TCP/IP (Port 42674)     ┌──────────┐
│   Simulator     │ ──────────────────────> │  TacView Wrapper │ ─────────────────────────> │  TacView │
│   (50 Hz)       │                         │                  │                             │  Client  │
└─────────────────┘                         └──────────────────┘                             └──────────┘
```

### Components

1. **Simulator (`simulator/`)**: C++ application that simulates aircraft, missiles, and events at 50 Hz
   - Publishes data to shared memory
   - Simulates F-16 vs MiG-29 engagement
   - Generates missile firing events and radar tracking

2. **TacView Wrapper (`tacview_wrapper/`)**: TCP/IP server that reads shared memory and streams to TacView
   - Implements TacView Real-Time Telemetry protocol
   - Converts simulation data to ACMI 2.2 format
   - Supports multiple TacView clients

3. **Shared Memory Protocol (`include/`)**: Common data structures
   - Aircraft state (position, orientation, velocity, radar)
   - Missile state (position, trajectory, target)
   - Event system (missile firing, hits, etc.)

## Features

- **Real-time simulation** at 50 Hz
- **Shared memory IPC** for high-performance data transfer
- **ACMI 2.2 format** compliance
- **Full aircraft state**: position, orientation, velocity, IAS/TAS/Mach, fuel
- **Radar simulation**: azimuth, elevation, range, beamwidth, target lock
- **Missile tracking**: trajectory, target, time-to-impact
- **Event system**: missile firing, hits, radar locks, etc.
- **Multi-client support**: multiple TacView instances can connect

## Requirements

- **Windows**: Windows 7 or later, Visual Studio 2017+ or MinGW with C++17
- **CMake**: 3.15 or later
- **TacView**: TacView 1.6+ (for real-time telemetry feature)

## Building on Windows

### Using Visual Studio

```bash
mkdir build
cd build
cmake .. -G "Visual Studio 16 2019" -A x64
cmake --build . --config Release
```

### Using MinGW

```bash
mkdir build
cd build
cmake .. -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build .
```

### Using CMake GUI

1. Open CMake GUI
2. Set source directory to the project root
3. Set build directory to `build`
4. Click "Configure" and select your generator
5. Click "Generate"
6. Open the generated solution/makefiles and build

## Running the System

### Step 1: Start the Simulator

```bash
cd build/simulator/Release  # or Debug
simulator.exe
```

You should see:
```
========================================
  TacticalView Aircraft Simulator
========================================

Simulation running. Press Ctrl+C to stop...

Scenario:
  - F-16C Viper (Friendly) vs MiG-29 Fulcrum (Enemy)
  - Missiles fire periodically
  - Radar tracking active
```

### Step 2: Start the TacView Wrapper

In a separate terminal:

```bash
cd build/tacview_wrapper/Release  # or Debug
tacview_wrapper.exe
```

You should see:
```
========================================
  TacticalView TacView Wrapper
========================================

TacView server running on port 42674
Connect TacView to: localhost:42674

Instructions:
  1. Open TacView
  2. Go to File -> Connect to Remote Host...
  3. Enter hostname: localhost
  4. Enter port: 42674
  5. Click Connect
```

### Step 3: Connect TacView

1. Open TacView application
2. Go to **File → Connect to Remote Host...**
3. Enter:
   - **Hostname**: `localhost`
   - **Port**: `42674`
4. Click **Connect**

You should now see the real-time simulation in TacView!

## Shared Memory Protocol

The system uses Windows named memory mapping for IPC:

- **Name**: `TacticalViewSharedMemory`
- **Size**: ~256 KB
- **Format**: Binary C++ struct (see `include/shared_memory_protocol.h`)

### Data Structure

```cpp
struct SharedMemoryData {
    uint32_t magic;              // 0x54415654 ("TAVT")
    uint32_t version;            // Protocol version
    uint64_t timestamp_us;       // Simulation time
    uint32_t frame_counter;
    bool simulation_running;

    // Aircraft (up to 32)
    AircraftState aircraft[32];
    uint32_t aircraft_count;

    // Missiles (up to 64)
    MissileState missiles[64];
    uint32_t missile_count;

    // Events (ring buffer, 128 entries)
    EventBuffer event_buffer;
};
```

## ACMI 2.2 Format

The wrapper converts simulation data to ACMI 2.2 format:

```
FileType=text/acmi/tacview
FileVersion=2.2
0,ReferenceTime=2025-01-10T12:00:00Z
#0.00
1,T=-115.0|36.0|5000.0|0.0|5.0|0.0,Name=F-16C Viper,Type=Air+FixedWing+Fighter,...
2,T=-115.0|36.2|6000.0|0.0|0.0|180.0,Name=MiG-29 Fulcrum,Type=Air+FixedWing+Fighter,...
```

### Supported Properties

**Aircraft:**
- Position (longitude, latitude, altitude)
- Orientation (roll, pitch, yaw)
- IAS, TAS, Mach, AOA
- Throttle, Fuel
- Radar (mode, azimuth, elevation, range, beamwidth, locked target)
- Afterburner, landing gear, airbrakes

**Missiles:**
- Position and orientation
- Velocity (Mach)
- Parent aircraft
- Locked target

**Events:**
- Missile fired
- Missile hit/miss
- Radar lock/unlock
- Aircraft destroyed

## Customization

### Adding Your Own Aircraft

Edit `simulator/aircraft_simulator.cpp`, function `createTestScenario()`:

```cpp
auto& myAircraft = data->aircraft[0];
myAircraft.id = 1;
myAircraft.active = true;
std::strcpy(myAircraft.name, "My Aircraft");
myAircraft.position = {longitude, latitude, altitude_meters};
// ... set other properties
```

### Changing Update Rate

Edit `simulator/aircraft_simulator.h`:

```cpp
static constexpr float UPDATE_RATE_HZ = 50.0f;  // Change to desired rate
```

### Custom Events

Use `addEvent()` in the simulator:

```cpp
addEvent(EventType::MISSILE_FIRED, source_id, target_id, "Custom message");
```

## Integration with Your Simulator

To integrate with your existing C++ simulator:

1. **Include the shared memory protocol**:
   ```cpp
   #include "shared_memory_protocol.h"
   ```

2. **Create a writer** (see `simulator/aircraft_simulator.cpp`):
   ```cpp
   SharedMemoryWriter writer(SHARED_MEMORY_NAME);
   writer.initialize();
   ```

3. **Update data at 50 Hz**:
   ```cpp
   auto* data = writer.getData();
   data->aircraft[0].position = {lon, lat, alt};
   // ... update other fields
   ```

4. **Run the TacView wrapper** to stream to TacView

## Troubleshooting

### "Failed to create/open file mapping"

- Make sure only one instance of the simulator is running
- On Linux, check `/dev/shm/` for stale shared memory segments

### "Failed to initialize shared memory reader"

- Start the **simulator** first, then the wrapper
- The simulator creates the shared memory segment

### TacView doesn't connect

- Check firewall settings (allow port 42674)
- Verify the wrapper is running and listening
- Try 127.0.0.1 instead of localhost

### No data in TacView

- Check that `simulation_running` is true
- Verify aircraft `active` flag is set
- Check TacView's time controls (play/pause)

## Performance

- **Update rate**: 50 Hz (20ms period)
- **Latency**: < 1ms (shared memory) + network latency
- **Memory**: ~256 KB shared memory
- **CPU**: < 1% on modern systems

## License

MIT License - see LICENSE file for details

## References

- [TacView Real-Time Telemetry Documentation](https://www.tacview.net/documentation/realtime/en/)
- [ACMI 2.2 Format Specification](https://www.tacview.net/documentation/acmi/en/)
- TacView SDK (Enterprise edition)

## Support

For issues, questions, or contributions, please open an issue on GitHub.
