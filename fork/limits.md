# Known limits

What the fork gets wrong, can't tell or hasn't been tried on. [design.md](design.md) explains the terms.

## Run and code hashes
- Two programs with one run hash can still crash with different names or line numbers in the message.
- Renaming an error can move the hash of a function that fails with it. An uncaught error prints its name, and Blood orders several by an ID made from their names.
- Making a field private, adding `@inline`, or swapping a literal for a constant moves a hash without changing what the code does.
- A function that quotes a definition by name (`quote { f() }` in a deriver) has no run hash, and neither does anything that calls it. That is about 1% of std. It does have a definition hash. Code a deriver generates is unaffected.
- `blood hash` describes a clean build. A build in a used store can differ from it, and `--binary` shows that ([#8538](https://github.com/anomalyco/blood/issues/8538)).
- `blood hash` on all of std needs about 20 GB of memory. `--defs` doesn't.

## C
- System headers aren't hashed, and neither is whether `__has_include` finds one. System libraries are known by name. The C compiler, its settings and the SDK aren't in the hash.
- A library's own dependencies aren't followed. A system macro that expands `__FILE__` puts the checkout's path in the program unseen.
- Assembly behind a CPU-feature macro is seen only when hashing with the same `BLOOD_CPU`. An SDK outside the usual folders refuses all C.

## Definition hashes
- Renaming a type, trait, service, constant, field, variant, operation or dot-called method moves them.
- They leave out linked C, the runtime, the target and the compiler.
- A release that stores code another way can move them, though from 0.0.25 to 0.0.27 none moved for that reason. A release that edits a low-level function in std moves everything above it, which was most of `http` ([design.md](design.md#do-definition-hashes-survive-a-new-blood-release)).

## Comparing
- A rewritten generic function counts as changed, even if it behaves alike.
- Most refactors count as changed too, because they compile to other code. In four real ones, 1 of 622 affected functions and tests was "rewritten, same behaviour". What `--compare` does well is narrowing down: 178 of 1,779 had changed themselves.
- Code that hasn't changed isn't compiled, so `--compare` doesn't tell you that it compiles.
- If the runtime itself differs between the two versions, generic functions are "can't tell".

## What an upgrade means for your code
- **Only `pkg update` says it.** `pkg lock` and `pkg add` can upgrade a package too, and only list its changed functions.
- The comparison is of your code as it is now, with the old and the new versions. If you already adapted it to the new version, it may not compile with the old one, and then the answer is "can't tell".
- Where a package pins a prebuilt library for this platform (`Ffi.archives`), `pkg update` downloads it if it isn't here, the old one too, because it has to hash it. Not with `--offline` or `--frozen`; then the answer can be "can't tell". Another library for this platform always counts as "affected", even if only a header that nothing includes changed.
- After moving to a new Blood release it is always "can't tell", because every program is compiled anew.
- Programs, tests and C are judged for the platform it runs on. Where C for Linux, macOS or Windows changed that isn't this one, the answer is "can't tell" and CI doesn't merge. Run it there to know. It says that somewhat too often, because it compares files and not what they compile to.
- It can say "affected" where nothing you would notice changes, because it goes by what was written: a refactor, or code that only another platform runs. It takes everything in the workspace into account, also code no program uses.
- An unaffected program can still name other lines or functions in a crash message.
- It takes about as long as checking the whole workspace twice from nothing: 20 s on top of 2 s for [Bloodshot](https://github.com/anomalyco/bloodshot), 2 s for a small program.
- Whatever `blood check` accepts and `blood build` then refuses is seen only as "can't tell" or "affected", never named as that.

## The lock file
- Telling a package's own edits from its dependencies' needs the previous version in the package cache.
- "Changed" doesn't say whether callers still compile.
- A change to linked C is reported once, on the package that links it.

## Binaries
- The record is a claim anyone can write. `--dev` builds and libraries carry none. Apple's universal files aren't read.
- Rebuilding gives other bytes when C uses `__FILE__`, or with another C compiler, linker, SDK, optimisation profile or output name.

## Shared results
- Both sides need the same compiler binary, stack limit and link settings (`TZ`, `SDKROOT`, `DEVELOPER_DIR` and others). Tests that run as native code also need the same C compiler at the same path.
- A test near the time or memory limit can pass in CI and fail elsewhere.
- Tests that Blood never saves aren't shared: those that touch the outside world or depend on the run. In `yaml` that is all 31.

## What a failing test's code did before
- After an undo whose pass was replayed, Blood doesn't know of that pass. The note then says "unless it passed in between".
- For a test that Blood doesn't remember, a pass in another checkout is known only if it came after the failure. Before that it has no run hash.
- Packages that link C get no notes, as they share no passes. In `http` that leaves out five tests of `h3` that crash on the Mac this was tested on every time, on unmodified 0.0.26 too.
- A seeded or property test gets "already failed" one run late: Blood first retries only the input that failed, and that has another key.
- A test with a step budget, or whose run hash can't be made, is recognised only in its own checkout.
- Another compiler, time limit or setting is another key, so after building a new compiler nothing is known.
- `blood test --last` doesn't repeat the notes.

**Not tested:** Linux, Windows, WebAssembly, and two real machines.
