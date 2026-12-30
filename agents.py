#!/usr/bin/env python3
"""Several agents, one film. Each has a branch and a folder of its own, and this is the way to main.

agents.py               who works on what, and what would collide with your branch
agents.py start NAME    a new branch and folder beside this one, from the newest main (--agent codex or claude)
agents.py land          merge main into your branch, see that it compiles, and push it to main. Never forces
agents.py hook          the first of these for the start of a session, as Claude Code and Codex read it
"""
import argparse
import json
from pathlib import Path
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parent
MAIN = "origin/main"
DAYS = 4                                    # a branch without a commit for longer is not being worked on
# Nobody can merge these by hand. The second of two changes is made again on top of the first.
MADE = {"assets/jack.bin.xz": "python3 -m director.dress_jack", "assets/SHA256SUMS": "sha256sum of the files as they are now",
        "shots/stacked.bin": "python3 tagline.py", "shots/tagline.bin": "python3 tagline.py"}


def git(*args, check=True):
    run = subprocess.run(["git", *args], cwd=ROOT, text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if check and run.returncode:
        sys.exit(f"git {' '.join(args)}\n{run.stderr.strip()}")
    return run


def lines(*args):
    return [x for x in git(*args, check=False).stdout.splitlines() if x]


def fetch():
    """The newest main and every branch of an agent. False without a network."""
    # A cloud clone may be cut short, and then git does not see where two branches parted.
    whole = ["--unshallow"] if lines("rev-parse", "--is-shallow-repository") == ["true"] else []
    heads = [f"+refs/heads/{x}:refs/remotes/origin/{x}" for x in ("main", "claude/*", "codex/*")]
    return git("fetch", "-q", "--prune", *whole, "origin", *heads, check=False).returncode == 0


def contains(new, old):
    return git("merge-base", "--is-ancestor", old, new, check=False).returncode == 0


def touched(ref):
    return set(lines("diff", "--name-only", f"{MAIN}...{ref}"))


def collisions(ref, other):
    """The files that git could not merge by itself."""
    run = git("merge-tree", "--write-tree", "--name-only", "--no-messages", ref, other, check=False)
    return run.stdout.splitlines()[1:] if run.returncode == 1 else []


def others():
    mine = git("branch", "--show-current").stdout.strip()
    for row in lines("for-each-ref", "--sort=-committerdate", "--format=%(refname:short)\t%(committerdate:unix)\t%(committerdate:relative)\t%(subject)",
                     "refs/remotes/origin/claude", "refs/remotes/origin/codex"):
        ref, when, ago, subject = row.split("\t", 3)
        if ref != f"origin/{mine}" and time.time()-int(when) < DAYS*86400 and not contains(MAIN, ref):
            yield ref, ago, subject


def status():
    online = fetch()
    branch = git("branch", "--show-current").stdout.strip() or "no branch"
    behind, ahead = (git("rev-list", "--left-right", "--count", f"{MAIN}...HEAD").stdout.split())
    mine = touched("HEAD") | {row[3:].split(" -> ")[-1] for row in lines("status", "--porcelain")}
    out = [f"You are on {branch}: {ahead} commits that main lacks, {behind} of main that it lacks."]
    if not online:
        out.append("GitHub did not answer, so this may be old.")
    if branch == "main":
        out.append("Do not work on main itself: python3 agents.py start NAME")
    clash = collisions("HEAD", MAIN)
    if clash:
        out.append(f"It collides with main in {', '.join(clash)}.")
    found = list(others())
    out.append("Others at work:" if found else "Nobody else has open work.")
    for ref, ago, subject in found:
        files = sorted(touched(ref))
        out.append(f"- {ref}, {ago}: {subject}\n  {', '.join(files[:12])}{f' and {len(files)-12} more' if len(files) > 12 else ''}")
        both, clash = sorted(mine & set(files)), collisions("HEAD", ref)
        if clash:
            out.append(f"  COLLIDES with yours in {', '.join(clash)}")
        elif both:
            out.append(f"  You both change {', '.join(both)}. So far git can merge it")
    return "\n".join(out)


def start(name, agent):
    fetch()
    place = ROOT.parent/f"{ROOT.name}-{name}"
    git("worktree", "add", str(place), "-b", f"{agent}/{name}", MAIN)
    git("config", "core.hooksPath", ".githooks")
    print(f"{place} is yours, on {agent}/{name}. It needs caches of its own:\n"
          f"  cd {place} && python3 assets/unpack.py && make bake director")


def compiles():
    """A clean merge can still be two halves that do not fit."""
    if not any(f.endswith((".h", ".hpp", ".cpp")) for f in touched("HEAD")):
        return True
    return not subprocess.run(["make", "-s", "syntax"], cwd=ROOT).returncode


def land(check=True):
    branch = git("branch", "--show-current").stdout.strip()
    if branch in ("", "main"):
        sys.exit("Land from a branch of your own, not from main.")
    if lines("status", "--porcelain"):
        sys.exit("Commit first. Only what is committed can land.")
    for attempt in range(5):                # somebody else may land in between
        if not fetch():
            sys.exit("GitHub did not answer.")
        for ref in (f"origin/{branch}", MAIN):          # the first if another session works on this very branch
            if not lines("rev-parse", "-q", "--verify", ref) or contains("HEAD", ref):
                continue
            run = git("merge", "--no-edit", ref, check=False)
            if run.returncode:
                clash = lines("diff", "--name-only", "--diff-filter=U")
                git("merge", "--abort", check=False)
                again = "".join(f"\n  {f} cannot be merged. Take main's, and make yours again: {MADE[f]}" for f in clash if f in MADE)
                sys.exit(f"Nothing was pushed. Yours and {ref} both change {', '.join(clash) or run.stderr.strip()}.{again}\n"
                         f"Run git merge {ref}, keep what both wanted, look at the picture, commit, and land again.")
        if check and not compiles():
            sys.exit("Nothing was pushed: with main in it, it does not compile.")
        run = git("push", "origin", f"HEAD:refs/heads/{branch}", "HEAD:refs/heads/main", "--atomic", check=False)
        if not run.returncode:
            print(f"Landed: main is {git('rev-parse', '--short', 'HEAD').stdout.strip()}.")
            return
        # Git has many words for being too late. Whether it was shows in what is there now.
        fetch()
        if all(contains("HEAD", ref) for ref in (f"origin/{branch}", MAIN) if lines("rev-parse", "-q", "--verify", ref)) and "lock" not in run.stderr:
            sys.exit(run.stderr.strip())
        time.sleep(1+attempt)
    sys.exit("Main moved five times. Try again.")


if __name__ == "__main__":
    job = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    job.add_argument("job", nargs="?", choices=("status", "start", "land", "hook"), default="status")
    job.add_argument("name", nargs="?")
    job.add_argument("--agent", choices=("claude", "codex"), default="claude")
    job.add_argument("--unchecked", action="store_true", help="land without compiling")
    a = job.parse_args()
    if a.job == "start":
        start(a.name or job.error("start needs a NAME"), a.agent)
    elif a.job == "land":
        land(not a.unchecked)
    elif a.job == "hook":
        git("config", "core.hooksPath", ".githooks", check=False)
        print(json.dumps({"hookSpecificOutput": {"hookEventName": "SessionStart", "additionalContext": status()}}))
    else:
        print(status())
