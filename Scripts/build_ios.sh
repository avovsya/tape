#!/bin/bash

# TapeVST - iOS Build Script
# Generates Xcode project for iOS deployment (AUv3 + Standalone)

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"

echo "TapeVST - iOS Build Script"
echo "=========================="

# Check dependencies
if ! command -v xcodebuild &> /dev/null; then
    echo "Error: Xcode is not installed"
    exit 1
fi

if ! command -v cmake &> /dev/null; then
    echo "Error: CMake is not installed. Run: brew install cmake"
    exit 1
fi

# Clean previous iOS build
if [ -d "$PROJECT_ROOT/build_ios" ]; then
    echo "Cleaning previous iOS build..."
    rm -rf "$PROJECT_ROOT/build_ios"
fi

# Create build directory
mkdir -p "$PROJECT_ROOT/build_ios"
cd "$PROJECT_ROOT/build_ios"

# Apple Developer Team ID
TEAM_ID="459NG4GM5R"

echo "Generating Xcode project for iOS..."
echo "Team ID: ${TEAM_ID}"

cmake -G Xcode \
    -DBUILD_FOR_IOS=ON \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0 \
    -DCMAKE_OSX_ARCHITECTURES=arm64 \
    -DDEVELOPMENT_TEAM_ID="${TEAM_ID}" \
    -DCMAKE_XCODE_ATTRIBUTE_CODE_SIGN_STYLE="Automatic" \
    -DCMAKE_XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY="iPhone Developer" \
    -DCMAKE_XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY="1,2" \
    -DCMAKE_XCODE_ATTRIBUTE_ONLY_ACTIVE_ARCH="NO" \
    ..

if [ $? -eq 0 ]; then
    echo ""
    echo "Xcode project generated successfully!"

    # Replace auto-generated Standalone scheme with fixed version that builds both AUv3 and Standalone
    if [ -f "$PROJECT_ROOT/Resources/XcodeSchemes/TapeVST_Standalone.xcscheme" ]; then
        echo "Installing fixed Standalone scheme (builds AUv3 + Standalone)..."
        cp "$PROJECT_ROOT/Resources/XcodeSchemes/TapeVST_Standalone.xcscheme" \
           "$PROJECT_ROOT/build_ios/TapeVST.xcodeproj/xcshareddata/xcschemes/"
        echo "Standalone scheme configured to build and embed AUv3"
    fi

    echo ""
    echo "Next Steps:"
    echo "1. Open TapeVST.xcodeproj in Xcode"
    echo "2. Select your iOS device"
    echo "3. Choose scheme: TapeVST_Standalone"
    echo "4. Build and run (Cmd+R)"
    echo "5. After install, AUv3 will be available in AUM/GarageBand"
    echo ""
    echo "Scheme: TapeVST_Standalone"
    echo "  - Builds both Standalone app AND AUv3 extension"
    echo "  - Runs the Standalone app"
    echo "  - AUv3 is embedded and registered with iOS"
    echo ""
    echo "Project: $PROJECT_ROOT/build_ios/TapeVST.xcodeproj"

    # Open Xcode
    open "$PROJECT_ROOT/build_ios/TapeVST.xcodeproj"
else
    echo "Failed to generate Xcode project"
    exit 1
fi
