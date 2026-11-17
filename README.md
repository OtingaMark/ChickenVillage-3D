# Chicken Village 3D

An OpenGL 3.3 village scene with an automatically playing 150-second cinematic: **Chicken Village: The Little Chick — The Last Race**.

## Build and run

The project uses C++17, CMake, Ninja, GLFW, GLEW, GLM and TinyObjLoader. With the dependencies configured as in `CMakeLists.txt`:

```powershell
cmake -S . -B build -G Ninja
cmake --build build
.\build\ChickenVillage.exe
```

Character OBJ assets are copied beside the executable during the build. The application expects its `assets` directory to be available from the working directory.

## Controls

- **Space**: pause or resume the cinematic
- **R**: restart the 150-second sequence
- **F**: switch between cinematic and manual camera mode
- **WASD**: move in manual camera mode
- **Mouse**: look around; scroll to zoom
- **Escape**: exit

## Cinematic sequence

The 150-second, nine-scene timeline opens a cracked two-piece egg in the coop doorway, takes the chick out along the dirt-road route, crossfades to the adult at the same position, approaches and stops in front of the board, stages the race, and finishes with a victory card and fade. The timeline uses delta time and smooth camera interpolation. Brief screen-space title cards introduce the village, competition and ending. The bundled OBJ characters are cuboid placeholders, so the renderer uses a rounded procedural bird mesh with layered feather shapes, a comb or duck bill, eyes and feet. Separate leg meshes swing in alternating phases during walking and running to keep the feet planted instead of bobbing the whole character.

The championship board is a low-poly 3D prop with a pixel-block lettering mesh, trophy, frame, ten duck-marked annual records and a winning-streak statement. Trees now have individual leaf shapes and the grass field uses denser, taller tufts. Twenty-one simple cheering bird fans sit in the race stands and sway during playback.

## Graphics techniques

The renderer uses vertex and fragment shaders, VAO/VBO/EBO-backed meshes, GLM model/view/projection transforms, a perspective camera, ambient/diffuse/specular lighting, procedural environment geometry and delta-time character motion. The cinematic controller follows waypoints on the coop ramp and road, then uses an ellipse matching the race track. The project does not implement skeletal animation, texture mapping, shadow mapping, or DDA/Bresenham/midpoint raster algorithms. No sound or music is currently included.
