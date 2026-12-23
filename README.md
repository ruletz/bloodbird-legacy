# Bloodbird

Bloodbird is a from-scratch, GUI-only mail client written in
[Blood](https://blood-lang.org/) (Blood 0.0.19).

> **Status: early prototype.** Blood itself is early pre-alpha: its ownership
> checker has known gaps, and its cryptography and TLS are unaudited and not
> suitable for production. Bloodbird is a separate multi-session rewrite and
> does not replace the working Rustbird installation until feature parity is
> reached.

## Current milestone

- Native Blood GPU desktop UI (Windows/macOS/Linux): Thunderbird-style
  three-pane mail shell with toolbar, folder pane, message list and reading
  pane.
- In-memory message selection, mark read/unread and star toggles.
- Thunderbird-compatible mbox parser/exporter: `From ` separators, folded
  headers, `>From ` unescaping/escaping, body/header split.
- Core mail model: flags, messages, folder summaries.
- JSON-profile settings/account schema scaffold.
- Tests for flags, mbox parse/export and settings JSON.

Optional: set `BLOODBIRD_MBOX` to an mbox file path before launch to load that
mailbox into the shell (otherwise the demo mailbox is shown). This is a
temporary developer hook, not a CLI.

## Build and run (Windows)

The verified Blood 0.0.19 Windows compiler is installed under
`%LOCALAPPDATA%\Programs\Blood`. Clang/lld from Visual Studio LLVM must be on
`PATH`:

```powershell
$env:PATH = "$env:LOCALAPPDATA\Programs\Blood\bin;C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\Llvm\x64\bin;$env:PATH"
blood test
blood check
blood build bloodbird.main -o bloodbird.exe
.\bloodbird.exe
```

`blood pkg add` dependencies are pinned in `package.lock` (currently the
native `ui` and `ui.app` packages from the Blood 0.0.19 release).

## Next milestones

1. MIME parsing/rendering, encoded headers, attachments and HTML reading pane.
2. Profile storage layer: Mbox first (Thunderbird equivalent), then
   SQLite/Parquet with encryption and atomic conversion; import Thunderbird
   profiles.
3. IMAP/POP3/SMTP sync with OAuth/mail credentials.
4. Compose window, address book, calendar/tasks, search index, settings parity,
   and Windows installer/shortcut.

## Layout

- `src/main.blood` — GUI entry point and smoke test.
- `src/app.blood` — native UI shell and state updates.
- `src/mail.blood` — flags and message model.
- `src/mbox.blood` — mbox parser/writer.
- `src/profile.blood` — JSON profile settings/account schema.
