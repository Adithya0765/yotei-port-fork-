#!/usr/bin/env python3
"""Read an emulator log (_kyty.txt) and say where the frames went.

The emulator writes a page of diagnostics about every two seconds, and the numbers that matter are
spread over those pages: the frame time is on FRAME_TIMES, the card's own work on CARD_BUSY, what
the game thread waited for on GAME_THREAD. This puts one line per page in order, and the totals of
the whole run underneath, so that two runs of the same place can be compared without reading the
log. A log of a run with KYTY_GPU_PROFILE set gets its card-time breakdown last, since that is what
the mode is there to answer.

    python3 tools/logreport.py _kyty.txt
    python3 tools/logreport.py _kyty.txt --pages 20 --profile

Lines longer than the terminal are not a problem here; only the parts that are looked for are cut
out, so a log with very long lines reads the same as one without.
"""

import argparse
import re
import sys

# One number after a fixed word in a line. The words are the ones the emulator prints; a line that
# does not have one any more reads as unknown rather than as zero.
FIELDS = {
    "card": (r"CARD_BUSY with both queues: ([\d.]+) ms/frame", "ms/frame the card is given"),
    "graphics": (r"graphics alone ([\d.]+), compute alone ([\d.]+)", "graphics / compute alone"),
    "busy": (r"GPU_TIME: busy=([\d.]+) ms/s", "ms a second the card works"),
    "submits": (r"submits=([\d.]+)/s", "submits a second"),
    "gaps": (r"together ([\d.]+) ms: waiting for the compute queue", "ms/frame the card has no work"),
    "recorded": (r"recording what came next ([\d.]+)", "of that, recording"),
    "draws": (r"draws [\d.]+ \(([\d.]+),", "draws a frame"),
    "dispatches": (r"dispatches [\d.]+ \(([\d.]+),", "dispatches a frame"),
    "packets": (r"PACKETS per frame: (\d+)", "packets a frame"),
    "idle": (r"\| idle ([\d.]+)", "ms/frame the command thread waits"),
    "readbacks": (r"readbacks ([\d.]+)", "ms/frame the game reads back"),
    "game_running": (r"readbacks [\d.]+ \| running ([\d.]+)", "ms/frame the game runs"),
}

FIRST_NUMBER = re.compile(r"([\d.]+)")


def grab(pattern, line):
    """The first group of `pattern` in `line`, as a float, or None."""
    match = re.search(pattern, line)
    return float(match.group(1)) if match else None


def frame_times(line):
    """How many frames a page covers and their median, from FRAME_TIMES."""
    match = re.search(r"the game ends a frame (\d+) median ([\d.]+)", line)
    if not match:
        return None
    shown = re.search(r"it is shown \d+ median ([\d.]+)", line)
    given = re.search(r"pictures handed to Windows[^|]*?(\d+) median", line)
    return {
        "frames": int(match.group(1)),
        "median": float(match.group(2)),
        "shown": float(shown.group(1)) if shown else None,
        "given": float(given.group(1)) if given else None,
    }


def read(path):
    """Every page of the log, in order, with the numbers of the line above it."""
    pages = []
    page = {}
    totals = {"paused": [], "stalls": [], "long": [], "compile": [], "load": [], "memory": []}
    last = {}
    with open(path, "r", encoding="utf-8", errors="replace") as handle:
        for line in handle:
            line = line.rstrip("\r\n")
            for name, (pattern, _) in FIELDS.items():
                found = grab(pattern, line)
                if found is not None:
                    page[name] = found
                    last[name] = found
            times = frame_times(line)
            if times:
                pages.append({**page, **times})
                page = {}
            if "Long frames:" in line:
                totals["long"].append(line.strip())
            elif "Game paused" in line:
                totals["paused"].append(line.strip())
            elif "slow compile" in line:
                totals["compile"].append(line.strip())
            elif "was paused while" in line:
                totals["stalls"].append(line.strip())
            elif "slow load" in line:
                totals["load"].append(line.strip())
            for key in ("VIDEO_MEMORY", "TRIM_TEXTURES", "TESS_SUMMARY", "Game files:",
                        "Frame generation:", "Shader cache: ", "Frames:", "Frames: "):
                if line.startswith(key.strip()) or key in line[:40]:
                    last[key.rstrip(":")] = line.strip()
                    break
            if "MEMORY_POLICY:" in line:
                totals["memory"].append(line.strip())
            if "GPU_BUSY" in line or "GPU_SPLIT" in line or line.strip().startswith("between:"):
                totals.setdefault("profile", []).append(line.strip())
    return pages, totals, last


def fps(ms):
    return 1000.0 / ms if ms else 0.0


def stretch(pages):
    """Where the run was fast and where it was slow, as ranges of pages."""
    good = [p for p in pages if p["median"] and p["median"] <= 33.4]
    bad = [p for p in pages if p["median"] and p["median"] >= 80.0]
    return good, bad


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("log", help="the _kyty.txt the run wrote")
    parser.add_argument("--pages", type=int, default=0, help="show at most this many pages")
    parser.add_argument("--profile", action="store_true", help="show the card-time breakdown in full")
    args = parser.parse_args()

    pages, totals, last = read(args.log)
    if not pages:
        print("This log has no FRAME_TIMES page. It is older than the run timings, or the "
              "performance log was off (KYTY_PERF_LOG=0).", file=sys.stderr)

    print(f"=== {args.log}: {len(pages)} pages, "
          f"{sum(p['frames'] for p in pages)} frames of the game ===")
    print("  page    frames  frame ms     fps   card ms  graphics  packets  draws  "
          "dispatch  rb ms  cmd idle  gaps ms  recorded")
    shown = pages if not args.pages else pages[-args.pages:]
    first = 1 if not args.pages else len(pages) - len(shown) + 1
    for number, page in enumerate(shown, start=first):
        print(f"  {number:4d}  {page['frames']:6d}  {page['median']:8.1f}  {fps(page['median']):6.1f}"
              f"  {num(page, 'card'):8}  {num(page, 'graphics'):8}  {num(page, 'packets', True):6}"
              f"  {num(page, 'draws', True):5}  {num(page, 'dispatches', True):8}"
              f"  {num(page, 'readbacks'):5}"
              f"  {num(page, 'idle'):8}  {num(page, 'gaps'):6}  {num(page, 'recorded'):8}")

    good, bad = stretch(pages)
    if good and bad:
        print(f"\nThe run had both: {len(good)} pages at 30 FPS or better "
              f"(median of those {median([p['median'] for p in good]):.1f} ms, card "
              f"{median([p['card'] for p in good if p.get('card')]):.1f} ms) and {len(bad)} pages at "
              f"{fps(median([p['median'] for p in bad])):.0f} FPS or worse "
              f"(median {median([p['median'] for p in bad]):.1f} ms, card "
              f"{median([p['card'] for p in bad if p.get('card')]):.1f} ms).")
        print("The card work per frame, not the host, is what separates them: "
              f"{ratio([p['card'] for p in bad if p.get('card')], [p['card'] for p in good if p.get('card')])}.")

    shown = [p["shown"] for p in pages if p.get("shown")]
    given = [p["given"] for p in pages if p.get("given")]
    if shown or given:
        # With frame generation the frame the game ends is not what reaches the screen, and the
        # pictures handed to Windows come in pairs, so only the average of them says much.
        slow = [p["shown"] for p in bad if p.get("shown")]
        words = []
        if shown:
            words.append(f"shown frames {median(shown):.1f} ms apart at the middle of the run")
        if slow:
            words.append(f"{median(slow):.1f} ms in the slow pages")
        if given:
            words.append(f"{median(given):.1f} ms between the pictures handed to Windows")
        print("What reaches the screen: " + ", ".join(words) + ".")

    print("\n=== the whole run ===")
    for title in ("Frames", "TESS_SUMMARY", "Frame generation", "VIDEO_MEMORY", "TRIM_TEXTURES",
                  "Game files"):
        if title in last:
            print(" ", clip(last[title]))
    for line in totals["paused"][-2:]:
        print(" ", clip(line))
    for line in totals["stalls"][-4:]:
        print(" ", clip(line))
    for line in totals["compile"][-6:]:
        print(" ", clip(line))
    print("  what long frames were mainly:", len(totals["long"]), "lines, the first few:")
    for line in totals["long"][:12]:
        print("   ", clip(line))

    memory(totals.get("memory", []))

    profile = totals.get("profile", [])
    if profile:
        print(f"\n=== the card's time, {len(profile)} lines ===")
        for line in (profile if args.profile else profile[:40]):
            print(" ", clip(line))
    else:
        print("\nNo GPU_BUSY or GPU_SPLIT line: the run did not time the card's passes. Set "
              "gpuBackend.gpuProfileGroups to true in config.json (the launcher forces "
              "KYTY_GPU_PROFILE=0, so the settings file is the way), and run the same place again.")


# What one MEMORY_POLICY line says about a run: the bands are shares of the frames between two
# reports, and the levels are what the collector already traded away to keep the card from filling.
BANDS = (("idle", "frames the collector left alone"),
         ("pressure", "frames in its pressure band"),
         ("critical", "frames past the critical amount"),
         ("card full", "frames with nothing left to promise"))


def memory(lines):
    """Whether a small card is thrashing for room, or only short of it."""
    if not lines:
        return
    print("\n=== the card's room ===")
    budget = grab(r"MEMORY_POLICY: budget=([\d.]+) MB", lines[0])
    ramp = "pressure" if "ramp from the pressure amount" in lines[0] else "critical"
    print(f"  {len(lines)} reports, a budget of {budget:.0f} MB, the slope starts at the {ramp} amount")
    for name, label in BANDS:
        parts = [grab(rf"{name} ([\d.]+)%", line) for line in lines]
        values = [p for p in parts if p is not None]
        if values:
            print(f"  {label}: median {median(values):.0f}%, worst {max(values):.0f}%")
    images = [grab(r"levels left out: (\d+) images", line) for line in lines]
    bytes_ = [grab(r"levels left out: \d+ images ([\d.]+) MB", line) for line in lines]
    images = [v for v in images if v is not None]
    bytes_ = [v for v in bytes_ if v is not None]
    if images and bytes_:
        print(f"  levels left out: {median(images):.0f} images, {median(bytes_):.0f} MB of them, "
              f"at most {max(bytes_):.0f} MB")
    full = [grab(r"card full ([\d.]+)%", line) for line in lines]
    full = [v for v in full if v is not None]
    if full and median(full) > 30:
        print("  More than half of the frames had nothing left to promise. The card is not slow, it is "
              "full: ask it for fewer bytes (a smaller render size, fewer texture levels) before "
              "looking at the frame again, and read the recreated images in the frees line below it.")


def num(page, name, whole=False):
    value = page.get(name)
    if value is None:
        return "    -"
    return f"{value:6.0f}" if whole else f"{value:.1f}"


def clip(line, width=168):
    return line if len(line) <= width else line[:width - 3] + "..."


def median(values):
    values = sorted(values)
    if not values:
        return 0.0
    middle = len(values) // 2
    return values[middle] if len(values) % 2 else 0.5 * (values[middle - 1] + values[middle])


def ratio(slow, fast):
    if not slow or not fast or median(fast) == 0:
        return "too few pages to say"
    return f"{median(slow) / median(fast):.1f} times the work"


if __name__ == "__main__":
    main()
