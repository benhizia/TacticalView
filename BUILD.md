# Build Instructions

## Windows Build (Visual Studio)

### Prerequisites

1. Install Visual Studio 2017 or later with C++ desktop development
2. Install CMake 3.15 or later (https://cmake.org/download/)
3. Install Git for Windows (optional, for cloning)

### Build Steps

#### Option 1: Command Line

```powershell
# Open "x64 Native Tools Command Prompt for VS 2019" (or your VS version)

# Navigate to project directory
cd C:\path\to\TacticalView

# Create build directory
mkdir build
cd build

# Generate Visual Studio solution
cmake .. -G "Visual Studio 16 2019" -A x64

# Build Release configuration
cmake --build . --config Release

# Or build Debug configuration
cmake --build . --config Debug
```

Executables will be in:
- `build\simulator\Release\simulator.exe`
- `build\tacview_wrapper\Release\tacview_wrapper.exe`

#### Option 2: CMake GUI

1. Open CMake GUI
2. **Where is the source code**: Browse to `TacticalView` folder
3. **Where to build the binaries**: Browse to `TacticalView/build` folder
4. Click **Configure**
5. Select generator: "Visual Studio 16 2019" (or your version)
6. Select platform: x64
7. Click **Finish**
8. Click **Generate**
9. Click **Open Project** to open Visual Studio
10. In Visual Studio, select **Release** configuration
11. Build → Build Solution (or press F7)

#### Option 3: Visual Studio Code

1. Install "CMake Tools" extension
2. Open project folder in VS Code
3. Press Ctrl+Shift+P and select "CMake: Configure"
4. Select kit: "Visual Studio ... - amd64"
5. Press F7 or click "Build" in status bar

## Windows Build (MinGW)

### Prerequisites

1. Install MinGW-w64 (https://www.mingw-w64.org/)
2. Install CMake 3.15 or later
3. Add MinGW `bin` directory to PATH

### Build Steps

```bash
# Open Command Prompt or PowerShell

# Navigate to project directory
cd C:\path\to\TacticalView

# Create build directory
mkdir build
cd build

# Generate MinGW Makefiles
cmake .. -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build .

# Or use mingw32-make directly
mingw32-make -j4
```

Executables will be in:
- `build\simulator\simulator.exe`
- `build\tacview_wrapper\tacview_wrapper.exe`

## Linux Build (for development/testing)

**Note**: The application is designed for Windows (shared memory implementation), but can be adapted for Linux.

### Prerequisites

```bash
sudo apt-get update
sudo apt-get install build-essential cmake g++
```

### Build Steps

```bash
cd /path/to/TacticalView

mkdir build
cd build

cmake .. -DCMAKE_BUILD_TYPE=Release

make -j$(nproc)
```

On Linux, the shared memory implementation uses POSIX shared memory (`shm_open`).

## Build Configurations

### Release (Optimized)

```bash
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
```

- Optimizations enabled (-O3)
- No debug symbols
- Best performance

### Debug (Development)

```bash
cmake .. -DCMAKE_BUILD_TYPE=Debug
cmake --build . --config Debug
```

- Debug symbols included
- No optimizations
- Better for debugging

### RelWithDebInfo (Profiling)

```bash
cmake .. -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build . --config RelWithDebInfo
```

- Optimizations + debug symbols
- Good for profiling

## CMake Options

```bash
# Disable examples
cmake .. -DBUILD_EXAMPLES=OFF

# Set custom C++ standard (default is C++17)
cmake .. -DCMAKE_CXX_STANDARD=20

# Verbose build output
cmake --build . --verbose
```

## Verifying the Build

After building, verify executables exist:

**Windows:**
```powershell
dir build\simulator\Release\simulator.exe
dir build\tacview_wrapper\Release\tacview_wrapper.exe
```

**Linux:**
```bash
ls -lh build/simulator/simulator
ls -lh build/tacview_wrapper/tacview_wrapper
```

## Cleaning the Build

```bash
# Remove build directory
rm -rf build

# Or on Windows
rmdir /s /q build
```

## Common Build Issues

### Issue: "CMake not found"

**Solution**: Add CMake to PATH, or use full path:
```powershell
"C:\Program Files\CMake\bin\cmake.exe" ..
```

### Issue: "No CMAKE_CXX_COMPILER could be found"

**Solution**:
- Install Visual Studio with C++ desktop development
- Or use "x64 Native Tools Command Prompt"
- Or specify compiler manually:
  ```bash
  cmake .. -DCMAKE_CXX_COMPILER=g++
  ```

### Issue: "Cannot open include file: 'windows.h'"

**Solution**: Use Visual Studio Command Prompt, not regular cmd

### Issue: "unresolved external symbol WSAStartup"

**Solution**: Linking issue, should be fixed in CMakeLists.txt. Verify:
```cmake
target_link_libraries(tacview_wrapper PRIVATE ws2_32)
```

### Issue: Build succeeds but executable crashes

**Solution**:
- Make sure to run simulator.exe FIRST
- Then run tacview_wrapper.exe
- Check that shared memory is created

## Cross-Compilation

To cross-compile for Windows from Linux using MinGW:

```bash
sudo apt-get install mingw-w64

mkdir build-mingw
cd build-mingw

cmake .. \
  -DCMAKE_TOOLCHAIN_FILE=../cmake/mingw-w64-x86_64.cmake \
  -DCMAKE_BUILD_TYPE=Release

make -j$(nproc)
```

## IDE Integration

### Visual Studio

Open `build/TacticalView.sln` after running CMake configure

### CLion

CLion has native CMake support. Just open the project folder.

### Qt Creator

File → Open File or Project → Select `CMakeLists.txt`

### Visual Studio Code

1. Install "C/C++" and "CMake Tools" extensions
2. Open project folder
3. Configure and build using CMake Tools

## Next Steps

After successful build, see [README.md](README.md) for running instructions.
