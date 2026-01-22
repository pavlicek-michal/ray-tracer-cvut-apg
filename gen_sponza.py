import urllib.request
import sys

# Simplified Sponza OBJ URL
SPONZA_URL = "https://raw.githubusercontent.com/jimmiebergmann/Sponza/master/sponza.obj"

def get_sponza_data():
    print(f"Downloading Sponza geometry...", file=sys.stderr)
    try:
        response = urllib.request.urlopen(SPONZA_URL)
        content = response.read().decode('utf-8')
    except Exception as e:
        print(f"Error: {e}", file=sys.stderr)
        sys.exit(1)
    
    vertices = []
    faces = []
    
    for line in content.splitlines():
        if line.startswith('v '):
            vertices.append(list(map(float, line.split()[1:])))
        elif line.startswith('f '):
            # Handles f v1 v2 v3 and f v1/vt1/vn1 ...
            parts = line.split()[1:]
            face = [int(p.split('/')[0]) - 1 for p in parts]
            faces.append(face)
            
    return vertices, faces

def main():
    vertices, faces = get_sponza_data()

    # --- NFF HEADER ---
    print("b 0.5 0.7 0.9") # Blue sky background
    print("v")
    print("from 1000 500 0")   # Inside the atrium looking down the hall
    print("at 0 500 0")
    print("up 0 1 0")
    print("angle 60")
    print("hither 1.0")
    print("resolution 800 600")
    
    # Large overhead sun light
    print("l 0 2000 0 1 1 1")

    # --- MATERIALS ---
    print("f 0.8 0.8 0.7 0.2 0.8 10 0 1") # Stone material

    # --- SCALING & CENTERING ---
    # Sponza is large. Let's normalize it to ~2000 units wide.
    xs = [v[0] for v in vertices]
    ys = [v[1] for v in vertices]
    zs = [v[2] for v in vertices]
    
    min_x, max_x = min(xs), max(xs)
    min_y, max_y = min(ys), max(ys)
    min_z, max_z = min(zs), max(zs)
    
    scale = 2000.0 / (max_x - min_x)
    
    for f in faces:
        if len(f) >= 3:
            # Simple triangulation for N-gons
            for i in range(1, len(f) - 1):
                v_indices = [f[0], f[i], f[i+1]]
                v_str = ""
                for idx in v_indices:
                    v = vertices[idx]
                    # Center and Scale
                    nx = (v[0] - (min_x + max_x)/2) * scale
                    ny = (v[1] - min_y) * scale # Ground at Y=0
                    nz = (v[2] - (min_z + max_z)/2) * scale
                    v_str += f"{nx:.4f} {ny:.4f} {nz:.4f} "
                print(f"p 3 {v_str}")

if __name__ == "__main__":
    main()