# Snazzikopia build automation

| Workflow | Trigger | Machines | Output |
| --- | --- | --- | --- |
| [Source checks](https://github.com/RobSpectre/snazzikopia/actions/workflows/checks.yml) | Push, pull request or manual run | GitHub-hosted Ubuntu, Windows and macOS | Per-platform test results, Linux bake comparison |
| [Unreal Shipping](https://github.com/RobSpectre/snazzikopia/actions/workflows/package.yml) | Manual run from `main` in the original repository | Hosted checks first, then one isolated UE 5.5 runner per selected platform | Seven-day artifacts and an optional public GitHub Release |

A green source check confirms content, standalone gameplay code, tooling and simulated packaging layouts. Confirm native compilation, cooking and packaging in the Shipping job. Each platform still needs an on-device playtest before release. See [BUILD.md](BUILD.md) for local setup and [AGENTS.md](AGENTS.md) for the code map and handoff.

## Reproduce the checks

From the repository root with Node 24, Python 3.12 and a C++17 compiler named `c++` on PATH, run the following. On Windows use MinGW-w64 for these standalone checks. The actual Windows game uses MSVC. There are no npm or pip dependencies.

```sh
python -B tools/ci_check.py
node tools/bake.mjs
git diff --quiet -- Content/Data/City.json
```

Use `python3` if needed locally. The first command verifies the source inventory, runs Node and Python tests and compiles and runs the standalone C++ cases. Four C++ cases have Node harnesses. Windows can skip symlink tests. The last two commands regenerate the city and check for differences, so use a clean checkout. If they detect stale data, review the source and media inventory before committing the new bake.

## Build on standard GitHub-hosted machines

This path uses a fresh GitHub machine for each target. It requires a private, licensed installed build of Unreal 5.5 for each selected OS. The public project never contains the engine. The [standard GitHub-hosted runners](https://docs.github.com/en/actions/reference/runners/github-hosted-runners#standard-github-hosted-runners-for-public-repositories) are free for public repositories. Private storage and data transfer for large engine downloads may incur separate charges.

1. Prepare a clean installation with the editor, UAT, host toolchain support and precompiled editor modules. Use an installed build specific to the runner architecture. Do not include personal settings, Epic account data, project files or custom signing material. From the folder containing `Engine`, run `tar -czf ../UE55.tar.gz Engine`. Preserve executable modes and relative framework links. Confirm the tarball includes `Engine/Build/Build.version`. Compute its SHA-256 with `sha256sum`, `shasum -a 256` or `Get-FileHash`.
2. Keep the archive in private storage authorized for this use. Put its short-lived, read-only HTTPS download URL and the 64-digit SHA-256 in **Settings → Secrets and variables → Actions → Repository secrets**. Use the exact names below. Do not paste links into dispatch inputs, public logs, issues or release assets. Renew the link before it expires.
3. Run **Actions → Unreal Shipping** on `main`, select a platform, enable the hosted option and select compact mode. Leave the tag empty for the first test. Add a fresh tag after validating the build. With `All`, all three archives are required. No local listener or SSH host participates in this mode.

| Platform | GitHub image | URL secret | SHA-256 secret |
| --- | --- | --- | --- |
| Windows | `windows-2022` | `UE55_WINDOWS_URL` | `UE55_WINDOWS_SHA256` |
| Mac | `macos-15` | `UE55_MAC_URL` | `UE55_MAC_SHA256` |
| Linux | `ubuntu-22.04` | `UE55_LINUX_URL` | `UE55_LINUX_SHA256` |

```sh
gh workflow run package.yml --ref main -f platform=Windows -f hosted=true -f compact=true
gh workflow run package.yml --ref main -f platform=All -f hosted=true -f compact=true -f tag=v0.2.0
```

The hosted checks report current workspace space and compiler versions. Capacity varies by image and run. The machine needs space for both the compressed and extracted engine, with at least 15 GiB free after removing the tarball. The helper verifies the digest before extraction, blocks unsafe archive paths, checks the platform and engine version, and sets `UE_ROOT` for that job. Logs and artifacts exclude the engine archive. If the SDK, disk or memory is insufficient, use the isolated workers below. A successful source check alone does not validate an engine archive.

## Ship from a reviewed commit on self-hosted workers

The controller is the operator's terminal with Git, Python 3.9+ and a current `gh` logged in as the repository owner. It must have permission to dispatch workflows and administer this repository's runners. Start in a trusted checkout on the same commit as GitHub's `main`. Review workflow and runner changes before invoking them. Uncommitted edits stay local.

For an isolated Linux build, set `UE_ROOT` to the directory containing `Engine/` and run the following. Omit `--tag` for a test build with only a seven-day Actions artifact. Use an unused version for every publication.

```sh
export UE_ROOT="$HOME/UnrealEngine"
python3 -B tools/ue_runner.py --dispatch --tag v0.1.1-linux
```

For a prepared Windows or Apple silicon host, use its verified SSH alias. The controller checks the remote installation before dispatching. The worker receives the short-lived runner configuration over SSH. Keep GitHub credentials on the controller.

```sh
python3 -B tools/ue_runner.py --dispatch --target Windows --ssh windows-builder --tag v0.1.1-windows
python3 -B tools/ue_runner.py --dispatch --target Mac --ssh mac-builder --tag v0.1.1-mac
```

Each command starts a compact build, waits for all three hosted checks, launches one runner, then watches the workflow through publication. Keep the terminal open. The helper checks the repository, workflow, owner, branch, commit, target and run attempt before creating a [just-in-time runner](https://docs.github.com/en/actions/reference/security/secure-use#using-just-in-time-runners). It checks the downloaded runner against the digest from [GitHub's runner API](https://docs.github.com/en/rest/actions/self-hosted-runners). A job consumes one registration. Zero online runners between builds is expected.

### Prepare the hosts

This repository is public. Never give a pull request access to a machine with an engine, signing credentials or private files. Prefer disposable, isolated VMs without access to internal services or developer accounts. Review [GitHub's security guidance](https://docs.github.com/en/actions/reference/security/secure-use). Labels select jobs and provide no security boundary. Destroy disposable VMs after use. The self-hosted path uses the machine's installed Unreal Engine.

| Target | Build host | Download |
| --- | --- | --- |
| Windows | x64, Visual Studio 2022 C++ and Windows SDK | `Snazzikopia-Windows.zip` |
| Mac | Apple silicon and full Xcode | `Snazzikopia-Mac.tar.gz` |
| Linux | x86-64, UE Linux clang toolchain | `Snazzikopia-Linux.tar.gz` |

Install a licensed UE 5.5 editor with AutomationTool, the platform SDK and the plugins listed in the project file. See [BUILD.md](BUILD.md) for versions. Provide ample workspace for compilation, shader and asset caches, the stage and final archive. The source-check images have no configured Unreal installation. For a dedicated Mac worker, allow room for Unreal, Xcode and the cook.

**Linux.** The controller launches the runner inside Bubblewrap. Use a recent `bwrap` supporting unprivileged namespaces and `--overlay`, a local filesystem that supports overlayfs, a merged `/usr`, Python 3, tar, Git, CA certificates and Unreal's system libraries. Keep the installation free of personal files. A fresh home, temporary files, workspace and engine overlay go in a temporary directory under `Dist/`. The sandbox receives no personal home directory, SSH agent or inherited credentials. Its network namespace uses an HTTPS proxy restricted to GitHub and Azure artifact storage. This is process isolation on a shared kernel. A dedicated VM adds a separate kernel boundary. No root access or system-wide runner service is needed.

**Windows and Mac.** On the isolated worker, install Git and Python 3.9+ as `python` on PATH. Configure `UE_ROOT` and make the engine writable by the build account. Ensure the SSH login sees these settings. On macOS, launch Xcode once and select the developer tools. On Windows use a short home path and enable long paths for deep Unreal trees. From the worker account's home directory, clone the public bootstrap code, then test the host. Use `Mac` in the last command on Apple silicon.

```sh
git clone --depth 1 https://github.com/RobSpectre/snazzikopia.git snazzikopia
python snazzikopia/tools/ue_runner.py --check Windows
```

Provision key-based SSH for the dedicated account. Verify the host fingerprint through a trusted channel and configure a local SSH alias. The helper uses strict host verification and disables agent forwarding. Each remote worker downloads its own runner, checks the package digest and removes the temporary runner directory on exit. The actual game is checked out by Actions at the run SHA. These remote hosts must supply their own isolation.

If an SSH key lives on a trusted Linux bridge, append `--via BRIDGE_ALIAS --via-key KEY_FILENAME` to the controller command. The second SSH client uses the bridge's own `.ssh/KEY_FILENAME`. Verify both host keys first. No private key is copied. For Windows workers with portable tools under the bootstrap checkout, `--portable` uses `snazzikopia\python\python.exe` and adds `snazzikopia\git\cmd` to the worker's process PATH. Configure the embedded Python search path to include `..\tools`. The Windows engine defaults to `C:\Program Files\Epic Games\UE_5.5` if `UE_ROOT` is unset.

### All platforms in one release

In [Actions → Unreal Shipping](https://github.com/RobSpectre/snazzikopia/actions/workflows/package.yml), run from `main` as the owner and leave the hosted option off and select `All` only when all three hosts are ready. Set a new tag such as `v0.2.0` to publish. Once the checks pass and packaging jobs queue, replace `RUN_ID` below with the same numeric run ID in three terminals. The same commands let you connect to a single queued job or recover from an interrupted dispatch.

```sh
python3 -B tools/ue_runner.py RUN_ID
python3 -B tools/ue_runner.py RUN_ID --target Windows --ssh windows-builder
python3 -B tools/ue_runner.py RUN_ID --target Mac --ssh mac-builder
gh run watch RUN_ID
```

The label is `snazzikopia-PLATFORM-RUN_ID-ATTEMPT` alongside `self-hosted` and `ue-5.5`. A rerun needs a fresh registration. If no worker connects, cancel the queued run or start the corresponding helper. If the controller times out before a job queues, inspect the source checks and resume with the same ID. For a canceled setup, check **Settings → Actions → Runners** for an unused offline registration before retrying.

### Publication and verification

Only the final hosted job has repository write access. It runs after every selected build succeeds, downloads the artifacts from that run, checks archive integrity, generates `SHA256SUMS` and creates a [GitHub Release](https://github.com/RobSpectre/snazzikopia/releases) at the built SHA. A tag must look like `v1.2.3` or `v1.2.3-linux`. Existing releases are never overwritten. The publication step does not sign or notarize the games. Review the release assets, verify the selected archive against its checksum and test on actual hardware.

```sh
gh release download VERSION --dir Dist/download
cd Dist/download
sha256sum -c SHA256SUMS
```

Replace `VERSION` with the release tag. On Mac use `shasum -a 256 -c SHA256SUMS`. On Windows compare `Get-FileHash .\Snazzikopia-Windows.zip -Algorithm SHA256` to the Windows line in the checksum file. For an untagged workflow use `gh run download RUN_ID --dir Dist/download`.

For a local build set `UE_ROOT` first, then run `python tools/ci_package.py --compact`. The script selects the current host and writes to `Dist/ci`. It refuses to replace an existing platform folder or archive. Preserve earlier builds and use a clean clone for retries.

The wrapper calls `tools/native.py package`, validates the launcher, executable and Pak/IoStore files and includes [the player guide](PLAY.md) as the archive README. It omits debug output, saves and logs. Only the selected game archives and their checksums are published as release assets.

Extract the game archive. If using a browser download from Actions, first unpack its outer ZIP. On Unix use `tar -xzf` on the tarball to keep file modes and framework links. Keep the extracted folder intact. Launch `Snazzikopia.exe`, the Mac app or `Snazzikopia.sh`. Test a fresh save, spoken dialogue, audio, travel, driving, co-op building and relaunch per [the playtest checklist](BUILD.md#check-the-game-in-unreal). Record OS, hardware, commit, archive checksum and unresolved issues.

### Smoke-test the extracted Linux game

From inside the extracted `Snazzikopia-Linux` folder on a host with working Vulkan graphics, run the following. The process should exit on its own. The fresh marker proves the gameplay check completed even in a Shipping build with sparse logs.

```sh
(
  set -e
  profile=$(mktemp -d)
  timeout 180 ./Snazzikopia.sh -SnazSmoke -UserDir="$profile/" -sm5 -RenderOffscreen \
    -nosound -windowed -ResX=960 -ResY=540 -unattended -nosplash -nocrashreports
  grep -Fx passed "$profile/Saved/SnazSmoke.ok"
  test ! -e "$profile/Saved/SaveGames"
)
```

### Troubleshooting

For failures, check the first failed step in Actions. Verify the runner labels and process environment for a queued job or missing engine. For compile and cook errors, inspect the first Unreal error and the local AutomationTool log. If archive validation fails after a successful cook, compare the staged tree with `tools/ci_package.py` and add a fixture in `tests/test_ci_package.py` before changing the file rules. Keep raw logs and personal paths out of public artifacts.
