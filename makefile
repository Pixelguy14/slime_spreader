# Variables
CC = g++
CFLAGS = -Wall -Wextra -std=c++17 -Iinclude -Wno-missing-field-initializers -Wno-unused-parameter
LIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
TARGET = slime_spreader

SOURCES = src/main.cpp src/simulation/simEngine.cpp src/ui/uiManager.cpp src/core/mazeGenerator.cpp src/simulation/sprayManager.cpp

# The default 'make' command
all:
	$(CC) $(CFLAGS) $(SOURCES) $(LIBS) -o $(TARGET)

# Clean up the folder
clean:
	rm -f $(TARGET)