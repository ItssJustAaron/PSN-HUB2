"""Generate the optional worker's embedded oracle header from a pinned upstream ELF."""
from hashlib import sha256
from pathlib import Path
import sys

source, destination = map(Path, sys.argv[1:])
image = source.read_bytes()
expected = "79531d407e88ebf5a2c2663225a49c19f662c0aa2c4aea8f61aeedf23825c0dc"
if not image.startswith(b"\x7fELF") or sha256(image).hexdigest() != expected:
    raise SystemExit("The pinned GarlicTransfer PPR oracle ELF did not match its checksum.")
rows = [",".join(str(byte) for byte in image[i:i + 32]) for i in range(0, len(image), 32)]
destination.parent.mkdir(parents=True, exist_ok=True)
destination.write_text("static const unsigned char transfer_oracle[] = {\n" +
                       ",\n".join(rows) + "\n};\n", encoding="ascii")

