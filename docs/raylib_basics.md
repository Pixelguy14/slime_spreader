### install raylib in linux:
```bash
sudo apt update
sudo apt install build-essential cmake git libasound2-dev libx11-dev libxrandr-dev libxi-dev libgl1-mesa-dev libglu1-mesa-dev libxcursor-dev libxinerama-dev
```

### setup the engine:
```bash
# 1. Clone the repo
git clone https://github.com/raysan5/raylib.git
cd raylib

# 2. Create a build directory
mkdir build && cd build

# 3. Configure and Compile
# We enable SHARED libraries so other projects can link to it easily
cmake -DBUILD_SHARED_LIBS=ON ..
make

# 4. Install to /usr/local/lib and /usr/local/include
sudo make install
```

### run the check verification:
```bash
g++ check.cpp -lraylib -lGL -lm -lpthread -ldl -lrt -lX11 -o check_game
./check_game # to launch it
```

### or use the more dedicated launch code: (makefile)
```bash
make
./slime_spreader
```

```cpp
// Load the image into RAM, then convert to Texture in VRAM
Texture2D slimeTex = LoadTexture("assets/sprites/slime.png");
DrawTexture(slimeTex, x * TILE_SIZE, y * TILE_SIZE, WHITE); // puts the slime at x y tile coordinates
UnloadTexture(slimeTex);
CloseWindow();
```
