# GBZ ROM compressor

`comp-gb` converts a legally obtained Game Boy or Game Boy Color ROM into the optional `.gbz` format read by PrizmGBC.

## Build

Open `proj/PrizmGBC.sln` in Visual Studio, select the `comp-gb` project, and build the Release configuration. The output is `comp-gb.exe` in this directory.

The project includes the ZX7 compression implementation under `zx7/`. Its original copyright and BSD 3-Clause terms are preserved in `zx7/LICENSE.txt`.

## Use

From a terminal:

```text
comp-gb.exe game.gb
comp-gb.exe game.gbc
comp-gb.exe game.gb game-compressed.gbz
comp-gb.exe -o game-compressed.gbz game.gbc
```

If no output path is supplied, the tool writes a `.gbz` file beside the input ROM. On Windows, a ROM can also be dragged onto `comp-gb.exe`.

The input must be a `.gb` or `.gbc` file between 4 KiB and 4 MiB, with a size divisible by 4096 bytes. The tool writes to a temporary file first and only moves it into place after the output is complete.

## Container compatibility

The output follows the layout expected by PrizmGBC's existing GBZ reader:

1. The first `0x180` bytes of the ROM, unchanged.
2. A two-byte big-endian page count.
3. One two-byte big-endian payload-size entry per page.
4. The page payloads in order. Each page represents 4096 ROM bytes plus a two-byte instruction overlap. ZX7 is used when the compressed payload is below the existing 3700-byte threshold; otherwise the page is stored uncompressed as 4098 bytes.

The final overlap is padded with `0xFF`, avoiding the uninitialised out-of-bounds bytes used by the old utility. Existing ROM loading code and the on-device decoder are unchanged.

`.gbz` is an optional storage format. The compressor is not needed to build or run the emulator.
