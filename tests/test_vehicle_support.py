"""Exercise the shared movement code on controlled road and wall contacts."""
import pathlib
import shutil
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "drag"))
import launch_sweep


def test_vehicle_support_and_static_friction() -> None:
    compiler = shutil.which("gcc") or "C:/msys64/mingw64/bin/gcc.exe"
    code = launch_sweep.CODE
    with tempfile.TemporaryDirectory(prefix="q3rally-vehicle-support-") as directory:
        binary = pathlib.Path(directory) / "vehicle_support_test.exe"
        subprocess.run([
            compiler, "-O2", '-DARCH_STRING="x86_64"', "-DCGAME", "-I", str(code),
            str(ROOT / "tests" / "vehicle_support_test.c"),
            *(str(code / source) for source in launch_sweep.SOURCES),
            "-o", str(binary), "-lm",
        ], check=True)
        run = subprocess.run([str(binary)], capture_output=True, text=True, timeout=10)
        assert run.returncode == 0, run.stdout + run.stderr
