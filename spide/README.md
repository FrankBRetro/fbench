# FBench for SpriNTtoMac

The benchmark for the VDI, the AES and GDOS with an interface made with SpIDE from the [spasm](https://github.com/FrankBRetro/spasm) project, for
[SpriNTtoMac](https://github.com/FrankBRetro/SpriNTtoMac). The FBench in the folder above is as it was.

What measures is the same: `TESTS.C`, `PDFREP.C` and the others here only include the sources of the folder above, so that results, profiles (`*.FBP`), reports and
script commands of the two can be compared and exchanged. The window is new.

![Results](docs/results.png)

- On the left the groups of tests, on the right those of the chosen group. A double click, or Space, takes a test (or a group) in or leaves it out.
- The columns below compare with the baseline, on a scale of powers of ten: green is faster, red is slower. Without a baseline they compare the tests with each other. A click on a
  column picks its test.
- *Run the chosen* (^R), *Run all* (^A). Escape or the red button stops.
- The *Baseline* menu has up to four machines. A is the STE that is built in.
- *File* has the reports: text, PDF, blitter off and on, and a folder with profiles.
- *Settings* (F2): how long each test takes, ten runs with their swing, the GDOS font, the blitter, the mouse, and staying behind other programs.
- Hints, keyboard control for everything, the looks of other systems and see-through windows: *Window > Theme...*

![Machine](docs/machine.png)

*The figures in the first picture are from a simulator, where time does not pass as on a computer: they say nothing.*

The processor is what the system says it is; the other FBench finds out by itself. The settings are in `FBENCH.INF` beside the program.

## Build

    make          FBENCH.PRG, for a 68030, with spcc and spasm from ../../spasm
    make test     on the simulated Atari

In SpIDE on the Atari: open `FBENCH.PRJ` and choose *Build*. The sources of the folder above have to be there.

MIT licence, Copyright (c) 2026 Francis C Bullen: see `../LICENSE`.
