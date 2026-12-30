"""Compile telemetry.proto to Python and Nanopb sources."""

from pathlib import Path
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
PROTO_DIR = ROOT / "proto"
TOOLS_DIR = ROOT / "tools"


def find_nanopb_generator() -> Path:
    candidates = sorted(
        (ROOT / ".pio" / "libdeps").glob("*/Nanopb/generator/nanopb_generator.py"),
        key=str,
    )
    if not candidates:
        raise FileNotFoundError(
            "Nanopb generator not found. Run 'pio run' to install dependencies first."
        )
    return candidates[0]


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
    nanopb_generator = find_nanopb_generator()
    subprocess.run(
        [
            sys.executable,
            str(nanopb_generator),
            "-I", str(PROTO_DIR),
            "-D", str(ROOT / "src/generated"),
            str(PROTO_DIR / "telemetry.proto"),
        ],
        check=True,
    )


if __name__ == "__main__":
    main()
