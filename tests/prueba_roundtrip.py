#!/usr/bin/env python3
"""Prueba de ida y vuelta para los diez algoritmos. Solo usa la biblioteca estándar de Python."""
from pathlib import Path
import os
import random
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
PROGRAM = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else (
    ROOT / "build" / "bin" / "Release" / ("compresor.exe" if os.name == "nt" else "compresor")
)


def run(*args):
    subprocess.run([str(PROGRAM), *map(str, args)], check=True,
                   stdout=subprocess.DEVNULL)


def main():
    if not PROGRAM.exists():
        raise SystemExit("No se encontró el ejecutable. Compile primero el proyecto con CMake.")

    random.seed(2026)
    samples = {
        "vacio.bin": b"",
        "repetitivo.bin": b"A" * 12000,
        "mixto.bin": (b"ABRACADABRA! " * 700) + bytes(range(256)) * 3 + b"\x00" * 500,
        "pseudoaleatorio.bin": bytes(random.randrange(256) for _ in range(4096)),
    }

    with tempfile.TemporaryDirectory(prefix="prueba_compresor10_") as temporary:
        folder = Path(temporary)
        for filename, data in samples.items():
            source = folder / filename
            source.write_bytes(data)
            for algorithm in range(1, 11):
                archive = folder / f"{filename}.{algorithm}.tcmp"
                restored = folder / f"{filename}.{algorithm}.restaurado"
                run("compress", algorithm, source, archive)
                run("decompress", archive, restored)
                if restored.read_bytes() != data:
                    raise SystemExit(f"FALLO: {filename}, algoritmo {algorithm}")
        print("OK: 4 tipos de archivo x 10 algoritmos = 40 ciclos de compresión/descompresión.")


if __name__ == "__main__":
    main()
