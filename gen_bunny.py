import urllib.request
import sys

# Configuration
BUNNY_OBJ_URL = "https://raw.githubusercontent.com/alecjacobson/common-3d-test-models/master/data/stanford-bunny.obj"
SCENE_SIZE = 550

def get_bunny_data():
    """Downloads the bunny OBJ and returns vertices and faces."""
    print("# Downloading Bunny OBJ...", file=sys.stderr)
    response = urllib.request.urlopen(BUNNY_OBJ_URL)
    content = response.read().decode('utf-8')
    
    vertices = []
    faces = []
    
    for line in content.splitlines():
        if line.startswith('v '):
            vertices.append(list(map(float, line.split()[1:])))
        elif line.startswith('f '):
            # OBJ indices are 1-based
            faces.append([int(idx.split('/')[0]) - 1 for idx in line.split()[1:]])
            
    return vertices, faces

def header():
    print("b 0.1 0.1 0.3")
    print("v")
    print(f"from 275 400 800")
    print(f"at 275 100 0")
    print("up 0 1 0")
    print("angle 45")
    print("hither 0.1")
    print("resolution 800 600")
    print(f"l 275 1000 500 1 1 1") # Overhead light

def main():
    import sys
    vertices, faces = get_bunny_data()
    
    header()
    
    # Material: Glossy White
    print("\n# Bunny Material")
    print("f 1 1 1 0.2 0.8 20 0 1")
    
    # Normalize and Scale Bunny
    # The original bunny is small and off-center.
    min_y = min(v[1] for v in vertices)
    max_y = max(v[1] for v in vertices)
    scale = 1500.0 # Adjust scale for NFF units
    
    # Center the bunny horizontally, place on floor (y=0)
    for f in faces:
        if len(f) == 3:
            v_str = ""
            for idx in f:
                v = vertices[idx]
                # Transform: Scale, then center in X/Z, and sit on Y=0
                nx = (v[0] * scale) + 275
                ny = (v[1] - min_y) * scale
                nz = (v[2] * scale) + 100
                v_str += f"{nx:.4f} {ny:.4f} {nz:.4f} "
            print(f"p 3 {v_str}")

    # Add a floor for context
    print("\n# Floor")
    print("f 0.4 0.4 0.4 1 0 0 0 1")
    print("p 3 -1000 0 -1000 2000 0 -1000 2000 0 2000")
    print("p 3 -1000 0 -1000 2000 0 2000 -1000 0 2000")

if __name__ == "__main__":
    main()