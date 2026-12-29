# The cones fork

A fork of [Blood](https://github.com/anomalyco/blood) where code is identified by what it does, based on v0.0.26.

- `blood hash NAME|FILE|DIR|PKG...` prints a hash of what code does. Names never enter it. `run1:` covers a function's final code, everything it runs, the runtime and linked C. `code1:` leaves out the last two. `def1:` covers what was written and everything it names, and needs no compiling (`--defs`).
- `blood hash --compare REF TARGET...` lists what really changed between a git ref and the working tree, and tells a function's own edit from one further down.
- `blood pkg` commands keep a hash of every public function in `package-cones.lock`, and list what an upgrade changed. `package.lock` stays as upstream writes it.
- `blood pkg update` also says what the upgrade means for your own code: which programs and tests it affects, that it affects none, or that it can't tell. `--require-unaffected` puts that in the exit code (0, 4 and 3), so that CI can merge a harmless upgrade by itself. `blood hash --uses` lists what your code uses of its packages.
- A release build of a program carries its hash. `blood hash --binary FILE NAME` checks it against the source here. A match is a claim, not proof: anyone can write a hash into a file. For proof, rebuild from a new store with the same compiler and compare the bytes. Different bytes do not prove tampering.
- `blood test` shares passes between checkouts by run hash. `BLOOD_SHARED_VERDICTS` names another folder (`DIR:ro` only reads it), or `0` turns it off.

A cone is a function and everything it reaches, as upstream uses the word. The hashes are of cones.

`attacks/` holds pairs of programs written to break the hashes. If a pair prints different things, its run hashes must differ. A case with a `def` file holds a `def1:` to the same rule.

`upgrades/` holds upgrades, some made to look harmless and four from Blood's own history. Where a program behaves differently after one, or C for another platform changed, the answer must not be "unaffected".
