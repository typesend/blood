# The cones fork

A fork of [Blood](https://github.com/anomalyco/blood) where code is identified by what it does, based on v0.0.27.

- `blood cone NAME|FILE|DIR|PKG...` prints a hash of a function's or test's final code and everything it runs. Names never enter it.
- It also prints, in JSON, a `def1:` hash of each function and test as written: its definition and every definition it names. A generic function, or one whose caller supplies a layer, has no final code of its own and gets only that. `blood cone --defs` gives every function, test, impl and layer its `def1:` and compiles nothing.
- A `def1:` leaves out the compiler, the target, the runtime and linked C, so it does not say a test result still holds. A release that checks or stores code another way moves it, and so does renaming a type, trait, service, constant, field, variant, operation or dot-called method. In a checkout with another history, a function that needs several services or raises several errors can get another `def1:`, and so can what uses it.
- A release build of a program puts its cone in the binary. `blood cone --binary FILE` prints it without running the program, and `blood cone --binary FILE NAME` checks it against the source here. A match is a claim, not proof: anyone can write a hash into a file. For proof, rebuild from a new store with the same compiler and compare the bytes; different bytes do not prove tampering.
- `blood test` shares passes between checkouts by that hash. `BLOOD_SHARED_VERDICTS` names another folder (`DIR:ro` only reads it), or `0` turns it off.

`attacks/` holds pairs of programs written to break the hashes. If a pair prints different things, its cones must differ; a case with a `def` file holds a `def1:` to the same rule.
