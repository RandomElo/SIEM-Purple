"""Real test (compiles and runs the actual C code, via ctypes) of the two
pure, testable pieces of the exec hook (bank/poste_default/exec_hook.c,
loaded via /etc/ld.so.preload): building the datagrams it sends to the
poste agent, one per exec and one per connect() call. The constructor and
the connect() wrapper themselves (getpid/readlink/socket/sendto, dlsym) are
OS glue, verified for real by the integration test instead (see
contracts/lab.md, "Capteurs réseau" is the network equivalent of this same
split)."""

import ctypes
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from tests.shimlib import LAB_DIR

SOURCE = LAB_DIR / "bank" / "poste_default" / "exec_hook_format.c"


class _CompiledFormatTest(unittest.TestCase):
    """Common setup: compile exec_hook_format.c once per test class."""

    @classmethod
    def setUpClass(cls):
        # `make lab-test` runs in a plain python:3.12-slim container (no
        # compiler, deliberately offline/minimal): skip there rather than
        # fail. Anyone with gcc available (this dev machine, CI with
        # build-essential) gets the real check.
        if shutil.which("gcc") is None:
            raise unittest.SkipTest("gcc not available in this environment")

        cls._tmpdir = tempfile.TemporaryDirectory()
        so_path = Path(cls._tmpdir.name) / "exec_hook_format.so"
        subprocess.run(
            ["gcc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-shared", "-fPIC", "-O0", "-o",
             str(so_path), str(SOURCE)],
            check=True,
        )
        cls.lib = ctypes.CDLL(str(so_path))

    @classmethod
    def tearDownClass(cls):
        cls._tmpdir.cleanup()


class TestExecHookFormatDatagram(_CompiledFormatTest):
    @classmethod
    def setUpClass(cls):
        super().setUpClass()
        if not hasattr(cls, "lib"):
            return
        cls.lib.exec_hook_format_datagram.restype = ctypes.c_size_t
        cls.lib.exec_hook_format_datagram.argtypes = [
            ctypes.c_char_p,
            ctypes.c_size_t,
            ctypes.c_long,
            ctypes.c_long,
            ctypes.c_long,
            ctypes.c_char_p,
            ctypes.c_char_p,
        ]

    def format_datagram(self, pid, ppid, uid, exe, cmdline, buffer_size=256):
        buf = ctypes.create_string_buffer(buffer_size)
        length = self.lib.exec_hook_format_datagram(
            buf, buffer_size, pid, ppid, uid, exe.encode(), cmdline.encode()
        )
        return length, buf.raw[: max(length, 0)] if length != ctypes.c_size_t(-1).value else None

    def test_starts_with_the_exec_type_tag(self):
        length, raw = self.format_datagram(4242, 1, 1000, "/usr/bin/uname", "uname -a")
        self.assertIsNotNone(raw)
        self.assertEqual(raw, b"exec\x004242\x001\x001000\x00/usr/bin/uname\x00uname -a")
        self.assertEqual(length, len(raw))

    def test_truncates_a_cmdline_that_does_not_fit(self):
        long_cmdline = "x" * 500
        length, raw = self.format_datagram(1, 1, 0, "/bin/sh", long_cmdline, buffer_size=64)
        self.assertIsNotNone(raw)
        # It fits in the buffer and still ends with the fixed fields intact.
        self.assertTrue(raw.startswith(b"exec\x001\x001\x000\x00/bin/sh\x00"))
        self.assertLessEqual(length, 64)

    def test_reports_failure_when_the_fixed_fields_alone_do_not_fit(self):
        length, raw = self.format_datagram(1, 1, 0, "/usr/bin/a-very-long-executable-path",
                                           "cmd", buffer_size=8)
        self.assertEqual(length, ctypes.c_size_t(-1).value)
        self.assertIsNone(raw)


class TestConnHookFormatDatagram(_CompiledFormatTest):
    """outbound_conn telemetry sent by the connect() wrapper: a connection
    attempt is reported the instant it is made, not from polling
    /proc/net/tcp afterwards, so a refused or very short connection (a
    lateral-movement SSH probe that nothing answers, a sub-second C2 beacon)
    is never missed (contracts/lab.md)."""

    @classmethod
    def setUpClass(cls):
        super().setUpClass()
        if not hasattr(cls, "lib"):
            return
        cls.lib.conn_hook_format_datagram.restype = ctypes.c_size_t
        cls.lib.conn_hook_format_datagram.argtypes = [
            ctypes.c_char_p,
            ctypes.c_size_t,
            ctypes.c_long,
            ctypes.c_char_p,
            ctypes.c_char_p,
            ctypes.c_long,
            ctypes.c_char_p,
        ]

    def format_datagram(self, pid, proc, dest_ip, dest_port, proto, buffer_size=256):
        buf = ctypes.create_string_buffer(buffer_size)
        length = self.lib.conn_hook_format_datagram(
            buf, buffer_size, pid, proc.encode(), dest_ip.encode(), dest_port, proto.encode()
        )
        return length, buf.raw[: max(length, 0)] if length != ctypes.c_size_t(-1).value else None

    def test_starts_with_the_conn_type_tag(self):
        length, raw = self.format_datagram(4242, "nc", "172.18.0.3", 4444, "tcp")
        self.assertIsNotNone(raw)
        self.assertEqual(raw, b"conn\x004242\x00nc\x00172.18.0.3\x004444\x00tcp")
        self.assertEqual(length, len(raw))

    def test_reports_failure_when_the_fixed_fields_do_not_fit(self):
        length, raw = self.format_datagram(1, "a-very-long-process-name-indeed", "10.0.0.1",
                                           80, "tcp", buffer_size=8)
        self.assertEqual(length, ctypes.c_size_t(-1).value)
        self.assertIsNone(raw)


if __name__ == "__main__":
    unittest.main()
