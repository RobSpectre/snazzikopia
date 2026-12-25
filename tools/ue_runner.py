"""Register a single-use runner for an owner-dispatched Snazzikopia Shipping job."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import shlex
import subprocess
import sys
import tempfile
import time
import urllib.request
import zipfile

REPO = "RobSpectre/snazzikopia"
ROOT = Path(__file__).resolve().parents[1]
HOSTS = {"Linux": ("linux", "x64"), "Windows": ("win", "x64"), "Mac": ("osx", "arm64")}


def api(path, payload=None):
    cmd = ["gh", "api", f"repos/{REPO}/actions/{path}"]
    if payload is not None:
        cmd += ["--input", "-"]
    data = subprocess.check_output(cmd, input=json.dumps(payload) if payload else None, text=True)
    return json.loads(data)


def job_labels(run, jobs, target, sha):
    if (run["event"] != "workflow_dispatch" or run["path"] != ".github/workflows/package.yml"
            or run["actor"]["login"] != REPO.split("/")[0] or run["head_branch"] != "main"
            or run["head_sha"] != sha or run["head_repository"]["full_name"] != REPO):
        raise ValueError("Run must be an owner dispatch of the reviewed main commit")
    label = f"snazzikopia-{target}-{run['id']}-{run['run_attempt']}"
    labels = ["self-hosted", "ue-5.5", label]
    if not any(j["status"] == "queued" and j["name"] == f"Package {target}"
               and set(j["labels"]) == set(labels) for j in jobs):
        raise ValueError(f"No matching queued {target} job. Check the source gate and selected platform.")
    return labels


def dispatch(target, sha, tag):
    if tag and not re.fullmatch(r"v[0-9]+\.[0-9]+\.[0-9]+(?:-[0-9A-Za-z.-]+)?", tag):
        raise ValueError("Use a new version tag, e.g. v0.1.0-linux")
    head = subprocess.check_output(["gh", "api", f"repos/{REPO}/commits/main", "--jq", ".sha"], text=True)
    if sha != head.strip():
        raise ValueError("Review and check out the current main revision before dispatch")
    command = ["gh", "workflow", "run", "package.yml", "-R", REPO, "--ref", "main",
               "-f", f"platform={target}", "-f", "compact=true"]
    if tag:
        command += ["-f", "tag=" + tag]
    result = subprocess.check_output(command, text=True).strip()
    print(result, flush=True)
    url = re.search(r"/actions/runs/(\d+)", result)
    if not url:
        raise ValueError("Dispatched. Run again with the numeric ID from Actions instead of --dispatch.")
    run_id = int(url[1])
    for _ in range(90):
        time.sleep(15)
        record = api(f"runs/{run_id}")
        if record["status"] == "completed":
            raise ValueError(f"Run ended before packaging. See {result}")
        if record["head_sha"] != sha:
            raise ValueError("Dispatch revision changed. Verify the run before continuing.")
        jobs = api(f"runs/{run_id}/jobs")["jobs"]
        if any(j["status"] == "queued" and j["name"] == f"Package {target}" for j in jobs):
            job_labels(record, jobs, target, sha)
            return run_id
    raise ValueError(f"Job not queued yet. Inspect {result} and resume with run ID {run_id}.")


def distribution(target):
    os_name, arch = HOSTS[target]
    record = next(r for r in api("runners/downloads")
                  if r["os"] == os_name and r["architecture"] == arch)
    return {key: record[key] for key in ("download_url", "sha256_checksum")}


def download(folder, target, record):
    url = record["download_url"]
    if not url.startswith("https://github.com/actions/runner/releases/download/"):
        raise ValueError("Unexpected GitHub runner source")
    package = folder / "runner.download"
    digest = hashlib.sha256()
    with urllib.request.urlopen(url, timeout=120) as response, package.open("xb") as dest:
        while block := response.read(1024 * 1024):
            digest.update(block)
            dest.write(block)
    if digest.hexdigest() != record["sha256_checksum"]:
        raise ValueError("GitHub runner checksum mismatch")
    runner = folder / "runner"
    runner.mkdir()
    if target == "Windows":
        with zipfile.ZipFile(package) as archive:
            archive.extractall(runner)
    else:
        subprocess.run(["tar", "-xzf", package, "-C", runner], check=True)
    return runner


def receive():
    """Run on a disposable Windows or Mac worker over an authenticated SSH channel."""
    import ci_package
    target = ci_package.HOSTS[platform.system()]
    if target not in ("Windows", "Mac"):
        raise ValueError("Expected a Windows or Mac build VM")
    ci_package.preflight(target, os.environ.get("UE_ROOT"))
    message = json.loads(sys.stdin.readline())
    if message["target"] != target or platform.machine().lower() not in {
            "Windows": ("amd64", "x86_64"), "Mac": ("arm64",)}[target]:
        raise ValueError("Wrong target host or processor architecture")
    scratch = ROOT / "Dist"
    scratch.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=scratch) as temp:
        runner = download(Path(temp), target, message["distribution"])
        # Call the listener directly. The one-job configuration must never be logged.
        binary = runner / "bin" / ("Runner.Listener.exe" if target == "Windows" else "Runner.Listener")
        process = subprocess.Popen([binary, "run", "--jitconfig", message["config"]], cwd=runner)
        try:
            if process.wait(timeout=11500):
                sys.exit("Runner failed. Inspect the job in Actions.")
        finally:
            if process.poll() is None:
                process.kill()
                process.wait()


def start(run_id, target, sha, launch):
    record = api(f"runs/{run_id}")
    labels = job_labels(record, api(f"runs/{run_id}/jobs")["jobs"], target, sha)
    name = labels[-1]
    answer = api("runners/generate-jitconfig",
                 {"name": name, "runner_group_id": 1, "labels": labels, "work_folder": "_work"})
    runner_id = answer["runner"]["id"]
    print(f"Starting {name} for {sha}", flush=True)
    try:
        launch(answer["encoded_jit_config"])
    finally:
        # A consumed JIT runner is normally already gone.
        existing = api("runners")["runners"]
        if any(r["id"] == runner_id and r["name"] == name and not r["busy"] for r in existing):
            subprocess.run(["gh", "api", "-X", "DELETE",
                            f"repos/{REPO}/actions/runners/{runner_id}"], check=True)


def remote_command(alias, via=None, identity=None, portable=False, check=None):
    """A trusted bridge can use a local identity without forwarding an SSH agent."""
    for host in [alias] + ([via] if via else []):
        if not re.fullmatch(r"[a-zA-Z0-9_][a-zA-Z0-9_.@-]*", host):
            raise ValueError("Use a trusted SSH alias")
    ssh = ["ssh", "-T", "-o", "StrictHostKeyChecking=yes", "-o", "BatchMode=yes",
           "-o", "ForwardAgent=no", "-o", "ConnectTimeout=15"]
    target = ssh.copy()
    if identity:
        if not via or not re.fullmatch(r"[a-zA-Z0-9_.-]+", identity) or identity in (".", ".."):
            raise ValueError("Expected a key filename in the bridge account's .ssh directory")
        target += ["-o", "IdentitiesOnly=yes", "-i", ".ssh/" + identity]
    python = r"snazzikopia\python\python.exe" if portable else "python"
    operation = f"--check {check}" if check else "--receive"
    target += [alias, f"{python} snazzikopia/tools/ue_runner.py {operation}"]
    return ssh + [via, shlex.join(target)] if via else target


def worker_environment():
    if platform.system() == "Windows":
        os.environ.setdefault("UE_ROOT", r"C:\Program Files\Epic Games\UE_5.5")
        paths = [str(Path(sys.executable).parent), str(ROOT / "git/cmd"), os.environ["PATH"]]
        os.environ["PATH"] = os.pathsep.join(paths)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("run_id", type=int, nargs="?")
    parser.add_argument("--dispatch", action="store_true", help="Start a new compact build on main")
    parser.add_argument("--tag", help="Publish a new version with --dispatch")
    parser.add_argument("--ssh", help="Verified SSH alias of a disposable Windows or Mac VM")
    parser.add_argument("--via", help="SSH alias of a trusted intermediary")
    parser.add_argument("--via-key", help="Key filename in the intermediary's .ssh folder")
    parser.add_argument("--portable", action="store_true", help="Use the Windows worker's local Python folder")
    parser.add_argument("--target", choices=("Windows", "Mac"))
    parser.add_argument("--check", choices=("Windows", "Mac"), help="Check a remote worker locally")
    parser.add_argument("--receive", action="store_true", help=argparse.SUPPRESS)
    args = parser.parse_args()
    if args.check or args.receive:
        worker_environment()
    if args.check:
        import ci_package
        return ci_package.preflight(args.check, os.environ.get("UE_ROOT"))
    if args.receive:
        return receive()
    if bool(args.run_id) == args.dispatch or (args.tag and not args.dispatch):
        parser.error("Use a run ID or --dispatch [--tag VERSION]")
    if bool(args.ssh) != bool(args.target):
        parser.error("Use --ssh and --target together for remote workers")
    if (args.via or args.via_key or args.portable) and not args.ssh:
        parser.error("SSH routing options require --ssh")
    if args.portable and args.target != "Windows":
        parser.error("--portable requires a Windows worker")
    sha = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    if args.ssh:
        route = (args.ssh, args.via, args.via_key, args.portable)
        command = remote_command(*route)
        if args.dispatch:
            subprocess.run(remote_command(*route, check=args.target),
                           check=True, timeout=60)
            args.run_id = dispatch(args.target, sha, args.tag)
        record = distribution(args.target)

        def send(config):
            message = {"target": args.target, "distribution": record, "config": config}
            subprocess.run(command, input=json.dumps(message) + "\n", text=True, check=True, timeout=12000)

        start(args.run_id, args.target, sha, send)
        return watch(args.run_id) if args.dispatch else None

    import ci_package
    import linux_runner
    ci_package.preflight("Linux", os.environ.get("UE_ROOT"))
    if args.dispatch:
        args.run_id = dispatch("Linux", sha, args.tag)
    engine = Path(os.environ["UE_ROOT"]).expanduser().resolve()
    scratch = ROOT / "Dist"
    scratch.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=scratch) as temp:
        folder = Path(temp)
        runner = download(folder, "Linux", distribution("Linux"))
        start(args.run_id, "Linux", sha, lambda config: linux_runner.run(folder, runner, engine, config))

    if args.dispatch:
        watch(args.run_id)


def watch(run_id):
    subprocess.run(["gh", "run", "watch", str(run_id), "-R", REPO, "--exit-status",
                    "--interval", "15"], check=True)


if __name__ == "__main__":
    main()
