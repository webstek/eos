# Eos

Eos is a C++ rendering research testbed for exploring physically based light transport. Its highly modular design separates scene components—geometry, materials, lights, cameras, and media—from interchangeable integrators, making it a flexible place to prototype rendering algorithms and effects. The most advanced rendering mode features a delta-tracking bidirectional path-tracing integrator (BPT) to compute difficult light transport effects from surface scattering and participating media, including heterogeneous volumes, with reasonable convergence.

## Features

- Multiple path integrators - direct illumination, surface, volume, combined surface/volume, and bidirectional path-tracing integrators
- Homogeneous and heterogeneous participating media
- Specular and microfacet (with VNDF sampling) diffuse, dielectric, conductor, reflective, and mixture materials
- AVX2-accelerated low-discrepancy padded Sobol-Owen random number sampling
- Tiled rendering with optional OpenMP parallelism
- PNG output with filmic tone mapping and gamma correction
- Built-in test scenes featuring OBJ geometry and heterogeneous media

## Development

Planned and in-progress areas include:

- **Scene Authoring and Animation:** scene loading, DCC integration, time-parameterized scene functions, scripts for generating animation
- **Materials and Spectral Effects:** procedural textures such as fBm, Perlin noise, Worley noise, spectral IoR, spectral basis function transport
- **Image Synthesis** image reconstruction kernels, density-based outlier rejection, orthographic camera, analog film simulation
- **Performance:** distributed rendering, wide BVH with SIMD box intersection

Scene-file loading is not implemented yet, so the `--scene` option is not currently usable. Run Eos from the repository root to use the built-in test scene.

## Requirements

- A C++20 compiler; the Makefile defaults to `clang++-20`
- OpenMP support (enabled by default)
- An AVX2-capable processor (SIMD is enabled by default)

The default build also uses `-march=native`, so the executable is optimized for the machine on which it is built.

## Build

From the repository root, run:

```sh
make -j<nprocs>
```

The executable is written to `bin/eos`. Run `make clean` to remove build products.

## Usage

Run Eos from the repository root so the built-in scene can find its assets:

```sh
./bin/eos
```

This renders the built-in scene at 1600 × 900 pixels and 16 samples per pixel, writing the final image to `img/image.png`. Eos also writes an un-post-processed image alongside it as `img/image-no-pp.png`.

For example, render a smaller image with more samples and select an integrator:

```sh
./bin/eos --width 800 --height 450 --spp 64 \
  --integrator BPT \
  --out_path img/bpt.png
```

> Note that the volume scattering and surface and volume scattering integrators (`VPT` and `SVPT`) do not support heterogeneous media. The surface-only bidirectional integrator (`SBPT`) is deprecated and may produce incorrect results.

### Common options

| Option | Default | Description |
| --- | --- | --- |
| `-s, --spp` | `16` | Samples per pixel |
| `-x, --width` | `1600` | Image width |
| `-y, --height` | `900` | Image height |
| `-T, --tile` | `8` | Image tile size |
| `-o, --out_path` | `./img/image.png` | Output image path |
| `--integrator` | `BPT` | Integrator to use: `direct`, `SPT`, `VPT`, `SVPT`, `SBPT`, or `BPT` |
| `-b, --max-segments` | `1` | Maximum path segments |
| `-W, --spw` | `16` | Samples per render wave |
| `-C, --samples-per-checkpoint` | `0` (off) | Write a preview every N samples |
| `--separate-checkpoints` | off | Write each checkpoint to a separate numbered file |
| `--noreport-progress` | off | Disable stage messages, progress bar, and ETA |
| `--no-timing` | off | Disable the final timing table |

Integrator names are case-insensitive. `SBPT` remains available for compatibility but is deprecated; selecting it prints a warning. Use `./bin/eos --help` for the complete command-line help.

## License

Eos is distributed under the MIT License. See [LICENSE](LICENSE).
