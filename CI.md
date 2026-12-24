# Snazzikopia build automation

| Workflow | Trigger | Machines | Output |
| --- | --- | --- | --- |
| [Source checks](https://github.com/RobSpectre/snazzikopia/actions/workflows/checks.yml) | Push, pull request or manual run | GitHub-hosted Ubuntu, Windows and macOS | Per-platform test results, Linux bake comparison |
| [Unreal Shipping](https://github.com/RobSpectre/snazzikopia/actions/workflows/package.yml) | Manual run from `main` in the original repository | Hosted checks first, then one isolated UE 5.5 runner per selected platform | Downloadable game archives for seven days |

A green source check confirms content, standalone gameplay code, tooling and simulated packaging layouts. Confirm native compilation, cooking and packaging in the Shipping job. Each platform still needs an on-device playtest before release. See [BUILD.md](BUILD.md) for local setup and [AGENTS.md](AGENTS.md) for the code map and handoff.

## Reproduce the checks

From the repository root with Node 24, Python 3.12 and a C++17 compiler named `c++` on PATH, run the following. On Windows use MinGW-w64 for these standalone checks. The actual Windows game uses MSVC. There are no npm or pip dependencies.

```sh
python -B tools/ci_check.py
node tools/bake.mjs
git diff --quiet -- Content/Data/City.json
```

Use `python3` if needed locally. The first command verifies the source inventory, runs Node and Python tests and compiles and runs the standalone C++ cases. Four C++ cases have Node harnesses. Windows can skip symlink tests. The last two commands regenerate the city and check for differences, so use a clean checkout. If they detect stale data, review the source and media inventory before committing the new bake.

## Provision a Shipping host

The workflows do not install or redistribute Unreal Engine. Each selected platform needs a matching online runner. With no matching runner, the job stays queued. You can also run the same build directly in a fresh local clone.

This repository is public. Follow [GitHub's runner security guidance](https://docs.github.com/en/actions/reference/security/secure-use). Use an isolated, disposable, single-job VM for each build, with no access to developer home folders, internal services, signing keys or other secrets. Keep the engine in a licensed image. Review workflow changes and the exact commit before assigning a runner. Never route pull requests to these machines. Labels select hosts and provide no security boundary. If isolation is unavailable, use the local build procedure.

1. Install UE 5.5 with the editor, AutomationTool and target SDK as described in [BUILD.md](BUILD.md). Provide a writable engine and cache for the build user. Use a short work path with ample space. Check that `python` invokes Python 3.9+ and that Git is on PATH.
2. Set `UE_ROOT` in the runner process environment to the installation directory containing `Engine/`. Restart the runner after changes. Test from the runner account. Run `python tools/native.py prepare` in a scratch checkout to verify toolchain and asset import.
3. In **Settings → Actions → Runners**, use GitHub's registration instructions for the actual host. Use a current runner configured for a single job with `--ephemeral`, retain `self-hosted` and add the two custom labels in the table. Destroy the VM after the job. Keep registration tokens outside the project.
4. Confirm **Settings → Actions → General** permits the pinned GitHub actions in the two workflows. Both request read-only repository access. The jobs use a fresh checkout with no saved Git credentials.

| Target | Host toolchain | Custom labels | File in Dist/ci |
| --- | --- | --- | --- |
| Windows | x64, VS 2022 C++ and Windows SDK | `ue-5.5`, `snazzikopia-Windows` | `Snazzikopia-Windows.zip` |
| Mac | Apple silicon, full Xcode | `ue-5.5`, `snazzikopia-Mac` | `Snazzikopia-Mac.tar.gz` |
| Linux | x86-64, UE Linux clang toolchain | `ue-5.5`, `snazzikopia-Linux` | `Snazzikopia-Linux.tar.gz` |

## Build and verify a game

Use [Run workflow](https://docs.github.com/en/actions/how-tos/manage-workflow-runs/manually-run-a-workflow) under **Actions → Unreal Shipping**, choose `main` and select one target or `All`. Enable compact mode to reduce parallel compilation. The equivalent GitHub CLI commands from a clone are below.

```sh
gh workflow run package.yml --ref main -f platform=All -f compact=true
gh run list --workflow package.yml
gh run watch RUN_ID
gh run download RUN_ID --dir Dist/download
```

Replace `RUN_ID` with the ID printed by the list command. Each artifact name contains the target and commit SHA. For a local build set `UE_ROOT` first, then run `python tools/ci_package.py --compact`. The script selects the current host. It refuses to replace an existing platform folder or archive. Preserve earlier builds and use a clean clone for retries.

The wrapper calls `tools/native.py package`, validates the launcher, executable and Pak/IoStore files and includes [the player guide](PLAY.md) as the archive README. It omits debug output, saves and logs. The workflow uploads only the selected archive. It does not create a public Release, sign Windows executables or notarize Mac apps.

Extract the downloaded artifact and its inner archive. On Unix use `tar -xzf` on the tarball to keep file modes and framework links. Keep the extracted folder intact. Launch `Snazzikopia.exe`, the Mac app or `Snazzikopia.sh`. Test a fresh save, spoken dialogue, audio, travel, driving, co-op building and relaunch per [the playtest checklist](BUILD.md#check-the-game-in-unreal). Record OS, hardware, commit, archive checksum and unresolved issues.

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
