#!/bin/bash

# Tree Performance Analysis System - Full Run Script
# This script builds, tests, runs the analyzer, starts the backend, and opens the dashboard

set -e  # Exit on any error

PROJECT_DIR="/home/niraj/Projects /college projects /DS_Actual_CP-main"
BUILD_DIR="$PROJECT_DIR/build"
BACKEND_DIR="$PROJECT_DIR/backend"

echo "🚀 Starting Tree Performance Analysis System..."

# 1. Build the C++ project
echo "📦 Building C++ project..."
cd "$PROJECT_DIR"
mkdir -p build
cd build
cmake ..
cmake --build .

# 2. Run tests
echo "🧪 Running tests..."
ctest --output-on-failure

# 3. Generate performance metrics
echo "📊 Generating performance metrics..."
cd "$PROJECT_DIR"
./build/TreeAnalyzer

# 4. Install backend dependencies and start server
echo "🌐 Starting backend server..."
cd "$BACKEND_DIR"
npm install
node server.js &
BACKEND_PID=$!

# 5. Open dashboard
echo "📱 Opening dashboard..."
xdg-open "$PROJECT_DIR/dashboard/index.html" &
xdg-open "$PROJECT_DIR/dashboard/manual.html" &
xdg-open "$PROJECT_DIR/dashboard/applications.html" &

echo "✅ Full system is now running!"
echo "📊 Performance Dashboard: $PROJECT_DIR/dashboard/index.html"
echo "🎮 Manual Simulation: $PROJECT_DIR/dashboard/manual.html"
echo "🏢 Applications Demo: $PROJECT_DIR/dashboard/applications.html"
echo "🔌 Backend API: http://localhost:3000"
echo ""
echo "Press Ctrl+C to stop the backend server"

# Wait for backend to keep running
wait $BACKEND_PID