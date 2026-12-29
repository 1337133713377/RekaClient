"""Publishes a version of Rekaclient on GitHub. See workflows/publish.yml, which runs it.

plan      decides what to publish, and whether the program must be compiled
publish   checks the program, then puts it on the page of the version with its text

The update button of the launcher reads these pages: a version must never be there with the program of another one.
"""

import hashlib
import json
import os
import re
import struct
import subprocess
import sys
import time
import urllib.error
import urllib.request
from pathlib import Path

PROGRAM = "Rekaclient.exe"
API = os.environ.get("GITHUB_API_URL", "https://api.github.com")
REPOSITORY = os.environ.get("GITHUB_REPOSITORY", "")


class Problem(Exception):
    """Something that the person who publishes can fix. Written in French, like the button."""


def say(text):
    print(text)
    if summary := os.environ.get("GITHUB_STEP_SUMMARY"):
        with open(summary, "a", encoding="utf-8") as file:
            file.write(text + "\n\n")


# ---- GitHub


def request(method, address, data=None, kind="application/json", accept="application/vnd.github+json", token=True):
    demand = urllib.request.Request(address, data, {"Accept": accept, "User-Agent": "Rekaclient-publish"}, method=method)
    if data is not None:
        demand.add_header("Content-Type", kind)
    if token:  # Not sent any further when GitHub redirects a download to another site
        demand.add_unredirected_header("Authorization", "Bearer " + os.environ.get("GITHUB_TOKEN", ""))
    with urllib.request.urlopen(demand, timeout=120) as answer:
        return answer.read()


def api(method, path, body=None):
    data = None if body is None else json.dumps(body).encode()
    answer = request(method, f"{API}/repos/{REPOSITORY}/{path}", data)
    return json.loads(answer) if answer else None


def find_release(tag):
    # The address of a single release leaves out the drafts
    return next((release for release in api("GET", "releases?per_page=100") if release["tag_name"] == tag), None)


def find_program(release):
    return next((file for file in (release or {}).get("assets", []) if file["name"] == PROGRAM and file["state"] == "uploaded"), None)


def download(asset):
    return request("GET", asset["url"], accept="application/octet-stream")


# ---- Files


def version_of_project():
    found = re.search(r"project\(Rekaclient VERSION (\d+\.\d+\.\d+) ", Path("CMakeLists.txt").read_text(encoding="utf-8"))
    if not found:
        raise Problem("Le numéro de version n'est pas dans CMakeLists.txt.")
    return found[1]


def version_of_program(content):
    """The number that Windows shows in the properties of the file."""
    versions = set()
    place = content.find(b"\xbd\x04\xef\xfe")  # Start of VS_FIXEDFILEINFO
    while place != -1:
        high, low = struct.unpack_from("<II", content, place + 8) if place + 16 <= len(content) else (0, 0)
        if struct.unpack_from("<I", content, place + 4)[0] == 0x10000:
            versions.add(f"{high >> 16}.{high & 0xFFFF}.{low >> 16}")
        place = content.find(b"\xbd\x04\xef\xfe", place + 4)
    return versions.pop() if content[:2] == b"MZ" and len(versions) == 1 else None


def notes_of(version, program=None):
    file = Path("docs/releases") / f"{version}.md"
    if not file.exists():
        raise Problem(f"Il manque le texte de la version {version} : crée le fichier {file.as_posix()}, puis recommence.")
    text = file.read_text(encoding="utf-8")
    return text if program is None else text.replace("{SHA256}", hashlib.sha256(program).hexdigest())


def git(*arguments):
    return subprocess.run(["git", *arguments], capture_output=True, text=True, check=False).stdout.strip()


# ---- The two steps


def write_plan(version, source, publish, compile):
    with open(os.environ["GITHUB_OUTPUT"], "a", encoding="utf-8") as output:
        output.write(f"version={version}\nsource={source}\npublish={str(publish).lower()}\ncompile={str(compile).lower()}\n")


def plan():
    version = version_of_project()
    tag = "v" + version
    release = find_release(tag)

    # Without anybody asking for it, only a version that nobody has seen yet: a page without its program was withdrawn on purpose
    is_automatic = os.environ.get("GITHUB_EVENT_NAME") == "push"
    if is_automatic and (git("tag", "--list", tag) or (release and not release["draft"])):
        say(f"La {version} a déjà été publiée : rien à faire. Pour publier une nouvelle version, augmente le numéro dans CMakeLists.txt.")
        return write_plan(version, "", publish=False, compile=False)
    notes_of(version)

    # A tag that exists says which code this version is: the later changes belong to the next one
    source = git("rev-list", "-n", "1", f"refs/tags/{tag}") or git("rev-parse", "HEAD")
    published = find_program(release)
    found = version_of_program(download(published)) if published else None
    must_compile = found != version

    if published and must_compile:
        say(f"⚠️ La page de la {version} contient un programme {found or 'inconnu'} : il va être remplacé.")
    elif published:
        say(f"La {version} est déjà publiée avec le bon programme : seul son texte sera remis à jour. "
            "Pour publier une nouvelle version, augmente le numéro dans CMakeLists.txt.")
    else:
        say(f"La {version} va être compilée et publiée, à partir du commit {source[:7]}.")

    write_plan(version, source, publish=True, compile=must_compile)


def put_program(release, program):
    """The old program stays until the new one is completely there."""
    address = release["upload_url"].split("{")[0]
    for file in release.get("assets", []):
        if file["name"] == PROGRAM + ".new":
            api("DELETE", f"releases/assets/{file['id']}")  # Left by an attempt that stopped halfway
    asset = json.loads(request("POST", f"{address}?name={PROGRAM}.new", program, "application/x-msdownload"))
    for file in release.get("assets", []):
        if file["name"] == PROGRAM:
            api("DELETE", f"releases/assets/{file['id']}")
    api("PATCH", f"releases/assets/{asset['id']}", {"name": PROGRAM})


def check_page(version, program):
    """Downloads the program like a player does."""
    tag = "v" + version
    for attempt in range(6):
        asset = find_program(find_release(tag))
        if asset:
            try:
                if request("GET", asset["browser_download_url"], accept="*/*", token=False) == program:
                    return
            except urllib.error.HTTPError as error:
                print(f"{asset['browser_download_url']} : {error.code}")
        time.sleep(float(os.environ.get("RETRY_DELAY", "10")) * (attempt + 1))
    raise Problem(f"La page de la {version} ne donne pas encore le bon programme. Vérifie-la, puis relance la publication.")


def publish():
    version, source, is_beta = os.environ["VERSION"], os.environ["SOURCE"], os.environ.get("BETA", "true") == "true"
    tag = "v" + version
    release = find_release(tag)

    compiled = Path("program") / PROGRAM
    program = compiled.read_bytes() if compiled.exists() else download(find_program(release))
    if (found := version_of_program(program)) != version:
        raise Problem(f"Le programme porte le numéro {found or 'inconnu'} au lieu de {version} : rien n'a été publié.")

    page = {"name": f"Rekaclient {version}" + (" (bêta)" if is_beta else ""), "body": notes_of(version, program), "prerelease": is_beta}
    if release is None:  # Invisible until the program is there
        release = api("POST", "releases", page | {"tag_name": tag, "target_commitish": source, "draft": True})
    if compiled.exists():
        put_program(release, program)
    release = api("PATCH", f"releases/{release['id']}", page | {"tag_name": tag, "draft": False})

    check_page(version, program)
    say(f"✅ [La {version} est publiée]({release['html_url']}), avec le bon programme et son texte.")
    say(f"Empreinte SHA-256 : `{hashlib.sha256(program).hexdigest()}`")


if __name__ == "__main__":
    try:
        {"plan": plan, "publish": publish}[sys.argv[1]]()
    except Problem as problem:
        say(f"❌ {problem}")
        print(f"::error::{problem}")
        sys.exit(1)
