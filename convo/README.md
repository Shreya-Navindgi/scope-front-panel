# Claude Code conversations

The conversations with Claude Code in which this project was built, one Markdown file per session. They are a record to read. Nothing in the project depends on them.

## How they are made

Claude Code keeps each session as a `.jsonl` file in the home folder of the person using it. [tools/convo_log.py](../tools/convo_log.py) turns such a file into Markdown. It needs Python 3.8 or later and no other packages.

**Automatically:** two hooks in [.claude/settings.json](../.claude/settings.json) run the script after every response (`Stop`) and at the end of a session (`SessionEnd`). Each run writes the current session's file again, so do not edit these files by hand. The hook never stops Claude Code: it always reports success, and errors go to `logs/convo_log.log`, which is not committed.

**By hand,** from the repository folder:

```bash
python3 tools/convo_log.py --all                    # every session of this folder
python3 tools/convo_log.py /path/to/session.jsonl   # one session
```

## Format

The name is `<date>_<session-id>.md`, with the date on which the session started in Indian time (IST).

| Part | Content |
|---|---|
| Top of the file | Session ID, start, last entry, number of questions |
| `## 1. <time>` | One turn. The time is when the question was sent, in IST and UTC |
| `### Question` | What the user typed or pasted, as a quote |
| `### Claude` | Claude's replies, in order |
| *Used: Bash ×2, Read* | Tools used at that point, without their input or output |
| *Background task: …* | A task that finished in the background |
| `## Conversation summary` | The summary Claude Code wrote when a long conversation was shortened. Click to open it |

Headings inside messages are moved down some levels, and links are adjusted to work from this folder.

**Left out:** tool input and output, Claude's thinking, skill instructions, reminders added by the editor or Claude Code, and the separate transcripts of subagents.

## Secrets

Text that looks like a password, token, API key or private key is replaced with `[hidden]`. This works by pattern, so it can miss a secret in an unusual form. Look through new files before you commit them. Names and folder paths are not hidden.
