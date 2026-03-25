# Slime Spread - System Documentation

Overview of the core algorithms and mechanics implemented in the project.

## 1. Maze Generation Algorithm (`mazeGenerator.cpp`)

The world is generated using a hybrid approach combining random room placement and a **Recursive Backtracker** for corridors.

### Phase A: Room Placement (`place_random_rooms`)
- Randomly chooses a quantity of rooms (between 7 and 15).
- Each room is assigned a random width and height (3 to 9 tiles).
- Rooms are "carved" into the grid by setting their tile state to `CLEAN` and marking the area as `ROOM`.
- Overlapping rooms are permitted, resulting in varied architectural shapes.

### Phase B: Thick-Path Recursive Backtracker (`backtracker_step`)
- Unlike traditional mazes with 1-tile paths, this implementation uses **2x2 thick corridors**.
- The algorithm "jumps" 3 cells at a time to ensure there is always a wall buffer between paths.
- It carves a 2x2 target area and a 2x2 "bridge" between the current and next cell.
- This results in a highly navigable environment suitable for player movement and slime spread.

### Phase C: Island Removal (`remove_small_wall_islands`)
- Post-processing identifies connected islands of wall tiles using a Flood Fill/BFS approach.
- Small clusters (≤ 9 tiles) are turned into `HARDFLOOR` (decorative tiles that don't block movement).
- This prevents "noise" in the maze and ensures a cleaner visual appearance.

---

## 2. Slime Simulation (`simEngine.cpp`)

The simulation uses **Cellular Automata** rules with double-buffering for stability.

### Spread Rules
- **Source Slime:** Has a **40% chance** per tick to spread to any adjacent `CLEAN` tile.
- **Normal Slime:** Has a **15% chance** to spread.
- **Infection:** Slime can "infect" `WEAK_WALL` tiles, converting them into new `SOURCE_SLIME` nodes. This creates secondary outbreaks.

### Aging Logic
- After a successful spread, the original `SLIME` tile has a **35% chance** to become `WEAK_SLIME`.
- This creates a visual trail and manages the "living" feel of the slime.

---

## 3. Water Spray Mechanics (`sprayManager.cpp`)

The player fights the slime with a pressurized water hose.

### Trajectory & Collision
- **Ray-casting:** When a particle is emitted, the system performs a ray-cast to see if it will hit a wall before reaching its maximum distance (determined by hose pressure).
- **Parabolic Visuals:** Particles are rendered using a parabolic arch formula: `h = 20 * (4 * t * (1 - t))`. This gives the visual illusion of water being sprayed in a 3D arc, complete with a shadow on the floor.

### Impact Logic (`handle_impact`)
- **Direct Hit:** Any slime tile hit directly by a particle is immediately set to `CLEAN`.
- **Splash Effect:** Neighbors of the impact point have a **30% chance** to also be cleaned, simulating water splashing and wetting the area.

---

## 4. UI & Resources (`uiManager.cpp`)

- **Hose pressure (Charge):** Holding the aim key increases the spray distance (charge).
- **Water Management:** Spraying consumes water. If the tank is empty, the hose "sputters" (slower firing rate) until it refills (which happens automatically over time when not spraying).
- **Optimization:** The tile grid is rendered to a `RenderTexture2D` and only redrawn when `world.isDirty` is true (e.g., after a simulation tick or a player action). This significantly boosts performance.

---

## 5. Distribution Strategy

### Binary Releases
To distribute the application, the executable must be bundled with the `assets/` directory. The project includes a `make package` command that automates this by creating a `dist/` folder ready for zipping.

### Web Deployment (Emscripten)
Because the project is built on **Raylib**, it can be compiled to WebAssembly (WASM) using Emscripten. This allows for zero-install distribution on platforms like **Itch.io** or **GitHub Pages**.

### Future Hosting Planned:
- **Itch.io**: Use for game-centric presentation and web builds.
- **GitHub**: Use for source transparency and automated releases.
