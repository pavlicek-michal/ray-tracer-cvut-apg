import sys
import os

def convert_obj_to_nff(input_file, output_file):
    vertices = []
    faces = []
    
    if not os.path.exists(input_file):
        print(f"Error: {input_file} not found.")
        return

    print(f"Parsing {input_file}...")
    with open(input_file, 'r') as f:
        for line in f:
            parts = line.split()
            if not parts:
                continue
            if parts[0] == 'v':
                vertices.append([float(x) for x in parts[1:4]])
            elif parts[0] == 'f':
                # Handle vertex/texture/normal indices (e.g., 1/1/1 or 1//1)
                try:
                    face = [int(p.split('/')[0]) for p in parts[1:]]
                    faces.append(face)
                except ValueError:
                    continue

    if not vertices:
        print("Error: No vertices found in OBJ file.")
        return

    # --- Normalization Logic ---
    # Find bounding box
    min_v = [min(v[i] for v in vertices) for i in range(3)]
    max_v = [max(v[i] for v in vertices) for i in range(3)]
    center = [(min_v[i] + max_v[i]) / 2.0 for i in range(3)]
    
    # Calculate scale factor to make the max extent exactly 10.0 units
    extent = [max_v[i] - min_v[i] for i in range(3)]
    max_extent = max(extent)
    if max_extent == 0:
        max_extent = 1.0
    
    scale = 10.0 / max_extent

    print(f"Original Bounds: Min{min_v} Max{max_v}")
    print(f"Normalization: Centering at {center} with scale {scale:.4f}")

    normalized_v = []
    for v in vertices:
        nv = [(v[i] - center[i]) * scale for i in range(3)]
        normalized_v.append(nv)

    # --- Write NFF ---
    with open(output_file, 'w') as f:
        # 1. Viewpoint configuration
        # Positioned inside the cathedral looking down the central aisle
        f.write("v\n")
        f.write("from 4.0 1.0 0.0\n") 
        f.write("at -4.0 0.5 0.0\n")
        f.write("up 0 1 0\n")
        f.write("angle 60\n")
        f.write("hither 0.01\n")
        f.write("resolution 512 512\n")
        
        # 2. Background color (dark for interior feel)
        f.write("b 0.05 0.05 0.1\n") 
        
        # 3. Light Source (High intensity for interior)
        # Positioned high up in the middle of the vaulted ceiling
        f.write("l 0.0 4.0 0.0 80 80 80\n") 
        
        # 4. Default Material (Matte gray)
        # format: f r g b kd ks shine T ior
        f.write("f 0.7 0.7 0.7 1.0 0.2 10 0.0 1.0\n")
        
        # 5. Geometry
        for face in faces:
            if len(face) == 3:
                f.write("p 3\n")
                for idx in face:
                    # OBJ indices are 1-based
                    v = normalized_v[idx - 1]
                    f.write(f"{v[0]:.6f} {v[1]:.6f} {v[2]:.6f}\n")
            elif len(face) == 4:
                # Split quads into triangles for SGL compatibility
                v_indices = [idx - 1 for idx in face]
                v = [normalized_v[i] for i in v_indices]
                
                # Triangle 1
                f.write("p 3\n")
                for i in [0, 1, 2]:
                    f.write(f"{v[i][0]:.6f} {v[i][1]:.6f} {v[i][2]:.6f}\n")
                # Triangle 2
                f.write("p 3\n")
                for i in [0, 2, 3]:
                    f.write(f"{v[i][0]:.6f} {v[i][1]:.6f} {v[i][2]:.6f}\n")

    print(f"Conversion complete: {output_file}")
    print(f"Total Triangles: {len(faces)} (approx, quads split)")

if __name__ == "__main__":
    if len(sys.argv) < 3:
        print("Usage: python convert_obj.py input.obj output.nff")
    else:
        convert_obj_to_nff(sys.argv[1], sys.argv[2])