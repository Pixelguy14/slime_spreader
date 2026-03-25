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

### raygui installation
```bash
git clone https://github.com/raysan5/raygui.git
```

### emscripten (WASM) installation:
#### Linux (Debian/Ubuntu)
```bash
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk
./emsdk install latest
./emsdk activate latest
source ./emsdk_env.sh
```

#### macOS (Homebrew)
```bash
brew install emscripten
```

#### Windows (PowerShell)
```powershell
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk
.\emsdk.bat install latest
.\emsdk.bat activate latest
.\emsdk_env.ps1
```

### Portability & The Double-Loop
To support both the Desktop and the Web, the game uses a **Double-Loop architecture**:
1. **Desktop**: Uses a standard `while(!WindowShouldClose())` loop.
2. **Web (WASM)**: Uses `emscripten_set_main_loop()`. This is because the browser must control when each frame is drawn.

The core logic is kept in a separate function called `UpdateDrawFrame()`. Both loops call this same function, ensuring identical behavior across platforms.

### Build Targets (Makefile)
*   `make package`: Bundles the game for desktop. Optimizes code and strips debug symbols for a smaller download.
*   `make web`: Compiles for the browser. Bakes all files in `assets/` into the build so they can be loaded instantly.

---


```cpp
// Load the image into RAM, then convert to Texture in VRAM
Texture2D slimeTex = LoadTexture("assets/sprites/slime.png");
DrawTexture(slimeTex, x * TILE_SIZE, y * TILE_SIZE, WHITE); // puts the slime at x y tile coordinates
UnloadTexture(slimeTex);
CloseWindow();
```

Data (the Grid) acts as the "Source of Truth" and the Systems (Movement, Simulation, UI) act as "Visitors" that simply read or modify that data. This is the secret to stable game engines.

The recommended docstrings are Doxygen style.

Setting on github for the URL:

Go to the repository on GitHub.
Go to Settings > Pages.
Under Build and deployment, change the Source drop-down from "Deploy from a branch" to "GitHub Actions".

the deploy.yml does the following:
It spins up the Ubuntu server and checks out the code
It runs the setup_emsdk.sh script to get the compiler.
It compiles the Web version of Raylib and the slime spread game.
It takes the dist_web/ folder and zips it into a temporary GitHub Artifact.

It explicitly waits for the build job to finish using needs: build.
It assumes the special environment: github-pages context.
It downloads the zipped Artifact from the first job and securely publishes it directly to the pixelguy14.github.io URL.