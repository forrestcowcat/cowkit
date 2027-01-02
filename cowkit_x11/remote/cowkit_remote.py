# CowKit Copyright (c) 2027 Forrest Cowcat. MIT License (see LICENSE).
# cowkit_remote.py -- CowKit 0.39.27, requested by Forrest Cowcat (2027-01-01): a program built on cowkit_x11, used from outside
# through the folder of COWKIT_X11_REMOTE (cowkit_x11/include/cowkit_x11.h has the commands).  For tests, scripts and AIs.
# Python 3.6+, its standard library only.
#
#     import cowkit_remote
#     r = cowkit_remote.Remote("/tmp/folder")          # the folder the program was started with: COWKIT_X11_REMOTE=/tmp/folder
#     r.wait_ready()
#     r.screen("screen.png")                           # a picture of all windows; its pixels are screen coordinates
#     tree = r.widgets()                               # Motif programs with cowkit_x11/xm/widgets_xm.cpp
#     button = cowkit_remote.find(tree, label="Show Contig")[0]
#     r.click_widget(button)
#     r.run(["text Contig1", "key Return", "wait 300"])
#
# As a command:   python3 cowkit_remote.py FOLDER COMMAND...      e.g.  python3 cowkit_remote.py /tmp/folder "screen s.png" "click 100 200"
import json
import os
import struct
import sys
import time
import zlib


class RemoteError(Exception):
    pass


class Remote:
    def __init__(self, folder):
        self.folder = folder
        self._count = 0

    def path(self, name):
        return os.path.join(self.folder, name)

    def wait_ready(self, timeout=60.0):
        """Until the program has opened its display and looked at the folder. Returns ready.txt's text."""
        end = time.time() + timeout
        while time.time() < end:
            try:
                with open(self.path("ready.txt"), "r", encoding="utf-8", errors="replace") as f:
                    text = f.read()
                if text.endswith("\n"):
                    return text
            except OSError:
                pass
            time.sleep(0.05)
        raise RemoteError("no ready.txt in %s after %g s: is the program running with COWKIT_X11_REMOTE set to it?" % (self.folder, timeout))

    def run(self, commands, timeout=60.0, check=True):
        """Commands (a string or a list of strings) done in order. Returns the result's lines.
        check: an "error ..." line raises RemoteError."""
        if isinstance(commands, str):
            commands = [commands]
        for name in ("result.txt",):
            try:
                os.remove(self.path(name))
            except OSError:
                pass
        temp = self.path("command.tmp")
        with open(temp, "w", encoding="latin-1", newline="\n") as f:
            f.write("\n".join(commands) + "\n")
        os.replace(temp, self.path("command.txt"))
        end = time.time() + timeout
        while time.time() < end:
            try:
                with open(self.path("result.txt"), "r", encoding="utf-8", errors="replace") as f:
                    lines = f.read().splitlines()
                os.remove(self.path("result.txt"))
                if check:
                    wrong = [l for l in lines if not l.startswith("ok ")]
                    if wrong:
                        raise RemoteError("; ".join(wrong))
                return lines
            except OSError:
                time.sleep(0.02)
        raise RemoteError("no result after %g s for: %s" % (timeout, "; ".join(commands)))

    def _name(self, ending):
        self._count += 1
        return "remote_%03d%s" % (self._count, ending)

    def screen(self, name=None):
        """A picture of the screen as X has it (all shown windows). Returns the file's path."""
        name = name or self._name(".png")
        self.run("screen " + name)
        return self.path(name)

    def png(self, window, name=None):
        """A picture of one window (an id as in windows() / widgets(): "0x400012"). Returns the file's path."""
        name = name or self._name(".png")
        self.run("png %s %s" % (name, window))
        return self.path(name)

    def _json(self, command):
        name = self._name(".json")
        self.run("%s %s" % (command, name))
        with open(self.path(name), "r", encoding="utf-8") as f:
            data = json.load(f)
        os.remove(self.path(name))
        return data

    def windows(self):
        return self._json("windows")

    def widgets(self):
        return self._json("widgets")

    def click(self, x, y, button=1, wait_ms=200):
        self.run(["click %d %d %d" % (x, y, button), "wait %d" % wait_ms])

    def click_widget(self, widget, button=1, wait_ms=200):
        x, y = center(widget)
        self.click(x, y, button, wait_ms)

    def wait_for(self, what, timeout=30.0, every=0.2):
        """what(): called again and again until it returns something true, which is returned."""
        end = time.time() + timeout
        while True:
            found = what()
            if found:
                return found
            if time.time() >= end:
                raise RemoteError("not there after %g s" % timeout)
            time.sleep(every)


def walk(tree):
    """Every window / widget of windows()' or widgets()' answer, parents before children."""
    todo = list(reversed(tree.get("windows", []))) if isinstance(tree, dict) and "windows" in tree else [tree]
    while todo:
        node = todo.pop()
        yield node
        todo.extend(reversed(node.get("children", [])))


def find(tree, name=None, label=None, cls=None, title=None, shown=True):
    """The widgets (or windows) with this name, label, class, title; shown=None: also the ones that are not on the screen."""
    out = []
    for node in walk(tree):
        if name is not None and node.get("name") != name:
            continue
        if label is not None and node.get("label") != label:
            continue
        if cls is not None and node.get("class") != cls:
            continue
        if title is not None and node.get("title") != title:
            continue
        if shown is not None and node.get("shown") != shown:
            continue
        out.append(node)
    return out


def center(node):
    return node["x"] + node["w"] // 2, node["y"] + node["h"] // 2


def read_png(path):
    """(width, height, rows): rows[y] is the bytes R, G, B of each pixel. For the 8-bit RGB files cowkit_x11 writes."""
    with open(path, "rb") as f:
        data = f.read()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise RemoteError(path + " is not a PNG file")
    at, width, height, packed = 8, 0, 0, b""
    while at + 12 <= len(data):
        size, kind = struct.unpack(">I4s", data[at:at + 8])
        body = data[at + 8:at + 8 + size]
        if zlib.crc32(kind + body) != struct.unpack(">I", data[at + 8 + size:at + 12 + size])[0]:
            raise RemoteError(path + ": a damaged chunk")
        if kind == b"IHDR":
            width, height, bits, colour = struct.unpack(">IIBB", body[:10])
            if (bits, colour) != (8, 2):
                raise RemoteError(path + ": not 8-bit RGB")
        elif kind == b"IDAT":
            packed += body
        at += 12 + size
    raw = zlib.decompress(packed)
    row = width * 3
    rows, above = [], bytearray(row)
    for y in range(height):
        start = y * (row + 1)
        kind = raw[start]
        line = bytearray(raw[start + 1:start + 1 + row])
        if kind == 1:
            for k in range(3, row):
                line[k] = (line[k] + line[k - 3]) & 255
        elif kind == 2:
            for k in range(row):
                line[k] = (line[k] + above[k]) & 255
        elif kind != 0:
            raise RemoteError(path + ": a filter cowkit_x11 does not write")
        rows.append(bytes(line))
        above = line
    return width, height, rows


if __name__ == "__main__":
    if len(sys.argv) < 3:
        sys.exit("usage: python3 cowkit_remote.py FOLDER COMMAND...")
    for line in Remote(sys.argv[1]).run(sys.argv[2:], check=False):
        print(line)
