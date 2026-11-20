# Chicken Village 3D: Technical Report

## Rendering pipeline

The application requests an OpenGL 3.3 core context through GLFW and initializes GLEW. The vertex shader applies model, view and projection matrices and transforms normals. The fragment shader combines vertex colour with ambient, diffuse and specular lighting. Depth testing is enabled. There is no shadow-map pass.

Meshes upload indexed vertex data to OpenGL buffers: a VAO stores the vertex layout and VBO/EBO store vertex attributes and triangle indices. Environment props are generated from simple box, quad and triangle geometry. The checked-in OBJ characters are cuboid placeholders, so the scene uses low-polygon procedural bird meshes with layered feather shapes and independently animated head and wing meshes. The TinyObjLoader path remains available elsewhere in the project but is bypassed for these placeholder character assets.

## Camera and timeline

Manual camera movement uses keyboard input, mouse yaw/pitch and scroll zoom. Cinematic mode sets camera position and look target from a set of timestamped shots; smoothstep interpolation eases between them. Playback is delta-time based, pauses with Space, restarts with R and can be toggled with F.

The 150-second, nine-scene controller coordinates the village introduction, egg hatch, first steps, growth and training montage, board close-up, competitor entrance, race and victory ending. The egg rocks before three progressive pips appear along its lower shell, rolls onto its side, and opens toward the chick's exit route. The hatchling is revealed head-first, followed by its body, wings and feet, then walks forward away from the shell. Training and village paths continue from their previous endpoints. The blue chick's actual baby mesh grows through the training montage; a brief black “Months Later” cut switches to the adult mesh without rendering both heads at once. Screen-space pixel-font title cards identify the village, time skip, challenge and victory; the stadium and opposing team stands appear only for race day.

## Character motion and race

Chicken models use procedural idle, hatch, walk, run, celebration and disappointment motion. Separate rounded leg meshes use a stance phase with backward foot travel matched to scripted route speed, then lift and recover; heads nod on independent pivots, and independently pivoted wings flap. Raceway ground height and lane spacing are set for foot contact and body clearance. The blue character and duck race in nested inner and outer lanes around an ellipse centered at `(0, -14)` in the XZ plane. Three fan variants fill opposing blue and red stands, 21 positions per side, and bounce during the race. Tree canopies combine rounded foliage masses with pointed leaf geometry, and grass uses denser scattered blade tufts. No skeletal rig is present or claimed.

## Championship board

The board is generated as one indexed mesh. It combines a timber frame and supports, a gold trophy silhouette, engraved-style pixel-block lettering, ten year entries, duck icons and the streak message. No external font or graphics dependency is added.

## Limitations

Hatching, crowd movement and character reactions are procedural and have no sound. The family scene uses the available adult blue chicken and regular chicken assets; no extra parent characters were added. The birds remain stylized, low-poly procedural forms rather than photorealistic feather simulations. The rendered pixels could not be captured from the shell environment.
