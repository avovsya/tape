#!/bin/bash

# Build script for TapeVST (iOS)

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"

echo "Generating Xcode project for iOS..."

# Create iOS build directory
mkdir -p "$PROJECT_DIR/build_ios"
cd "$PROJECT_DIR/build_ios"

# Configure with CMake for iOS
cmake .. -G Xcode -DBUILD_FOR_IOS=ON

echo ""
echo "Xcode project generated!"
echo "Open: $PROJECT_DIR/build_ios/TapeVST.xcodeproj"
echo ""
echo "To build from command line:"
echo "  xcodebuild -project TapeVST.xcodeproj -scheme TapeVST_Standalone -configuration Release -sdk iphoneos"
