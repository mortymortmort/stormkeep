"""tests/keep.py - builds tests/keep_test.c for the PC with zig and runs it: "Keep the map on"; and two more, see below."""
import os, subprocess, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
inc = ["-I" + os.path.join(ROOT, *p) for p in (("tests", "host30", "posix"), ("tests", "host30"), ("resize",), ("view",))]
os.makedirs(os.path.join(ROOT, "build"), exist_ok=True)
sys.path[:0] = [ROOT, os.path.join(ROOT, "ihu")]
import manifest
STABLE = ["-DSTABLE"] if manifest.read_conf(os.path.join(ROOT, "app.conf")).get("Stable") == "1" else []
text = open(os.path.join(ROOT, "view", "carplay.c"), encoding="utf-8").read()      # sizes_test.c: carplay.c's own lines about the sizes, against a stand-in for DiPO.exe
open(os.path.join(ROOT, "build", "sizes.inc"), "w", encoding="utf-8").write(text[text.index("static const u32 unit_size[6]"):text.index("/* ---- the unit's player: its decoder")])
inc.append("-I" + os.path.join(ROOT, "build"))
bad = 0
for test in ("keep_test", "made_test", "boot_test", "player_test", "choices_test", "smooth_test", "sizes_test", "report_test", "curve_test") + (() if os.name == "nt" else ("third_test", "door_test", "sound_test", "soak_test", "speed_test")):      # made_test.c: pictures of our own between those of the iPhone; third_test.c: the third picture on the driver display
    exe = os.path.join(ROOT, "build", test + (".exe" if os.name == "nt" else ""))
    subprocess.check_call([sys.executable, "-m", "ziglang", "cc", "-O2" if test in ("speed_test", "curve_test") else "-O1", *(["-I" + os.path.join(ROOT, "tests", "boot")] if test == "boot_test" else []), "-fno-sanitize=undefined", "-std=gnu11", *(STABLE if test != "boot_test" else []), "-D_GNU_SOURCE", '-DAPP_VERSION="test"', "-w", "-Wno-incompatible-function-pointer-types", "-Wno-int-conversion", *inc, "-o", exe, os.path.join(ROOT, "tests", test + ".c"), *([os.path.join(ROOT, "view", "cover.c")] if test == "player_test" else []), "-lm", *(["-no-pie", "-fno-pie", "-lpthread"] if test == "sound_test" else [])])
    bad |= subprocess.call([exe], cwd=ROOT)
bad |= subprocess.call([sys.executable, os.path.join(ROOT, "tests", "cover_test.py")])      # the small picture of a song's cover
sys.exit(bad)
