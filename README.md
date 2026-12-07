# CPU & CUDA GPU Ray Tracer

A project implementing CPU rasterizer and ray tracer in C++ and GPU ray tracer with a kd-tree using CUDA.

## Content
- **`main` branch:** Custom software rasterizer & recursive ray tracer (`SGL` API) with shadows, reflections, refractions, and environment mapping.
- **`GPU` branch:** GPU ray tracer benchmarking **stack-based**, **short-stack**, and **stackless** k-d tree traversal.
- **Technical Report:** [Comparison of K-d Tree Traversal Variations for GPU Ray Tracing (PDF)](/report/cuda-kdtree.pdf)

## Result examples

| Software Rasterizer _(lines, circles, ellipses...)_ | Cornell boxes with area lights | CPU ray tracer _(reflections, refractions and environmental map)_ |
| :---: | :---: | :---: |
| ![Software Rasterizer](/results/test2b-ref.png) | ![Cornell boxes](/results/test5b-ref.png) | ![CPU ray tracer](/results/test5c-ref.png) |

---

## CPU Renderer (`main`)

The CPU renderer implements two approaches:

- **Rasterization:** Line/circle/polygon rasterization, depth buffering, and MVP transforms.
- **Ray Tracing:** Recursive Whitted ray tracing. Supports point and area lights, shadows, reflections, refractions, and HDR environment maps.

### Files
- `sgl-cpp/src/sgl_rasterizer.cpp` — Software rasterization pipeline
- `sgl-cpp/src/sgl_raytracing.h` — CPU ray tracing, shading, and reflections/refractions
- `sgl-cpp/src/sgl.cpp` — Core SGL state machine and API implementation

---

## GPU Ray Tracer (`GPU` branch)

The GPU program ports the CPU ray tracer to the GPU using the CUDA platform. It contains a subset of the functionality of the CPU ray tracer, including reflections. The benchmarks have been measured on NVIDIA GTX 1070 Ti with Pascal CC 6.1. Testing scenes include simple Cornell blocks, a custom scene filled with mirror blocks and the Stanford bunny.

The GPU part focuses on comparing kd tree traversal strategies, including `stack`, `restart` and `short stack`. These strategies are further explained in the [report](/report/cuda-kdtree.pdf). 

### Benchmarks

**Per-Thread Resource Usage (`-Xptxas -v`):**
| Strategy | Registers | Local Memory Spill | Stack Capacity |
| :--- | :---: | :---: | :---: |
| `kd-restart` (stackless) | 73 | 0 B | 0 entries |
| **`kd-short-stack`** | **87** | **32 B (-89%)** | **4 entries** |
| `kd-stack` (baseline) | 86 | 288 B | 36 entries |

**Throughput (MRays/s, avg. of 100 runs):**
| Scene | Triangles | `kd-stack` | `kd-short-stack` | `kd-restart` |
| :--- | :---: | :---: | :---: | :---: |
| Multiple Blocks | ~6,000 | 33.76 | 32.79 | 29.06 |
| Mirror Blocks (reflective) | ~6,000 | 10.54 | 10.24 | 8.96 |
| Stanford Bunny | ~70,000 | 10.10 | 9.95 | 8.59 |

---

## Build & Run

```bash
# CPU version (main)
mkdir build && cd build
cmake .. && make -j
cd ..
./testapp
```