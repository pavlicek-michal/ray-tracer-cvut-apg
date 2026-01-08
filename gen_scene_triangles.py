import random
import sys

# Configuration
SCENE_SIZE = 1200
GRID_COUNT = 10     # 10x10x10 grid
OBJECT_SIZE = 60
SPACING = 120

def header():
    """Outputs the NFF header with camera and lights."""
    # Dark Blue background (Diagnostics: Blue = Empty space, Black = Error/Shadow)
    print("b 0.1 0.1 0.3")  
    print("v")
    
    # Camera placed high and back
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
    # 1. Headlamp (Near camera to guarantee visibility)
    print(f"l {cam_x} {cam_y} {cam_z-200} 1 1 1")
    
    # 2. Sun (High above center, increased intensity)
    print(f"l {SCENE_SIZE//2} {SCENE_SIZE*2} {SCENE_SIZE//2} 1 1 1")

def print_material(mat_type):
    if mat_type == 'glass' and False:
        print(f"f 0.9 0.9 0.9 0.1 0.9 50 0.95 1.5") 
    elif mat_type == 'mirror':
        r = random.uniform(0.8, 1.0)
        print(f"f {r} {r} {r} 0.1 0.8 20 0 1") 
    else: 
        # Bright matte colors
        r = random.uniform(0.5, 1.0)
        g = random.uniform(0.5, 1.0)
        b = random.uniform(0.5, 1.0)
        print(f"f {r} {g} {b} 1 0 0 0 1")

def print_triangle(v1, v2, v3):
    print(f"p 3 {v1[0]:.2f} {v1[1]:.2f} {v1[2]:.2f} {v2[0]:.2f} {v2[1]:.2f} {v2[2]:.2f} {v3[0]:.2f} {v3[1]:.2f} {v3[2]:.2f}")

def create_cube(x, y, z, s):
    # Vertices
    v0 = (x, y, z);     v1 = (x+s, y, z);     v2 = (x+s, y, z+s);     v3 = (x, y, z+s)
    v4 = (x, y+s, z);   v5 = (x+s, y+s, z);   v6 = (x+s, y+s, z+s);   v7 = (x, y+s, z+s)
    
    # Winding Order: Counter-Clockwise (CCW) -> Normals point OUT
    
    # Front (0, 5, 1) - Normal -Z (Correct if looking from -Z? No, wait. Local Z is front.)
    # Let's align with Standard Right Hand Rule (CCW)
    
    # Front Face (Z aligned)
    print_triangle(v0, v5, v1); print_triangle(v0, v4, v5)
    
    # Right Face (+X)
    print_triangle(v1, v6, v2); print_triangle(v1, v5, v6)
    
    # Back Face (+Z)
    print_triangle(v2, v7, v3); print_triangle(v2, v6, v7)
    
    # Left Face (-X)
    print_triangle(v3, v4, v0); print_triangle(v3, v7, v4)
    
    # Top Face (+Y)
    print_triangle(v4, v6, v5); print_triangle(v4, v7, v6)
    
    # Bottom Face (-Y)
    print_triangle(v0, v1, v2); print_triangle(v0, v2, v3)

def main():
    header()

    print("\n# --- Floor Plane ---")
    print("f 0.5 0.5 0.5 1 0 0 0 1")
    # Floor triangles
    print_triangle((-500, -10, -500), (SCENE_SIZE+500, -10, SCENE_SIZE+500), (SCENE_SIZE+500, -10, -500))
    print_triangle((-500, -10, -500), (-500, -10, SCENE_SIZE+500), (SCENE_SIZE+500, -10, SCENE_SIZE+500))

    print("\n# --- Generated Objects ---")
    
    for ix in range(GRID_COUNT):
        for iy in range(GRID_COUNT // 2): 
            for iz in range(GRID_COUNT):
                
                px = ix * SPACING + random.randint(-10, 10)
                py = iy * SPACING + random.randint(-10, 10)
                pz = iz * SPACING + random.randint(-10, 10)
                
                dice = random.random()
                if dice < 0.15:
                    print_material('glass')
                elif dice < 0.30:
                    print_material('mirror')
                else:
                    print_material('matte')

                # Generate Cube
                s = OBJECT_SIZE * random.uniform(0.5, 1.2)
                create_cube(px, py, pz, s)

if __name__ == "__main__":
    main()