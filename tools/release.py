"""Build and verify the downloadable PBW without the local webpack source map."""
import json
from pathlib import Path
import shutil
import subprocess
import zipfile

def find_pebble():
    return [shutil.which("pebble")] if shutil.which("pebble") else ["uvx", "--offline", "--from", "pebble-tool", "pebble"]

def find_uglifyjs():
    for candidate in (
        shutil.which("uglifyjs"),
        Path.home() / ".local/share/pebble-sdk/SDKs/4.44/node_modules/.bin/uglifyjs",
        Path.home() / "Library/Application Support/Pebble SDK/SDKs/4.44/node_modules/.bin/uglifyjs",
    ):
        if candidate and Path(candidate).is_file():
            return str(candidate)
    return None

def minify_js(data):
    tool = find_uglifyjs()
    if not tool:
        return data
    res = subprocess.run([tool, "-c", "-m"], input=data, capture_output=True)
    return res.stdout if res.returncode == 0 and res.stdout else data

root = Path(__file__).resolve().parents[1]
package = json.loads((root / "package.json").read_text())
app = package["pebble"]
subprocess.run(["npm", "test"], cwd=root, check=True)
subprocess.run([*find_pebble(), "build"], cwd=root, check=True)
out = root / "release"
out.mkdir(exist_ok=True)
dest = out / "meridiana.pbw"
temp = dest.with_suffix(".tmp")
bundle = root / "build" / (root.name + ".pbw")

with zipfile.ZipFile(bundle) as source, zipfile.ZipFile(temp, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as release:
    for item in source.infolist():
        if item.filename.endswith(".map"):
            continue
        data = source.read(item)
        if item.filename == "pebble-js-app.js":
            data = data.rstrip().removesuffix(b"//# sourceMappingURL=pebble-js-app.js.map")
            data = minify_js(data)
        item.compress_type = zipfile.ZIP_DEFLATED
        release.writestr(item, data, compresslevel=9)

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
