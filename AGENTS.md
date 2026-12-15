# Working in IHSplay

Preserve [IHSplay's identity and support policy](docs/adr/004-steam-and-webos.md). This is an unofficial standalone Steam Link client for LG webOS, connecting directly to official desktop Steam through ihslib. Keep SS4S. Windows and Linux are development targets. No replacement protocol or required host middleware. Do not acquire, build, fix or require CI for Raspberry Pi or other unsupported legacy platforms. Keep inherited source until removal is separately authorized. Never modify shared Steam installations or libraries.

Read [DEVELOPMENT.md](DEVELOPMENT.md) and the guidance for the affected component before editing. Follow the authorized assignment, including its stop point. The roadmap is planning context, not permission to start another task.

1. Check the branch, HEAD, working tree and submodules using the [preflight](DEVELOPMENT.md). Report unexpected baseline differences. Preserve others' work; never reset or clean it away.
2. Keep changes focused. Follow the [engineering standards](docs/ENGINEERING.md) and [architecture decisions](docs/ARCHITECTURE.md). Treat all five submodules as read-only unless a dependency change is explicitly approved under the [dependency policy](docs/DEPENDENCIES.md).
3. On the shared Windows computer, stay within this repository and authorized user-local development directories. Do not access other users' files or configuration. Do not change PATH, the registry, services, drivers, execution policies, global Git or OpenCode settings. Do not enable WSL or install Docker. Software provisioning requires separate authorization and must be user-local.
4. Run the relevant [validation](docs/VALIDATION.md), inspect the full diff including new files, and report actual results, skips, failures and remaining risks. Separate observations from proposed fixes.
5. Do not commit, push, open a PR, tag, publish or deploy without explicit authorization for the action. Follow the [release rules](CONTRIBUTING.md).
