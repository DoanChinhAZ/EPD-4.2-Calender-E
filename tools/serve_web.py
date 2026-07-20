#!/usr/bin/env python3
from http.server import ThreadingHTTPServer, SimpleHTTPRequestHandler
from pathlib import Path
import os
import webbrowser

root = Path(__file__).resolve().parents[1] / "web"
os.chdir(root)
url = "http://localhost:8000"
print("EPD42 Studio:", url)
webbrowser.open(url)
ThreadingHTTPServer(("127.0.0.1", 8000), SimpleHTTPRequestHandler).serve_forever()
