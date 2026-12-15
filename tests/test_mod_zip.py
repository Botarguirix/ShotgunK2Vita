"""Host test for drop-in mod zips: layouts, zip-slip, kept duplicates."""
import os, subprocess, sys, tempfile, zipfile

def run(probe, root):
    return subprocess.run([probe, root], capture_output=True, text=True, timeout=60).stdout

def main(probe):
    with tempfile.TemporaryDirectory() as root:
        zin = os.path.join(root, "mods_in"); os.makedirs(zin)
        info = 'name="alpha mod"\nid=1\n'
        with zipfile.ZipFile(os.path.join(zin, "folder.zip"), "w") as z:
            z.writestr("12345/info.lua", info); z.writestr("12345/script.lua", "x=1")
            z.writestr("__MACOSX/._junk", "j")
        with zipfile.ZipFile(os.path.join(zin, "flat.zip"), "w") as z:
            z.writestr("info.lua", 'name="beta mod"\n'); z.writestr("modes/m.lua", "x=1")
        with zipfile.ZipFile(os.path.join(zin, "evil.zip"), "w") as z:
            z.writestr("../../escape.txt", "bad")
        with zipfile.ZipFile(os.path.join(zin, "empty.zip"), "w") as z:
            z.writestr("777/info.lua", 'name="empty mod"\n')
        open(os.path.join(zin, "broken.zip"), "wb").write(b"not a zip")
        out = run(probe, root); print(out)
        assert "MOD_ZIP installed=2" in out, out
        m = os.path.join(root, "mods")
        assert os.path.isfile(os.path.join(m, "12345", "script.lua"))
        assert os.path.isfile(os.path.join(m, "flat", "info.lua"))
        assert os.path.isfile(os.path.join(m, "flat", "modes", "m.lua"))
        assert not os.path.exists(os.path.join(root, "escape.txt"))
        assert not os.path.exists(os.path.join(m, "__MACOSX"))
        done = os.listdir(os.path.join(zin, "done")); assert sorted(done) == ["flat.zip", "folder.zip"], done
        assert not os.path.exists(os.path.join(m, "777")) and "steam_mod_zip_empty" in out
        assert os.path.exists(os.path.join(zin, "evil.zip")) and os.path.exists(os.path.join(zin, "broken.zip"))
        # a second copy of an installed mod is kept, not overwritten
        open(os.path.join(m, "12345", "script.lua"), "w").write("mine")
        with zipfile.ZipFile(os.path.join(zin, "again.zip"), "w") as z:
            z.writestr("12345/script.lua", "new")
        os.makedirs(os.path.join(m, "hand")); open(os.path.join(m, "hand", "info.lua"), "w").write('name="hand"')
        os.makedirs(os.path.join(m, "handok", "modes")); open(os.path.join(m, "handok", "info.lua"), "w").write('name="handok"')
        out = run(probe, root)
        assert os.path.isdir(os.path.join(zin, "rejected", "hand")) and not os.path.exists(os.path.join(m, "hand")), out
        assert os.path.isdir(os.path.join(m, "handok")), out
        assert "kept" in out and open(os.path.join(m, "12345", "script.lua")).read() == "mine", out
    print("PASS mod zip")

if __name__=="__main__":
    main(sys.argv[1])
