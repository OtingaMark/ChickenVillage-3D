# Chicken Village 3D

An OpenGL 3.3 village scene with an automatically playing 150-second cinematic: **Chicken Village: The Little Chick - The Last Race**.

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

The 150-second, nine-scene timeline shows an egg rock and crack in a separate straw nest. It rolls onto its side, opens toward the chick's exit, and reveals the chick's head, body, wings and feet in stages. The chick then walks away from the shell and grows through its training montage. A brief black cut at the “Months Later” beat switches to the adult model without overlapping heads. Its feet use route-speed-matched stance motion. The visiting duck follows the open yard gate, studies the championship board, and races before the finish reactions, victory card and fade. The stadium and opposing team stands are held for race day. The timeline uses delta time and smooth camera interpolation. The bundled OBJ characters are cuboid placeholders, so the renderer uses procedural bird meshes with layered feather shapes, independently animated heads and wings, and alternating leg motion.

The championship board is a low-poly 3D prop with a pixel-block lettering mesh, trophy, frame, ten duck-marked annual records and a winning-streak statement. Trees now have individual leaf shapes and the grass field uses denser, taller tufts. Forty-two cheering bird fans fill opposing blue and red stands and bounce during the race.

## Graphics techniques

The renderer uses vertex and fragment shaders, VAO/VBO/EBO-backed meshes, GLM model/view/projection transforms, a perspective camera, ambient/diffuse/specular lighting, procedural environment geometry and delta-time character motion. The cinematic controller follows waypoints on the coop ramp and road, then uses an ellipse matching the race track. The project does not implement skeletal animation, texture mapping, shadow mapping, or DDA/Bresenham/midpoint raster algorithms. No sound or music is currently included.
