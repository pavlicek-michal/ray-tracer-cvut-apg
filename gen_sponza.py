import urllib.request
import sys
import zipfile
import io

# Configuration
SPONZA_URL = "https://raw.githubusercontent.com/jimmiebergmann/Sponza/master/sponza.obj"

def get_sponza_data():
    """Downloads Sponza ZIP, extracts the OBJ, and returns vertices and faces."""
    print(f"Downloading Sponza atrium (approx. 5MB)...", file=sys.stderr)
    
    try:
        response = urllib.request.urlopen(SPONZA_URL)
        zip_data = io.BytesIO(response.read())
        with zipfile.ZipFile(zip_data) as z:
            # Finding the .obj file in the zip
            obj_name = [n for n in z.namelist() if n.endswith('sponza.obj')][0]
            with z.open(obj_name) as f:
                content = f.read().decode('utf-8')
    except Exception as e:
        print(f"Error: {e}", file=sys.stderr)
        sys.exit(1)
    
    vertices = []
    faces = []
    
    for line in content.splitlines():
        parts = line.split()
        if not parts: continue
        
        if parts[0] == 'v':
            vertices.append([float(parts[1]), float(parts[2]), float(parts[3])])
        elif parts[0] == 'f':
            # Handle OBJ face indices (v/vt/vn)
            face = [int(p.split('/')[0]) - 1 for p in parts[1:]]
            # NFF only supports polygons; we split quads/ngons into triangles
            for i in range(1, len(face) - 1):
                faces.append([face[0], face[i], face[i+1]])
                
    print(f"Loaded {len(vertices)} vertices and {len(faces)} triangles.", file=sys.stderr)
    return vertices, faces

def main():
    vertices, faces = get_sponza_data()

    # --- NFF HEADER ---
    print("b 0.5 0.7 0.9")  # Sky blue background
    print("v")
    # Positioned at one end of the atrium looking down the length
    print("from 1000 500 0")
    print("at 0 500 0")
    print("up 0 1 0")
    print("angle 60")
    print("hither 1.0")
    print("resolution 1024 1024")
    
    # Lighting: High intensity point light in the center
    print("l 0 1000 0 1 1 1")

    # --- GEOMETRY ---
    
    # Material: Generic Matte Stone
    # Format: f r g b kd ks shine transmittance ior
    print("f 0.8 0.8 0.7 0.9 0.1 5 0 1")
    
    # Scale: Sponza units are usually large; no normalization needed 
    # but we can shift if necessary.
    for f in faces:
        v_str = ""
        for idx in f:
            v = vertices[idx]
            # Sponza is centered around origin usually
            v_str += f"{v[0]:.4f} {v[1]:.4f} {v[2]:.4f} "
        
        # NFF polygon: p [num_verts] [v1.x v1.y v1.z ...]
        print(f"p 3 {v_str}")

if __name__ == "__main__":
    main()