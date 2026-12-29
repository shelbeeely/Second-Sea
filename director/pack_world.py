"""Embed a local GLB and bundled viewer in one offline HTML file."""
import base64
from pathlib import Path
import sys

if __name__ == "__main__":
    model = Path(sys.argv[1])
    viewer = Path(sys.argv[2]).read_text()
    template = Path(__file__).with_name("explore.html").read_text()
    data = base64.b64encode(model.read_bytes()).decode()
    model.with_suffix(".html").write_text(
        template.replace("VIEWER_JS", viewer).replace("WORLD_DATA", data)
    )
