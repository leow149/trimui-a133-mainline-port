#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
# Copyright (C) 2026-present ROCKNIX (https://github.com/ROCKNIX)
"""patch-xr829-mfp-ba.py FILE: make the XR829 Wi-Fi firmware 52.73 negotiate block ack on MFP (WPA3) links.

The firmware handles ADDBA/DELBA itself but only knows them unprotected, so there is no A-MPDU with
management frame protection. This adds a little code (source: patch-xr829-mfp-ba.S) behind the main code
segment and redirects a few calls to it. The xradio driver detects the patch by the marker at its end.
A file that is already patched is left alone, any other version is refused."""
import hashlib, os, struct, sys

ORIG = "e3962a22ccd586cc4d1d7d2d6839e37b"
DONE = "b49790c4bb1cda133d512177efeeb7d8"
HDR, BASE = 0x6400, 0x1FDF0         # record header of the main code (loaded to address 0), its size

# address: (original, patched)
HOOKS = {
    0x3C92: ("0af0b7fd", "1cf009f9"),  # send protected frames of the firmware through the crypto engine
    0x7286: ("fcf7a3fc", "18f0eafd"),  # protect DELBA
    0x7366: ("fcf733fc", "18f07afd"),  # protect ADDBA request
    0x74D2: ("fcf77dfb", "18f0c4fc"),  # protect ADDBA response
    0xC834: ("017e0329", "13f0dcfa"),  # look for the action category behind the CCMP header
    0xC848: ("f8f772ff", "13f0dcfa"),  # parse protected block ack frames
    0xC856: ("faf7fcfe", "13f0f1fa"),  # do not forward them to the host
}
CODE = bytes.fromhex(
    "4178490602d4017e032970472021415c03297047f0b58bb04478640612d56e460025445b74530235182dfad107000837"
    "7c5b74530235242dfad130000839242900d92421254ca0470bb0f0bdf0b50400256ae6696978490604d5290008312162"
    "2121e1611e4988472562e661f0bdf0b50400c921615c3d2212015143194a5158c90715d0e56916262f1c08372223e95a"
    "f952023bb342fad10021e982a961e96169784022114369705c22a15a1031a15220000d498847f0bd10b5c3695b785b06"
    "02d40a4b984710bd0021a823c150e423c1505833c150064b984710bd315700005376000018490004d13b000005e80000"
    "f1ec000058524d4650424131")

f = sys.argv[1]
d = bytearray(open(f, "rb").read())
md5 = hashlib.md5(d).hexdigest()
if md5 == DONE:
    sys.exit(0)
if md5 != ORIG:
    sys.exit("%s: unknown XR829 firmware (md5 %s), not patched" % (f, md5))
seg = HDR + 12
for at, (old, new) in HOOKS.items():
    assert d[seg + at:seg + at + 4].hex() == old
    d[seg + at:seg + at + 4] = bytes.fromhex(new)
struct.pack_into("<I", d, HDR + 8, BASE + len(CODE))
d[seg + BASE:seg + BASE] = CODE
# all words add up to 0
struct.pack_into("<I", d, len(d) - 4, -sum(struct.unpack("<%dI" % (len(d) // 4 - 1), d[:-4])) & 0xFFFFFFFF)
if hashlib.md5(d).hexdigest() != DONE:
    sys.exit(f + ": unexpected result, not written")
with open(f + ".tmp", "wb") as out:
    out.write(d)
    os.fsync(out.fileno())
os.replace(f + ".tmp", f)
print(f + ": patched for block ack with MFP")
