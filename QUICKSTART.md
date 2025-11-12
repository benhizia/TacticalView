# Quick Start Guide

Get TacticalView running in 5 minutes!

## 1. Build the Project

### Windows (Visual Studio)

```powershell
mkdir build
cd build
cmake .. -G "Visual Studio 16 2019" -A x64
cmake --build . --config Release
```

### Windows (MinGW)

```bash
mkdir build
cd build
cmake .. -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build .
```

## 2. Run the Simulator

Open a terminal and run:

```bash
cd build/simulator/Release
simulator.exe
```

You should see:
```
========================================
  TacticalView Aircraft Simulator
========================================

Aircraft Simulator initialized successfully
Shared memory: TacticalViewSharedMemory
Update rate: 50 Hz
Test scenario created with 2 aircraft
Simulation loop started
Simulation running. Press Ctrl+C to stop...
```

**Keep this terminal open!**

## 3. Run the TacView Wrapper

Open a **second terminal** and run:

```bash
cd build/tacview_wrapper/Release
tacview_wrapper.exe
```

You should see:
```
========================================
  TacticalView TacView Wrapper
========================================

Connecting to shared memory: TacticalViewSharedMemory
Shared memory connected successfully
TacView server running on port 42674
Connect TacView to: localhost:42674
```

**Keep this terminal open too!**

## 4. Connect TacView

1. **Open TacView** (download from https://www.tacview.net/ if you don't have it)

2. In TacView menu: **File → Connect to Remote Host...**

3. Enter connection details:
   - **Hostname**: `localhost`
   - **Port**: `42674`
   - **Password**: (leave empty)

4. Click **Connect**

5. **You should now see the live simulation!**
   - F-16C Viper (Blue, friendly)
   - MiG-29 Fulcrum (Red, enemy)
   - Missiles firing periodically
   - Radar cones tracking targets

## What You Should See

- **Two aircraft** flying towards each other
- **Radar cones** pointing at the opposing aircraft
- **Missiles** launching every ~10 seconds
- **Event messages** in TacView's event log
- **Real-time updates** at 50 Hz

## Controls in TacView

- **Mouse**: Rotate view
- **Mouse Wheel**: Zoom
- **Right Click + Drag**: Pan
- **Space**: Play/Pause
- **Click on aircraft**: Select and view details
- **Timeline slider**: Scrub through time (works in real-time mode too!)

## Stopping the System

1. In TacView: Disconnect (File → Disconnect)
2. In wrapper terminal: Press **Ctrl+C**
3. In simulator terminal: Press **Ctrl+C**

## Troubleshooting

### Problem: "Failed to initialize shared memory reader"

**Solution**: Start the **simulator first**, then the wrapper. The simulator creates the shared memory.

### Problem: TacView shows "Connection failed"

**Solutions**:
- Check that the wrapper is running
- Try `127.0.0.1` instead of `localhost`
- Check firewall (allow port 42674)
- Make sure TacView version supports real-time telemetry (1.6+)

### Problem: TacView connects but shows no data

**Solutions**:
- Check that simulator is running and showing "Simulation running"
- In TacView, press Space to ensure playback is active
- Check TacView's time controls are not paused
- Verify in wrapper terminal that client connected

### Problem: Build errors

**Solution**: See [BUILD.md](BUILD.md) for detailed build instructions

## Next Steps

- **Customize the scenario**: Edit `simulator/aircraft_simulator.cpp`
- **Add more aircraft**: Increase count in `createTestScenario()`
- **Change behavior**: Modify `updateAircraft()` and `updateMissiles()`
- **Integrate your sim**: See "Integration with Your Simulator" in [README.md](README.md)

## Need Help?

- Read the full [README.md](README.md)
- Check [BUILD.md](BUILD.md) for build issues
- Review TacView documentation: https://www.tacview.net/documentation/

## System Architecture

```
┌──────────────────┐
│   simulator.exe  │  ← Start FIRST
│   (50 Hz loop)   │
└────────┬─────────┘
         │
         │ Writes to
         ▼
┌─────────────────────────┐
│   Shared Memory         │
│ (TacticalViewSharedMem) │
└────────┬────────────────┘
         │
         │ Reads from
         ▼
┌──────────────────────┐
│ tacview_wrapper.exe  │  ← Start SECOND
│ (TCP Server :42674)  │
└────────┬─────────────┘
         │
         │ Streams ACMI
         ▼
┌──────────────────┐
│   TacView.exe    │  ← Connect THIRD
│   (Client)       │
└──────────────────┘
```

Enjoy your real-time tactical view! 🚀✈️
