<img src="icon.png" width="64" align="left" alt="">

# R Memo for Haiku OS

[한국어](README.ko.md)

Notes that sit on the desktop and look like notes. Each one is a borderless window that draws itself — a coloured sheet with a header strip and a folded bottom-right corner.

![Three notes on the Haiku desktop](screenshots/notes.png)

## Requirements

Haiku (x86 or x86_64). Build it on the machine you are going to run it on — no cross-compiler needed.

Also builds and runs on arm64, cross-compiled against the Haiku kits; it needs nothing outside them.

## Install with pkgman

| Haiku | Commands |
| --- | --- |
| 32-bit x86 (x86_gcc2) | `pkgman add-repo https://pkgman.rainygirl.com/x86_gcc2`<br>`pkgman install rmemo` |
| x86_64 | `pkgman add-repo https://pkgman.rainygirl.com/x86_64`<br>`pkgman install rmemo` |
| arm64 | `pkgman add-repo http://pkgman.rainygirl.com/arm64`<br>`pkgman install rmemo` |

Then start **R Memo** from Deskbar -> Applications.

If `pkgman add-repo` fails with `Operation not supported`, the network kit of that image has no TLS; use `http://` instead of `https://` in the address.

Or with one command, which picks the repository for the architecture by itself ([how it works](https://github.com/rainygirl/renkuos-rappmarket#install-with-one-command)):

```sh
curl -fsSL https://raw.githubusercontent.com/rainygirl/renkuos-rappmarket/main/install.sh | sh -s -- rmemo
```

## Install from source

```sh
./install.sh
```

This compiles R Memo and its Deskbar item (`RMemoTray`), puts both in `~/config/non-packaged/apps/`, adds R Memo to **Deskbar → Applications**, and puts a link on the Desktop.

```sh
./install.sh --build-only   # compile in place, install nothing
./install.sh --uninstall    # remove it again
```

## Using it

- **The header is the drag handle.** Grab it anywhere to move the note.
- **The folded corner is the resize grip.** Pull it to change the size.
- **The swatch on the left opens the colour menu** — 7 colours.
- **`+` makes a new note**, cascaded down-right of the current one.
- **`×` throws the note away.** If it has anything written on it you are asked first.
- **Closing the last note quits the application**, and launching with nothing saved opens one empty note.
- **The swatch menu** (or a secondary click on the header) also has **Search notes…** and **Show in Deskbar**.

## Searching

![The search window, with the match selected in its note](screenshots/search.png)

- **Alt-F** in any note opens the search window. The list of notes narrows as you type; it looks in the whole text of every note, and each row shows the note's first line and the line the match is on.
- Case is ignored in every script (`éclair` finds `ÉCLAIR`, `жёлтый` finds `Жёлтый`), and Korean, Japanese and Chinese are found as typed.
- **↑ ↓** move through the list, **Return** (or a double click) brings that note to the front with the match selected, and **Alt-G** in the note selects the next match. Text selected in a note when you press Alt-F becomes the search.
- **Escape** closes the search window.

## Deskbar item

![The Deskbar item and its menu](screenshots/deskbar.png)

**Show in Deskbar** in the swatch menu puts a small note into the Deskbar tray; it is off until you turn it on.

- **Click it for a new note.** A running R Memo just opens one; otherwise R Memo starts with it. There is never a second copy.
- **A secondary click opens its menu:** New note, Search notes…, Remove from Deskbar.
- The choice is kept in `~/config/settings/RMemo/tray`, and the item comes back after a restart. From a Terminal, `RMemoTray` (it lies next to R Memo) adds it and `RMemoTray --remove` takes it away.

Notes are saved on quit to `~/config/settings/RMemo/notes` and restored with their text, position, size and colour.

The menus, the search window, the Deskbar item, the confirmation dialog and the button tooltips follow the system language: English, Korean, Japanese, Simplified and Traditional Chinese, Russian, Turkish, Indonesian, Polish, Hungarian, German, French, Italian, Spanish and Vietnamese.

## License

MIT

## AI disclosure

Parts of R Memo were developed with the assistance of AI coding tools
(Anthropic's Claude). All code has been reviewed and tested by the author.
