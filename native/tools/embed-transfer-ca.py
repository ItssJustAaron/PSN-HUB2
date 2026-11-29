"""Generate a C header from a trusted PEM CA bundle supplied at build time."""
from pathlib import Path
import ssl
import sys

source, destination = map(Path, sys.argv[1:])
ssl.create_default_context(cafile=str(source))
bundle = source.read_bytes()
rows = [",".join(str(byte) for byte in bundle[i:i + 32]) for i in range(0, len(bundle), 32)]
destination.parent.mkdir(parents=True, exist_ok=True)
destination.write_text("static const unsigned char transfer_ca[] = {\n" +
                       ",\n".join(rows) + "\n};\n", encoding="ascii")
