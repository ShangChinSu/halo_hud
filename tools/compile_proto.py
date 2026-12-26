"""Compile telemetry.proto to Python and Nanopb sources."""

from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
PROTO_DIR = ROOT / "proto"
TOOLS_DIR = ROOT / "tools"
NANOPB_GENERATOR = ROOT / ".pio/libdeps/esp32-c3-devkitm-1/Nanopb/generator/nanopb_generator.py"


def main() -> None:
    subprocess.run(
        [
            sys.executable, "-m", "grpc_tools.protoc",
            f"-I{PROTO_DIR}",
            f"--python_out={TOOLS_DIR}",
            str(PROTO_DIR / "telemetry.proto"),
        ],
        check=True,
    )
    subprocess.run(
        [
            sys.executable,
            str(NANOPB_GENERATOR),
            "-I", str(PROTO_DIR),
            "-D", str(ROOT / "src/generated"),
            str(PROTO_DIR / "telemetry.proto"),
        ],
        check=True,
    )


if __name__ == "__main__":
    main()
