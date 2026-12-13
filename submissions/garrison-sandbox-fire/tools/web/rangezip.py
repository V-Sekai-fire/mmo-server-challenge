#!/usr/bin/env python3
"""Read one member of a remote zip with HTTP range requests (no full download).
Usage: rangezip.py <url> list | <url> get <member> <out>"""
import io, sys, urllib.request, zipfile
class HttpRange(io.RawIOBase):
    def __init__(self, url):
        self.url, self.pos = url, 0
        req = urllib.request.Request(url, method='HEAD')
        with urllib.request.urlopen(req) as r:  # follows the release redirect once
            self.size = int(r.headers['Content-Length'])
            self.url = r.geturl()
        self.reads = 0
    def seekable(self): return True
    def readable(self): return True
    def tell(self): return self.pos
    def seek(self, off, whence=0):
        self.pos = off if whence == 0 else self.pos + off if whence == 1 else self.size + off
        return self.pos
    def readinto(self, b):
        if self.pos >= self.size: return 0
        end = min(self.pos + len(b), self.size) - 1
        req = urllib.request.Request(self.url, headers={'Range': f'bytes={self.pos}-{end}'})
        with urllib.request.urlopen(req) as r: data = r.read()
        b[:len(data)] = data; self.pos += len(data); self.reads += 1
        return len(data)
url, cmd = sys.argv[1], sys.argv[2]
f = HttpRange(url)
z = zipfile.ZipFile(io.BufferedReader(f, buffer_size=1 << 20))
if cmd == 'list':
    for i in z.infolist(): print(f"{i.file_size/1048576:8.1f} MB  {i.filename}")
else:
    with z.open(sys.argv[3]) as src, open(sys.argv[4], 'wb') as dst:
        while True:
            chunk = src.read(1 << 20)
            if not chunk: break
            dst.write(chunk)
    print(f"extracted {sys.argv[3]}; {f.reads} range requests", file=sys.stderr)
