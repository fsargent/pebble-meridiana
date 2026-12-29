"""Build and verify the downloadable PBW without the local webpack source map."""
import json
from pathlib import Path
import subprocess
import zipfile

root = Path(__file__).resolve().parents[1]
package = json.loads((root / "package.json").read_text())
app = package["pebble"]
subprocess.run(["npm", "test"], cwd=root, check=True)
subprocess.run(["pebble", "build"], cwd=root, check=True)
out = root / "release"
out.mkdir(exist_ok=True)
dest = out / "meridiana.pbw"
temp = dest.with_suffix(".tmp")
bundle = root / "build" / (root.name + ".pbw")

with zipfile.ZipFile(bundle) as source, zipfile.ZipFile(temp, "w") as release:
    for item in source.infolist():
        if item.filename.endswith(".map"):
            continue
        data = source.read(item)
        if item.filename == "pebble-js-app.js":
            data = data.rstrip().removesuffix(b"//# sourceMappingURL=pebble-js-app.js.map")
            item.compress_type = zipfile.ZIP_DEFLATED
        release.writestr(item, data)

with zipfile.ZipFile(temp) as pbw:
    info = json.loads(pbw.read("appinfo.json"))
    if pbw.testzip() or not info["watchapp"]["watchface"]:
        raise ValueError("Invalid watch face")
    if info["uuid"] != app["uuid"] or info["versionLabel"] != package["version"]:
        raise ValueError("Manifest mismatch. Rebuild from a clean checkout.")
    for platform in app["targetPlatforms"]:
        for name in ("pebble-app.bin", "app_resources.pbpack", "manifest.json"):
            if not pbw.read(f"{platform}/{name}"):
                raise ValueError(f"Missing {platform}/{name}")
    js = pbw.read("pebble-js-app.js")
    if not js or b"sourceMappingURL=" in js or bytes(str(Path.home()), "utf8") in js:
        raise ValueError("Invalid companion bundle")

temp.replace(dest)
print(f"{dest} ({dest.stat().st_size:,} bytes)")
