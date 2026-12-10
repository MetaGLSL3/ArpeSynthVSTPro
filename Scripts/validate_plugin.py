import argparse
import pathlib
import subprocess
import sys
import urllib.request
import zipfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
TOOLS = ROOT / "build" / "tools"
PLUGIN = ROOT / "build" / "release" / "ArpeSynthVSTPro_artefacts" / "Release" / "VST3" / "ArpeSynthVST Pro.vst3"
PLUGINVAL_VERSION = "1.0.4"
PLUGINVAL_URL = f"https://github.com/Tracktion/pluginval/releases/download/v{PLUGINVAL_VERSION}/pluginval_Windows.zip"
STRICTNESS = 10


def run(command):
    print(" ".join(str(part) for part in command), flush=True)
    return subprocess.run([str(part) for part in command], check=False).returncode


def build_validator(sdk):
    build = TOOLS / "validator"
    configure = ["cmake", "-S", sdk, "-B", build, "-A", "x64", "-DSMTG_ENABLE_VST3_PLUGIN_EXAMPLES=OFF",
                 "-DSMTG_ENABLE_VST3_HOSTING_EXAMPLES=ON", "-DSMTG_ENABLE_VSTGUI_SUPPORT=OFF",
                 "-DSMTG_CREATE_PLUGIN_LINK=OFF"]
    if run(configure) or run(["cmake", "--build", build, "--config", "Release", "--target", "validator"]):
        raise SystemExit("the Steinberg validator could not be built")
    return build / "bin" / "Release" / "validator.exe"


def fetch_pluginval():
    folder = TOOLS / f"pluginval-{PLUGINVAL_VERSION}"
    executable = folder / "pluginval.exe"
    if not executable.exists():
        folder.mkdir(parents=True, exist_ok=True)
        archive = folder / "pluginval.zip"
        urllib.request.urlretrieve(PLUGINVAL_URL, archive)
        with zipfile.ZipFile(archive) as content:
            content.extract("pluginval.exe", folder)
    return executable


def main():
    options = argparse.ArgumentParser()
    options.add_argument("--vst3-sdk", type=pathlib.Path, required=True)
    options.add_argument("--plugin", type=pathlib.Path, default=PLUGIN)
    arguments = options.parse_args()
    if not arguments.plugin.exists():
        raise SystemExit(f"plug-in not found: {arguments.plugin}")
    validator = build_validator(arguments.vst3_sdk)
    pluginval = fetch_pluginval()
    results = {
        "validator": run([validator, arguments.plugin]),
        "pluginval": run([pluginval, "--strictness-level", STRICTNESS, "--validate", arguments.plugin]),
    }
    for name, code in results.items():
        print(f"{name}: {'passed' if code == 0 else f'failed ({code})'}")
    return 1 if any(results.values()) else 0


if __name__ == "__main__":
    sys.exit(main())
