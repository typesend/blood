# The cones fork

A fork of [Blood](https://github.com/anomalyco/blood) where code is identified by what it does, based on v0.0.27.

- `blood cone NAME|FILE|DIR|PKG...` prints a hash of a function's or test's final code and everything it runs. Names never enter it.
- A release build of a program puts its cone in the binary. `blood cone --binary FILE` prints it without running the program, and `blood cone --binary FILE NAME` checks it against the source here. A match is a claim, not proof: anyone can write a hash into a file. For proof, rebuild from a new store with the same compiler and compare the bytes; different bytes do not prove tampering.
- `blood test` shares passes between checkouts by that hash. `BLOOD_SHARED_VERDICTS` names another folder (`DIR:ro` only reads it), or `0` turns it off.

`attacks/` holds pairs of programs written to break the hash. If a pair prints different things, its cones must differ.
