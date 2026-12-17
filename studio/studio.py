"""One optional local window. The native CLI is the only music engine."""

import argparse
import json
import pathlib
import re
import secrets
import shutil
import subprocess
import sys
import tempfile
import threading
import webbrowser
import zipfile
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent
EXE = ROOT / "build" / ("lac.exe" if sys.platform == "win32" else "lac")
MAX_SIZE = 8 * 1024 * 1024
ASSETS = {
    "/": ("index.html", "text/html"),
    "/style.css": ("style.css", "text/css"),
    "/panels.css": ("panels.css", "text/css"),
    **{
        f"/{name}.js": (f"{name}.js", "text/javascript")
        for name in ("studio", "roll", "patch", "api", "library", "expression", "effects", "i18n", "revision", "conductor")
    },
}
MIME = {
    "render": "audio/wav",
    "key": "audio/wav",
    "midi": "audio/midi",
    "midi_bends": "audio/midi",
    "stems": "application/zip",
}
SLOTS = threading.BoundedSemaphore(3)


def engine(args, score=b""):
    """Never interpret paths or switches supplied by a score."""
    proc = subprocess.run(
        [str(EXE), *args],
        input=score,
        capture_output=True,
        timeout=120,
        check=False,
        creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
    )
    result = json.loads(proc.stdout)
    return proc.returncode, result


def library():
    _, bank = engine(["catalog"])
    files = sorted((ROOT / "examples").glob("*.json"))
    return {"catalog": bank, "examples": {p.stem: json.loads(p.read_bytes()) for p in files}}


class Studio(ThreadingHTTPServer):
    def __init__(self):
        self.index = library()
        self.key = secrets.token_urlsafe(24)
        super().__init__(("127.0.0.1", 0), Handler)
        self.host = "127.0.0.1:" + str(self.server_port)
        self.origin = "http://" + self.host


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def headers_for(self, status, content_type, length):
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(length))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("Cross-Origin-Resource-Policy", "same-origin")
        self.send_header("Referrer-Policy", "no-referrer")
        self.send_header(
            "Content-Security-Policy",
            "default-src 'self'; style-src 'self' 'unsafe-inline'; "
            "media-src 'self' blob:; object-src 'none'; frame-ancestors 'none'; base-uri 'none'",
        )
        self.end_headers()

    def send_json(self, result, status=200):
        content = json.dumps(result, ensure_ascii=False).encode()
        self.headers_for(status, "application/json; charset=utf-8", len(content))
        self.wfile.write(content)

    def fail(self, status, msg):
        self.send_json({"ok": False, "error": {"code": "studio", "path": "", "message": msg}}, status)

    def do_GET(self):
        if self.headers.get("Host") != self.server.host:
            return self.fail(403, "Localhost only")
        if self.path == "/api/library":
            return self.send_json(self.server.index)
        if self.path == "/favicon.ico":
            return self.headers_for(204, "image/x-icon", 0)
        if self.path not in ASSETS:
            return self.fail(404, "Unknown resource")
        name, content_type = ASSETS[self.path]
        data = (HERE / name).read_bytes()
        if name == "index.html":
            data = data.replace(b"__LOCAL_KEY__", self.server.key.encode())
        self.headers_for(200, content_type + "; charset=utf-8", len(data))
        self.wfile.write(data)

    def do_POST(self):
        if (
            self.headers.get("Host") != self.server.host
            or self.headers.get("Origin") != self.server.origin
            or self.headers.get("X-Studio-Key") != self.server.key
            or self.headers.get_content_type()
            != ("audio/midi" if self.path == "/api/import" else "application/json")
        ):
            return self.fail(403, "Open the local Yuranevo tab")
        command = self.path.removeprefix("/api/")
        if self.path != "/api/" + command or command not in (
            *MIME,
            "arrange",
            "validate",
            "compose",
            "candidates",
            "temperatures",
            "compare",
            "revise",
            "diagnose",
            "search",
            "fit",
            "import",
            "close",
        ):
            return self.fail(404, "Unknown operation")
        try:
            size = int(self.headers.get("Content-Length", "0"))
        except ValueError:
            size = -1
        if not 0 <= size <= MAX_SIZE:
            return self.fail(413, "Score exceeds 8 MiB")
        score = self.rfile.read(size)
        if command == "close":
            self.send_json({"ok": True})
            self.server.shutdown()
            return
        try:
            with SLOTS:
                self.process(command, score)
        except (ConnectionResetError, BrokenPipeError):
            pass
        except subprocess.TimeoutExpired:
            self.fail(408, "Preview timed out. Use the CLI for complex scores.")
        except (OSError, ValueError):
            self.fail(500, "Could not run the engine or read its output")

    def fit(self, data):
        """Only numeric options and a JSON score can cross this boundary."""
        try:
            bundle = json.loads(data)
            if not isinstance(bundle, dict) or "score" not in bundle:
                return self.fail(422, "Expected a score and a duration")
            raw = json.dumps(bundle.pop("score"), allow_nan=False).encode()
            if set(bundle) not in ({"seconds"}, {"frames", "fps"}):
                return self.fail(422, "Select seconds or video frames and fps")
            args = ["fit", "-"]
            for name, value in bundle.items():
                if not re.fullmatch(r"[0-9./]{1,32}", str(value)):
                    return self.fail(422, "Expected a positive number or a frame rate")
                args.extend(["--" + name, str(value)])
        except (ValueError, RecursionError):
            return self.fail(422, "Invalid timing input")
        rc, result = engine(args, raw)
        return self.send_json(result, 422 if rc else 200)

    def process(self, command, score):
        if command == "fit":
            return self.fit(score)
        if command in ("candidates", "temperatures"):
            # Keep the audition small. The engine validates the original JSON,
            # including duplicate fields. Never accept paths or flags here.
            vary = "temperature" if command == "temperatures" else "all"
            rc, result = engine(["candidates", "-", "--count", "4", "--vary", vary], score)
            return self.send_json(result, 422 if rc else 200)
        if command in ("validate", "arrange", "compose", "compare", "import", "revise", "diagnose", "search"):
            rc, result = engine([command, "-"], score)
            return self.send_json(result, 422 if rc else 200)
        rc, meta = engine(["validate", "-"], score)
        if rc:
            return self.send_json(meta, 422)
        if command == "key" and (meta["parts"] != 1 or meta["events"] != 1 or meta["seconds"] > 5):
            return self.fail(422, "Key previews take one note")
        if command == "stems" and meta["frames"] * 6 * (meta["parts"] + 1) > 256 * 1024**2:
            return self.fail(413, "Use the CLI for stems larger than 256 MiB")
        with tempfile.TemporaryDirectory(prefix="lac-studio-") as tmp:
            folder = pathlib.Path(tmp)
            midi = command in ("midi", "midi_bends")
            path = folder / ("score.mid" if midi else "mix.wav")
            args = ["midi" if midi else "render", "-", "-o", str(path)]
            if command == "midi_bends":
                args += ["--bends"]
            if command in ("key", "render"):
                # Short previews can reuse the exact samples measured for normalization.
                args += ["--buffer-mib", "16"]
            if command == "stems":
                args += ["--stems", str(folder / "parts")]
            rc, result = engine(args, score)
            if rc:
                return self.send_json(result, 422)
            if command == "stems":
                path = folder / "stems.zip"
                with zipfile.ZipFile(path, "w") as bundle:
                    bundle.write(folder / "mix.wav", "mix.wav")
                    for part in sorted((folder / "parts").glob("*.wav")):
                        bundle.write(part, "parts/" + part.name)
                    bundle.writestr("score.json", score)
            self.headers_for(200, MIME[command], path.stat().st_size)
            with path.open("rb") as stream:
                shutil.copyfileobj(stream, self.wfile)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--no-browser", action="store_true")
    parser.add_argument("--lang", choices=("ja", "en"), default="ja", help="Initial Yuranevo language")
    args = parser.parse_args()
    if not EXE.is_file():
        raise SystemExit(
            f"Missing {EXE.name}. Run the editor from the extracted package for your OS. "
            "https://github.com/BigNekoGames/yuranevo/releases/latest"
        )
    with Studio() as app:
        url = app.origin + ("/#en" if args.lang == "en" else "/")
        print(url, flush=True)
        print("Close from the page or press Ctrl+C to stop.", flush=True)
        if not args.no_browser:
            webbrowser.open(url)
        try:
            app.serve_forever(poll_interval=0.25)
        except KeyboardInterrupt:
            pass


if __name__ == "__main__":
    main()
