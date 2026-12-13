# ASM101 1.3.0

Native x86-64 assembly debugging for Ubuntu 24.04 amd64, using real NASM, ld and GDB.

## New features

- **Link with external objects:** right-click Build or press **F8** to show the **Link with** field. List extra object files, archives or `ld` options, such as `bib.o`, and they are linked after the program's own object. Relative paths resolve from the source file's folder, **Add…** picks files with a dialog, and quotes handle paths with spaces. Changing the field requires a new Build.
- **Step over library calls:** Step on a `call` into code from another source file, such as a course library, runs that function to its return as one step, and the status bar names the function. Calls to functions in your own file still step inside. If the program stops in foreign code, the editor no longer highlights an unrelated line.

## Fixes

- **Working directory:** the program now runs in the source file's folder, like Build. Relative file names in program arguments, such as `image.bmp`, are found next to the `.asm` file, and output files are created there.

## Download and install

Download `asm101_1.3.0-1_amd64.deb` and optionally verify it with `SHA256SUMS`.

```sh
sudo apt install ./asm101_1.3.0-1_amd64.deb
```

Launch **ASM101** from the applications menu or run `asm101`.

Build **F7** → Start **F5** → Step **F10**; Stop is **Shift+F5**.

This desktop release comes from `main`. Android development remains on the separate `android` branch.

## Validation

The release build runs ten integration tests covering real GDB execution, memory/symbols, stack transfers and pointer labels, program arguments, stdout capture, per-byte ASCII interaction, and linking with an external object that has its own debug information.
