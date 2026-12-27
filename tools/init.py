#!/usr/bin/env python3
"""Turn a fresh copy of the template into the decompilation of one game. Run once, by `make init`.

    tools/init.py EXE NAME [--title TITLE] [--compiler COMPILER]

EXE is the original program, as Visual C++ 2005 or 2003 made it. NAME is a short name for the project, such as LIJ1. This

    - reads from it which compiler made it, and downloads that one where it is missing. COMPILER, a name in
      tools/decomp-tools/vc8/compilers.py, says it instead
    - copies the exe into res/orig/, which Git ignores
    - reads from it what the tools have to know (config/game.json; tools/settings.py says what that is)
    - finds its functions, and names those of the C runtime and the DirectX SDK, by comparing with the libraries
    - writes the hashes that CI checks matches with, the list of source files the exe names, matching.json and the README
    - deletes the sample game, itself, and the rest of what only the template needs

Nothing it writes for Git holds code or data of the game: addresses, lengths, hashes, and the names of libraries' functions,
of imports and of source files.
"""
import argparse
import bisect
import hashlib
import json
import re
import shutil
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools/decomp-tools")]
try:
    import pefile  # noqa: E402
except ModuleNotFoundError:
    sys.exit("init: run `make setup` first, then `. .venv/bin/activate` in this shell")
from vc8 import compilers  # noqa: E402

GAME = ROOT / "config/game.json"
SYMBOLS = ROOT / "config/symbols.csv"
FUNCTIONS = ROOT / "config/functions.tsv"
LINKMAP = ROOT / "docs/mapping/linkmap.md"
README = ROOT / "tools/init-readme.md"
STARTS = ROOT / "config/starts.txt"
STARTS_HEAD = """# Function starts nothing in the exe points at, and the few it gets wrong. One
# per line; tools/decomp.py retail reads them. `-0x...` is not a start.
"""
# the sample game, which the template is about until then
SAMPLE = ("src/hello", "docs/sample.md", "res/orig/hello.exe", "matching.json", "config/sizes.tsv",
          "docs/mapping/linkmap.md", ".github/workflows/template.yml")
# what the compiler calls by itself
HELPERS = ("__ftol2_sse", "__ftol2", "@__security_check_cookie@4", "_memset", "_memcpy", "__allshl", "__allshr", "__aullshr",
           "__allmul", "__alldiv", "__aulldiv", "__allrem", "__aullrem", "__alldvrm", "__aulldvrm", "__chkstk")
LINKER_71 = 0x5A   # what the Rich header calls the linker of Visual C++ 2003
SP1_71 = 6030      # and the build number of its service pack 1
SOURCE = re.compile(rb"[a-zA-Z]:\\[^\x00-\x1f\"*<>?|]{3,200}?\.(?:cpp|c|h|inl)\0", re.I)
CLUSTER = 0x4000   # library functions this close belong to one block of libraries
BLOCK = 100        # library functions that make a block: then all of it is the libraries'


def fail(why):
    sys.exit(f"init: {why}")


def git(*args):
    return subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True).stdout.strip()


# --- what the headers say ---------------------------------------------------------

def check(pe):
    """Stop at a program that these tools can do nothing with."""
    header = pe.OPTIONAL_HEADER
    if pe.FILE_HEADER.Machine != 0x14C:
        fail("the exe is not a 32-bit x86 program")
    if (header.MajorLinkerVersion, header.MinorLinkerVersion) not in ((8, 0), (7, 10)):
        fail(f"the exe was linked by version {header.MajorLinkerVersion}.{header.MinorLinkerVersion} of Microsoft's linker. "
             "This template is for Visual C++ 2005, version 8.0, and Visual C++ 2003, version 7.10")
    if header.ImageBase != 0x400000:
        fail(f"the exe is linked for {header.ImageBase:#x}; the tools expect 0x400000")
    names = [section.Name.rstrip(b"\0").decode(errors="replace") for section in pe.sections]
    entry = pe.get_section_by_rva(header.AddressOfEntryPoint)
    if ".text" not in names or not entry or entry.Name.rstrip(b"\0") != b".text":
        fail(f"the program starts outside .text (sections: {' '.join(names)}): it is packed or wrapped by a copy protection. "
             "Its code can't be read; use a release without one")


def compiler_of(pe):
    """The name in tools/decomp-tools/vc8/compilers.py of what built the exe."""
    if pe.OPTIONAL_HEADER.MajorLinkerVersion == 8:
        return "vc8-sp1"
    values = (pe.parse_rich_header() or {}).get("values", [])
    builds = {number >> 16: number & 0xFFFF for number in values[::2]}
    if LINKER_71 not in builds:
        print("init: the exe doesn't say whether Visual C++ 2003 had its service pack 1; taking the one without. "
              "COMPILER=vc71-sp1 is the other")
    return "vc71-sp1" if builds.get(LINKER_71) == SP1_71 else "vc71"


def section(pe, name):
    """(address, bytes) of a section."""
    found = next(s for s in pe.sections if s.Name.rstrip(b"\0") == name)
    return pe.OPTIONAL_HEADER.ImageBase + found.VirtualAddress, found.get_data()[:found.Misc_VirtualSize]


def thunk_table(start, code):
    """(first, behind the last) of the jumps that /INCREMENTAL puts at the start of .text, or (0, 0)."""
    at = len(code) - len(code.lstrip(b"\xcc"))
    first = at
    while code[at:at + 1] == b"\xe9" and 0 <= at + 5 + struct.unpack_from("<i", code, at + 1)[0] < len(code):
        at += 5
    return (start + first, start + at) if at - first >= 50 else (0, 0)


def source_folder(pe):
    """The folder that most __FILE__ strings start with, or ""."""
    paths = [m[0][:-1].decode() for s in pe.sections if s.Name.rstrip(b"\0") in (b".rdata", b".data") for m in SOURCE.finditer(s.get_data())]
    paths = [path for path in paths if "microsoft visual studio" not in path.lower() and "\\vctools\\" not in path.lower()]
    if len(paths) < 2:
        return ""
    drives = {}
    for path in paths:
        drives.setdefault(path[0].lower(), []).append(path)
    most = max(drives.values(), key=len)
    parts = [path.lower().split("\\")[:-1] for path in most]
    # as deep as four of five paths agree
    depth = 0
    while True:
        here = {}
        for part in parts:
            if len(part) > depth:
                here.setdefault(tuple(part[:depth + 1]), []).append(part)
        best = max(here.values(), key=len, default=[])
        if len(best) < 0.8 * len(most):
            break
        parts, depth = best, depth + 1
    if not depth:
        return ""
    example = next(path for path in most if path.lower().split("\\")[:depth] == parts[0][:depth])
    return "\\".join(example.split("\\")[:depth]) + "\\"


def libraries_with(toolchain, compiler):
    """The names of the import libraries that the toolchain has."""
    folders = (toolchain / compiler.folder / "lib", toolchain / compiler.sdk / "Lib", toolchain / "dxsdk/Lib/x86")
    return {path.stem.lower() for folder in folders if folder.is_dir() for path in folder.iterdir() if path.suffix.lower() == ".lib"}


def import_definitions(pe, toolchain, compiler):
    """Write a .def file for each imported DLL that the toolchain has no library for; their paths. A DLL made with
    `extern "C" __stdcall` and no .def file of its own exports `_Name@4`: then the linker looks for both spellings."""
    known, out = libraries_with(toolchain, compiler), []
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
    for entry in getattr(pe, "DIRECTORY_ENTRY_IMPORT", ()):
        dll = entry.dll.decode()
        stem = dll.rpartition(".")[0].lower()
        if stem in known or re.sub(r"_\d+$", "", stem) in known or stem.startswith(("msvcr", "msvcp")):
            continue
        names = [(i.name.decode(), i.hint) for i in entry.imports if i.name]
        if not names:
            print(f"init: {dll} is imported by number only: `make link` will miss it")
            continue
        path = ROOT / f"tools/imports/{stem}.def"
        path.parent.mkdir(exist_ok=True)
        lines = ["; What the original imports from this DLL. The numbers are the import hints.", f"LIBRARY {dll}", "EXPORTS"]
        for name, hint in names:
            lines.append(f"    {name} @{hint}" if hint else f"    {name}")
            if re.fullmatch(r"_\w+@\d+", name):
                lines.append(f"    {name[1:]} == {name}")
        path.write_text("\n".join(lines) + "\n")
        out.append(path.relative_to(ROOT).as_posix())
    return out


# --- the code ----------------------------------------------------------------------

def library_functions(pe, thunks, start, code):
    """{address: (size, name)} of the C runtime's and the DirectX SDK's functions in the exe."""
    import decomp  # noqa: F401  (tells the shared tools which game this is)
    from annotated import libmatch
    from compare import libmatch as search
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
    imports = {i.address: i.name.decode() for entry in getattr(pe, "DIRECTORY_ENTRY_IMPORT", ()) for i in entry.imports if i.name}
    taken = [thunks] if thunks[0] else []
    library = search.scan(libmatch.members(libmatch.libraries()), code, start)
    return {address: (f["size"], f["symbol"]) for address, f in libmatch.identify(library, taken, imports).items()}


def game_ranges(start, end, thunks, library):
    """The code without the thunks and the blocks of libraries. A lone library function between the game's own doesn't
    cut: it is left out by its name."""
    blocks = []
    for address, (size, _) in sorted(library.items()):
        if blocks and address - blocks[-1][1] < CLUSTER:
            blocks[-1][1:] = [address + size, blocks[-1][2] + 1]
        else:
            blocks.append([address, address + size, 1])
    out, at = [], thunks[1] or start
    for first, last, count in blocks:
        if count >= BLOCK:
            if first > at:
                out.append((at, first))
            at = last
    if at < end:
        out.append((at, end))
    return out


def functions(pe, library, ranges, thunks):
    """{address: (size, name)} of every function that the exe shows without a disassembler's analysis: what is called,
    pointed at, or stands behind padding, with the first end that its code allows."""
    from annotated import hashes
    base = pe.OPTIONAL_HEADER.ImageBase
    _, signals, end = hashes.starts(pe, base)
    cut = sorted(signals["call"] | signals["ilt"] | signals["post-int3"] | set(library))

    def region(address):
        """(the bytes from there to the next sure start, its instructions, whether it goes on)"""
        i = bisect.bisect_right(cut, address)
        stop = cut[i] if i < len(cut) else end
        code = pe.get_data(address - base, min(stop - address, hashes.MAXLEN))
        return code, hashes.decode(code, address), stop - address > hashes.MAXLEN

    regions = {address: region(address) for address in cut if any(lo <= address < hi for lo, hi in ranges)}
    # Code or a switch table behind a `ret` in the middle of a function looks like a start when it happens to be aligned.
    # A conditional jump to it, or a read from it, says that it is none: neither leaves the function.
    inside = set()
    for address, (code, instructions, _) in regions.items():
        targets = {i.short or i.imm and i.imm[1] for i in instructions if i.branch and i.mnem not in ("jmp", "call")}
        targets |= {i.disp[1] for i in instructions if i.disp}
        inside.update(t for t in targets if t and address < t < address + len(code))
    every = set().union(*signals.values()) - (inside - set(cut)) | set(library)
    out, behind = dict(library), 0
    known = sorted((address, address + size) for address, (size, _) in library.items())
    for address in sorted(every):
        if not any(lo <= address < hi for lo, hi in ranges) or thunks[0] <= address < thunks[1]:
            continue
        i = bisect.bisect_right(known, (address, 1 << 32)) - 1
        if i >= 0 and address < known[i][1]:
            behind = max(behind, known[i][1])
            continue
        if address < behind:
            continue  # inside the one before it: a label, or a number that looks like an address
        code, instructions, capped = regions.get(address) or region(address)
        if not code.strip(b"\xcc\x90\0"):
            continue
        sizes = hashes.ends(code, instructions, address, every, None, capped)
        if sizes:
            out[address] = (min(sizes), f"FUN_{address:08x}")
            behind = address + min(sizes)
    return out


# --- files --------------------------------------------------------------------------

def tool(*args, out=None):
    """Run one of the repository's own commands."""
    done = subprocess.run([sys.executable, *args], cwd=ROOT, stdout=subprocess.PIPE, text=True)
    if done.returncode:
        fail(f"{' '.join(args)} failed; `git status` shows what is already written\n{done.stdout[-3000:]}")
    if out:
        out.write_text(done.stdout)
    elif done.stdout:
        print(done.stdout.strip())


def repository():
    """owner/name of the GitHub repository that this is a clone of, or ""."""
    found = re.search(r"github\.com[:/]([\w.-]+/[\w.-]+?)(?:\.git)?/?$", git("remote", "get-url", "origin"))
    return found[1] if found else ""


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("exe", type=Path)
    parser.add_argument("name")
    parser.add_argument("--title", default="")
    parser.add_argument("--compiler", choices=compilers.COMPILERS)
    args = parser.parse_args()
    if not re.fullmatch(r"[A-Za-z]\w*", args.name):
        fail("NAME may only have letters, digits and _, and starts with a letter")
    if not args.exe.is_file():
        fail(f"there is no {args.exe}")
    if not re.fullmatch(r"[\w.-]+", args.exe.name):
        fail(f"copy the exe to a name without spaces first: {args.exe.name}")
    toolchain = ROOT / "build/tools"
    if not (toolchain / "bin/wibo").is_file():
        fail("the tools are missing: run make setup")
    data = args.exe.read_bytes()
    try:
        pe = pefile.PE(data=data, fast_load=True)
    except pefile.PEFormatError as error:
        fail(f"{args.exe} is no Windows program: {error}")
    check(pe)
    built_with = args.compiler or compiler_of(pe)
    compiler = compilers.get(built_with)
    print(f"init: {'using' if args.compiler else 'the exe was built with'} {compiler.title}")
    if subprocess.run([sys.executable, "tools/decomp-tools/vc8/setup.py", str(toolchain), compiler.folder], cwd=ROOT).returncode:
        fail("the compiler could not be downloaded")
    subprocess.run([sys.executable, "tools/decomp-tools/vc8/casefold.py", str(toolchain), "src"], cwd=ROOT, check=True)

    for name in SAMPLE:
        if (ROOT / name).is_dir():
            shutil.rmtree(ROOT / name)
        elif (ROOT / name).resolve() != args.exe.resolve():
            (ROOT / name).unlink(missing_ok=True)
    target = ROOT / "res/orig" / args.exe.name
    target.parent.mkdir(parents=True, exist_ok=True)
    if not target.exists() or not target.samefile(args.exe):
        shutil.copyfile(args.exe, target)
    (ROOT / "config/checksum.sha1").write_text(f"{hashlib.sha1(data).hexdigest()}  res/orig/{target.name}\n")

    start, code = section(pe, b".text")
    end = start + len(code)
    thunks = thunk_table(start, code)
    first_data = min(pe.OPTIONAL_HEADER.ImageBase + s.VirtualAddress for s in pe.sections
                     if pe.OPTIONAL_HEADER.ImageBase + s.VirtualAddress >= end)
    imports = import_definitions(pe, toolchain, compiler)
    dynamic = any(entry.dll.lower() in (b"msvcr80.dll", b"msvcr71.dll") for entry in getattr(pe, "DIRECTORY_ENTRY_IMPORT", ()))
    title = args.title or args.name
    game = {"name": args.name, "title": title, "exe": target.name, "repository": repository(), "compiler": built_with,
            "code": [[f"{thunks[1] or start:#010x}", f"{end:#010x}"]], "thunks": [f"{a:#010x}" for a in thunks],
            "data": f"{first_data:#010x}", "built_at": source_folder(pe), "crt": "/MD" if dynamic else "/MT",
            "subsystem": "console" if pe.OPTIONAL_HEADER.Subsystem == 3 else "windows",
            "helpers": {}, "imports": imports}

    def save():
        GAME.write_text(json.dumps(game, indent=2) + "\n")

    save()  # the tools read it from here on
    FUNCTIONS.write_text("")
    STARTS.write_text(STARTS_HEAD)
    SYMBOLS.write_text("address,symbol,size,ctype,unit\n")
    print("init: looking for the functions of the C runtime and the DirectX SDK")
    library = library_functions(pe, thunks, start, code)
    ranges = game_ranges(start, end, thunks, library)
    found = functions(pe, library, ranges, thunks)
    ranges = [(first, last) for first, last in ranges if any(first <= a < last and a not in library for a in found)]
    game["code"] = [[f"{first:#010x}", f"{last:#010x}"] for first, last in ranges]
    names = {name: address for address, (_, name) in library.items()}
    game["helpers"] = {f"{names[name]:#010x}": name for name in HELPERS if name in names}
    save()
    inside = {address: row for address, row in found.items() if any(first <= address < last for first, last in ranges)}
    FUNCTIONS.write_text(f"# addr\tsize\tname  (code of res/orig/{target.name}: make init found it; after make ghidra-import, "
                         "make refresh writes what ghidra found)\n"
                         + "".join(f"{address:08x}\t{size}\t{name}\n" for address, (size, name) in sorted(inside.items())))
    # the libraries' code is not aligned: say where it cuts the game's last function off
    STARTS.write_text(STARTS_HEAD + "".join(f"0x{last:08x}  # where the libraries start\n" for _, last in ranges if last in library and last % 16))
    # a call to one of these is then checked like one to the game's own functions
    once = {}
    for address, (_, name) in library.items():
        once.setdefault(name, []).append(address)
    SYMBOLS.write_text("address,symbol,size,ctype,unit\n" + "".join(
        f"0x{address:08x},{name},{size},,\n" for address, (size, name) in sorted(library.items())
        if len(once[name]) == 1 and "," not in name and '"' not in name and ":" not in name))
    print(f"init: {len(inside) - sum(address in library for address in inside)} functions of the game, {len(library)} of libraries")

    text = README.read_text()
    for key in ("name", "title", "exe"):
        text = text.replace(f"@{key.upper()}@", game[key])
    text = text.replace("@COMPILER@", compiler.title)
    text = text.replace("@REPOSITORY@", game["repository"] or f"OWNER/{args.name.lower()}")
    text = text.replace("@FOLDER@", (game["repository"] or args.name.lower()).rpartition("/")[2])
    (ROOT / "README.md").write_text(text)
    (ROOT / "res/README.md").write_text(f"""# Game files

Put your own copy of the original here. Git ignores everything in this folder except this page.

| File | Bytes | SHA-1 |
|---|---:|---|
| `res/orig/{target.name}` | {len(data):,} | `{hashlib.sha1(data).hexdigest()}` |

`make verify` compares it with [config/checksum.sha1](../config/checksum.sha1).
""")
    print("init: writing the hashes and the lists that come from the exe")
    LINKMAP.parent.mkdir(parents=True, exist_ok=True)
    tool("tools/decomp.py", "retail")
    tool("tools/decomp.py", "linkmap", out=LINKMAP)
    tool("tools/decomp.py", "results")
    tool("tools/progress.py", "--readme")
    README.unlink()
    Path(__file__).unlink()
    print(f"""
init: done. {args.name} is set up. Look at `git status`, then commit it all:

    git add -A && git commit -m "Set up {args.name}"

How to write the first function: docs/workflow.md#the-first-functions""")


if __name__ == "__main__":
    main()
