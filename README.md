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
| [Browse the examples and tests](examples/sdk-guide/README.md) | Python inspector, shader arithmetic and a C++ wizard with mock callbacks. |
| [Historical SDK reference](docs/index.md) | Doxygen pages converted to Markdown, including the original development notes. |

## Build a Windows plug-in

The [Windows build guide](docs/plugin-development.md) shows how to create a command HXT for A:M 19.5 x64. GitHub Actions runs Visual Studio 2022 with MFC on Windows Server 2022. The default workflow builds the AMBuildSmoke diagnostic in Release and Debug. Test the exact Release binary in a local copy of A:M.

| Resource | What to check |
|---|---|
| [Builder and package verification](tools/am-cloud/README.md) | Use the complete SDK at `tools/am-cloud/vendor/sdk195.zip` with the locked toolchain. Keep it separate from the historical top-level `Include/` and `Lib/` directories. |
| [Automation runbook](docs/plugin-automation.md) and [repository instructions](AGENTS.md) | Select the project, branch and workflow run, then verify the package and its receipt. |
| [Host test and rollback](tools/am-cloud/HOST-TEST.md) | Back up the existing HXT, test the command in A:M and restore the previous binary if needed. |
| [Validation record](docs/plugin-build-validation.md) and [tested baseline](tools/am-cloud/validation/known-good.json) | The confirmed test covers diagnostic v2 from run #7 in the Group context of A:M 19.5g. A new build requires its own host test. |

The workflow builds and checks packages. Installation, host testing and merging remain separate manual steps. The original SDK and third-party notices still apply.

## Run locally

The [examples](examples/sdk-guide/README.md) have standalone tests. Building a native HXT additionally needs the matching SDK, import libraries and Windows toolchain. To preview the documentation from the repository root with MkDocs Material, run the following commands in a Python environment.

```sh
python -m pip install mkdocs-material
python -m mkdocs serve
```

Open the local address printed by MkDocs. The generated site goes under `site/` when running `python -m mkdocs build`. Edit the guides directly under `docs/`. The original conversion tool regenerates files from Doxygen and can overwrite manually edited pages and configuration.
