# Chicken Village 3D

An OpenGL 3.3 village scene with an automatically playing 150-second cinematic trailer: **Chicken Village**.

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

The 150-second trailer opens on the village, then spends a 20-second act on egg movement, cracking, opening and emergence. The chick pauses beside the shell, wobbles, takes hesitant first steps and gradually dries before a growth montage and village exploration. The championship board, duck arrival and race lead to the final 15-second finish and title act. One elapsed-time clock is mapped across the authored beats, with a target of 30 FPS (4,500 frames). Camera keyframes use smoothstep transitions. Chicken leg phase follows route speed; recovery states animate the hatchling, and a per-character shader parameter adds a subtle wet sheen and feather compression that ease away as it dries. The bundled OBJ assets are placeholders; the renderer supplements them with procedural bird meshes, layered feather shapes and independently animated heads and wings.

The championship board is a low-poly 3D prop with a pixel-block lettering mesh, trophy, frame, ten duck-marked annual records and a winning-streak statement. Trees now have individual leaf shapes and the grass field uses denser, taller tufts. Forty-two cheering bird fans fill opposing blue and red stands and bounce during the race.

## Graphics techniques

The renderer uses vertex and fragment shaders, VAO/VBO/EBO-backed meshes, GLM model/view/projection transforms, a perspective camera, ambient/diffuse/specular lighting, procedural environment geometry and elapsed-time character motion. Collision handling uses deterministic bird separation and selected scene bounds rather than a general-purpose physics engine. The project does not implement skeletal animation, texture mapping, shadow mapping, an audio system, or a video encoder; the 150-second runtime is the in-app cinematic timeline, not an exported movie file. DDA/Bresenham/midpoint raster algorithms are not implemented.

See [TRAILER_CODE_EXPLANATION.md](TRAILER_CODE_EXPLANATION.md) for the implementation walkthrough, timeline and known limitations.
