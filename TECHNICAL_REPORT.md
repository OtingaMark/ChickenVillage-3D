# Chicken Village 3D: Technical Report

## Rendering pipeline

The application requests an OpenGL 3.3 core context through GLFW and initializes GLEW. The vertex shader applies model, view and projection matrices and transforms normals. The fragment shader combines vertex colour with ambient, diffuse and specular lighting. Depth testing is enabled. There is no shadow-map pass.

Meshes upload indexed vertex data to OpenGL buffers: a VAO stores the vertex layout and VBO/EBO store vertex attributes and triangle indices. Environment props are generated from simple box, quad and triangle geometry. The checked-in OBJ characters are cuboid placeholders, so the scene uses a rounded procedural bird mesh with smooth ellipsoids and layered feather shapes. The TinyObjLoader path remains available to the project but is bypassed for these placeholder character assets.

## Camera and timeline

Manual camera movement uses keyboard input, mouse yaw/pitch and scroll zoom. Cinematic mode sets camera position and look target from a set of timestamped shots; smoothstep interpolation eases between them. Playback is delta-time based, pauses with Space, restarts with R and can be toggled with F.

The 150-second, nine-scene controller coordinates the village introduction, cracked-shell hatch, coop exit, continuous road route, same-position baby-to-adult crossfade, board close-up, competitor staging, race and victory ending. The egg is built from two generated shell meshes with a jagged seam; the upper cap lifts and tips away while the small chick emerges. Screen-space pixel-font title cards identify the village, challenge and victory; scene lighting and the clear colour fade down at the end.

## Character motion and race

Chicken models use procedural idle, walk and run motion. Separate rounded leg meshes swing in opposite phases so one foot advances while the other pushes back; the torso keeps a restrained bob above the planted feet. The blue character and duck move along an ellipse centered at `(0, -14)` in the XZ plane, with approximate radii `9.2` and `5.0`; the duck starts behind the blue chicken. Three simple bird-fan variants are reused across 21 stand positions and sway during playback. Tree canopies combine rounded foliage masses with small pointed leaf geometry, and grass uses denser scattered blade tufts. No skeletal rig is present or claimed.

## Championship board

The board is generated as one indexed mesh. It combines a timber frame and supports, a gold trophy silhouette, engraved-style pixel-block lettering, ten year entries, duck icons and the streak message. No external font or graphics dependency is added.

## Limitations

The hatching effect uses animated shell halves and a scale/position reveal, without sound. The family scene uses the available adult blue chicken and regular chicken assets; no extra parent characters were added. The celebration uses procedural fan figures and character motion, without audio. The birds remain stylized, low-poly procedural forms rather than photorealistic feather simulations. Runtime continued beyond 150 seconds without the application exiting; the rendered pixels could not be captured from the shell environment.
