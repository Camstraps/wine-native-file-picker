#!/usr/bin/python3 -I
# SPDX-FileCopyrightText: 2026 Camstraps
# SPDX-License-Identifier: LGPL-2.1-or-later
"""Puts ~/.local/bin in the PATH of the desktop session, or takes it out again. Called by install.sh and uninstall.sh.

path-setup.py fix         show the change, ask, then write it          (install.sh --fix-path)
path-setup.py undo        show what it wrote before, ask, remove it    (install.sh --undo-path)
path-setup.py can-fix     exit status only: 0 if "fix" would propose a change, 2 if it was made but needs a new session
path-setup.py can-undo    exit status only: is there anything to undo?

The only change it knows is one small file of its own, for sessions where that was tested: see docs/ARCHITECTURE.md. It
never edits a file of the user, never runs their startup files, and never writes without a "y" typed in a terminal.
"""
import glob, hashlib, os, pwd, re, shutil, stat, sys

HOME = os.environ.get("HOME", "")
OURS = HOME + "/.local/share/wine-native-picker/bin/wine-native-picker"
LINE = b'case ":$PATH:" in *":$HOME/.local/bin:"*) ;; *) export PATH="$PATH:$HOME/.local/bin" ;; esac\n'
NOTE = b'# Wine Native File Picker: added by "install.sh --fix-path", removed by "install.sh --undo-path"\n'
PLASMA, FISH = HOME + "/.config/plasma-workspace/env/wnfp.sh", HOME + "/.config/fish/conf.d/wnfp.fish"
CONTENTS = {PLASMA: NOTE + LINE, FISH: NOTE + b"contains -- ~/.local/bin $PATH; or set -gx PATH $PATH ~/.local/bin\n"}
# The session script of SDDM 0.20 and 0.21, the one that was tested
SDDM_SCRIPT = "/usr/share/sddm/scripts/wayland-session"
SDDM_TESTED = "ced779e62d8d87096e1af6db9d3ac823d4b519e7bd07ac8a56cf7fbb64c196ae"


class No(Exception):
    """Nothing can or needs to be proposed; the text says why."""


class Pending(No):
    """The change is made already."""


def read(path):
    try:
        with open(path, "rb") as f:
            return f.read()
    except FileNotFoundError:
        return None


# --- which session is this, and does it find wnfp? ---

def processes():
    """pid -> (name, parent, ours?)"""
    found = {}
    for d in glob.glob("/proc/[0-9]*"):
        try:
            with open(d + "/status", errors="replace") as f:
                s = f.read()
            found[int(d[6:])] = (re.search(r"^Name:\t(.*)", s, re.M)[1], int(re.search(r"^PPid:\t(\d+)", s, re.M)[1]),
                                 int(re.search(r"^Uid:\t(\d+)", s, re.M)[1]) == os.getuid())
        except (OSError, TypeError):
            pass
    return found


def environ(pid):
    try:
        return dict(e.split("=", 1) for e in os.fsdecode(read(f"/proc/{pid}/environ") or b"").split("\0") if "=" in e)
    except OSError:
        return {}


def session():
    """("plasma" or "sddm", PATH of the session)"""
    procs, found = processes(), []
    mine = lambda *names: [p for p, (name, _, own) in procs.items() if own and name in names]
    if mine("startplasma-way"):  # the kernel cuts names at 15 characters
        for p in mine("plasmashell"):
            env = environ(p)
            if env.get("KDE_SESSION_VERSION") == "6" and "PATH" in env:
                found.append(("plasma", env["PATH"]))
    for p in mine("sway"):
        up = p
        while up in procs and procs[up][0] != "sddm-helper":  # started through systemd, as uwsm does: ends at process 1
            up = procs[up][1]
        env = environ(p)
        if up in procs and "PATH" in env:
            found.append(("sddm", env["PATH"]))
    if len(found) != 1:
        raise No("this session is not one where the correction was tested")
    return found[0]


def check_sddm():
    """Does SDDM use the script that was tested, with fish, the only shell with a folder where we can put a file?"""
    if os.path.basename(pwd.getpwuid(os.getuid()).pw_shell) != "fish":
        raise No("with this login shell, it would mean editing one of your own files")
    script = read(SDDM_SCRIPT)
    if script is None or hashlib.sha256(script).hexdigest() != SDDM_TESTED:
        raise No("the session script of this SDDM is not the one that was tested")
    for f in ["/etc/sddm.conf", *glob.glob("/etc/sddm.conf.d/*"), *glob.glob("/usr/lib/sddm/sddm.conf.d/*")]:
        try:
            text = os.fsdecode(read(f) or b"")
        except OSError:
            raise No(f"{f} cannot be read")
        for command in re.findall(r"^\s*SessionCommand\s*=\s*(.*?)\s*$", text, re.M):
            if command not in (SDDM_SCRIPT, "/usr/share/sddm/scripts/Xsession"):
                raise No(f"{f} makes SDDM use another session script")


# --- may this file be written or removed? ---

def usable(path):
    """Refuses links, which often lead into a dotfiles repository, and what belongs to somebody else."""
    p = HOME
    for part in os.path.relpath(path, HOME).split("/"):
        p += "/" + part
        try:
            s = os.lstat(p)
        except FileNotFoundError:
            return
        kind = stat.S_ISREG if p == path else stat.S_ISDIR
        if stat.S_ISLNK(s.st_mode):
            raise No(f"{p} is a symbolic link, perhaps managed by another tool")
        if not kind(s.st_mode) or s.st_uid != os.getuid() or not os.access(p, os.W_OK):
            raise No(f"{p} cannot be changed safely")


# --- fix ---

def plan():
    """The file to create."""
    if os.getuid() == 0 or not HOME.startswith("/") or re.search(r"[:\n]", HOME) or os.stat(HOME).st_uid != os.getuid():
        raise No("this home folder is not supported")
    kind, path = session()
    found = shutil.which("wnfp", path=path)
    if found and os.path.realpath(found) == os.path.realpath(OURS):
        raise No("your session already finds wnfp. If Steam does not, close it and start it again from your desktop's menu")
    if found:
        raise No(f"another program with that name comes first: {found}")
    if os.path.realpath(os.environ.get("XDG_CONFIG_HOME") or HOME + "/.config") != os.path.realpath(HOME + "/.config"):
        raise No("your settings are not in ~/.config")
    if kind == "sddm":
        check_sddm()
    target = PLASMA if kind == "plasma" else FISH
    usable(target)
    old = read(target)
    if old == CONTENTS[target]:
        raise Pending(f"The correction is already in {target}. Log out and in again. If you already did, it is not enough here.")
    if old is not None:
        raise No(f"{target} already exists with other contents")
    return target


def ask(question):
    if not (sys.stdin.isatty() and sys.stdout.isatty()):
        raise No("Nothing changed: run it in a terminal, where you can confirm.")
    print(question + " [y/N] ", end="", flush=True)
    if sys.stdin.readline().strip().lower() not in ("y", "yes"):
        raise No("Nothing changed.")


def fix():
    path = plan()
    print(f"\nOptional correction: create the file\n    {path}")
    for line in CONTENTS[path].decode().splitlines():
        print("    + " + line)
    print("Nothing else is changed: not your own files, not Steam, not its launch options.\nTo undo it later: install.sh --undo-path")
    ask("Create this file?")
    usable(path)  # the question may have waited for long
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with os.fdopen(os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o644), "wb", buffering=0) as f:
        try:
            if f.write(CONTENTS[path]) != len(CONTENTS[path]):
                raise OSError(f"{path} could not be written whole")
            os.fsync(f.fileno())
        except OSError:
            os.unlink(path)
            raise
    print("Done. It takes effect in a NEW SESSION: when it suits you, log out and in again.\n"
          "Then start Steam and run install.sh --check-path. Until it says that Steam finds wnfp, keep the full path.")


# --- undo ---

def written():
    """[(path, why it must be left alone, or None)]"""
    found = []
    for path, contents in CONTENTS.items():
        try:
            old = read(path)
            if old is None or NOTE not in old:
                continue
            usable(path)
            found.append((path, None if old == contents else f"{path} was edited since: remove it yourself"))
        except (OSError, No) as e:
            found.append((path, str(e)))
    return found


def undo(uninstalling=False):
    found = written()
    if not found:
        raise No("Nothing to undo: no correction of this tool was found.")
    for path, why in found:
        print(f"\nLeft alone: {why}" if why else f"\nRemove this file, which this tool created:\n    {path}")
    todo = [path for path, why in found if not why]
    if not todo:
        raise No("Nothing changed.")
    if not uninstalling:
        print('\nIn a new session, Steam may then no longer find "wnfp": in the launch options, use the full path instead:\n'
              f"    {HOME}/.local/bin/wnfp %command%")
    ask("Remove it?")
    for path in todo:
        usable(path)
        if read(path) != CONTENTS[path]:
            raise No(f"Left alone: {path} was changed by something else meanwhile.")
        os.unlink(path)
    print("Done. It takes effect in a new session.")


def main():
    mode = sys.argv[1] if len(sys.argv) == 2 else ""
    try:
        if mode == "fix":
            fix()
        elif mode in ("undo", "uninstall"):
            undo(mode == "uninstall")
        elif mode == "can-fix":
            plan()
        elif mode == "can-undo":
            return 0 if written() else 1
        else:
            return "usage: path-setup.py fix|undo|can-fix|can-undo"
    except No as e:
        if not mode.startswith("can-"):
            print(e if str(e)[0].isupper() else f"No automatic change: {e}.")
        return 2 if isinstance(e, Pending) else 1
    except OSError as e:
        return 1 if mode.startswith("can-") else f"install.sh: {e}"
    except KeyboardInterrupt:
        return "\nNothing changed."
    return 0


if __name__ == "__main__":
    sys.exit(main())
