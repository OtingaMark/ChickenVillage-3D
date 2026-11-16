from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "assets"
ASSETS.mkdir(exist_ok=True)


def add_box(vertices, faces, center, size):
    cx, cy, cz = center
    sx, sy, sz = size
    hx, hy, hz = sx / 2.0, sy / 2.0, sz / 2.0
    pts = [
        (cx - hx, cy - hy, cz - hz),
        (cx + hx, cy - hy, cz - hz),
        (cx + hx, cy + hy, cz - hz),
        (cx - hx, cy + hy, cz - hz),
        (cx - hx, cy - hy, cz + hz),
        (cx + hx, cy - hy, cz + hz),
        (cx + hx, cy + hy, cz + hz),
        (cx - hx, cy + hy, cz + hz),
    ]
    start = len(vertices)
    for p in pts:
        vertices.append(p)
    faces.extend([
        (start + 0, start + 1, start + 2), (start + 0, start + 2, start + 3),
        (start + 4, start + 6, start + 5), (start + 4, start + 7, start + 6),
        (start + 0, start + 4, start + 5), (start + 0, start + 5, start + 1),
        (start + 1, start + 5, start + 6), (start + 1, start + 6, start + 2),
        (start + 2, start + 6, start + 7), (start + 2, start + 7, start + 3),
        (start + 3, start + 7, start + 4), (start + 3, start + 4, start + 0),
    ])


def add_sphere(vertices, faces, center, radius, rings=6, sectors=8):
    cx, cy, cz = center
    for i in range(rings + 1):
        v = i / rings
        phi = v * 3.141592653589793
        y = cy + radius * __import__('math').cos(phi)
        r = radius * __import__('math').sin(phi)
        for j in range(sectors):
            u = j / sectors
            theta = u * 2.0 * 3.141592653589793
            x = cx + r * __import__('math').cos(theta)
            z = cz + r * __import__('math').sin(theta)
            vertices.append((x, y, z))
    for i in range(rings):
        for j in range(sectors):
            a = i * sectors + j
            b = i * sectors + (j + 1) % sectors
            c = (i + 1) * sectors + j
            d = (i + 1) * sectors + (j + 1) % sectors
            faces.extend([(a, c, b), (b, c, d)])


def write_obj(path, body_color, head_color, scale=1.0):
    vertices = []
    faces = []

    add_box(vertices, faces, center=(0.0, 0.1, 0.0), size=(1.9, 1.2, 1.4))
    add_box(vertices, faces, center=(0.95, 0.7, 0.0), size=(0.7, 0.6, 0.7))
    add_box(vertices, faces, center=(1.45, 0.6, 0.0), size=(0.4, 0.2, 0.2))
    add_box(vertices, faces, center=(0.15, -0.8, 0.38), size=(0.18, 0.9, 0.18))
    add_box(vertices, faces, center=(0.15, -0.8, -0.38), size=(0.18, 0.9, 0.18))
    add_box(vertices, faces, center=(-0.45, -0.15, 0.55), size=(0.75, 0.15, 0.18))
    add_box(vertices, faces, center=(-0.45, -0.15, -0.55), size=(0.75, 0.15, 0.18))
    add_box(vertices, faces, center=(0.9, 0.8, 0.32), size=(0.10, 0.12, 0.12))
    add_box(vertices, faces, center=(0.9, 0.8, -0.32), size=(0.10, 0.12, 0.12))

    # Normalize to mild scale so the model reads cleanly in the engine.
    max_extent = max(max(abs(x), abs(y), abs(z)) for x, y, z in vertices)
    if max_extent > 0:
        vertices = [(x / max_extent * scale, y / max_extent * scale, z / max_extent * scale) for x, y, z in vertices]

    with path.open("w", encoding="utf-8") as f:
        f.write("# Auto-generated low-poly character model\n")
        for x, y, z in vertices:
            f.write(f"v {x:.6f} {y:.6f} {z:.6f}\n")
        f.write("\n")
        f.write(f"o {path.stem}\n")
        for a, b, c in faces:
            f.write(f"f {a + 1} {b + 1} {c + 1}\n")


def generate_models():
    models = {
        "BabySpecialChick.obj": (0.16, 0.43, 0.88),
        "AdultSpecialChick.obj": (0.20, 0.48, 0.88),
        "RegularChicken.obj": (0.95, 0.72, 0.18),
        "VillainDuck.obj": (0.55, 0.29, 0.12),
    }

    for name, color in models.items():
        # The engine uses filename hints to choose colors; the geometry itself is enough.
        write_obj(ASSETS / name, body_color=color, head_color=(1.0, 0.7, 0.0), scale=1.0)


generate_models()
print(f"Generated character OBJ files in: {ASSETS}")
