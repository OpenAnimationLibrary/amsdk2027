# Animation:Master SDK

Build a plug-in, study the format of an A:M file or bring an animated model into OT3D. This repository combines the historical v12 documentation with practical guides targeting A:M 19.5 on Windows x64.

| Start here | What you’ll find |
|---|---|
| [Download A:M plug-ins](docs/downloads/index.md) | Windows x64 preview builds, installation steps, source revisions and checksums. |
| [Developer guide](docs/guide/index.md) | SDK versions, sample projects, factory functions and repeatable tests. |
| [Plug-ins](docs/guide/plugins.md) · [Modeling and animation](docs/guide/modeling.md) | Project Probe, import and export, spline editing, bones and Actions. |
| [Shaders and materials](docs/guide/shaders.md) | Rendering callbacks, examples, material evaluation and pass diagnostics. |
| [A:M file formats](docs/guide/formats.md) | Text models, Actions, choreographies, materials and projects, with a one-patch exercise. |
| [Using A:M resources in OT3D](docs/ot3d/index.md) | A 25-frame walkthrough, asset support, rigging, sculpting and troubleshooting. |
| [Examples and tests](examples/sdk-guide/README.md) · [ZIP](https://github.com/OpenAnimationLibrary/amsdk2027/raw/e0bbdf1accfa76647ed29bb06e6646c4bdea2ab9/docs/downloads/AM-SDK-Examples.zip) | Python inspector, shader arithmetic and a C++ wizard with mock callbacks. |
| [Historical SDK reference](docs/index.md) | Doxygen pages converted to Markdown, including the original development notes. |

## Run locally

The [examples](examples/sdk-guide/README.md) have standalone tests. Building a native HXT additionally needs the matching SDK, import libraries and Windows toolchain. To preview the documentation from the repository root with MkDocs Material, run the following commands in a Python environment.

```sh
python -m pip install mkdocs-material
python -m mkdocs serve
```

Open the local address printed by MkDocs. The generated site goes under `site/` when running `python -m mkdocs build`. Edit the guides directly under `docs/`. The original conversion tool regenerates files from Doxygen and can overwrite manually edited pages and configuration.
