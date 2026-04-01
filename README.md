# tracker-qt

A Qt6/KDE port of the Haiku Tracker file manager, for Linux.

## What this is

[Haiku](https://www.haiku-os.org/) is an open-source operating system that continues the work of BeOS. Its file manager, Tracker, traces its lineage back to classic MacOS finder. The Haiku developers have been actively maintaining and improving it for years. We have a lot of respect for that work.

We just want to run it on Linux.

This project is a port of Tracker's ideas and UX to Qt6/KDE Frameworks 6. It is not a fork or a replacement — if you want the real thing, run Haiku.

## Relationship to upstream

We track the Haiku Tracker source at `src/kits/tracker/` in the [haiku/haiku](https://github.com/haiku/haiku) repository. A scheduled agent pulls upstream and flags relevant changes. When the Haiku developers improve Tracker's behavior — trash handling, drag semantics, keyboard navigation — we review it and merge as best we can.

We are not trying to be a perfect translation of every Haiku-specific feature. Things like BeFS attributes and live queries are Haiku OS primitives that don't map cleanly to Linux. But the UX decisions, the interaction model, the feel — that we try to honor faithfully.

## What we added

A few things we built I wanted:

- **Disclosure triangles in list view** — because thats how classic MacOS worked, I liked it.
- **Markdown hover preview** — hover over a `.md` file for 500ms and get a rendered preview. Uses [mdread](https://github.com/gemalai/mdread), a small Rust rendering library.
- **KDE integration** — file operations go through KIO, so copy/move/trash works with KDE's job system, undo stack, and progress notifications. Drag and drop follows Dolphin modifier conventions.

## Building

```bash
# Dependencies: Qt6, KDE Frameworks 6 (KIO, KIconThemes, Solid, and friends), SQLite3, mdread
cmake -B build -S .
cmake --build build
```

mdread must be installed system-wide first:
```bash
# from the mdread source tree
cargo build --release
sudo install -m 755 target/release/libmdread.so /usr/local/lib/
sudo install -m 644 mdread/include/mdread.h /usr/local/include/mdread/
sudo ldconfig
```

## The full 1998 experience

If you want BeOS-style icons system-wide, [jcherven/BeOS-r5-Icons](https://github.com/jcherven/BeOS-r5-Icons) is a labor of love. Install it as an icon theme and point Qt at it:

```bash
QIcon::setThemeName("BeOS-r5-Icons");
```

Note that the repo has no declared license — use at your own discretion.

## License

tracker-qt is original code written for this port, released under the MIT License.

The Haiku Tracker source, which we study and draw design inspiration from, is licensed under the [Be Sample Code License](https://github.com/haiku/haiku/blob/master/docs/develop/darkwyrm/learning_to_program_with_haiku/sources/BeOS%20Sample%20Code%20License.txt) — a permissive MIT-style license from Be Inc., 2000. We are grateful to Be Inc., the OpenTracker project, and the Haiku developers for keeping this software alive and open.

## Who are we?
Stephen Roylance and Anthropic claude.  This would not have been possible without competent AI coding agents.  Porting tracker to QT and linux sounds like a 6 month project. it was a prompt and an afternoon.
