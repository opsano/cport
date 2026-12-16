# cport

A software rasterizer and 3D viewport written from scratch in C. No graphics libraries: just the C standard library, plus Xlib to open a window and read input.

## Goal

By the end of winter break: a C program, built on Linux, that renders a shaded 3D scene you can fly through with WASD and the mouse.

**Finished means:**

- A window showing a ground grid, a few cubes, and one or two loaded .obj models
- WASD movement, mouse look, and a smooth frame rate at 640x480
- Correct depth (z-buffer), shading, and no glitches when the camera passes through geometry (near-plane clipping)

**Ground rules (so I actually learn it):**

1. Read a section of a resource, close it, implement from memory, then compare.
2. Never copy code from tinyrenderer or anyone else. Pseudocode and math are fine; code is not.
3. Before asking AI or looking up a fix, spend at least 30 minutes debugging it myself with output images, printf, and gdb.
4. Each phase ends with a check: explain the concept out loud in my own words. If I can't, I'm not done.
5. Commit to git after every milestone, so I can always go back to a working version.

## Setup

Runs in WSL2 (Ubuntu) on Windows.

- **Packages:** `sudo apt install build-essential gdb valgrind git libx11-dev x11-apps feh`
- **Location:** keep the project in `~/projects/cport`, not on `/mnt/c` or `/mnt/d` (slow)
- **Compiler flags:** `-Wall -Wextra -g` while debugging; add `-O2` once things work, since speed matters for the live viewport
- **Sanitizers:** build a debug target with `-fsanitize=address,undefined`. Out-of-bounds framebuffer writes are the most common bug in this project, and ASan catches them instantly
- **Math library:** link with `-lm` (it goes at the end of the link command)

**Layout:**

- `main.c`: setup and the main loop
- `vecmath.c/.h`: vectors and matrices (not `math.h`, which would clash with the standard library header). Prefix functions like `v3_add`, `m4_mul`
- `raster.c/.h`: framebuffer, lines, triangles, z-buffer
- `model.c/.h`: .obj loading
- `platform_x11.c/.h`: window, input, timing. Everything X11-specific stays in this one file, so a Win32 version could be swapped in later
- `Makefile`

**Check:** `make` builds an empty program cleanly with zero warnings.

## Phase 0: Math foundations

Just enough linear algebra to move points around in 3D. Learn it alongside phases 1 to 3, not as a blocker before them.

**Learn:**

- Vectors: addition, scaling, length, normalizing
- Dot product: angle between vectors, projecting one onto another, "is this facing me?"
- Cross product: a vector perpendicular to two others (surface normals); its sign gives winding order
- Matrices as transformations: scale, rotate, translate; multiplying matrices composes transforms; order matters
- Homogeneous coordinates: why 3D points become 4D (x, y, z, w) so translation and perspective can be matrix multiplies

**Sources:** 3Blue1Brown's Essence of Linear Algebra (chapters 1 to 4, 7, 9 to 10) and the linear algebra appendix of Computer Graphics from Scratch.

**Build:** a small `vec3`, `vec4`, `mat4` module with the operations above. Write tiny tests that print results you can verify by hand (for example, rotating (1, 0, 0) by 90 degrees around Z should give (0, 1, 0)).

**Check:** without notes, explain why the cross product of two triangle edges gives its normal, and why a 3x3 matrix can't do translation but a 4x4 can.

## Phases 1 to 3: Pixels, lines, triangles

Everything here renders to a PPM file. No window yet, so bugs stay easy to see and reproduce.

### Phase 1: Framebuffer and PPM output

- A framebuffer is a width x height array of colors. Pick a pixel format (packed `uint32_t` RGB is easy) and write `set_pixel`, `clear`, and `write_ppm`
- Learn the P6 PPM format: a short text header, then raw RGB bytes
- Decide where (0, 0) is. Images are stored top-down, but math usually treats y as going up. Pick one convention now and stick to it

**Check:** produce a gradient image and a checkerboard. Writing outside the buffer should be impossible (bounds-check in `set_pixel` for now).

### Phase 2: Lines

- Naive line drawing with floats first, then **Bresenham's algorithm** (integer-only)
- Handle all 8 octants: steep vs shallow, left-to-right vs right-to-left

**Check:** draw a "star" of lines from the center at many angles. Every line should be gap-free and the same thickness.

### Phase 3: Filled triangles

1. **Scanline method:** sort vertices by y, split into flat-top and flat-bottom halves, fill row by row. Good for understanding, awkward to extend
2. **Bounding box + edge functions (the modern approach, what GPUs do):** for each pixel in the triangle's bounding box, test which side of each edge it's on. The same math gives **barycentric coordinates**, used later to interpolate depth, color, and texture coordinates
3. **Top-left fill rule:** decides who owns pixels exactly on a shared edge, so two adjacent triangles don't double-draw or leave gaps

**Check:** draw two triangles sharing an edge with different colors: no seam gap, no overlap. Draw a triangle with each vertex a different color and interpolate across it with barycentrics (the classic RGB triangle).

## Phases 4 to 6: Models, depth, perspective

These phases turn flat triangles into a real 3D render. Still PPM output.

### Phase 4: Loading .obj models

- Parse only the lines you need: `v` (vertex positions), `f` (faces), later `vt` and `vn`
- Face indices are 1-based and can look like `f 1/2/3 4/5/6 7/8/9`. Parse the format properly with `sscanf`/`strtol`; don't assume
- Store vertices and faces in dynamic arrays grown with `realloc`
- Grab the African head model from the tinyrenderer repo or any simple low-poly model

**Check:** render the model as a wireframe with a simple orthographic projection (drop z, scale x and y to the image). It should look recognizable. Zero leaks under valgrind.

### Phase 5: Z-buffer, culling, flat shading

- **Back-face culling:** skip triangles facing away from the viewer, using the normal's direction or the winding order
- **Flat shading:** brightness = dot(face normal, light direction), clamped at 0
- **Z-buffer:** a float per pixel storing the nearest depth so far. Interpolate depth with barycentrics and only draw a pixel if it's closer. Culling alone isn't enough: overlapping parts will draw in the wrong order

**Check:** the shaded model renders with no see-through artifacts. Dump the z-buffer as a grayscale image; it should look like a smooth depth map.

### Phase 6: Transforms and perspective

The full pipeline, in order:

1. **Model matrix:** object space to world space (place and rotate each object)
2. **View matrix:** world space to camera space (a lookAt matrix built from eye, target, and up)
3. **Projection matrix:** camera space to clip space (perspective matrix with FOV, aspect ratio, near and far planes)
4. **Perspective divide:** divide x, y, z by w to get normalized device coordinates (-1 to 1)
5. **Viewport transform:** NDC to pixel coordinates

**Check:** render a cube at several positions and rotations. Far edges should converge. Changing the FOV should zoom the image. Be able to explain what w holds after projection and why dividing by it creates perspective.

## Phases 7 to 8: Window, input, camera

This is where it becomes a real-time program, and where the OS side comes in.

### Phase 7: X11 window and the main loop

- **Window:** `XOpenDisplay`, create a window, select the input events you want, map it
- **Showing the framebuffer:** wrap it in an `XImage` and push it with `XPutImage` each frame. Check that your pixel byte order matches what the X server expects
- **Event loop:** drain all pending events each frame (`XPending` + `XNextEvent`); handle key press/release, mouse motion, and window close (the `WM_DELETE_WINDOW` protocol)
- **Frame timing:** measure delta time with `clock_gettime(CLOCK_MONOTONIC)`. Scale all movement by delta time so speed doesn't depend on frame rate
- **Keyboard state:** track which keys are held in an array updated on press/release, instead of reacting to individual events. Watch out for X11's key auto-repeat
- Show FPS in the window title to catch performance regressions immediately

**Check:** a spinning shaded cube in a window at a steady frame rate that closes cleanly with zero valgrind leaks.

**OS reading to pair with this:** what a display server is, what a socket is (Xlib talks to the X server over one), and optionally the MIT-SHM extension (shared memory) to speed up `XPutImage`.

### Phase 8: First-person camera

- Camera state: a position plus yaw and pitch angles. Derive forward, right, and up vectors from the angles each frame
- WASD moves along forward and right; Space and Ctrl (or E and Q) move up and down
- **Mouse look:** use mouse motion deltas to change yaw and pitch. Clamp pitch to just under plus or minus 90 degrees or the camera flips. For unlimited motion, either warp the pointer back to the center each frame (`XWarpPointer`, ignoring the event the warp itself generates) or use XInput2 raw motion events
- Build the view matrix from the camera each frame
- Add a ground grid of lines so movement is visible

**Check:** fly around a scene of several cubes and a model, smoothly, with no drift or flipping. If mouse look misbehaves under WSLg, fall back to arrow keys for looking and move on.

## Phases 9 to 10: Clipping, shading, textures

Phase 9 is required for the viewport to be usable. Phase 10 is what makes it look good.

### Phase 9: Clipping (required)

- **The problem:** a vertex behind the camera has w at or below 0. Dividing by it flips or explodes coordinates, producing giant garbage triangles or crashes the moment you walk into geometry
- **The fix:** clip triangles against the near plane in clip space, before the perspective divide. A triangle crossing the plane becomes 1 or 2 new triangles (Sutherland-Hodgman clipping against one plane)
- Interpolate every vertex attribute (depth, color, UVs) at the new clipped vertices
- The other 5 planes are optional: the bounding-box rasterizer can just clamp to the screen. Do **frustum culling** of whole objects outside the view as a cheap speedup

**Check:** walk straight through a cube and a model from every direction. No flashes, no spikes, no crashes, ASan clean.

### Phase 10: Better shading and textures

1. **Gouraud shading:** compute lighting per vertex using vertex normals (`vn`), interpolate brightness across the triangle
2. **Phong shading:** interpolate the normal instead and light per pixel; add a specular highlight
3. **Texture mapping:** load a texture (PPM keeps it library-free, or write a small TGA loader), read `vt` coordinates, sample with nearest-neighbor
4. **Perspective-correct interpolation:** interpolate attribute/w and 1/w, then divide per pixel. Without it, textures warp and swim as you move, which is very visible on a ground plane

**Check:** a textured floor that stays straight while moving, and a model with smooth per-pixel lighting.

## Stretch goals

Only after Phase 10 works. Roughly easiest first:

- Bilinear texture filtering
- Multiple lights, or a moving point light
- Fog based on depth
- MIT-SHM for faster frame uploads, and measuring the difference
- Profile with `perf` and optimize the triangle loop: incremental edge functions, fixed-point math
- Multithreading: split the screen into tiles, one thread per tile (pthreads)
- Mipmapping
- Shadow mapping (render depth from the light's view first)

**Out of scope for this break:** collision and physics, large scenes, a Win32 port. Write them down as future projects instead of starting them.

## 4-week schedule

About 4 weeks of part-time work. If behind, cut Phase 10 down to Gouraud shading only; never skip clipping.

### Week 1: Pixels to shaded model (PPM)

- [ ] Setup working, Makefile builds cleanly
- [ ] Phase 0 math module with tests (ongoing all week)
- [ ] Phase 1 framebuffer and PPM
- [ ] Phase 2 Bresenham lines
- [ ] Phase 3 filled triangles with barycentrics
- [ ] Phase 4 .obj wireframe

### Week 2: Real 3D, then a window

- [ ] Phase 5 z-buffer, culling, flat shading
- [ ] Phase 6 full MVP pipeline with perspective
- [ ] Phase 7 X11 window, event loop, delta time

### Week 3: The viewport

- [ ] Phase 8 first-person camera with mouse look
- [ ] Phase 9 near-plane clipping (budget 2 to 3 days)

### Week 4: Polish and buffer

- [ ] Phase 10 shading and perspective-correct textures
- [ ] Clean up, add screenshots to this README
- [ ] Stretch goals if time remains

## Debugging tips and common pitfalls

**Habits that save hours:**

- Make it visual: render normals as colors, depth as grayscale, barycentrics as RGB. A picture of the bug beats a printf
- Keep a "golden" scene and save its output image after each phase. If a later change breaks it, compare against the saved image
- Change one thing at a time and commit working states
- Always build a debug target with ASan

**Pitfalls almost everyone hits:**

| Symptom | Likely cause |
| --- | --- |
| Image upside down | y-axis convention mismatch between the math and the framebuffer |
| Model inside out, or the wrong faces show | culling or winding order reversed, or normal computed with edges in the wrong order |
| Gaps or double-drawn pixels along shared edges | no consistent fill rule, or rounding vertices differently per triangle |
| Z-fighting or flickering depth | near plane too close (0.001); use about 0.1 |
| Rotations look skewed or translate wrong | matrix multiplication order, or row-major vs column-major mixup |
| Huge spikes or crashes when close to objects | no near-plane clipping (Phase 9) |
| Textures warp and swim while moving | affine instead of perspective-correct interpolation |
| Movement speed changes with frame rate | not scaling by delta time |
| Red and blue swapped in the window | pixel byte order differs between the buffer and the X server |

## Resources

| Resource | Use it for | Phases |
| --- | --- | --- |
| [Computer Graphics from Scratch](https://gabrielgambetta.com/computer-graphics-from-scratch/) (Gambetta) | Main guide. Pseudocode only, so all the C is mine | 1 to 10 |
| [tinyrenderer wiki](https://github.com/ssloy/tinyrenderer/wiki) (ssloy) | Second explanation of each step, test models and textures. Read the concepts, ignore the code | 2 to 6, 10 |
| [Essence of Linear Algebra](https://www.youtube.com/playlist?list=PLZHQObOWTQDPD3MizzM2xVFitgF8hE_ab) (3Blue1Brown) | Intuition for vectors, matrices, transforms | 0 |
| [Scratchapixel](https://www.scratchapixel.com/) | Deeper dives: rasterization rules, perspective-correct interpolation, projection matrices | 3, 6, 10 |
| [Xlib Programming Manual](https://tronche.com/gui/x/xlib/) | Reference for every X11 call used | 7, 8 |
| `man` pages (`man XPutImage`, `man clock_gettime`) | Exact behavior of functions, offline | 7, 8 |
| [OSTEP](https://pages.cs.wisc.edu/~remzi/OSTEP/) | OS reading alongside the project: processes, memory, I/O | Background |
| Tsoding streams | Watching someone else hit and debug the same problems | Any |
