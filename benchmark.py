import subprocess
import csv
import json
import os

# --- Configuration ---
EXE_PATH = "./testapp.exe"
CONFIG_FILENAME = "config.json"

# We use these four to show the progression from simple to complex/reflective
SCENES = [
    "cornell-blocks.nff",
    "bunny.nff",
    "million_blocks.nff",
    "million_blocks_mirror.nff"
]

# Comparing shallow vs. deep trees is crucial for the "Restart" penalty argument
DEPTHS = [10, 15, 20]

STRATEGIES = {
    "kd-stack": "Stack",
    "kd-short-stack": "Short-Stack",
    "kd-restart": "Restart"
}

OUTPUT_CSV = "final_thesis_results.csv"

def run_benchmark():
    results = []
    
    for depth in DEPTHS:
        for scene in SCENES:
            for strat_key, strat_display in STRATEGIES.items():
                print(f"Running: {scene} | {strat_display} | MaxDepth: {depth}")

                config_data = {
                    "window": {"width": 512, "height": 512},
                    "render": {"bounces": 9, "strategy": strat_key},
                    "kdtree": {
                        "max_depth": depth,
                        "sah_cost_traversal": 2.0,
                        "sah_cost_intersection": 5.0
                    },
                    "scene": {"file": scene, "runMultiplier": 1},
                    "benchmark": {
                        "warmup_frames": 5,
                        "iterations": 100,
                        "collect_statistics": 1,
                        "output_mode": "color"
                    }
                }

                with open(CONFIG_FILENAME, "w") as f:
                    json.dump(config_data, f, indent=4)

                try:
                    process = subprocess.Popen([EXE_PATH], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
                    stdout, stderr = process.communicate()
                    
                    mrays, steps = "N/A", "N/A"
                    ni, nl, dmax = "N/A", "N/A", "N/A"

                    for line in stdout.splitlines():
                        if line.startswith("BENCHMARK_DATA"):
                            parts = line.split(',')
                            if len(parts) >= 6: mrays = float(parts[5].strip())
                        if line.startswith("STATS_DATA"):
                            parts = line.split(',')
                            if len(parts) >= 3: steps = float(parts[2].strip())
                        if line.startswith("STATS_STRUCT"):
                            # STATS_STRUCT,NI:572,NL:573,DMAX:11
                            parts = line.split(',')
                            ni = parts[1].split(':')[1]
                            nl = parts[2].split(':')[1]
                            dmax = parts[3].split(':')[1]

                    results.append({
                        "Config_Depth": depth,
                        "Scene": scene,
                        "Strategy": strat_display,
                        "MRays_per_s": mrays,
                        "Avg_Steps": steps,
                        "NI": ni,
                        "NL": nl,
                        "Actual_Dmax": dmax
                    })
                    
                except Exception as e:
                    print(f"Error executing {scene}: {e}")

    # Write to CSV
    header = ["Config_Depth", "Scene", "Strategy", "MRays_per_s", "Avg_Steps", "NI", "NL", "Actual_Dmax"]
    with open(OUTPUT_CSV, "w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=header)
        writer.writeheader()
        writer.writerows(results)
    
    print(f"\nResults generated: {OUTPUT_CSV}")

if __name__ == "__main__":
    run_benchmark()