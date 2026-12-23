# Bloodbird

Bloodbird is a native, GUI-only desktop mail client written from scratch in
[Blood](https://blood-lang.org/) (Blood 0.0.19).

> **Status: early prototype.** Blood itself is early pre-alpha: its ownership
> checker has known gaps, and its cryptography and TLS are unaudited and not
> suitable for production. Bloodbird is a separate project from the Rustbird
> codebase and currently focuses on a complete local mailbox workflow.

## Showcase

<p align="center">
  <video src="docs/assets/showcase.mp4" poster="docs/assets/showcase.png" controls muted playsinline width="100%">
    <a href="docs/assets/showcase.mp4">Watch the Bloodbird showcase video</a>
  </video>
</p>

[![Bloodbird desktop app](docs/assets/showcase.png)](docs/assets/showcase.mp4)

The showcase walks through reading mail, starring and replying, search,
composing and saving to Sent, Settings and Archive on Windows 11.

## What works

- **Native Blood GUI** — polished light desktop shell built with Blood's own
  GPU `ui` library: blue accent brand mark, pill toolbar, folder pane with
  coloured icons and unread count badges, rounded message cards with sender
  avatars, star/attachment indicators and short dates, a structured reading
  pane with action pills, card-based compose and settings views, and a subtle
  status bar. No browser runtime, no Electron, no CLI/TUI frontend.
- **Thunderbird-compatible local storage** — one standard `.mbox` file per
  folder under `Mail/` (`Inbox.mbox`, `Sent.mbox`, `Drafts.mbox`,
  `Archive.mbox`, `Trash.mbox`), written atomically with readable RFC 5322
  messages. Flags live in a companion `Mail/flags.json` sidecar so the mbox
  files stay portable.
- **Mbox import/export** — parses `From ` separators, folded headers,
  `>From ` escaping, CRLF/LF, `X-Mozilla-Status` read/star/reply bits, and RFC
  2047 Q/B encoded headers. Settings → Import mbox imports a file into Inbox
  and skips duplicate Message-IDs.
- **Reading and folders** — Inbox, Sent, Drafts, Archive and Trash with unread
  counts; select, mark read/unread, star/unstar, reply, forward, archive and
  delete/move to Trash.
- **MIME reading** — multipart/alternative and nested MIME parts, base64 and
  quoted-printable decoding, HTML-to-text rendering and attachment hints.
- **Search** — case-insensitive quick search across subject, sender,
  recipients and body, with a clear button.
- **Compose and drafts** — compose in-app, save to Drafts, send locally to Sent
  (reply marks the original as answered), with reply/forward prefill.
- **Settings** — storage and profile summary, mark-read-on-open toggle, mbox
  import, reload from disk, and account identity/settings editor (email,
  display name, IMAP/SMTP host/port, username) persisted to `settings.json`.
- **Persistence** — changes are saved automatically after UI actions; the
  profile is created on first run with a demo mailbox.

## Profile layout

```
%LOCALAPPDATA%\Bloodbird\          (or $BLOODBIRD_PROFILE; ~/.bloodbird on Unix)
  settings.json                    preferences + account identities
  Mail/
    Inbox.mbox                     standard mbox mailbox
    Sent.mbox
    Drafts.mbox
    Archive.mbox
    Trash.mbox
    flags.json                     read/star/reply/draft flags keyed by folder + message id
```

Set `BLOODBIRD_PROFILE` to use another profile folder (optional, mainly for
testing).

## Build and run (Windows)

The verified Blood 0.0.19 Windows compiler is installed at
`%LOCALAPPDATA%\Programs\Blood`. Clang/lld from Visual Studio LLVM and the
Windows SDK are required for native linking:

```powershell
pwsh -File scripts\build.ps1
.\bloodbird.exe
```

`scripts/build.ps1` runs `blood test`, `blood check`, builds `bloodbird.exe`,
and marks the PE as Windows GUI-subsystem (2) so launching it does not open a
console window. The individual commands are equivalent to:

```powershell
$env:PATH = "$env:LOCALAPPDATA\Programs\Blood\bin;C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\Llvm\x64\bin;$env:PATH"
blood test
blood check
blood build bloodbird.main -o bloodbird.exe
.\bloodbird.exe
```

Dependencies (`ui`, `ui.app` and their transitive Blood packages) are pinned
in `package.lock` to the Blood 0.0.19 release.

## Layout

| File | Purpose |
|---|---|
| `src/main.blood` | GUI runner loop, persistence flush, profile import/reload hooks |
| `src/app.blood` | Window state, messages, views and all Bloodbird UI drawing |
| `src/mail.blood` | Folder kinds, flags, message and folder summary models |
| `src/mbox.blood` | Thunderbird mbox parser/writer, header folding, status flag parsing |
| `src/mime.blood` | RFC 2047 decoding, transfer encodings, multipart/HTML text extraction |
| `src/profile.blood` | JSON settings/account schema and profile load/save |
| `src/storage.blood` | MailStore load/persist, flag sidecar, folder queries, welcome mailbox |
| `scripts/build.ps1` | test/check/build + GUI-subsystem PE marking |

## Tests

```powershell
blood test
```

Covers flags/folders, mbox parsing/export, Thunderbird status flags,
encoded-word decoding, HTML conversion, multipart extraction, settings JSON
roundtrip and folder mbox partitioning.

## Limitations

- **Local mail client**: IMAP/POP3/SMTP network synchronization and OAuth are
  not wired up yet. Account identities are stored in settings, but Blood's
  TLS/crypto are pre-alpha and unaudited, so network transport and at-rest
  encryption need a hardening pass before production use.
- Attachments are detected and summarized; saving/opening arbitrary attachments
  is not implemented yet.
- Compose body is a single-line field in this build.
- Windows x86-64 is the tested platform; `pkg/ui` also targets macOS/Linux,
  but those builds have not been verified here.
