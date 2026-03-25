# Slime Spreader

A cellular automata simulation with arcade play.

**[Play it in your browser now!](https://pixelguy14.github.io/slime_spreader/)**

## Quick Start
To play the game immediately:
1. Download the latest [Release in github](https://github.com/pixelguy14/slime_spreader/releases) [Release in codeberg](https://codeberg.org/pixelguy14/slime_spreader/releases)
2. Ensure the `assets/` folder is in the same directory as the executable.
3. Run `./slime_spreader`.

## Controls
- **WASD**: Move character
- **Arrow Keys**: Aim and Spray water

## Goals
- **Procedural Mazes**: Hybrid Recursive Backtracker with organic room placement and 2x2 "thick path" architecture.
- **Advanced Slime CA**: Multi-state cellular automata (Source, Slime, Weak Slime) with probability-based spreading and aging logic.
- **Physics-based Spray**: Parabolic water projectiles with ray-cast collision detection and water resource management.
- **Optimized Rendering**: Uses `RenderTexture2D` to only redraw the environment when changes occur, aiming to mantain 60 FPS.

## Building from source
### Clone the Repository
This project uses Git Submodules for dependencies (Raylib, Raygui). You **must** clone it recursively:
```bash
git clone --recursive https://github.com/pixelguy14/slime_spreader.git
cd slime_spreader
```
*(If you already cloned normally, run `git submodule update --init --recursive`)*

### Dependencies
- C++17 Compiler (GCC/Clang)
- [Raylib 5.0+](https://www.raylib.com/) (Included as Submodule)
- [raygui](https://github.com/raysan5/raygui) (Included as Submodule)

You can verify your environment by running:
```bash
make setup
```

### Compile & Run (Native)
```bash
make
./slime_spreader
```

### Advanced Distribution
- **Native Package**: Creates a release-ready `dist/` folder with optimizations.
  ```bash
  make package
  ```

- **Web Build**: Compiles the game to WASM/Web for browser-based play.
  1. First, set up the WebAssembly toolchain (only needed once):
     `bash scripts/setup_emsdk.sh`
  2. Source the environment before building:
     `source include/emsdk/emsdk_env.sh`
  3. Compile the web bundle:
     `make web`
  4. Run it locally:
  If you have Python or Node installed, run one of these commands inside your dist_web/ folder:
    ```bash
    Python 3: python3 -m http.server 8000
    ```

    ```bash
    Node.js: npx serve or npx http-server
    ```

## License
This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.
