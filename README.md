# Eos

![A rendering from Eos showing a crystal teapot on a pedestal](crystal-teapot.png)

Eos is a C++ rendering research testbed for exploring physically based light transport focusing on modularity and full design control. Currently, the most advanced rendering mode features an RGB-based delta-tracking bidirectional path-tracing integrator with spectral index of refraction; it is used to compute difficult light transport effects from surface scattering and participating media, including heterogeneous volumes, with reasonable convergence.

## Features

- Multiple path integrators - direct illumination, surface, volume, combined surface/volume, and bidirectional path-tracing integrators
- Homogeneous and heterogeneous participating media
- Specular and microfacet (with VNDF sampling) diffuse, dielectric, conductor, reflective, and mixture materials
- AVX2-accelerated low-discrepancy padded Sobol-Owen random number sampling
- Surface area heuristic splitting for binary BVHs (used for both top-level and mesh BVHs)
- Tiled rendering with OpenMP parallelism
- PNG output with filmic tone mapping and gamma correction

## Development

Planned and in-progress areas include:

- **Scene Authoring and Animation:** scene-file loading, DCC integration
- **Materials and Spectral Support:** procedural textures such as fBm, Perlin noise, Worley noise, spectral IoR, spectral basis function transport
- **Image Synthesis** image reconstruction kernels, density-based outlier rejection, orthographic camera, analog film simulation
- **Performance:** distributed rendering, wide BVH with SIMD box intersection

## Requirements

- Clang++20
- OpenMP support

Note that AVX2 is used for SIMD acceleration by default.

## Build & Usage

To build the binary run the following from the project root:

```sh
make -j<nprocs>
```

The makefile also provides debugging and featureset targets. For example `make nolowdiscrepancy spectral all` builds release with spectral effects and no low discrepancy sampling.

For built-in test scenes, run Eos from the repository root for asset paths to be consistent. A CLI description is available by passing the `-h` option.

```sh
./bin/eos --width 800 --height 450 --spp 64 \
  --integrator BPT \
  --out_path img/bpt.png
```


> Note that the volume scattering integrator (`VPT`) does not support heterogeneous media. The surface-only bidirectional integrator (`SBPT`) is deprecated and may produce incorrect results.

### Options

| Option | Default | Description |
| --- | --- | --- |
| `-h, --help` | — | Show command-line help |
| `-s, --spp` | `16` | Samples per pixel |
| `-x, --width` | `1600` | Image width |
| `-y, --height` | `900` | Image height |
| `-T, --tile` | `8` | Image tile size |
| `-o, --out_path` | `./img/image.png` | Output image path |
| `-f, --scene` | none | Scene file path (not implemented) |
| `--scene-function` | `sunset` | Built-in scene name; excludes `--scene` |
| `--integrator` | `BPT` | Integrator to use: `direct`, `SPT`, `VPT`, `SVPT`, `SBPT`, or `BPT` |
| `-b, --max-segments` | `1` | Maximum path segments |
| `-W, --spw` | `16` | Samples per render wave |
| `-C, --samples-per-checkpoint` | `0` (off) | Write a preview every N samples |
| `--separate-checkpoints` | off | Write each checkpoint to a separate numbered file |
| `--noreport-progress` | off | Disable stage messages, progress bar, and ETA |
| `--no-timing` | off | Disable the final timing table |
| `-t` | `0` | Floating-point animation time passed to the scene function |
| `--animate` | off | Render an image sequence; excludes `-t` |
| `--frame` | `0` | First frame to render (zero-based); requires `--animate` |
| `--frame-count` | unlimited | Maximum number of frames to render; requires `--animate` |
| `--time-start` | `0` | Initial scene time; requires `--animate` |
| `--time-end` | `1` | Exclusive final scene time; requires `--animate` |
| `--duration` | `4` | Positive playback duration in seconds; requires `--animate` |
| `--fps` | `24` | Positive playback frame rate; requires `--animate` |

Integrator names are case-insensitive. `SBPT` remains available for compatibility but is deprecated.

Built-in scene names are case-insensitive: `sunset`, `studio`, `cloud-teapot`, `jade-teapot`,
`crystal-teapot`, `milled-teapot`, `teapot-group`, `wdas-cloud`, `volume-caustic`, `sphere-trio`, `material-test`, `dragon`,
`xyzrgb-dragon`, `armadillo`, `material-series`, `darkmoon`, `gold-teapot-box`, and `veach-ajar`.
`teapot-group`.

```sh
./bin/eos --scene-function teapot-group -x 800 -y 450 --animate \
  --integrator svpt -b 64 -s 64 --out_path img/teapots.png
```

### Animation Example

For a four second animation at 24 fps using the default test scene - parameterized over [0,1) - run the following from the project root:

```sh
./bin/eos --animate --time-start 0 --time-end 1 --duration 4 --fps 24 \
  --out_path img/frame.png
```

This generates a sequence of images `img/frame-000000.png` to `img/frame-000095.png`. Then, to generate the animation encode the frames with [FFmpeg](https://ffmpeg.org/), matching `-framerate` to `--fps`.

**MP4:**

```sh
ffmpeg -framerate 24 -start_number 0 -i 'img/frame-%06d.png' \
  -vf 'pad=ceil(iw/2)*2:ceil(ih/2)*2' \
  -c:v libx264 -crf 18 -pix_fmt yuv420p -movflags +faststart img/animation.mp4
```

**GIF:**

```sh
ffmpeg -framerate 24 -start_number 0 -i 'img/frame-%06d.png' \
  -vf 'split[a][b];[a]palettegen[p];[b][p]paletteuse' \
  -loop 0 img/animation.gif
```

## License

Eos is distributed under the MIT License. See [LICENSE](LICENSE).
