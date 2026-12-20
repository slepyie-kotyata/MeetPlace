"""Check bundled Mach-O dependencies for the app's supported architectures."""

import re
import subprocess
import sys
from functools import cache
from pathlib import Path


DYLD_PATH_PREFIXES = ("@loader_path/", "@executable_path/")
DYLIB_LOAD_COMMANDS = {
    "LC_LOAD_DYLIB",
    "LC_LOAD_WEAK_DYLIB",
    "LC_REEXPORT_DYLIB",
    "LC_LOAD_UPWARD_DYLIB",
    "LC_LAZY_LOAD_DYLIB",
}


@cache
def architectures(binary):
    return set(subprocess.check_output(["lipo", "-archs", binary], text=True).split())


@cache
def load_paths(binary, arch):
    output = subprocess.check_output(["otool", "-arch", arch, "-l", binary], text=True)
    rpaths = []
    dependencies = []
    for block in re.split(r"(?m)^Load command \d+\n", output)[1:]:
        command = re.search(r"(?m)^\s*cmd (\S+)$", block)
        if command is None:
            continue
        if command[1] == "LC_RPATH":
            rpaths.append(re.search(r"(?m)^\s*path (.+) \(offset \d+\)$", block)[1])
        elif command[1] in DYLIB_LOAD_COMMANDS:
            dependencies.append(re.search(r"(?m)^\s*name (.+) \(offset \d+\)$", block)[1])
    return rpaths, dependencies


def expand(path, binary, executable):
    if path.startswith("@loader_path/"):
        return binary.parent / path.removeprefix("@loader_path/")
    if path.startswith("@executable_path/"):
        return executable.parent / path.removeprefix("@executable_path/")
    return Path(path)


def is_bundled_rpath(path, binary, executable, bundle):
    return path.startswith(DYLD_PATH_PREFIXES) and expand(path, binary, executable).resolve().is_relative_to(bundle)


def check(bundle, executable, strip_external_rpaths):
    executable_arches = architectures(executable)
    for binary in sorted((bundle / "Contents").rglob("*")):
        if binary.is_symlink() or not binary.is_file():
            continue
        kind = subprocess.check_output(["file", "-b", binary], text=True)
        if not kind.startswith("Mach-O"):
            continue
        binary_arches = architectures(binary)
        if strip_external_rpaths:
            # macdeployqt can leave unused SDK-relative paths in copied plugins.
            external = {
                path for arch in binary_arches for path in load_paths(binary, arch)[0]
                if not is_bundled_rpath(path, binary, executable, bundle)
            }
            if external:
                arguments = [argument for path in sorted(external) for argument in ("-delete_rpath", path)]
                subprocess.run(["install_name_tool", *arguments, binary], check=True)
                load_paths.cache_clear()

        # Qt ships universal plugins even when the application is arm64-only.
        for arch in sorted(binary_arches & executable_arches):
            rpaths, dependencies = load_paths(binary, arch)
            for path in rpaths:
                if not is_bundled_rpath(path, binary, executable, bundle):
                    raise SystemExit(f"{binary} ({arch}): non-portable LC_RPATH {path}")
            directories = [expand(path, binary, executable) for path in rpaths]
            if binary != executable:
                main_rpaths, _ = load_paths(executable, arch)
                directories.extend(
                    expand(path, executable, executable) for path in main_rpaths
                    if is_bundled_rpath(path, executable, executable, bundle)
                )
            for dependency in dependencies:
                if dependency.startswith(("/usr/lib/", "/System/Library/")):
                    continue
                if dependency.startswith("@rpath/"):
                    relative = dependency.removeprefix("@rpath/")
                    candidates = [directory / relative for directory in directories]
                elif dependency.startswith(DYLD_PATH_PREFIXES):
                    candidates = [expand(dependency, binary, executable)]
                else:
                    candidates = []
                for candidate in candidates:
                    resolved = candidate.resolve()
                    if resolved.is_relative_to(bundle) and resolved.is_file() and arch in architectures(resolved):
                        break
                else:
                    raise SystemExit(f"{binary} ({arch}): no bundled dependency for {dependency}")


if __name__ == "__main__":
    app = Path(sys.argv[1]).resolve(strict=True)
    check(app, app / "Contents/MacOS/appMeetPlace", "--strip-external-rpaths" in sys.argv[2:])
