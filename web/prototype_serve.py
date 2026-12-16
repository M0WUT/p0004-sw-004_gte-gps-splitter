#!/usr/bin/env python3
"""PROTOTYPE, throwaway: serve the web prototypes the way the Instrument serves its page.

    python3 web/prototype_serve.py [--core PATH] [--port 8000]

then open http://localhost:8000/ (the web page layout; any prototype_*.html also works).

/gte.js and /lib/... come from GTE Core's web/ folder (default: the GTE Core checkout
beside this repo), so Channel Colours and the rest are GTE Core's own, never copied.
Everything else comes from this folder. Only listens on localhost.
"""
import argparse
import functools
import http.server
import pathlib

HERE = pathlib.Path(__file__).resolve().parent

parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
parser.add_argument("--core", type=pathlib.Path,
                    default=HERE.parent.parent / "p0004-sw-002_claude-firmware",
                    help="GTE Core checkout (default: beside this repo)")
parser.add_argument("--port", type=int, default=8000)
args = parser.parse_args()
core_web = (args.core / "web").resolve()
if not (core_web / "gte.js").is_file():
    raise SystemExit(f"No gte.js in {core_web}: pass --core with GTE Core's checkout")


class Handler(http.server.SimpleHTTPRequestHandler):
    def translate_path(self, path):
        clean = path.split("?", 1)[0].split("#", 1)[0]
        if clean == "/":
            return str(HERE / "prototype_web_layout.html")
        if clean == "/gte.js" or clean.startswith("/lib/"):
            return str(core_web / clean.lstrip("/"))
        return super().translate_path(path)

    def end_headers(self):
        self.send_header("Cache-Control", "no-store")
        super().end_headers()


server = http.server.ThreadingHTTPServer(
    ("127.0.0.1", args.port), functools.partial(Handler, directory=str(HERE)))
print(f"Serving http://localhost:{args.port}/ (GTE Core: {core_web}); Ctrl+C stops")
try:
    server.serve_forever()
except KeyboardInterrupt:
    pass
