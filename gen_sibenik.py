import sys
import os

# Configuration
INPUT_FILE = "sibenik.obj"

def parse_obj(filename):
    """Parses vertices and triangulates faces from an OBJ file."""
    if not os.path.exists(filename):
        print(f"Error: {filename} not found. Please extract it from the ZIP first.", file=sys.stderr)
        sys.exit(1)

    vertices = []
    faces = []
    
    print(f"Reading {filename}...", file=sys.stderr)
    with open(filename, 'r') as f:
        for line in f:
            parts = line.split()
            if not parts:
                continue
            
            if parts[0] == 'v':
                vertices.append([float(parts[1]), float(parts[2]), float(parts[3])])
            elif parts[0] == 'f':
                # Handle v, v/vt, or v/vt/vn formats
                indices = []
                for p in parts[1:]:
                    try:
                        indices.append(int(p.split('/')[0]) - 1)
                    except (ValueError, IndexError):
                        continue
                
                # Fan triangulation for NFF (p 3 ...)
                for i in range(1, len(indices) - 1):
                    faces.append([indices[0], indices[i], indices[i+1]])

    return vertices, faces

def main():
    vertices, faces = parse_obj(INPUT_FILE)
    if not vertices:
        print("Error: No vertices found in file.", file=sys.stderr)
        sys.exit(1)

    # --- NORMALIZATION ---
    # Corrected variables: using 'vertices' instead of 'v'
    min_v = [min(vertices[i][j] for i in range(len(vertices))) for j in range(3)]
    max_v = [max(vertices[i][j] for i in range(len(vertices))) for j in range(3)]
    
    center = [(min_v[j] + max_v[j]) / 2 for j in range(3)]
    extent = max(max_v[j] - min_v[j] for j in range(3))
    scale = 20.0 / extent if extent != 0 else 1.0

    # --- NFF HEADER ---
    print("b 0.05 0.05 0.1")
    print("v")
    print("from 15 10 25")
    print("at 0 0 0")
    print("up 0 1 0")
    print("angle 60")
    print("hither 0.1")
    print("resolution 1024 1024")
    print("l 20 40 20 1 1 1")
    
    # Material
    print("f 0.8 0.75 0.7 1 0 0 0 1")

    # --- GEOMETRY ---
    for tri in faces:
        v_str = ""
        for i in tri:
            # Transform: Center then Scale
            nx = (vertices[i][0] - center[0]) * scale
            ny = (vertices[i][1] - center[1]) * scale
            nz = (vertices[i][2] - center[2]) * scale
            v_str += f"{nx:.4f} {ny:.4f} {nz:.4f} "
        
        print(f"p 3 {v_str}")

    print(f"Success: Generated {len(faces)} triangles.", file=sys.stderr)

if __name__ == "__main__":
    main()