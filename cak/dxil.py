"""Everything needed to take the game's compiled shaders apart and put them together again.

A .ysh file is a pack of compiled shaders. Each shader is a "DXBC container": a 32-byte header and a list of
parts (DXIL = the code, RTS0 = root signature, PSV0, STAT, ...). This module finds the containers in a pack,
turns the code into text and text into code (with Microsoft's dxc), and rebuilds containers at their old size.
Only the Python standard library is used. Windows only.
"""
import ctypes, os, re, struct, subprocess, threading, uuid
from ctypes import wintypes
from pathlib import Path


# ----------------------------------------------------------------------------------------- packs and containers

def find_shaders(pack):
    """[(offset, size)] of every shader in the bytes of a .ysh file, in order. The position is its number."""
    found = []
    for m in re.finditer(b"DXBC", pack):
        at = m.start()
        if at + 32 > len(pack):
            continue
        size, parts = struct.unpack_from("<II", pack, at + 24)
        if 0 < parts < 20 and at + size <= len(pack):
            found.append((at, size))
    return found


def digest(container):
    """The checksum that names a compiled shader. hardway.asi recognises shaders by it."""
    return container[4:20].hex()


def split(container):
    count = struct.unpack_from("<I", container, 28)[0]
    parts = []
    for at in struct.unpack_from(f"<{count}I", container, 32):
        size = struct.unpack_from("<I", container, at + 4)[0]
        parts.append([container[at:at + 4].decode("latin1"), container[at + 8:at + 8 + size]])
    return parts


def join(parts):
    header = 32 + 4 * len(parts)
    offsets, body, at = [], b"", header
    for name, data in parts:
        offsets.append(at)
        body += name.encode("latin1") + struct.pack("<I", len(data)) + data
        at += 8 + len(data)
    return b"DXBC" + bytes(16) + struct.pack("<HHII", 1, 0, at, len(parts)) + struct.pack(f"<{len(parts)}I", *offsets) + body


# --------------------------------------------------------------------------------------------- Microsoft's dxc

def find_sdk():
    found = sorted(Path("C:/Program Files (x86)/Windows Kits/10/bin").glob("10.*/x64/dxcompiler.dll"))
    if not found:
        raise SystemExit("The Windows SDK (with dxc) is not installed. Give its folder with --dxc.")
    return found[-1].parent


class _Guid(ctypes.Structure):
    _fields_ = [("data", ctypes.c_ubyte * 16)]

    def __init__(self, text):
        super().__init__((ctypes.c_ubyte * 16)(*uuid.UUID(text).bytes_le))


def _call(obj, slot, types, *args):
    """Calls method number `slot` of a COM object."""
    table = ctypes.cast(ctypes.cast(obj, ctypes.POINTER(ctypes.c_void_p))[0], ctypes.POINTER(ctypes.c_void_p))
    return ctypes.WINFUNCTYPE(ctypes.c_long, ctypes.c_void_p, *types)(table[slot])(obj, *args)


class Dxc:
    """dxcompiler.dll can turn DXIL text back into code (dxc.exe cannot); dxil.dll checks and signs the result."""

    def __init__(self, folder=None):
        self.folder = Path(folder) if folder else find_sdk()
        self._lock = threading.Lock()
        self._handle = os.add_dll_directory(str(self.folder))
        signer = ctypes.WinDLL(str(self.folder / "dxil.dll"))
        compiler = ctypes.WinDLL(str(self.folder / "dxcompiler.dll"))
        self._library = self._create(compiler, "6245D6AF-66E0-48FD-80B4-4D271796748C", "e5204dc7-d18c-4c3c-bdfb-851673980fe7")
        self._assembler = self._create(compiler, "D728DB68-F903-4F80-94CD-DCCF76EC7151", "091f7a26-1c1f-4948-904b-e6e3a8a771d5")
        self._validator = self._create(signer, "8CA3E215-F728-4CF3-8CDD-88AF917587A1", "A6E82BD2-1FD7-4826-9811-2857E797F49A")

    @staticmethod
    def _create(dll, class_id, interface_id):
        obj = ctypes.c_void_p()
        dll.DxcCreateInstance.restype = ctypes.c_long
        hr = dll.DxcCreateInstance(ctypes.byref(_Guid(class_id)), ctypes.byref(_Guid(interface_id)), ctypes.byref(obj))
        if hr < 0:
            raise OSError(f"DxcCreateInstance failed: 0x{hr & 0xffffffff:08x}")
        return obj

    def _blob(self, data):
        blob = ctypes.c_void_p()                            # method 7 makes a copy of the data
        hr = _call(self._library, 7, (ctypes.c_char_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_void_p), data, len(data), 65001, ctypes.byref(blob))
        if hr < 0:
            raise OSError(f"0x{hr & 0xffffffff:08x}")
        return blob

    @staticmethod
    def _bytes(blob):
        table = ctypes.cast(ctypes.cast(blob, ctypes.POINTER(ctypes.c_void_p))[0], ctypes.POINTER(ctypes.c_void_p))
        pointer = ctypes.WINFUNCTYPE(ctypes.c_void_p, ctypes.c_void_p)(table[3])(blob)
        size = ctypes.WINFUNCTYPE(ctypes.c_size_t, ctypes.c_void_p)(table[4])(blob)
        return ctypes.string_at(pointer, size)

    def _outcome(self, result):
        status, blob = ctypes.c_long(), ctypes.c_void_p()
        _call(result, 3, (ctypes.c_void_p,), ctypes.byref(status))
        failed = status.value < 0
        _call(result, 5 if failed else 4, (ctypes.c_void_p,), ctypes.byref(blob))
        if failed:
            raise ValueError(self._bytes(blob).decode("utf-8", "replace") if blob else hex(status.value))
        return blob

    def assemble(self, text):
        """DXIL text -> container (not signed yet)."""
        with self._lock:
            result = ctypes.c_void_p()
            hr = _call(self._assembler, 3, (ctypes.c_void_p, ctypes.c_void_p), self._blob(text.encode()), ctypes.byref(result))
            if hr < 0:
                raise OSError(f"0x{hr & 0xffffffff:08x}")
            return self._bytes(self._outcome(result))

    def sign(self, container):
        """Checks the shader and fills in its checksum. The game's Direct3D refuses unsigned shaders."""
        with self._lock:
            blob, result = self._blob(container), ctypes.c_void_p()
            hr = _call(self._validator, 3, (ctypes.c_void_p, ctypes.c_uint32, ctypes.c_void_p), blob, 1, ctypes.byref(result))
            if hr < 0:
                raise OSError(f"0x{hr & 0xffffffff:08x}")
            self._outcome(result)
            return self._bytes(blob)

    def disassemble(self, container, scratch):
        """Container -> DXIL text. `scratch` is a file name to use."""
        scratch = Path(scratch)
        scratch.write_bytes(container)
        try:
            return subprocess.run([str(self.folder / "dxc.exe"), "-dumpbin", str(scratch)], capture_output=True, encoding="utf-8", check=True).stdout
        finally:
            scratch.unlink()


def rebuild(dxc, text, old):
    """Assembles changed text and packs it into a container of exactly the same size as `old`.

    The pack has a table of offsets that we do not want to touch, so every shader must keep its size. The new
    code usually still fits, because Microsoft's text form drops the names of variables. What is left over is
    filled with a PRIV part ("private data", which Direct3D ignores)."""
    parts = split(dxc.assemble(text))
    parts += [p for p in split(old) if p[0] == "RTS0"]
    room = len(old) - len(join(parts))
    if room < 0:
        raise ValueError(f"the changed shader is {-room} bytes too big")
    if room >= 12:                                          # a part costs 12 bytes: name, size, and its offset
        parts.append(["PRIV", bytes(room - 12)])
    elif room:                                              # too small for a part of its own: stretch STAT
        next(p for p in parts if p[0] == "STAT")[1] += bytes(room)
    new = dxc.sign(join(parts))
    if len(new) != len(old):
        raise ValueError(f"the changed shader has {len(new)} bytes instead of {len(old)}")
    return new


# -------------------------------------------------------------------------------------------------- DXIL text

def lines_of(text):
    """The meaningful lines: no comments, but labels ("; <label>:12") as "%12:" - they count as numbers too."""
    lines = []
    for line in text.splitlines():
        label = re.match(r"; <label>:(\d+)", line)
        if label:
            lines.append(f"%{label[1]}:")
        elif line.strip() and not line.startswith(";"):
            lines.append(re.sub(r"\s+; .*$", "", line).rstrip())
    return lines


NUMBER = re.compile(r"(?<![\w\"])([%!])(\d+)\b")


def renumber(lines):
    """After a change: gives values (%12) and metadata (!12) new numbers in the order they are defined."""
    new, count = {}, {"%": 1, "!": 0}
    for line in lines:
        m = re.match(r"\s*([%!])([\w.$]+)( =|:)", line)
        if m and (m[2].isdigit() or m[2][0] == "$"):
            new[m[1] + m[2]] = m[1] + str(count[m[1]])
            count[m[1]] += 1
    names = re.compile(r"(?<![\w\"])[%!](?:\d+\b|\$[\w.]+)")
    return [names.sub(lambda m: new.get(m[0], m[0]), line) for line in lines]


def to_text(lines):
    """Back to what the assembler reads."""
    return "\n".join(re.sub(r"^%(\d+):$", r"; <label>:\1", line) for line in lines) + "\n"
