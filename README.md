# Ray Tracing in One Weekend

A CPU ray tracer written in C++, built by working through [*Ray Tracing in One Weekend*](https://raytracing.github.io/books/RayTracingInOneWeekend.html) by Peter Shirley, Trevor David Black and Steve Hollasch.

It has no dependencies: the renderer computes every pixel itself and writes the result as a plain-text PPM image.

![Final render](image.png)

## Features

- Vector maths (`vec3`) and rays, written from scratch
- Spheres, with a list of objects that rays are tested against
- Antialiasing by averaging several random samples per pixel
- Materials:
  - **Diffuse** (Lambertian): matte surfaces that scatter light randomly
  - **Metal**: reflective surfaces with adjustable fuzz
  - **Glass** (dielectric): refraction, total internal reflection and the Schlick approximation
- A movable camera with adjustable field of view
- Defocus blur (depth of field)
- Gamma correction
- Multithreaded rendering: the image is split across 10 threads, which render in parallel

## Building

Requires CMake and a C++17 compiler (Clang, GCC or MSVC).

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

For Windows:
cmake -B build
cmake --build build --config Release
```

Build in **Release** mode: the debug build is many times slower.

## Running

The program prints the image to standard output, so redirect it into a file.

**macOS / Linux**
```
./build/raytracing > image.ppm
```

**Windows** (use Command Prompt, or `cmd /c` from PowerShell, since PowerShell's `>` can corrupt the file)
```
cmd /c "build\Release\raytracing.exe > image.ppm"
```

Progress is printed to standard error, so it still shows in the terminal.

The final scene still takes a while, even with 10 threads, and keeps every core busy, so expect the fans to spin up. For quick tests, lower `image_width`, `samples_per_pixel` and `max_depth` in `main.cpp`. Set the thread count to match your CPU: more threads than it has cores won't make it faster.

### Viewing the image

The full-quality render is included as `image.ppm`. PPM files open in Preview on macOS and in GIMP on Windows, but GitHub can't display them, so the preview at the top is a PNG copy.

## Project structure

| File | Contents |
|---|---|
| `main.cpp` | Builds the scene and starts the render |
| `rtweekend.h` | Common constants, helpers and includes |
| `vec3.h` | 3D vector class and vector maths (dot product, cross product, unit vectors) |
| `color.h` | Writes a pixel colour to the output, with gamma correction |
| `ray.h` | A ray as an origin and a direction: `P(t) = A + t·b` |
| `interval.h` | A min/max range of values |
| `hittable.h` | Interface for anything a ray can hit, and the hit record |
| `hittable_list.h` | A list of objects, returning the closest hit |
| `sphere.h` | Ray–sphere intersection |
| `material.h` | Diffuse, metal and glass materials |
| `camera.h` | Camera setup, ray generation and the render loop |

## Possible next steps

- [*Ray Tracing: The Next Week*](https://raytracing.github.io/books/RayTracingTheNextWeek.html): motion blur, textures, lights and a bounding volume hierarchy (BVH) for much faster renders

## Credits

Based on the *Ray Tracing in One Weekend* series by Peter Shirley, Trevor David Black and Steve Hollasch.
