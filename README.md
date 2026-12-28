# Nuklear widgets for EFI64-DOS

The combined build fetches the pinned Nuklear revision in `upstream/`.
The adapter uses the upstream single-header API unchanged. It renders
one widget at a time into a fixed scratch arena and translates Nuklear's
rectangles and text into the terminal display list. GUI.EXE and DESKTOP.EXE
have no Java or Nuklear dependency.

The JamVM AWT peers and Swing delegates supply bounds, text and state.
Java handles input, model updates and listener dispatch. See
`jamvm/examples/Counter.java` and `jamvm/examples/Widgets.java`.
Use the MIT option in upstream/LICENSE for Nuklear.

## License

Original EFI64-DOS contributions use [GPL-2.0-only OR GPL-3.0-or-later](LICENSE), subject to the exceptions listed there.
