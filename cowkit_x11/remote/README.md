# cowkit_x11 · a program used from outside (0.39.31)

Requested by Forrest Cowcat (2027-01-01). Nicknamed MineAI: "Motif Is Now AI-accessible".

A program built on cowkit_x11 (a Motif program, for instance) can be used by another program: a test script, or an AI
that looks at pictures, reads the widgets and clicks. Nothing of the program is changed or rebuilt for it, it needs no
screen and no X server, and it works the same with every backend (Qt, Win32) on Linux, Windows, Cygwin and Android.

## Start

```sh
mkdir /tmp/folder
COWKIT_X11_REMOTE=/tmp/folder QT_QPA_PLATFORM=offscreen ./consed -ace test.ace &
```

`QT_QPA_PLATFORM=offscreen` (Qt backend) shows no window anywhere; leave it out to watch. With the Win32 backend the
windows are always shown. Without `COWKIT_X11_REMOTE` nothing of this exists in the running program.

The program writes `ready.txt` into the folder when its display is open.

## One round

1. Write the commands, one a line, to a file of another name in the folder and rename it to `command.txt`.
2. The program takes `command.txt` away, does the lines in order from its own event loop, and writes `result.txt`:
   one line for each command, `ok <command>` or `error <command>: <why>`.
3. Read `result.txt` and take it away. Then the next round.

## The log

Every round is also added to the end of `log.txt` in the folder (0.39.28). The program never empties it.

```
# 2027-01-01 04:52:38 cowkit_x11 remote 1 began, shown by QPainter (offscreen platform: no windows on a screen)
# 2027-01-01 04:52:43
screen screen1.png
# ok
# 2027-01-01 04:52:44
doubleclick 64 237
# ok
nonsense 1 2
# error: not a command, or not its arguments (include/cowkit_x11.h)
```

The commands are there as they were given; times and answers are lines that begin with `#`, which `command.txt` skips.
So a copy of `log.txt`, or of a part of it, renamed to `command.txt`, does the same again. The time between two rounds is
not done again: add `wait` lines where the program needs time. A click is logged by its place, not by a widget's name.
`COWKIT_X11_REMOTE_LOG=0` in the environment: no log.

```
screen FILE            a PNG of the screen as X has it: every shown top-level window, in stacking order
png FILE WINDOW        a PNG of one window (an id from windows / widgets: 0x400012)
windows FILE           the X windows as JSON
widgets FILE           the widgets as JSON (Motif: the program has cowkit_x11/xm/widgets_xm.cpp among its sources)
move X Y               press [B]      release [B]      click X Y [B]      doubleclick X Y [B]
key NAME [shift] [ctrl] [alt]         keydown NAME ...   keyup NAME ...     (Return, Escape, Tab, BackSpace, Left, F1, a ...)
text ANY TEXT          typed key by key
wait MS                raise WINDOW   info             end
```

File names are relative to the folder. Coordinates are the screen's, and they are the pixels of `screen`'s picture and the
`x`, `y` of `windows` and `widgets`, so a widget is clicked at `x + w / 2`, `y + h / 2`.

## From Python

`cowkit_remote.py` (this folder; the standard library only) does the rounds:

```python
import cowkit_remote
r = cowkit_remote.Remote("/tmp/folder")
r.wait_ready()
tree = r.widgets()
r.click_widget(cowkit_remote.find(tree, label="Show Contig")[0])
picture = r.screen()                      # a path; cowkit_remote.read_png(picture) gives the pixels
r.run(["text Contig1", "key Return", "wait 300"])
```

From a shell: `python3 cowkit_remote.py /tmp/folder "screen s.png" "click 100 200"`.

## What to know

- **Pictures** are what X drew (as XGetImage gives it): the windows' insides, without the title bars and frames of the
  windowing system, and without the performance display that is laid over a window on its way to the screen.
- **`shown`** says a widget's window is mapped, not that nothing lies over it. `windows` gives the stacking order (the last
  top-level window is on top); `raise WINDOW` brings one to the front.
- **A new window** may be moved by a window manager just after it appears: read the widgets again until the places stay
  (with `offscreen` there is no window manager).
- **Menus**: a cascade button's `menu` lists its items before it is opened; once it is clicked, the open menu is a top-level
  window of its own (class XmMenuShell) with the items' places.
- **Lists and text**: an XmList gives its first 500 items, an XmText its first 4000 bytes (`items_cut`, `value_cut` say so).
- From the first input command on, the real mouse and keyboard are left out (they would move the pointer); `end` lets them
  in again.
- The folder is an open door to the program for whoever can write into it: use one that only you can write to.

## In C, inside the program

`CowkitX11SavePng`, `CowkitX11SaveWindows`, `CowkitX11SaveWidgets` (`include/cowkit_x11.h`) do the same for a test that is
compiled into the program (`CowkitX11SetTestHook`).

## A Motif program's widgets

Add `${COWKIT_X11_XM_WIDGETS_SOURCE}` (`cowkit_x11/xm/widgets_xm.cpp`) to the program's sources: it needs the program's own
Xt and Motif headers, and registers itself before `main()`. Consed 29.4.0.141's Motif GUI does (one line of CMake).

## NOT PORTED YET

- Pictures of a window the graphics card draws itself ("draw": "gpu"): the picture is X's, not the smoothed one.
- Widgets of toolkits other than Motif (Athena ...): `windows` still gives their X windows.
- Drag and drop between programs; the clipboard (CowkitX11TestSetSystemClipboard is C only).
