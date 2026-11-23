# Chicken Village Trailer Code Explanation

This guide describes the implementation in this repository as it currently exists. It distinguishes deterministic animation paths from a general physics simulation, and the in-app timeline from an exported video.

## 1. Project architecture

- `src/main.cpp` creates the OpenGL window and shader, then runs the render loop. It sends model, view and projection transforms and lighting values to the shader.
- `src/scenes/VillageScene.cpp` owns the village props and four bird characters. It draws the environment and advances the character animation objects.
- `src/scenes/CinematicController.cpp` is the director: it advances the story clock, chooses character positions and states, resolves selected collisions, and sets the camera pose.
- `src/objects/Chicken.cpp` draws and animates a bird from a body mesh, head mesh, two wing meshes and procedural leg/foot meshes.
- `src/objects/HatchingEgg.cpp` draws the nest, lower shell, upper shell cap and crack marks.
- `src/graphics/Camera.cpp` builds the view and perspective projection matrices.
- `src/graphics/CinematicTitles.cpp` draws pixel-style chapter cards in screen space.

The project uses C++17, OpenGL 3.3, GLFW, GLEW, GLM and CMake. Build and launch it from the project root with:

```powershell
cmake -S . -B build -G Ninja
cmake --build build
.\build\ChickenVillage.exe
```

Space pauses or resumes the cinematic, R restarts it, F switches camera modes, WASD moves the manual camera and Escape exits.

## 2. Trailer timeline and clock

`CinematicController::Duration` is 150 seconds. `TargetFrameRate` is 30 and `TargetFrameCount` is therefore 4,500. The app advances its master clock using elapsed GLFW time; reaching 150 seconds holds the final frame. It does not contain a frame recorder or encoder, so these constants describe the target playback duration and frame count, not a produced MP4.

The controller preserves its authored 60-second story beats and maps them onto this 150-second production timeline in `storyTimeAt()`. The mapping is one central piecewise-linear table; the same mapped clock drives titles, character routes, environment reveals and camera shots. Scene simulation receives the mapped time difference, while the master trailer clock uses elapsed real time.

| Trailer time | Story beat |
| --- | --- |
| 00:00–00:15 | Village establishing shots and approach to the nest |
| 00:15–00:35 | Egg movement, crack, shell opening, emergence and first stand |
| 00:35–00:55 | Chick growth loop and age handoff |
| 00:55–01:22 | Village path, championship board and duck reveal |
| 01:22–01:35 | Separate approaches to the starting line and referee cue |
| 01:35–02:15 | Race lap and finish approach |
| 02:15–02:20 | Approach the finish gate |
| 02:20–02:23 | Cross and slow down |
| 02:23–02:27 | Celebration and camera pullback |
| 02:27–02:30 | Village title and fade |

The source storyboard had overlapping and contradictory act labels. The table above is the implemented schedule; `storyTimeAt()` is authoritative. Camera shots are entries in the `shots` array. The controller finds the active pair and interpolates camera position and aim with smoothstep easing.

## 3. Egg and hatching

The same `babyChick` object is positioned at the egg center from the beginning and remains opaque. At first its hatch pose suppresses most of the body. The head becomes eligible to draw first, followed by the torso, wings and finally the legs. The intact shell is drawn before the birds and depth testing hides parts behind it. The controller then moves that same object continuously from the egg center to a grounded point beside the nest.

The egg geometry is generated as two curved shell meshes split at a jagged equator. The radius formula makes the lower part wider than the crown. Dark surface strips reveal crack lines in increasing groups. The lower shell remains at the nest; the upper half is translated and tilted away as `hatchProgress` increases. Rolling the egg aims the opened side toward the chick's exit route. The cap's final offset lowers it toward the nest.

After emerging, the chick uses the `Recovering`, `Wobbling` and `FirstSteps` animation states before normal walking. State changes reset the local pose timer, while the route remains on the shared story clock. It stays by the nest during recovery, then follows a short first-step path into the growth loop. `hatchlingWetnessAt()` eases wetness down after the emergence. The fragment shader mildly reduces saturation, broadens and strengthens the specular highlight, and darkens the plumage only slightly. The procedural layered-feather mesh is compressed vertically by a small amount while wet and returns to full scale as it dries.

This is a deterministic visual solution, not full shell physics. Crack marks are surface strips, the upper cap is one shell piece, and there is no per-triangle shell collision or collection of independently simulated shards. The chick's path is authored to pass through the opened side; it is not protected by a general egg collision solver. The renderer has no audio integration, so egg taps, shell sounds and music are not present.

## 4. Chicken hierarchy and locomotion

The body, head and wings are separate meshes transformed from a shared root. Their local transforms allow head nods, wing balance and celebration flaps. Two procedural upper-leg meshes, two lower-leg meshes and two feet are drawn from hip and ankle pivots. The legs are scaled with the torso; earlier, a minimum leg scale larger than the hatchling torso caused visibly detached legs.

For walking and running, each leg uses the other leg's phase offset by half a cycle. A stance interval moves its foot target backward relative to the body; the swing interval returns the lifted foot forward. The controller supplies path speed through `setLocomotionSpeed()`. Where a route uses smoothstep, the controller applies its derivative, `6p(1-p)`, so foot cadence follows the actual route speed. `Chicken::update()` integrates gait phase from that speed, stance fraction, bird scale and elapsed time. A two-bone cosine-rule calculation estimates the knee bend from the law of cosines, then a second triangle-angle calculation derives the hip angle. Body bob, head motion and wing movement provide secondary motion.

The hatchling transitions through `Idle` inside the intact shell, `Hatching` during emergence, `Recovering` beside the nest, `Wobbling` while trying to stand, `FirstSteps` on a short path, and `Walking` for the later growth loop. `setAnimation()` resets the state-local pose timer. It resets gait phase only when a planted bird begins moving; walking-to-running keeps the phase continuous. Pausing supplies a zero story-time delta, and switching to manual camera mode freezes the authored scene clock as well.

The route itself is deterministic and supplied by `CinematicController`; this is not a physical rigid-body character controller. At very low frame rates the character integration clamps a large step to avoid a visible simulation jump, while the master trailer clock continues to advance.

## 5. Collision handling and its limits

The controller contains expanded axis-aligned boxes for selected buildings, fences and props, circle bounds for tree trunks, and iterative horizontal separation for active birds. Routes are authored to use the gate and racing oval. These checks prevent some body-level intersections in the scripted paths.

There is no general collision mesh or physics world. The checks do not comprehensively test wings, beaks, feet, the shell interior, shell fragments, camera clearance or every environment prop. They should not be described as a guarantee that no part of any object can intersect another.

## 6. Camera and GLM transforms

Each bird's model matrix starts with world translation, then root rotations, then local part pivots and mesh scaling. In GLM's column-vector convention, the written matrix composition applies the rightmost local operation first. The camera view matrix converts world positions into camera space; the perspective projection matrix maps camera space into clip space for OpenGL. These are sent to the shader in `main.cpp`.

Camera keyframes contain a world-space camera position and a world-space look target. The controller smoothly interpolates both. Race tracking uses a high infield view before descending toward the finish, and late shots pull back toward the village. These paths are authored; the camera does not yet run collision tests against scene geometry.

## 7. Lighting, rendering and audio

The renderer uses vertex colors, ambient/diffuse/specular lighting and a slow warm-light transition. Mesh data is uploaded through the project's VAO/VBO/EBO wrapper. There is no texture mapping, shadow map, ambient-occlusion pass or external audio library configured. The application currently has no sound events or music synchronization.

## 8. How to demonstrate the code

1. Build and launch using the commands above.
2. Watch the full in-app timeline; the egg sequence is in the 00:15–00:35 section.
3. Watch the growth/path and board section from 00:35–01:35.
4. Watch the race and finish from 01:35 onward.
5. Press Space to pause on a pose, and R to replay from the beginning.
6. In a code walkthrough, show `storyTimeAt()`, the `shots` table, the chick's egg-to-ground route, `gaitPhase` integration, alternating leg phases and the two-bone angle calculation.

## 9. Verification status and incomplete work

The Release build passed after these changes. The application ran through 155 seconds of wall time and remained responsive after the 150-second ending. A pause/resume, restart and camera-mode key sequence was sent during a separate launch; the window remained responsive, but the app has no state telemetry to assert each input transition. Visual frame capture was unavailable in this run, so the new sheen and pose timing still need visual review. The application does not generate a video file, record frames, or provide automated collision assertions. Sound, independently falling shell shards, comprehensive collision coverage, camera collision avoidance and photorealistic feather textures remain unimplemented. The current birds are stylized procedural meshes, not photorealistic models.
