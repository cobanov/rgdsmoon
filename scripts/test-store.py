"""Exercise an ARM64 release with the BananaOS Store CLI in a temporary root."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import zipfile


def test(device, work, cli, catalog, package, previous=None):
    app = next(a for a in json.loads(catalog.read_text())["apps"] if a["id"] == "rgdsmoon")
    assert app["release"]["github"] == "cobanov/rgdsmoon"
    assert device in app["devices"]
    with zipfile.ZipFile(package) as z:
        version = z.read("rgdsmoon/VERSION").decode().strip()
        icon = z.read("rgdsmoon/assets/icon.png")
        assert icon == (Path(__file__).resolve().parents[1] / "assets/icon.png").read_bytes()
        assert z.testzip() is None
        assert not any(n.startswith("rgdsmoon/data/") for n in z.namelist())
        assert all(Path(n).parts[0]=="rgdsmoon" and ".." not in Path(n).parts for n in z.namelist())
        assert all("rgdsmoon/licenses/"+n in z.namelist() for n in ("enet","opus","uuid","ffmpeg","moonlight-common-c"))
        assert not any(n.endswith((".pem", ".pub", ".p12", ".dat")) for n in z.namelist())
        header = z.read("rgdsmoon/moon")[:20]
        assert header[:5] == b"\x7fELF\x02" and header[18:20] == b"\xb7\x00"
    assert package.name == app["release"]["asset"].format(version=version)
    root = work / "root"
    (root / "etc/banana").mkdir(parents=True)
    (root / "etc/banana/version").write_text("0.8.0\n")
    store = root / "data/store"
    tiles = store / "tiles"
    tiles.mkdir(parents=True)
    (work / "catalog.json").write_text(json.dumps({"schema": 1, "apps": [app]}))
    shutil.copytree(catalog.parent / "apps/rgdsmoon", work / "apps/rgdsmoon")
    env = {k: v for k, v in os.environ.items() if not k.startswith("RNDS_STORE_")}
    env.update(RNDS_STORE_ROOT=str(root), RNDS_STORE_PLATFORM="banana", RNDS_STORE_DEVICE=device,
               RNDS_STORE_CATALOG=str(work / "catalog.json"),
               RNDS_STORE_DOWNLOAD=work.as_uri() + "/{tag}/{asset}",
               RNDS_STORE_API=work.as_uri() + "/{repo}.json")
    (work / "cobanov").mkdir()

    def offer(source):
        with zipfile.ZipFile(source) as z:
            tag = z.read("rgdsmoon/VERSION").decode().strip()
        release = work / ("v" + tag)
        release.mkdir(exist_ok=True)
        target = release / source.name
        shutil.copyfile(source, target)
        asset = {"name": source.name, "size": target.stat().st_size,
                 "digest": "sha256:" + hashlib.sha256(target.read_bytes()).hexdigest()}
        (work / "cobanov/rgdsmoon.json").write_text(json.dumps([{"tag_name": release.name, "assets": [asset]}]))
        return tag, target

    initial, archive = offer(previous or package)

    def run(*args, success=True):
        result = subprocess.run([sys.executable, str(cli), *args], env=env, text=True,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        if success and (result.returncode or "FAIL " in result.stdout):
            raise RuntimeError(result.stdout)
        return result.stdout

    assert "OK" in run("refresh")
    for name in ("icon.raw", "shot.raw"):
        assert (store / "data/media/rgdsmoon" / name).stat().st_size > 12
    assert "DONE " + initial in run("install", "rgdsmoon")
    appdir = store / "apps/rgdsmoon"
    entry = tiles / "Moonlight.sh"
    assert str(appdir / "launch.sh") in entry.read_text()

    def check_icon():
        assert (tiles / "images/rgdsmoon-icon.png").read_bytes() == icon
        assert "./images/rgdsmoon-icon.png" in (tiles / "gamelist.xml").read_text()

    check_icon()
    for name in ("launch.sh", "moon"):
        assert os.access(appdir / name, os.X_OK)
    identity = appdir / "data/key.pem"
    identity.parent.mkdir(exist_ok=True)
    identity.write_text("test key\n")
    profiles = identity.parent / "computers.conf"
    profiles.write_text("fixture with preferences and history")
    if previous:
        _, archive = offer(package)
        assert "OK" in run("refresh")
    else:
        initial = "0.0.0"
        (appdir / "VERSION").write_text(initial + "\n")
    archive.write_bytes(b"damaged download")
    assert "Download damaged" in run("install", "rgdsmoon", success=False)
    assert (appdir / "VERSION").read_text().strip() == initial
    shutil.copyfile(package, archive)
    assert "DONE " + version in run("install", "rgdsmoon")
    check_icon()
    assert profiles.read_text() == "fixture with preferences and history"
    assert identity.read_text() == "test key\n"
    assert (appdir / "VERSION").read_text().strip() == version
    assert "DONE" in run("remove", "rgdsmoon")
    assert not entry.exists() and not (appdir / "moon").exists()
    assert profiles.read_text() == "fixture with preferences and history"
    assert identity.read_text() == "test key\n"
    assert "DONE " + version in run("install", "rgdsmoon")
    check_icon()
    assert profiles.read_text() == "fixture with preferences and history"
    assert identity.read_text() == "test key\n"
    if previous:
        saved = profiles.read_bytes()
        assert "DONE" in run("remove", "rgdsmoon")
        offer(previous)
        assert "OK" in run("refresh")
        assert "DONE " + initial in run("install", "rgdsmoon")
        assert (appdir / "VERSION").read_text().strip() == initial
        assert profiles.read_bytes() == saved and identity.read_text() == "test key\n"
        print(device, "passed rollback to", initial)
    print(device, "passed install, media, checksum rejection, upgrade, removal, reinstall and settings retention")


if __name__ == "__main__":
    if len(sys.argv) not in (4, 5) or not __debug__:
        sys.exit("python3 scripts/test-store.py <rocknixds-store> <catalog.json> <release.zip> [previous.zip]")
    for model in ("rgds", "rgds-plus"):
        with tempfile.TemporaryDirectory() as tmp:
            test(model, Path(tmp).resolve(), *(Path(arg).resolve() for arg in sys.argv[1:]))
