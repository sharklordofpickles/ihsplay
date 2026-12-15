# IHSplay development guide

IHSplay is an unofficial native Steam Link client. The [project overview](README.md) describes its original targets. [ADR-004](docs/adr/004-steam-and-webos.md) defines current support. Desktops accelerate TV development, without separate consumer distribution or parity commitments. A role alone does not establish a passing build.

| Target | Role | Baseline status |
| --- | --- | --- |
| LG webOS ARM | Primary production platform | Cross-build and IPK workflows exist; reproducibility needs verification. |
| Windows x64 | First-class native development | Portable MinGW-w64 UCRT64 selected; compilation and runtime unverified. |
| Linux x64 | Development and automated validation | Common SDL and POSIX paths exist; native CI needs verification. |

## Preflight

Run from the repository root. These commands inspect the checkout without fetching dependencies.

```text
git status --short --branch
git rev-parse HEAD
git ls-tree -r HEAD
git submodule status --recursive
```

Compare the expected branch and revision for the assignment. Match each `160000` entry against the checked-out submodule SHA. A leading `-`, `+` or `U` indicates an uninitialized, mismatched or conflicted submodule. Investigate differences before building. The [M001.1 snapshot](docs/DEPENDENCIES.md) is a historical reference.

## Build conventions

Keep each target, toolchain and configuration in a separate out-of-source build directory. Use Debug with assertions for development tests and Release for comparable performance and packaging measurements. Record the generator, build type, compiler, target and dependency inputs. Never reuse a CMake cache across targets.

The [root CMake project](CMakeLists.txt) can acquire missing dependencies during configuration. The [webOS helper](tools/webos/easy_build.sh) can update submodules outside CI. Neither is a read-only preflight. Reproducible provisioning and named configurations are pending M001 work. Do not assume desktop presets exist. On shared Windows hosts follow the [workspace restrictions](AGENTS.md).

## Engineering references

- [Architecture and accepted decisions](docs/ARCHITECTURE.md): component boundaries and target choices.
- [Engineering standards](docs/ENGINEERING.md): C, concurrency, diagnostics and measurement.
- [Dependencies](docs/DEPENDENCIES.md): pins, integrity, change control and licensing.
- [Validation](docs/VALIDATION.md): evidence, checks and device coverage.
- [Roadmap](docs/ROADMAP.md): milestones and exit criteria.
- [Contributing](CONTRIBUTING.md): review and release authority.
