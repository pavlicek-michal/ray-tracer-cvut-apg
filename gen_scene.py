import random

# Configuration
SCENE_SIZE = 1200
GRID_COUNT = 10     # 10x10x10 grid = 1000 spheres
SPACING = 120
SPHERE_RADIUS = 40

def header():
    """Outputs the NFF header with camera and lights."""
    # Dark Blue background
    print("b 0.1 0.1 0.3")  
    print("v")
    
    cam_x = SCENE_SIZE // 2
    cam_y = SCENE_SIZE // 2
    cam_z = SCENE_SIZE * 1.5
    
    print(f"from {cam_x} {cam_y} {cam_z}")
    print(f"at {SCENE_SIZE//2} {SCENE_SIZE//4} {SCENE_SIZE//2}")
    print("up 0 1 0")
    print("angle 45")
    print("hither 0.1")
    print("resolution 800 600")

    print("\n# --- Lights ---")
    # Headlamp
    print(f"l {cam_x} {cam_y} {cam_z-200} 1 1 1")
    # Overhead Sun
    print(f"l {SCENE_SIZE//2} {SCENE_SIZE*2} {SCENE_SIZE//2} 1 1 1")

def print_material(mat_type):
    if mat_type == 'glass':
        # Transmissive, high shininess, IOR 1.5
        print(f"f 0.9 0.9 0.9 0.1 0.9 50 0.95 1.5") 
    elif mat_type == 'mirror':
        # Reflective
        r = random.uniform(0.8, 1.0)
        print(f"f {r} {r} {r} 0.1 0.8 20 0 1") 
    else: 
        # Bright matte colors
        r = random.uniform(0.5, 1.0)
        g = random.uniform(0.5, 1.0)
        b = random.uniform(0.5, 1.0)
        print(f"f {r} {g} {b} 1 0 0 0 1")

def main():
    header()

    print("\n# --- Floor Plane (Triangles) ---")
    print("f 0.5 0.5 0.5 1 0 0 0 1")
    # Using triangles for the floor as requested previously
    print(f"p 3 -500 -10 -500 {SCENE_SIZE+500} -10 {SCENE_SIZE+500} {SCENE_SIZE+500} -10 -500")
    print(f"p 3 -500 -10 -500 -500 -10 {SCENE_SIZE+500} {SCENE_SIZE+500} -10 {SCENE_SIZE+500}")

    print("\n# --- Generated Native Spheres ---")
    
    for ix in range(GRID_COUNT):
        for iy in range(GRID_COUNT): 
            for iz in range(GRID_COUNT):
                
                # Position in 3D grid
                px = ix * SPACING
                py = iy * SPACING
                pz = iz * SPACING
                
                # Randomize Material
                dice = random.random()
                if dice < 0.2:
                    print_material('glass')
                elif dice < 0.4:
                    print_material('mirror')
                else:
                    print_material('matte')

                # Native Sphere Command: s x y z radius
                r = SPHERE_RADIUS * random.uniform(0.7, 1.3)
                print(f"s {px:.2f} {py:.2f} {pz:.2f} {r:.2f}")

if __name__ == "__main__":
    main()