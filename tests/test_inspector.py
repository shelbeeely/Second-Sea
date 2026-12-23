"""The frame inspector, built from made-up frames. No renderer, bake or browser required."""
import json
from pathlib import Path
import re
import shutil
import subprocess as sp
import unittest

import film
import inspect_film

BUNDLE = re.compile(r"const data=(\{.*\});\n")
# Just enough of a browser for the page's own script to run in Node.
STAGE = """
const made={}, listeners={};
const element=()=>({children:[],style:{},dataset:{},classList:{toggle(){}},firstElementChild:{offsetTop:0},offsetTop:0,paused:true,
  append(...c){this.children.push(...c)},replaceChildren(...c){this.children=c},add(o){this.value??=o.value},
  pause(){this.paused=true},play(){this.paused=false;return Promise.resolve()}});
const document={getElementById:id=>made[id]??=element(),createElement:element,createDocumentFragment:element,
  createTextNode:text=>text,querySelectorAll:()=>[],addEventListener:(name,f)=>listeners[name]=f};
class Option{constructor(text,value){this.value=value}}
"""
VISIT = """
const press=(key,shiftKey=false)=>listeners.keydown({key,shiftKey,target:{matches:()=>false},preventDefault(){}});
const look=()=>[made.idx.value,made.scrub.value,made.time.textContent,made.count.textContent];
const load=length=>{video.duration=length;video.onloadedmetadata();return [ready,made.empty.hidden,made.empty.textContent]};
const seen={limits:[made.scrub.max,made.idx.max],start:look(),bar:made.shotbar.children.map(b=>b.style.flexGrow)};
made.scrub.oninput({target:{value:String(made.scrub.max)}});seen.slider=look();
press('ArrowRight');seen.step=look();
made.idx.onchange({target:{value:'99999'}});seen.typed=look();
press('ArrowLeft');seen.back=look();
seen.short=load(51);seen.long=load(data.frames.length/24+1);seen.right=load(data.frames.length/24);
seek(99999);seen.time=video.currentTime;
toggle();seen.replay=[made.idx.value,video.paused];
console.log(JSON.stringify(seen));
"""


def frames(count, cuts=(0,)):
    """A timeline of any length, with what the page reads from the real one."""
    out = []
    for n in range(count):
        shot = sum(cut <= n for cut in cuts)-1
        out.append({"frame": n, "seconds": n/film.FPS, "shot": f"Shot {shot+1}", "local": (n-cuts[shot])/film.FPS,
                    "rain": 1, "call": 0, "reply": 0, "fade": 1})
    return out


def visit(html):
    """Run the page's script, use its controls, and report what they show."""
    script = html.split("<script>\n")[1].split("</script>")[0]
    return json.loads(sp.check_output(["node", "-"], input=STAGE+script+VISIT, text=True))


class Inspector(unittest.TestCase):
    def test_the_bundle_is_what_was_given(self):
        given = frames(100)
        events = [{"source": "Buoy bell </script>", "start": 1, "end": 2}]
        html = inspect_film.page(given, events, {99: "abc"})
        data = json.loads(BUNDLE.search(html)[1])
        self.assertEqual((data["frames"], data["events"], data["hashes"]), (given, events, {"99": "abc"}))
        self.assertEqual(data["sources"]["src/cut.h"], Path("src/cut.h").read_text())
        self.assertEqual(html.count("</script>"), 1)
        self.assertIn("Reference RGB", html)
        self.assertIn("Rendered RGB", inspect_film.page(given, events, {}, rendered=True))

    def test_no_length_is_written_into_the_page(self):
        # Two films of different lengths differ in their data and nowhere else.
        page, other = (BUNDLE.sub("", inspect_film.page(frames(n), [], {})) for n in (film.FRAMES, 100))
        self.assertEqual(page, other)
        markup, script = page.split("<script>")
        self.assertNotRegex(markup, r"\bmax=")
        # A frame number of any cut has three figures or more, and nothing else here does.
        self.assertEqual([n for n in re.findall(r"\d+", script) if int(n) >= 100], [])
        self.assertNotRegex(page, r"\d+[- ]second|00:00")
        self.assertIn("total=data.frames.length, last=total-1, seconds=total/24;", script)

    def test_page_stands_alone(self):
        page = BUNDLE.sub("", inspect_film.page(frames(2), [], {}))
        self.assertNotRegex(page, r"https?:|<link|<script |@import|fetch\(")
        self.assertIn(f"<footer><p>{film.DISCLAIMER} Free, and not for sale or monetization.</p></footer>", page)

    @unittest.skipUnless(shutil.which("node"), "Node runs the page's script")
    def test_limits_follow_the_data(self):
        for count, clock, before, length in ((1872, "01:17:23", "01:17:22", "78"), (100, "00:04:03", "00:04:02", "4.17"),
                                             (1441, "01:00:00", "00:59:23", "60.04")):
            with self.subTest(frames=count):
                last = count-1
                end = [last, last, clock, f"Frame {last} / {last}"]
                seen = visit(inspect_film.page(frames(count, (0, 24, 60)), [], {}))
                self.assertEqual(seen["limits"], [last, last])
                self.assertEqual(seen["start"], [0, 0, "00:00:00", f"Frame 0 / {last}"])
                self.assertEqual(seen["bar"], [24, 36, count-60])
                for way in ("slider", "step", "typed"):
                    self.assertEqual(seen[way], end, way)
                self.assertEqual(seen["back"], [last-1, last-1, before, f"Frame {last-1} / {last}"])
                refused = [False, False, f"Choose the full {length}-second cut to keep the timeline synchronized."]
                self.assertEqual((seen["short"], seen["long"]), (refused, refused))
                self.assertEqual(seen["right"][:2], [True, True])
                self.assertAlmostEqual(seen["time"], (last+.5)/film.FPS)
                self.assertEqual(seen["replay"], [0, False])
