import sys

def write_cube(f, x, y, z, size):
    hs = size / 2.0
    # NFF defines a box as 'b minx miny minz maxx maxy maxz' (non-standard but common)
    # or usually just polygons. Let's use polygons 'p' to be safe with your parser.
    
    vertices = [
        (x-hs, y-hs, z+hs), (x+hs, y-hs, z+hs), (x+hs, y+hs, z+hs), (x-hs, y+hs, z+hs), # Front
        (x-hs, y-hs, z-hs), (x+hs, y-hs, z-hs), (x+hs, y+hs, z-hs), (x-hs, y+hs, z-hs)  # Back
    ]
    
    # 6 faces, 2 triangles each -> 12 triangles
    indices = [
        (0,1,2), (0,2,3), # Front
        (5,4,7), (5,7,6), # Back
        (4,0,3), (4,3,7), # Left
        (1,5,6), (1,6,2), # Right
        (3,2,6), (3,6,7), # Top
        (4,5,1), (4,1,0)  # Bottom
    ]
    
    for idx in indices:
        v0 = vertices[idx[0]]
        v1 = vertices[idx[1]]
        v2 = vertices[idx[2]]
        # Write "p 3" (polygon with 3 vertices)
        f.write(f"p 3\n{v0[0]} {v0[1]} {v0[2]}\n{v1[0]} {v1[1]} {v1[2]}\n{v2[0]} {v2[1]} {v2[2]}\n")

def menger(f, x, y, z, size, level):
    if level == 0:
        write_cube(f, x, y, z, size)
        return

    new_size = size / 3.0
    for i in range(-1, 2):
        for j in range(-1, 2):
            for k in range(-1, 2):
                # The Menger sponge removes the center block and the 6 face centers
                if (abs(i) + abs(j) + abs(k)) > 1: # Keep these
                    # Actually Menger removes if sum of abs(zero_indices) > 1
                    # Simpler logic: Remove if at least two coordinates are 0
                    zeros = 0
                    if i == 0: zeros += 1
                    if j == 0: zeros += 1
                    if k == 0: zeros += 1
                    
                    if zeros < 2:
                        menger(f, x + i*new_size, y + j*new_size, z + k*new_size, new_size, level - 1)

if __name__ == "__main__":
    filename = "menger.nff"
    recursion_depth = 3 # WARNING: 4 creates ~160k triangles. 5 creates ~3.2M (huge).
    
    print(f"Generating {filename} with depth {recursion_depth}...")
    
    with open(filename, "w") as f:
        f.write("v\nfrom 2.5 2.5 3.5\nat 0 0 0\nup 0 1 0\nangle 45\nhither 0.1\nresolution 512 512\n\n")
        f.write("l 10 10 10 1 1 1\n") # Light
        f.write("f 1 0.2 0.2 0.6 0.4 20 0 0\n") # Red Material
        
        menger(f, 0, 0, 0, 2.0, recursion_depth)
        
    print("Done.")