#!/usr/bin/env python3
"""Writes Claude Code sessions as readable Markdown into convo/.

  python3 tools/convo_log.py --all                 every session of this folder
  python3 tools/convo_log.py --all --from <DIR>    ... and of another copy of the project
  python3 tools/convo_log.py <session.jsonl> ...   chosen transcripts
  python3 tools/convo_log.py --hook                called by Claude Code, see .claude/settings.json

Needs only the Python standard library. The format is described in convo/README.md.
"""

import argparse
import json
import os
import re
import sys
import tempfile
import traceback
from datetime import datetime, timedelta, timezone
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
OUTPUT = REPO / "convo"
ERROR_LOG = REPO / "logs" / "convo_log.log"  # logs/ is not committed
IST = timezone(timedelta(hours=5, minutes=30), "IST")
HIDDEN = "[hidden]"

# --- Secrets ---------------------------------------------------------------

SECRET_NAME = (r"[\w-]*(?:password|passwd|passphrase|pwd|secret|token|api[_ -]?key|access[_-]?key"
               r"|private[_-]?key|credentials?)")
SECRETS = [
    (re.compile(r"-----BEGIN [A-Z ]*PRIVATE KEY-----.*?(?:-----END [A-Z ]*PRIVATE KEY-----|\Z)", re.S), HIDDEN),
    # Well-known formats: Anthropic/OpenAI/Stripe, GitHub, GitLab, Slack, AWS, Google, npm, PyPI, Hugging Face, JWT
    (re.compile(r"\b(?:sk|pk|rk)[-_][\w-]{16,}|\bgh[pousr]_\w{20,}|\bgithub_pat_\w{20,}|\bglpat-[\w-]{16,}"
                r"|\bxox[a-z]-[\w-]{10,}|\b(?:AKIA|ASIA)[A-Z0-9]{16}\b|\bAIza[\w-]{30,}|\bya29\.[\w-]{20,}"
                r"|\bnpm_\w{30,}|\bpypi-[\w-]{30,}|\bhf_\w{20,}|\beyJ[\w-]{8,}\.[\w-]+(?:\.[\w-]*)?"), HIDDEN),
    (re.compile(r"\b(Bearer|Basic)\s+[\w.~+/-]{12,}=*", re.I), r"\1 " + HIDDEN),
    (re.compile(r"(\b[a-z][a-z0-9+.-]*://[^\s/:@]*:)[^\s/@]+(?=@)", re.I), r"\1" + HIDDEN),
    # name = value, "name": "value", --name value
    (re.compile(rf"(\b{SECRET_NAME}\b[\"'`]?\s*[:=]\s*)(\"[^\"\n]+\"|'[^'\n]+'|`[^`\n]+`|[^\s\"'`,;]+)", re.I),
     r"\1" + HIDDEN),
    (re.compile(rf"(--{SECRET_NAME}\s+)(?!-)\S+", re.I), r"\1" + HIDDEN),
    # "my password is hunter2": only values with a digit, so "the password is wrong" stays
    (re.compile(r"(\b(?:password|passphrase|token|api key|secret)\s+is\s+)(?=\S*\d)\S+", re.I), r"\1" + HIDDEN),
    # Anything long and random-looking. Git hashes have no capitals and stay.
    (re.compile(r"\b(?=\w*[a-z])(?=\w*[A-Z])(?=\w*\d)[A-Za-z0-9_]{40,}\b"), HIDDEN),
]


def hide_secrets(text):
    for pattern, replacement in SECRETS:
        text = pattern.sub(replacement, text)
    return text


# --- Markdown --------------------------------------------------------------

def outside_code(line, change):
    """Applies change to the parts of a line that are not `inline code`."""
    parts = re.split(r"(`+[^`]*`+)", line)
    return "".join(part if i % 2 else change(part) for i, part in enumerate(parts))


def tidy(text):
    """Makes a message safe to place inside our file: its headings go below ours,
    <tags> stay visible, and links relative to the repository work from convo/."""
    lines = []
    fence = None
    for line in text.strip().splitlines():
        marker = re.match(r"\s*(`{3,}|~{3,})", line)
        if fence:
            if marker and marker[1].startswith(fence) and not line.strip().strip("`~"):
                fence = None
        elif marker:
            fence = marker[1]
        else:
            line = re.sub(r"^(#{1,6})(?=\s)", lambda m: "#" * min(6, len(m[1]) + 3), line)
            line = re.sub(r"(\]\()(?![a-z][a-z0-9+.-]*:|[/#]|\.\./)(?=[^)\s])", r"\1../", line)
            line = outside_code(line, lambda s: re.sub(r"<(?=[A-Za-z/!])(?!https?:)", "&lt;", s))
        lines.append(line)
    if fence:
        lines.append(fence)  # never let an unclosed block swallow the rest of the file
    return "\n".join(lines)


def quote(text):
    # Two spaces at the end keep the line breaks as typed.
    return "\n".join(f"> {line}  " if line.strip() else ">" for line in tidy(text).splitlines())


def both_clocks(timestamp):
    ist, utc = timestamp.astimezone(IST), timestamp.astimezone(timezone.utc)
    day = "" if ist.date() == utc.date() else f"{utc:%Y-%m-%d} "
    return f"{ist:%Y-%m-%d %H:%M:%S} IST ({day}{utc:%H:%M:%S} UTC)"


# --- Reading a transcript --------------------------------------------------

def parse_time(text):
    return datetime.fromisoformat(text.replace("Z", "+00:00"))


def tag(name, text):
    match = re.search(rf"<{name}>(.*?)</{name}>", text, re.S)
    return match[1].strip() if match else ""


def without(names, text):
    return re.sub(rf"<({names})\b[^>]*>.*?</\1>", "", text, flags=re.S)


def typed_by_user(text):
    """The user's own words, without what the editor and Claude Code add."""
    if "<command-name>" in text:
        return f"{tag('command-name', text)} {tag('command-args', text)}".strip()
    if "<bash-input>" in text:
        return "! " + tag("bash-input", text)
    text = without("system-reminder|ide_opened_file|local-command-stdout|local-command-stderr"
                   "|local-command-caveat|bash-stdout|bash-stderr", text)
    return re.sub(r"</?pasted_content\b[^>]*>", "", text).strip()


def texts(content):
    if isinstance(content, str):
        return content
    parts = []
    for block in content or []:
        if block.get("type") == "text":
            parts.append(block["text"])
        elif block.get("type") in ("image", "document"):
            parts.append(f"[{block['type']} attached]")
    return "\n\n".join(parts)


def background_note(text):
    if "<task-notification>" in text:
        return "Background task: " + (tag("summary", text) or tag("status", text) or "finished")
    return "Report received from another agent"


def read_events(path):
    """Yields (kind, time, text) in file order. Kinds: user, summary, note, reply, tool."""
    seen = set()
    with open(path, encoding="utf-8", errors="replace") as file:
        for line in file:
            try:
                entry = json.loads(line)
                kind = entry.get("type")
                if kind not in ("user", "assistant", "attachment") or entry.get("isSidechain"):
                    continue
                if entry.get("uuid") in seen:
                    continue
                seen.add(entry.get("uuid"))
                time = parse_time(entry["timestamp"])

                if kind == "attachment":  # typed while Claude was still working
                    attachment = entry["attachment"]
                    if attachment.get("type") != "queued_command":
                        continue
                    text = texts(attachment.get("prompt"))
                    if "<task-notification>" in text or "<agent-message" in text:
                        yield "note", time, background_note(text)
                    elif not attachment.get("isMeta") and typed_by_user(text):
                        yield "user", time, typed_by_user(text)
                    continue

                content = entry["message"]["content"]
                if kind == "assistant":
                    for block in [{"type": "text", "text": content}] if isinstance(content, str) else content:
                        if block["type"] == "text" and block["text"].strip():
                            yield "reply", time, block["text"]
                        elif block["type"] == "tool_use":
                            yield "tool", time, block["name"]
                    continue

                text = texts(content)
                if entry.get("isCompactSummary"):
                    yield "summary", time, without("system-reminder", text)
                elif (entry.get("origin") or {}).get("kind") in ("task-notification", "peer"):
                    yield "note", time, background_note(text)
                elif entry.get("isMeta"):
                    continue  # skill instructions and reminders
                elif text.startswith("[Request interrupted by user"):
                    yield "note", time, "Interrupted by the user"
                elif typed_by_user(text):
                    yield "user", time, typed_by_user(text)
            except (ValueError, KeyError, TypeError, AttributeError):
                continue  # a half-written last line, or a form we do not know


# --- Writing the file ------------------------------------------------------

def render(path, session, last_reply=None):
    """Returns (file name, Markdown), or None if the user typed nothing."""
    events = list(read_events(path))
    questions = [e for e in events if e[0] == "user"]
    if not questions:
        return None
    if last_reply and last_reply.strip():
        # The hook can run before the last reply is in the transcript.
        after = events[max(i for i, e in enumerate(events) if e[0] == "user"):]
        if not any(e[0] == "reply" and e[2].strip() == last_reply.strip() for e in after):
            events.append(("reply", events[-1][1], last_reply))

    start = questions[0][1]
    out = [f"# Claude Code session, {start.astimezone(IST):%Y-%m-%d}",
           f"- **Session:** `{session}`\n- **Started:** {both_clocks(start)}\n"
           f"- **Last entry:** {both_clocks(events[-1][1])}\n- **Questions:** {len(questions)}"]
    tools = {}
    number = 0
    replying = False

    def flush_tools():
        if tools:
            out.append("*Used: " + ", ".join(n if c == 1 else f"{n} ×{c}" for n, c in tools.items()) + "*")
            tools.clear()

    for kind, time, text in events:
        if kind == "tool":
            if not replying:
                out.append("### Claude")
                replying = True
            tools[text] = tools.get(text, 0) + 1
            continue
        flush_tools()
        text = hide_secrets(text)
        if kind == "user":
            number += 1
            out += [f"## {number}. {both_clocks(time)}", "### Question", quote(text)]
            replying = False
        elif kind == "summary":
            out += [f"## Conversation summary, {both_clocks(time)}",
                    "Claude Code shortened the conversation here and continued from this summary.",
                    f"<details>\n<summary>Show the summary</summary>\n\n{tidy(text)}\n\n</details>"]
            replying = False
        elif kind == "note":
            out.append(f"*{tidy(text)} ({time.astimezone(IST):%H:%M} IST)*")
        else:
            if not replying:
                out.append("### Claude")
                replying = True
            out.append(tidy(text))
    flush_tools()
    name = f"{start.astimezone(IST):%Y-%m-%d}_{session}.md"
    return name, "\n\n".join(out) + "\n"


def export(path, last_reply=None):
    path = Path(path)
    result = render(path, path.stem, last_reply)
    if result is None:
        return None
    target = OUTPUT / result[0]
    data = result[1].encode("utf-8")
    if target.exists() and target.read_bytes() == data:
        return target
    OUTPUT.mkdir(exist_ok=True)
    # Written beside the target and then renamed, so a reader never sees half a file.
    handle, temporary = tempfile.mkstemp(dir=OUTPUT, prefix=".convo-", suffix=".tmp")
    try:
        with os.fdopen(handle, "wb") as file:
            file.write(data)
        os.chmod(temporary, 0o644)
        os.replace(temporary, target)
    except BaseException:
        os.unlink(temporary)
        raise
    return target


def transcripts(project):
    """Claude Code keeps sessions in a folder named after the project's path."""
    base = Path(os.environ.get("CLAUDE_CONFIG_DIR") or Path.home() / ".claude") / "projects"
    folder = base / re.sub(r"[^A-Za-z0-9]", "-", str(project))
    return sorted(folder.glob("*.jsonl"))


def run_hook():
    """Never raises and prints nothing, so it cannot disturb Claude Code."""
    try:
        event = json.load(sys.stdin)
        export(event["transcript_path"], event.get("last_assistant_message"))
    except BaseException:
        try:
            ERROR_LOG.parent.mkdir(exist_ok=True)
            with open(ERROR_LOG, "a", encoding="utf-8") as log:
                log.write(f"{datetime.now(timezone.utc):%Y-%m-%dT%H:%M:%SZ} {traceback.format_exc()}\n")
        except OSError:
            pass


def main():
    parser = argparse.ArgumentParser(description="Write Claude Code sessions as Markdown into convo/.")
    parser.add_argument("transcript", nargs="*", type=Path, help="session file (.jsonl)")
    parser.add_argument("--all", action="store_true", help="every session of this project folder")
    parser.add_argument("--from", dest="copies", action="append", default=[], metavar="DIR",
                        help="with --all: also sessions of another copy of the project")
    parser.add_argument("--hook", action="store_true", help="read the hook event from standard input")
    options = parser.parse_args()
    if options.hook:
        run_hook()
        return 0
    paths = list(options.transcript)
    if options.all:
        for project in [REPO, *(Path(copy).resolve() for copy in options.copies)]:
            paths += transcripts(project)
    if not paths:
        parser.error("no sessions found; give a transcript or --all")
    for path in paths:
        print(f"{path.name} -> {export(path) or 'nothing to write'}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
