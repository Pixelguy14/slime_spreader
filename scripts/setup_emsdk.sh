#!/bin/bash

# Slime Spreader - Emscripten Setup Script
# This script automates the installation of the Emscripten SDK locally in the include/ folder
# so developers can easily compile the WebAssembly version of the game.

set -e

echo "=========================================="
echo "    Slime Spreader - WASM Toolchain setup "
echo "=========================================="

echo "1. Checking directory..."
mkdir -p include
cd include

# Check if emsdk already exists
if [ -d "emsdk" ]; then
    echo "2. emsdk directory already exists. Fetching latest updates..."
    cd emsdk
    git pull
else
    echo "2. Cloning emsdk..."
    git clone https://github.com/emscripten-core/emsdk.git
    cd emsdk
fi

echo "3. Installing latest Emscripten SDK (This might take a while)..."
./emsdk install latest

echo "4. Activating latest Emscripten SDK..."
./emsdk activate latest

echo "=========================================="
echo "                   DONE!                  "
echo "=========================================="
echo ""
echo "To use the compiler, you MUST activate the environment variables in your terminal."
echo "Run this command BEFORE typing 'make web':"
echo ""
echo "    source include/emsdk/emsdk_env.sh"
echo ""
