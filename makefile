# Variables
CC = g++
EMCC = emcc
CFLAGS = -Wall -Wextra -std=c++17 -Iinclude -Wno-missing-field-initializers -Wno-unused-parameter -O3 -s

# Detect OS for Native Build
ifeq ($(OS),Windows_NT)
    LIBS = -Linclude/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
else
    LIBS = -Linclude/raylib/src -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif

TARGET = slime_spreader
DIST_DIR = dist
TARGET_NAME = slime_spreader

SOURCES = src/main.cpp src/simulation/simEngine.cpp src/ui/uiManager.cpp src/core/mazeGenerator.cpp src/simulation/sprayManager.cpp

# Add a 'setup' target to help new users
setup:
	@echo "Checking dependencies..."
	@which $(CC) || echo "Error: GCC/G++ not found."
	@test -d include || mkdir include
	@echo "Setup complete. Ensure Raylib is installed on your system or run 'make libs'."

# Compile Raylib for Native (Linux/Windows)
libs:
	@echo "Building Raylib from source (Native)..."
	cd include/raylib/src && $(MAKE)

# Compile Raylib for WebAssembly
libs_web:
	@echo "Building Raylib from source (WASM)..."
	cd include/raylib/src && emmake $(MAKE) PLATFORM=PLATFORM_WEB -e

# The default 'make' command
all: setup $(TARGET)

$(TARGET): $(SOURCES)
	$(CC) $(CFLAGS) $(SOURCES) $(LIBS) -o $(TARGET)

# Clean up the folder
clean:
	rm -f $(TARGET)
	rm -rf bin build $(DIST_DIR) dist_web
	cd include/raylib/src && $(MAKE) clean || true

# Professional Native Distribution
package: all
	@echo "--- Packaging Native Release ---"
	rm -rf $(DIST_DIR)
	mkdir -p $(DIST_DIR)
	# Copy the binary (optimized and stripped)
	cp $(TARGET) $(DIST_DIR)/$(TARGET_NAME)
	# Copy assets but EXCLUDE dev files (.pxo)
	cp -r assets $(DIST_DIR)/
	find $(DIST_DIR)/assets -name "*.pxo" -delete
	cp readme.md $(DIST_DIR)/
	@echo "Package ready in ./$(DIST_DIR)"

# Professional Web Target
web:
	mkdir -p dist_web
	# We use -DPLATFORM_WEB so the code knows to use the Emscripten loop
	$(EMCC) $(SOURCES) -o dist_web/index.html \
		-Iinclude -Iinclude/raylib/src -Iinclude/raygui/src \
		include/raylib/src/libraylib.web.a \
		-s USE_GLFW=3 -s ASYNCIFY -DPLATFORM_WEB \
		--preload-file assets \
		-O3 \
		--shell-file include/raylib/src/shell.html
	@echo "Web build created in dist_web/. Run a local server to test."