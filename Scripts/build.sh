#!/bin/bash

# Build script for TapeVST (macOS)

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
BUILD_TYPE="Debug"

# Parse arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        --release)
            BUILD_TYPE="Release"
            shift
            ;;
        --clean)
            rm -rf "$PROJECT_DIR/build"
            echo "Cleaned build directory"
            shift
            ;;
        *)
            echo "Unknown option: $1"
            echo "Usage: $0 [--release] [--clean]"
            exit 1
            ;;
    esac
done

echo "Building TapeVST ($BUILD_TYPE)..."

# Create build directory
mkdir -p "$PROJECT_DIR/build"
cd "$PROJECT_DIR/build"

# Configure with CMake
cmake .. -DCMAKE_BUILD_TYPE=$BUILD_TYPE

# Build
cmake --build . --config $BUILD_TYPE --parallel $(sysctl -n hw.ncpu)

echo ""
echo "Build complete!"
echo "VST3: $PROJECT_DIR/build/TapeVST_artefacts/$BUILD_TYPE/VST3/Tape VST.vst3"
echo "Standalone: $PROJECT_DIR/build/TapeVST_artefacts/$BUILD_TYPE/Standalone/Tape VST.app"
