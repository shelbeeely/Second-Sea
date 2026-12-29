"""Check the packed offline preview with Playwright and Chromium."""

from pathlib import Path
import sys
from playwright.sync_api import sync_playwright


def check(path, executable=None):
    with sync_playwright() as playwright:
        browser = playwright.chromium.launch(
            executable_path=executable, args=["--enable-unsafe-swiftshader"]
        )
        page = browser.new_page(viewport={"width": 800, "height": 450})
        page.set_default_timeout(90000)
        errors = []
        page.on("pageerror", lambda error: errors.append(str(error)))
        page.goto(path.resolve().as_uri(), wait_until="domcontentloaded")
        page.wait_for_function(
            'document.querySelector("canvas").dataset.pose!==undefined'
        )
        canvas = page.locator("canvas")
        pose = canvas.get_attribute("data-pose")
        for key in ("Jack", "Wide", "Follow", "Free"):
            page.select_option("#pov", key)
            page.wait_for_function(
                'key=>document.getElementById("status").textContent.startsWith(key)',
                arg=key,
            )
            if canvas.get_attribute("data-pose") != pose:
                raise ValueError(f"{key} changed the clock or vehicle")
        page.click("#ride")
        page.wait_for_function(
            'pose=>document.querySelector("canvas").dataset.pose!==pose', arg=pose
        )
        browser.close()
        if errors:
            raise ValueError(errors)
        print("Four camera mounts preserved the pose and playback resumed")


if __name__ == "__main__":
    check(Path(sys.argv[1]), *sys.argv[2:])
