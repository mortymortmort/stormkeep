"""view/cover.c against another reader of JPEGs: usual and progressive ones, in colour and grey, as large and as small as they come, and broken ones. Needs Pillow; without it, it says so"""
import os, random, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
def main():
    try: from PIL import Image, ImageDraw
    except ImportError: print("cover_test: no Pillow here, left out"); return 0
    random.seed(3); bad = n = 0
    with tempfile.TemporaryDirectory() as d:
        exe, out = os.path.join(d, "cover"), os.path.join(d, "o")
        subprocess.check_call(["gcc", "-O1", "-g", "-std=gnu11", "-Wall", "-Wextra", "-fsanitize=address,undefined", "-fno-sanitize-recover", os.path.join(HERE, "cover_test.c"), os.path.join(HERE, "..", "view", "cover.c"), "-o", exe])
        def picture(w, h, mode):
            p = Image.new("RGB", (w, h), tuple(random.randrange(256) for _ in range(3))); g = ImageDraw.Draw(p)
            for _ in range(14):
                x, y, r = random.randrange(w), random.randrange(h), random.randrange(max(4, w // 12), max(5, w // 3)); g.ellipse((x - r, y - r, x + r, y + r), tuple(random.randrange(256) for _ in range(3)))
            return p.convert(mode)
        for w, h in ((600, 600), (300, 300), (1280, 1280), (640, 480), (333, 517), (256, 256), (512, 512), (100, 100)):
            for mode, how in (("RGB", dict(quality=85)), ("RGB", dict(quality=90, progressive=True)), ("RGB", dict(quality=60, subsampling=0)), ("RGB", dict(quality=75, subsampling=1, optimize=True)), ("L", dict(quality=80)), ("L", dict(quality=80, progressive=True)), ("RGB", dict(quality=80, restart_marker_blocks=7)), ("RGB", dict(quality=70, restart_marker_rows=1, progressive=True))):
                p, name = picture(w, h, mode), os.path.join(d, "p.jpg"); p.save(name, **how)
                n += 1
                if subprocess.call([exe, name, out]): print("not read:", w, h, mode, how); bad += 1; continue
                side = min(w, h); q = p.convert("RGB").crop(((w - side) // 2, (h - side) // 2, (w - side) // 2 + side, (h - side) // 2 + side)).resize((32, 32), Image.BOX)
                got = Image.frombytes("RGB", (32, 32), open(out, "rb").read(), "raw", "BGRX")
                off = sum(abs(a - b) for a, b in zip(got.tobytes(), q.tobytes())) / 3072
                if off > (26 if side < 256 else 12): print("not the same:", w, h, mode, how, round(off, 1)); bad += 1
        for how in (dict(quality=80), dict(quality=80, progressive=True), dict(quality=80, restart_marker_blocks=9)):
            picture(200, 200, "RGB").save(name, **how); n += 1
            r = subprocess.run([exe, name], capture_output=True, text=True); print("     ", r.stdout.strip())
            if r.returncode: print(r.stderr[:2000]); bad += 1
        for data in (b"", b"\xff\xd8", b"\x89PNG\r\n\x1a\n" + bytes(200), b"\xff\xd8\xff\xd9" + bytes(20), bytes(500)):
            open(name, "wb").write(data); n += 1; bad += subprocess.call([exe, name, out]) != 1
    print("cover_test: %d checks, %d failed" % (n, bad))
    return 1 if bad else 0
if __name__ == "__main__": sys.exit(main())
