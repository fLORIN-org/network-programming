"""Integration test: run hw6_server before executing this script."""
import socket
import struct
import uuid
from pathlib import Path

ROOT = Path(__file__).resolve().parent / "files"
SERVER = ("127.0.0.1", 6969)

def packet(opcode, number):
    return struct.pack("!HH", opcode, number)

def upload(name, payload):
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.settimeout(4)
        sock.sendto(b"\x00\x02" + name.encode() + b"\x00octet\x00", SERVER)
        ack, peer = sock.recvfrom(1024)
        assert ack == packet(4, 0), ack
        for number, start in enumerate(range(0, len(payload) + 1, 512), 1):
            block = payload[start:start + 512]
            sock.sendto(packet(3, number) + block, peer)
            assert sock.recvfrom(1024)[0] == packet(4, number)
            if len(block) < 512:
                break

def main():
    prefix = "test_" + uuid.uuid4().hex
    try:
        for size in (0, 511, 512, 513, 1024, 1500):
            name = f"{prefix}_{size}.bin"
            data = bytes(i % 256 for i in range(size))
            upload(name, data)
            assert (ROOT / name).read_bytes() == data
            upload(name, b"second")
            assert (ROOT / name).read_bytes() == data
            assert (ROOT / f"{prefix}_{size}_1.bin").read_bytes() == b"second"
            print(f"PASS: {size} bytes and duplicate filename")
    finally:
        for path in ROOT.glob(prefix + "*"):
            path.unlink()

if __name__ == "__main__":
    main()
