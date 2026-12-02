"""packets.py - find, check and decode the Mega's 27-byte packets.

Layout (little-endian, matches packet.h):
  sync0 sync1 | type u8 | seq u16 | t_us u32 | data 8 x i16 | crc u16
The CRC (CRC-16/CCITT-FALSE) covers type .. data.
"""
import binascii
import struct

SYNC = b"\xAA\x55"
FMT = "<BBBHI8hH"
SIZE = struct.calcsize(FMT)
assert SIZE == 27, SIZE

# Python's built-in CRC-CCITT with init 0xFFFF is exactly CRC-16/CCITT-FALSE.
assert binascii.crc_hqx(b"123456789", 0xFFFF) == 0x29B1


class PacketReader:
    """Feed it raw bytes as they arrive; it returns complete, checked packets."""

    def __init__(self):
        self.buf = bytearray()
        self.good = 0
        self.bad = 0  # CRC failures (one or two at start-up are normal)
        self.missing = 0  # packets lost, from jumps in the sequence number
        self.last_seq = None

    def feed(self, chunk):
        self.buf += chunk
        packets = []
        while True:
            start = self.buf.find(SYNC)
            if start < 0:
                # No sync yet. Keep the last byte: it may be the first sync byte.
                del self.buf[:-1]
                break
            del self.buf[:start]
            if len(self.buf) < SIZE:
                break  # wait for the rest of the packet
            raw = bytes(self.buf[:SIZE])
            (crc_rx,) = struct.unpack_from("<H", raw, SIZE - 2)
            if binascii.crc_hqx(raw[2:SIZE - 2], 0xFFFF) != crc_rx:
                # AA 55 inside data, or a corrupted packet. Not a real start:
                # drop ONE byte and search again (not a whole packet).
                self.bad += 1
                del self.buf[:1]
                continue
            _, _, ptype, seq, t_us, *data, _ = struct.unpack(FMT, raw)
            if self.last_seq is not None:
                self.missing += (seq - self.last_seq - 1) & 0xFFFF
            self.last_seq = seq
            self.good += 1
            packets.append((ptype, seq, t_us, data))
            del self.buf[:SIZE]
        return packets


class TimeUnwrapper:
    """micros() wraps every 71.6 minutes; this keeps time increasing."""

    def __init__(self):
        self.offset = 0
        self.last = None

    def seconds(self, t_us):
        if self.last is not None and t_us < self.last:
            self.offset += 1 << 32
        self.last = t_us
        return (t_us + self.offset) * 1e-6