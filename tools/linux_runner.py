"""Run one Actions job in a fresh Linux user, network and mount namespace."""
import ipaddress
import os
from pathlib import Path
import re
import selectors
import socket
import socketserver
import subprocess
import sys
import threading


def tunnel(a, b):
    with selectors.DefaultSelector() as sel:
        sel.register(a, selectors.EVENT_READ, b)
        sel.register(b, selectors.EVENT_READ, a)
        while True:
            for key, _ in sel.select():
                chunk = key.fileobj.recv(65536)
                if not chunk:
                    return
                key.data.sendall(chunk)


def allowed(host):
    return bool(re.fullmatch(r"(?:[a-z0-9-]+\.)*(?:github\.com|githubusercontent\.com|"
                             r"githubassets\.com|blob\.core\.windows\.net)", host))


class GitHubOnly(socketserver.BaseRequestHandler):
    """Only proxy HTTPS to GitHub Actions, GitHub and their artifact storage."""
    def handle(self):
        conn = self.request
        conn.settimeout(30)
        request = b""
        while b"\r\n\r\n" not in request and len(request) < 16384:
            data = conn.recv(4096)
            if not data:
                return
            request += data
        first = request.split(b"\r\n", 1)[0]
        match = re.fullmatch(rb"CONNECT ([a-zA-Z0-9.-]+):443 HTTP/1\.[01]", first)
        if not match or not allowed(match[1].decode().lower()):
            print("Blocked non-GitHub connection", flush=True)
            conn.sendall(b"HTTP/1.1 403 Forbidden\r\n\r\n")
            return
        host = match[1].decode().lower()
        address = socket.gethostbyname(host)
        if not ipaddress.ip_address(address).is_global:
            return
        with socket.create_connection((address, 443), timeout=30) as server:
            server.settimeout(None)
            conn.settimeout(None)
            conn.sendall(b"HTTP/1.1 200 Connection established\r\n\r\n")
            tunnel(conn, server)


class Bridge(socketserver.BaseRequestHandler):
    def handle(self):
        with socket.socket(socket.AF_UNIX) as remote:
            remote.connect("/bridge/github")
            tunnel(self.request, remote)


def inside():
    with socketserver.ThreadingTCPServer(("127.0.0.1", 0), Bridge) as proxy:
        threading.Thread(target=proxy.serve_forever, daemon=True).start()
        url = f"http://127.0.0.1:{proxy.server_address[1]}"
        for key in ("http_proxy", "https_proxy"):
            os.environ[key] = os.environ[key.upper()] = url
        os.environ["no_proxy"] = os.environ["NO_PROXY"] = "localhost,127.0.0.1,::1"
        if sys.argv[1:] == ["check"]:
            subprocess.run(["curl", "-fsSI", "https://api.github.com"], check=True, stdout=subprocess.DEVNULL)
            subprocess.run(["./bin/Runner.Listener", "--version"], check=True)
            subprocess.run(["python", "/preflight/ci_package.py", "--preflight"], check=True)
        else:
            # Read the single-use configuration from the controller over stdin.
            config = sys.stdin.readline().strip()
            if not config:
                raise ValueError("Missing one-job configuration")
            code = subprocess.call(["./run.sh", "--jitconfig", config])
            sys.exit(code)


def run(root, runner, engine, config=None):
    for name in ("bridge", "upper", "work", "home", "tmp"):
        (root / name).mkdir()
    (root / "passwd").write_text(f"builder:x:{os.getuid()}:{os.getgid()}:Builder:/home/builder:/bin/bash\n")
    (root / "group").write_text(f"builder:x:{os.getgid()}:\n")
    (root / "hosts").write_text("127.0.0.1 localhost builder\n::1 localhost\n")
    tools = Path(__file__).resolve().parent
    args = ["bwrap", "--unshare-all", "--new-session", "--die-with-parent", "--hostname", "builder",
            "--clearenv", "--ro-bind", "/usr", "/usr", "--tmpfs", "/usr/local",
            "--symlink", "usr/bin", "/bin", "--symlink", "usr/lib", "/lib",
            "--symlink", "usr/lib64", "/lib64", "--symlink", "usr/sbin", "/sbin",
            "--dev", "/dev", "--tmpfs", "/dev/shm", "--proc", "/proc",
            "--ro-bind", "/sys/devices/system/cpu", "/sys/devices/system/cpu",
            "--ro-bind", root / "bridge", "/bridge", "--bind", runner, "/runner",
            "--bind", root / "tmp", "/tmp", "--bind", root / "home", "/home/builder",
            "--overlay-src", engine, "--overlay", root / "upper", root / "work", "/ue",
            "--symlink", "/usr/bin/python3", "/bin-tools/python", "--chdir", "/runner"]
    for name in ("hosts", "passwd", "group"):
        args += ["--ro-bind", root / name, "/etc/" + name]
    for name in ("/etc/ssl/certs", "/etc/ssl/openssl.cnf", "/etc/fonts", "/etc/ld.so.cache",
                 "/etc/os-release", "/etc/nsswitch.conf", "/etc/ca-certificates"):
        args += ["--ro-bind-try", name, name]
    for name in ("linux_runner.py", "ci_package.py", "native.py"):
        args += ["--ro-bind", tools / name, "/preflight/" + name]
    for key, value in {"PATH": "/bin-tools:/usr/bin:/bin", "USER": "builder", "HOME": "/home/builder",
                       "LANG": "C.UTF-8", "TARGET": "Linux", "UE_ROOT": "/ue",
                       "DOTNET_CLI_TELEMETRY_OPTOUT": "1"}.items():
        args += ["--setenv", key, value]
    args += ["python3", "/preflight/linux_runner.py", "check" if config is None else "job"]
    with socketserver.ThreadingUnixStreamServer(str(root / "bridge/github"), GitHubOnly) as proxy:
        threading.Thread(target=proxy.serve_forever, daemon=True).start()
        subprocess.run(args, input=config or "", text=True, check=True, timeout=11500)


if __name__ == "__main__":
    inside()
