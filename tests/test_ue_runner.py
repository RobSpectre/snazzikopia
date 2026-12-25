"""No registration, network requests or Unreal installations in these checks."""
import io
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import Mock, patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import ci_package
import native
import ue_runner as ue


class RunnerTests(unittest.TestCase):
    def setUp(self):
        self.run_info = dict(event="workflow_dispatch", path=".github/workflows/package.yml",
                             actor={"login": "RobSpectre"}, head_branch="main", head_sha="abc",
                             head_repository={"full_name": ue.REPO}, id=130, run_attempt=2)
        self.labels = ["self-hosted", "ue-5.5", "snazzikopia-Linux-130-2"]
        self.jobs = [dict(status="queued", name="Package Linux", labels=self.labels)]

    def test_only_selected_attempt_on_main(self):
        self.assertEqual(ue.job_labels(self.run_info, self.jobs, "Linux", "abc"), self.labels)
        for change in (dict(id=23), dict(run_attempt=1), dict(head_sha="other"),
                       dict(head_branch="fork"), dict(event="pull_request"), dict(path="other.yml"),
                       dict(actor={"login": "someone"}), dict(head_repository={"full_name": "x/y"})):
            with self.subTest(change=change), self.assertRaises(ValueError):
                ue.job_labels({**self.run_info, **change}, self.jobs, "Linux", "abc")
        for target in ("Windows", "Mac"):
            with self.assertRaises(ValueError):
                ue.job_labels(self.run_info, self.jobs, target, "abc")
        self.jobs[0]["status"] = "in_progress"
        with self.assertRaises(ValueError):
            ue.job_labels(self.run_info, self.jobs, "Linux", "abc")

    def test_no_registration_for_untrusted_run(self):
        with patch.object(ue, "api", side_effect=[self.run_info, {"jobs": self.jobs}]) as api:
            with self.assertRaises(ValueError):
                ue.start(130, "Linux", "different", self.fail)
            self.assertEqual(api.call_count, 2)

    def test_remove_only_unused_registration(self):
        runner = dict(id=55, name=self.labels[-1], busy=False)
        reply = {"runner": runner, "encoded_jit_config": "one-job"}
        for other, expected in ((runner, True), (dict(runner, busy=True), False), (dict(runner, id=66), False)):
            responses = [self.run_info, {"jobs": self.jobs}, reply, {"runners": [other]}]
            with patch.object(ue, "api", side_effect=responses), patch.object(ue.subprocess, "run") as remove:
                with self.assertRaises(OSError):
                    ue.start(130, "Linux", "abc", Mock(side_effect=OSError("no connection")))
                self.assertEqual(remove.called, expected)

    def test_dispatch_and_wait_for_target(self):
        record = dict(self.run_info, status="queued")
        responses = [record, {"jobs": []}, record, {"jobs": self.jobs}]
        with patch.object(ue, "api", side_effect=responses), patch.object(ue.time, "sleep"), \
                patch.object(ue.subprocess, "check_output", side_effect=[
                    "abc", "https://github.com/RobSpectre/snazzikopia/actions/runs/130"]) as call:
            self.assertEqual(ue.dispatch("Linux", "abc", "v0.1.0-linux"), 130)
            self.assertIn("tag=v0.1.0-linux", call.call_args.args[0])
        with self.assertRaises(ValueError):
            ue.dispatch("Linux", "abc", "--invalid")
        with patch.object(ue.subprocess, "check_output", return_value="other"), self.assertRaises(ValueError):
            ue.dispatch("Linux", "abc", None)

    def test_remote_platforms_receive_only_one_job(self):
        for target, system, architecture in (("Windows", "Windows", "AMD64"), ("Mac", "Darwin", "arm64")):
            message = json.dumps(dict(target=target, config="once", distribution={}))
            with tempfile.TemporaryDirectory() as tmp, patch.object(ue, "ROOT", Path(tmp)), \
                    patch.object(ue.platform, "system", return_value=system), \
                    patch.object(ue.platform, "machine", return_value=architecture), \
                    patch.object(ue.sys, "stdin", io.StringIO(message)), \
                    patch.object(ci_package, "preflight"), patch.object(ue, "download", return_value=Path(tmp)), \
                    patch.object(ue.subprocess, "Popen") as launch:
                launch.return_value.wait.return_value = 0
                ue.receive()
                self.assertEqual(launch.call_args.args[0][1:], ["run", "--jitconfig", "once"])

    def test_download_verification(self):
        data = {"sha256_checksum": "bad", "download_url": "https://github.com/actions/runner/releases/download/x/y"}
        with tempfile.TemporaryDirectory() as d, patch.object(ue.urllib.request, "urlopen", return_value=io.BytesIO(b"bad")):
            with self.assertRaisesRegex(ValueError, "checksum"):
                ue.download(Path(d), "Linux", data)
            with self.assertRaisesRegex(ValueError, "source"):
                ue.download(Path(d), "Linux", dict(data, download_url="https://example.org/"))

    def test_ssh_destination(self):
        self.assertIn("builder@whiteboard", ue.remote_command("builder@whiteboard"))
        for bad in ("-Fother", "host;cmd", "user host", "server:22"):
            with self.assertRaises(ValueError):
                ue.remote_command(bad)

    def test_bridge_uses_its_own_key_and_checks_both_hosts(self):
        cmd = ue.remote_command("win", "bridge", "worker", True, "Windows")
        self.assertIn("bridge", cmd)
        self.assertEqual(cmd[-1].count("StrictHostKeyChecking=yes"), 1)
        self.assertIn("ForwardAgent=no", cmd[-1])
        self.assertIn("-i .ssh/worker", cmd[-1])
        self.assertIn("--check Windows", cmd[-1])
        self.assertNotIn("--receive", cmd[-1])
        for name in ("../x", "-option test", "foo;bar"):
            with self.assertRaises(ValueError):
                ue.remote_command("win", "bridge", name)

    def test_engine_version_and_platform(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp) / "Engine"
            (root / "Build").mkdir(parents=True)
            version = root / "Build/Build.version"
            for system, target in ci_package.HOSTS.items():
                with patch.object(ci_package.platform, "system", return_value=system):
                    with self.assertRaises(ValueError):
                        ci_package.preflight("mismatch", temp)
                    for path in native.host_tools(system, root)[1:]:
                        path.parent.mkdir(parents=True, exist_ok=True)
                        path.touch()
                    for minor in (4, 5):
                        version.write_text(json.dumps(dict(MajorVersion=5, MinorVersion=minor, PatchVersion=4)))
                        if minor == 4:
                            with self.assertRaises(ValueError):
                                ci_package.preflight(target, temp)
                        else:
                            ci_package.preflight(target, temp)

    @unittest.skipUnless(sys.platform.startswith("linux"), "Linux runner isolation")
    def test_linux_proxy_domains(self):
        import linux_runner
        for ok in ("github.com", "api.github.com", "x.actions.githubusercontent.com", "a.blob.core.windows.net"):
            self.assertTrue(linux_runner.allowed(ok))
        for bad in ("hostgithub.com", "github.com.attacker.org", "127.0.0.1", "localhost", "metadata.internal"):
            self.assertFalse(linux_runner.allowed(bad))


if __name__ == "__main__":
    unittest.main()
