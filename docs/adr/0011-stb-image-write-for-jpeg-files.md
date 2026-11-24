# 11. Use stb_image_write to encode and save JPEG files

## Context

Milestone 2 asks for the image to be saved as a JPEG. ADR 6 chose LodePNG for PNG files and says
that other formats will be other `ImageSaver` classes, with their own decision. This is that
decision: which library encodes the JPEG.

JPEG is lossy: the encoder converts the colours, cuts the image in blocks, drops detail and
compresses what is left. It is far too much to write by hand for this project, so we need a
library.

What we need from it:

- It encodes an array of 8-bit red, green and blue bytes into a file, nothing more. We never read
  JPEG files in the program (the tests do, see below).
- It builds with CMake and the dev container as they are, with no package to install (ADR 1).
- It is downloaded and pinned like Catch2 (ADR 3) and LodePNG (ADR 6).

Alternatives:

- **libjpeg-turbo**: the reference JPEG library, fast and complete (reads and writes, many
  options). It is not installed in the dev container, so we would add a package to the image or
  build it with `FetchContent`, which needs `nasm` to be fast and brings a large build for a
  feature we use in one place. Its API is C, with error handling through `setjmp`, which is
  heavy to wrap for one call.
- **TooJpeg**: one `.cpp` and one `.h`, writes only, zlib licence. Its callback API
  (`TooJpeg::writeJpeg(output, pixels, width, height, ...)`) gives control over the quality and the
  chroma subsampling. But it writes through a callback, one byte at a time, so we would open the
  file and handle its errors ourselves.
- **stb_image_write**: one header, public domain (or MIT, at our choice), by the same author as
  `stb_image`. `stbi_write_jpg(path, width, height, 3, bytes, quality)` writes the file and
  returns 0 on failure. It also writes PNG, BMP and TGA, but we only use the JPEG function.
- **Write the encoder ourselves**: no.

## Decision

We use `stb_image_write` (version 1.19) to encode the JPEG files. It is used only by `JpegSaver`,
the JPEG implementation of the `ImageSaver` interface (see `include/raytracer/io/`). `PngSaver`
and LodePNG stay as they are.

- The header is downloaded with CMake's `FetchContent`, like Catch2 and LodePNG, and **pinned to
  the commit `6b5799bae8a1fe3792691ef4b72ae26434c3e799`** of `https://github.com/nothings/stb.git`
  (the stb repository has no useful tags). We take the whole repository because it is how the
  author publishes it, and we only include `stb_image_write.h`.
- `stb_image_write.h` has no `CMakeLists.txt` and is a header that holds its own code: exactly one
  `.cpp` file must define `STB_IMAGE_WRITE_IMPLEMENTATION` before including it. That file is
  `src/io/jpeg_saver.cpp`. The header is added to the include path as a `SYSTEM` directory, so our
  warning flags (and `-Werror`) do not apply to it. No header of ours includes it.
- `raytracer_core` links the include directory privately, as it does for LodePNG.
- The quality is **95** (on the 1 to 100 scale of the library), a constant of `JpegSaver`. Above 90
  the library stops reducing the resolution of the colours (it does it up to 90, see
  `subsample` in `stb_image_write.h`), which matters for our images: they are
  made of sharp edges between flat colours (the sphere, the plane, the triangle), and a lower
  quality blurs the colour at those edges. The file is bigger, but it is only a picture of
  512 by 512 pixels.
- The tests read the JPEG back with `stb_image.h` from the same repository (same commit), the
  way the PNG tests read the file back with LodePNG. They only check a tolerance, because JPEG
  does not give back the exact bytes.

## Status

Proposed

## Consequences

- We get JPEG files with a few lines of our own code, from one header with no dependency, and
  nothing is added to the dev container image.
- The first configuration needs internet access to download the stb repository, as for Catch2 and
  LodePNG. The CI downloads it on every run. The download is bigger than one header, since it is
  the whole repository.
- The version is pinned, so upgrading is a manual change of the commit.
- stb is third-party code compiled without our warnings, like LodePNG.
- A JPEG is lossy: reading the file back does not give the same colours as the `Image`, so the
  tests compare with a tolerance and the pixel values in the file are not the ones to compare with
  hand-computed results. The lossless file stays the PNG, which is why `make run` writes both.
- A JPEG has no transparency and no more than 8 bits per component: nothing we use.
- `JpegSaver` only handles file names in plain `char` strings, overwrites an existing file without
  asking, and gets only a yes or no from the library when it fails: the exception says that the
  file could not be written, not why.
- An image with no pixels is not something the library is meant to encode, so `JpegSaver` refuses
  empty images itself, as `PngSaver` does.
- The licence text is in the header, at the end (public domain or MIT, at our choice). It was
  not reviewed further here.
- This decision is about the JPEG format only. It does not change ADR 6.
