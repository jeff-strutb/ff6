"""movies.py: the two movies of the PlayStation version, from the player's own disc.

They go into files of their own beside game.dat, sector for sector as the disc has them: the game has a decoder for them
(src/movie/). Without the disc there are none, and the game plays without. The disc's third movie, for its bonus menu,
is cut together from these two and is left out.
"""
import glob
import hashlib
import os
import struct

from .cartridge import ROOT

SECTOR, HEAD, DATA = 2352, 24, 2048             # of a sector's bytes, those before its data, and the data's
FIRST_DESCRIPTOR = 16
FILES = {
    'opening.str': ('OPENING.STR', '93b7abd22b8f1555b2cd492244f977062de83e35'),
    'ending.str': ('ENDING.STR', '667bef752fd60caca43067cce30e4a943858ba59'),
}


class Disc:
    def __init__(self, file):
        self.file = file

    def sectors(self, first, count):
        self.file.seek(first * SECTOR)
        return self.file.read(count * SECTOR)

    def data(self, first, size):
        count = (size + DATA - 1) // DATA
        raw = self.sectors(first, count)
        return b''.join(raw[at + HEAD:at + HEAD + DATA] for at in range(0, len(raw), SECTOR))[:size]

    def folder(self, first, size):
        """What is in a folder: name to (first sector, bytes)."""
        data, found = self.data(first, size), {}
        for start in range(0, len(data), DATA):         # no entry goes over the end of a sector
            at = start
            while at < start + DATA and data[at]:
                name = data[at + 33:at + 33 + data[at + 32]].split(b';')[0].decode('latin-1')
                found[name] = struct.unpack_from('<I', data, at + 2) + struct.unpack_from('<I', data, at + 10)
                at += data[at]
        return found

    def movies(self):
        """The folder with the movies; empty when this is not such a disc."""
        descriptor = self.data(FIRST_DESCRIPTOR, DATA)
        if descriptor[1:6] != b'CD001':
            return {}
        root = struct.unpack_from('<I', descriptor, 156 + 2) + struct.unpack_from('<I', descriptor, 156 + 10)
        folder = self.folder(*root).get('MOVIE')
        return self.folder(*folder) if folder else {}


def is_right(data, sha1):
    return hashlib.sha1(data).hexdigest() == sha1


def is_there(path, sha1):
    if not os.path.exists(path):
        return False
    with open(path, 'rb') as f:
        return is_right(f.read(), sha1)


def take(assets):
    """Both movies into the folder of the game's data, if they are to be had. Says whether they are there."""
    missing = {name: file for name, file in FILES.items() if not is_there(os.path.join(assets, name), file[1])}
    references = os.path.join(ROOT, 'references')
    images = [path for part in ('*.bin', '*/*.bin') for path in glob.glob(os.path.join(references, part))]
    for path in sorted(images):
        if not missing:
            break
        with open(path, 'rb') as f:
            disc = Disc(f)
            on_disc = disc.movies()
            for name, (file, sha1) in list(missing.items()):
                if file not in on_disc:
                    continue
                first, size = on_disc[file]
                data = disc.sectors(first, size // DATA)
                if not is_right(data, sha1):
                    raise SystemExit('another %s than the one expected: %s' % (file, path))
                with open(os.path.join(assets, name), 'wb') as out:
                    out.write(data)
                del missing[name]
    return not missing
