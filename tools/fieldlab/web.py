"""Package an offline HTML file. No CDN, local server or external font is needed."""
import base64
import gzip
from pathlib import Path


def render(catalog, output):
    root = Path(__file__).parent
    raw = Path(catalog).read_bytes()
    encoded = base64.b64encode(gzip.compress(raw, compresslevel=5, mtime=0)).decode("ascii")
    template = (root / "page.html").read_text()
    html = template.replace("/*STYLE*/", (root / "fieldlab.css").read_text())
    html = html.replace("/*APP*/", (root / "fieldlab.js").read_text())
    html = html.replace("PAYLOAD_BASE64", encoded)
    temp = Path(output).with_suffix(".partial")
    try:
        temp.write_text(html, encoding="utf-8")
        temp.replace(output)
    finally:
        temp.unlink(missing_ok=True)
