import urllib.request
import sys

# Configuration
BUNNY_OBJ_URL = "https://raw.githubusercontent.com/alecjacobson/common-3d-test-models/master/data/stanford-bunny.obj"

def get_bunny_data():
    """Downloads the bunny OBJ and returns vertices and faces."""
    # Print to stderr so it doesn't end up in the NFF file
    print(f"Downloading bunny...", file=sys.stderr)
    
    try:
        response = urllib.request.urlopen(BUNNY_OBJ_URL)
        content = response.read().decode('utf-8')
    except Exception as e:
        print(f"Error downloading: {e}", file=sys.stderr)
        sys.exit(1)
    
    vertices = []
    faces = []
    
    for line in content.splitlines():
        if line.startswith('v '):
            vertices.append(list(map(float, line.split()[1:])))
        elif line.startswith('f '):
            # OBJ indices are 1-based, convert to 0-based
            faces.append([int(idx.split('/')[0]) - 1 for idx in line.split()[1:]])
            
    print(f"Downloaded {len(vertices)} vertices.", file=sys.stderr)
    return vertices, faces

def main():
    vertices, faces = get_bunny_data()

    # --- NFF HEADER ---
    print("b 0.1 0.1 0.3")
    print("v")
    print("from 275 400 800")
    print("at 275 100 0")
    print("up 0 1 0")
    print("angle 45")
    print("hither 0.1")
    print("resolution 512 512")
    print("l 275 1000 500 1 1 1") # Overhead light

    # --- GEOMETRY ---
    
    # Material: Glossy White
    print("f 1 1 1 0.2 0.8 20 0 1")
    
    # Normalize and Scale Bunny
    # The original bunny is tiny. We scale it up 1500x.
    min_y = min(v[1] for v in vertices)
    scale = 1500.0 
    
    for f in faces:
        if len(f) == 3:
            v_str = ""
            for idx in f:
                v = vertices[idx]
                
                # Transform: Scale, shift X by 275, set Y to ground level
                nx = (v[0] * scale) + 275
                ny = (v[1] - min_y) * scale
                nz = (v[2] * scale)
                
                v_str += f"{nx:.4f} {ny:.4f} {nz:.4f} "
            
            print(f"p 3 {v_str}")

    # Add a floor
    print("f 0.4 0.4 0.4 1 0 0 0 1")
    print("p 3 -1000 0 -1000 2000 0 -1000 2000 0 2000")
    print("p 3 -1000 0 -1000 2000 0 2000 -1000 0 2000")

if __name__ == "__main__":
    main()