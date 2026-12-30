# How the hashes work

[limits.md](limits.md) has what they can't do. [README.md](README.md) says how to build the fork and repeat its checks.

## The words

A **cone** is a function and everything it reaches, as Blood already uses the word. It is a region of code, never a hash. The hashes of it have their own names.

| Hash | Of | Moves when | Used for |
|---|---|---|---|
| `run1:` run hash | The final code, plus the runtime and linked C | Any of those change | Test results, binaries |
| `code1:` code hash | The final code alone | The code or the compiler changes | "Is it the same function?" |
| `def1:` definition hash | What was written, and everything it names | The code changes | Comparing versions, the lock file |

`blood hash NAME` prints the run hash, or the definition hash for a function that has no run hash. `--json` gives all three. `--defs` gives only definition hashes and compiles nothing. A list shows twelve digits of each. One row, JSON and everything stored have the whole hash.

## Run and code hashes

`compiler/cone/cone.blood` reads `ClosedBundle`, the program Blood hands to its code generators. By then every call is settled, so nothing is guessed.

1. Start from the function, the runtime and any function C may call. Follow every reference.
2. Hash each function's own code with debug information removed.
3. Combine hashes from the bottom up, so a function's hash covers what it calls.
4. For functions that call each other in a loop, group those that behave alike, then hash the whole group.

**Never included:** names of functions, types, fields, variants, layers, packages and locals; comments; formatting; the order things are declared in; line numbers; any ID that only means something in one checkout.

**Only what this program can run counts.** Since 0.0.26, what a compiled program holds depends on what is in it, so a test could get another hash because of the tests beside it. Two rules prevent that:
- A call that only another platform makes, such as one inside `if std.os.target() is .Windows`, is marked and not followed. Blood puts an empty stand-in there, unless something else in the program calls it for real.
- Some of the runtime joins only when a program needs it: the part for property tests, and the part for forking tasks. Each has its own hash, added only for code that can reach it. Runtime that joins for any other reason is refused.

Text a program can print is code, so it is included. Renaming a field that is written out as JSON does change the hash.

**If a reference can't be followed, there is no hash.** It is an error or a listed reason, never a smaller hash. A function without one doesn't cost its package the others.

**C** (`compiler/emit/native_cone.blood`): each source, the package's own headers and embedded files, the flags, and libraries in `lib_dirs`. Clang preprocesses each source the way a test, a release and a sanitizer build would, and reports every file it opened. If one of them belongs to the package and isn't in the hash, there is no hash. The same goes for inline assembly that may read a file, `__FILE__`, `__TIME__`, C++ and assembly sources. System headers and libraries aren't hashed.

## Definition hashes

`compiler/cone/def_cone.blood` and `compiler/drive/cone_defs.blood`. They read a definition after checking and before any compiling, and follow every definition it names, `std` included. What is hashed of each: its stored form, what every name in it settled on, and for generated code the form the generator wrote.

- **The checker's own working form is left out**, because it changes between releases while the source doesn't. The checker makes it from exactly the things that are hashed, so it says nothing more about behaviour. A first byte versions the encoding.
- **So are two traces of how a compiler works.** Between 0.0.25 and 0.0.26 they alone moved 116 of `csv`'s 359 hashes; without them, none moves.
  - Which types and traits the checker came across. One is left out only if the code reaches it anyway, so what it is still counts. If nothing else reaches it, it stays in.
  - The mark 0.0.26 puts on `X.Y {}`. It only lets the checker refuse that form where `X` is a constant. In accepted code it means the same as `X.Y`.

- **Nothing follows the store's order.** Blood numbers definitions as it meets them and keeps some lists, such as the errors a function can raise, in the order of those numbers. Before hashing, each form is written out again in an order taken from the forms of the definitions it names. Otherwise unrelated code moves the hash. [`checks/hash-steady`](checks/hash-steady) checks this. Where two forms are alike the full name decides, and that never ties: Blood refuses two definitions with one full name (`duplicate_definition`), private or in another package.
- Whatever a caller still has to decide stays in the hash as an open requirement: a trait bound and the operations called through it, or a service.
- Every function, test, impl and layer gets one, generic or not. Types and constants don't: what a type does sits in its impls, and a function that reads a constant already carries its value.
- The function's own name isn't in it, so a rename shows as a rename. Names of types, traits, services, constants, fields, variants, operations and dot-called methods are.
- Linked C, the runtime, the target and the compiler are left out. Whoever compares two of them has to compare those apart.
- So is a Blood function that only C calls. If C calls back into an `@export` function, editing it changes what the caller does and not the caller's `def1:`. `--compare` and `package-cones.lock` add the C and every function it can call back (`cone_def_beside`). Anything new that relies on `def1:` must do the same, or refuse packages that link C.

## What a hash can't say

**That two different pieces of code do the same thing.** It identifies what was written, or what that compiles to. Split a function in two, and the result behaves the same and has another hash. In four real commits of Blood's packages named "refactor", one of 622 affected functions and tests kept its compiled code. So the hash rarely proves a refactor safe. It does say exactly which functions to look at.

**Changes at the bottom spread.** A hash covers everything beneath it, so editing one low-level function gives a new hash to all code above it. That is why every report here tells "changed itself" from "changed only through something it calls".

## Do definition hashes survive a new Blood release?

Yes, when the code beneath them does. These are packages hashed with five versions of the compiler, each with its own standard library:

| Release | Definition hashes that moved | Of those, with no change in the code beneath |
|---|---|---|
| 0.0.23 to 0.0.24 | `csv` 226 of 340, `semver` 159 of 239 | Ten generated `Show` implementations, which the newer release writes differently |
| 0.0.24 to 0.0.25 | None | |
| 0.0.25 to 0.0.26 | `csv` 221 of 359, `semver` 80 of 126, `http` 5,216 of 6,740 | None |
| 0.0.26 to 0.0.27 | `csv` 28 of 225, `semver` 80 of 123, `http` 5,301 of 7,066 | None |

For the last two rows, one source was hashed with both compilers, and every hash agreed: 7,603 the first time, 15,185 the second. The movement comes from releases editing low-level functions in std that most of `http` sits on. (`csv` has fewer hashes in the last row because much of it was split and renamed.) Hashes of compiled code change with every release.

## Comparing two versions

`blood hash --compare REF TARGET...`, in `compiler/drive/cone_compare.blood`. The comparison itself is `compiler/cone/compare.blood`, which knows nothing of git or stores.

1. Read the old version out of git into a temporary folder, through a throwaway index. The checkout, its index, branch and worktree list aren't touched.
2. Hash both versions by definition, each with a new store, because generated code can depend on what a used store built before.
3. A function whose definition hash is equal is done, if the runtime and the package's C are equal too.
4. Compile only the rest, on both sides, and compare their run hashes.

- **Own change or a callee's:** it is the function's own if its body, closures, constants or layouts differ, or if a call now goes to a different function.
- **Rewritten, same behaviour:** the definition differs and the run hash doesn't. Not a change.
- **Generic functions, impls and layers** are judged by definition alone, so a rewrite of one counts as a change.

## The lock file

`package-cones.lock` sits beside `package.lock`, which stays exactly as upstream writes it. Code: `compiler/drive_core/workspace/cone_lock.blood` and `compiler/drive/packages/cone_*.blood`.

- The header names the hash format, the Blood version and std. Each entry names a package, its file and dependency hashes, a digest of the C it links, and one definition hash for each public function, impl and layer, or why there is none.
- Upstream Blood can rewrite `package.lock` without knowing about this file. So an entry that no longer matches counts as missing.
- It never fails a command and never stops a build. Only a report needs it.
- An upgrade report hashes both versions from the package cache with the compiler that is running, so a new compiler is never blamed on a package.

## What an upgrade means for your code

`blood pkg update`, also with `--dry-run`, ends with what the upgrade does to the workspace itself. The answer is one of three: **unaffected**, **affected**, or **can't tell**. Code: `compiler/cone/effect.blood` (the comparison, which knows nothing of files), `compiler/drive/packages/cone_effect.blood` (the two readings) and `compiler/drive/cone_uses.blood` (`blood hash --uses`).

1. Copy the workspace once into a temporary folder. Put the new `package.lock` there, check the code, and read every definition of the workspace and all it reaches. Then do the same with the old lock, and with the old tags and commits where `package.blood` names new ones. Each reading gets a new store.
2. Compare each of the workspace's own definitions by definition hash.
3. Compare what those hashes leave out, below.

**The compared thing is your code, not the list of changed functions.** Looking up which changed functions you use would miss an upgrade that adds something: a method that now wins over a trait's, or a package that writes other code into yours. Both change your program while nothing you used was edited. Your own definition's hash moves in both.

| What a definition hash leaves out | How it is settled |
|---|---|
| The compiler, std, the runtime, the target | The same in both readings. The answer names the target, and is for that one |
| C a package links, its headers, embedded files, flags and libraries | Compared by the digest the run hash uses. Only packages that moved are read: the workspace's own C and that of other packages is the same files in both readings, so it needn't even be hashable |
| C that a new version, or a new package under it, starts to link | The list of what is linked is compared too |
| A function that C calls back | Its definition hash is compared for every package that links the C |
| Whether it still compiles | `blood check` on both. Only code that compiled before can be broken by the upgrade |
| C for other platforms | Compared as written, without a C compiler: what the package's `ffi` links there, every file that can lead to, and Blood functions such C can call. A prebuilt library (`Ffi.archives`) is compared by the checksum the manifest pins, for every target but this one, so also for iOS and for another processor. If any of it differs, the whole answer is "can't tell", and each program keeps its own answer for this platform |
| Names and line numbers in crash messages | Not compared, as with every hash here |

**Which files C on another platform can lead to:** those the manifest names, those they name in quotes or brackets, and so on, whatever `#if` they are behind. That is more than it reads, never less. If a name can be put together from parts (`#include NAME(x)`, assembly that reads a file), every file of the package counts, except Blood's. Notes and tests that nothing includes don't count, so a new README isn't "can't tell". Blood code needs none of this: a definition hash covers what it does on every platform. Code: `compiler/drive/packages/cone_elsewhere.blood`.

**Which part of your code.** Every program (a `main` that can be built), test and other definition gets its own answer, and the workspace gets the gravest. So one affected helper that no program calls still makes the whole answer "affected". A program doesn't count the C of its test dependencies, because it doesn't link it; tests do.

**Can't tell** covers code that doesn't compile today, an old version that can't be read or fetched any more, no old `package.lock`, C that can't be hashed in a package that moved, C that changed for another platform, and a lock from another Blood release. It is never counted as unaffected, and one affected definition outweighs it.

**For CI:** `--require-unaffected` changes only the exit code: 0 unaffected, 3 can't tell, 4 affected. 1 and 2 still mean the update failed, and without the flag nothing about exit codes is new. The lock is written either way, so CI judges and commits the same file. A new CI runner never had the old version, so it is fetched, except with `--offline`. `--json` has it all under `effect`.

**Definition hashes, not run hashes.** A run hash takes about a minute for one of the 33 programs of [Bloodshot](https://github.com/anomalyco/bloodshot), a film studio with 430,000 lines of Blood. Both definition readings of all of it, tests included, take 20 s. A run hash could also call an upgrade harmless when the source changed and the compiled code didn't, but that is rare: in 40 real upgrades of the packages under eight of Blood's own apps, 17 affected a program, and only one of those programs compiled to the same code. So there is no option for it. `blood hash NAME` before and after gives that answer when someone wants it.

## The record in a binary

A release build of a program links a small record: run hash and code hash (or why there are none), entry, compiler, target, flags and C compiler. No paths, users, hosts or times. Code: `compiler/cone/record.blood`, `compiler/emit/cone_record.blood`, `compiler/drive/cone_binary.blood`.

- It is a separate object added after the program is settled, so it isn't part of what is hashed.
- **It is a claim, not proof.** Anyone can write any hash into a file. Rebuilding and comparing the bytes is proof. Different bytes don't prove tampering.
- A compiler's own build leaves out which compiler built it, or no two bootstrap stages would be identical.

## Sharing test results

Blood already remembers passes in each checkout, keyed partly by names. The fork leaves that alone. `compiler/drive/test_run/cone_verdicts.blood` adds a second place to look when it has no answer.

The key is Blood's own key with the test's name, ID and name-based hash blanked. What remains is the run hash, the compiler, the machine's setup, the time limit and the inputs. The fork adds the stack limit and the variables a Nix compiler wrapper reads. It doesn't hold machine speed, memory or the version of the operating system, so a shared pass says nothing about those.

**Rules**
- Only passes are shared, and only for tests Blood itself would save. A default run only: `--engine`, `--release`, `--guard`, sanitizers and `--seeds` turn sharing off.
- A test that fails in a checkout is in doubt there. It ignores shared passes until it passes a normal run.
- A failure removes the shared pass. What the code did is kept apart ([below](#what-a-failing-tests-code-did-before)).
- A shared pass is only as right as the run that made it.
- A checkout that has been edited a lot may reuse fewer passes than a fresh one: 28 instead of 47 of 49 after one other edit in `csv`. Most likely this is [#8538](https://github.com/anomalyco/blood/issues/8538), where the code Blood generates depends on what it built before: those tests get another key and run again. That costs time, never a wrong answer.

**Where:** `v1/cones` in the user's Blood cache, one small file per pass. `blood cache prune` cleans it. `BLOOD_SHARED_VERDICTS` names another folder, `DIR:ro` only reads it, and `0` turns sharing off.

**For a team:** CI writes, everyone else sets `DIR:ro`. Get the folder to other machines as a read-only network mount or a copied CI artifact, and keep it between CI jobs. Share this folder, never the stores. Anyone who can write to it, or to what it is copied from, can make any test look passed.

## What a failing test's code did before

A test that fails after an edit looks like the edit's fault. `blood test` now says when it can't be, or need not be. Code: `compiler/drive/test_run/cone_history.blood`.

| Now | Before, the same code | It says | For a test Blood would remember, it adds |
|---|---|---|---|
| Failed | Passed | "the same code passed 14 min ago in this checkout" | "No edit is the cause", and that the computer can be |
| Failed | Failed in another checkout | "the same code also failed 20 min ago in DIR" | "Nothing that differs between the two checkouts is the cause" |
| Failed | Failed here | "the same code already failed 20 min ago in this checkout" | "Unless it passed in between, nothing edited since then is the cause" |
| Failed | Failed, and the test passed here since with other code | The same, and "The test passed 5 min ago in this checkout with other code" | "so an edit can be the cause", for every test |
| Passed | Failed | "NAME passed, but the same code failed 3 min ago in DIR" | |

It stays a failure, with the same exit code. JSON has the same facts for each test under `same_code`. `blood test --flaky` runs nothing and lists the tests that have done both.

**What it never says.** Most flaky tests are ones Blood refuses to remember, because they read a file, the clock or the network, or depend on the run. No hash covers those, and an edit can change them. So for these the note only says that the code is the same, and that an edit to a file the test reads can still be the cause. The last column is for tests whose key covers everything but the computer itself: its speed, its memory and the version of its system.

**Old code can come back.** Break a test, undo it, and break it the same way again: the code is that of an old failure, and yet the last edit is the cause. Blood knows of the pass in between only if the test ran. A replayed pass leaves no trace, and Blood can replay a whole run before any of the fork's code sees it. So the note says "unless it passed in between" instead of trying to record every replay.

**It can't change a result.** Everything it knows is read after the tests have run. A damaged or missing file means that less is said. Nothing here is ever read as a pass, and the shared passes work as they did.

**Where it is kept:** two files for each checkout in the user's own cache, which every other checkout of that user reads. `v1/test-passes` has the latest pass of each test. `v1/test-failures` has the code that failed, when it first did, and its latest pass: four versions of a test at most, 2,000 rows in all. So neither grows with every edit. `blood cache prune` removes both.

**Teams.** The files hold paths of checkouts, so they never go into the folder `BLOOD_SHARED_VERDICTS` names. Failures aren't shared with a team at all. With `DIR:ro`, a pass in that folder does count: "the same code passed before: its pass is in DIR". Without a time, because the pass doesn't hold one. A store placed outside the cache with `--db` keeps no history, and `BLOOD_SHARED_VERDICTS=0` turns it off with the sharing.

**Two keys for the same code**
- **The shared key**, made from the run hash. It means the same in every checkout and survives a rename, so it is the only one used between checkouts.
- **Blood's own key** for the test. It costs nothing, but holds ids and paths that mean something only in one checkout.

**When a run hash is made.** Tests that Blood remembers have one already. For the others it needs the whole program closed, and doing that at every pass is too slow: a run of `compiler/diag` went from 3.6 to 5.1 s, `http` from 8.8 to 9.5 s. So it is made only when such a test fails, and when it passes while a test of that name failed in another checkout in the last hour. The name only says where to look; the hash decides. All of a run's failures are hashed together, from what the run already built, and nothing is stored in the store.

| A run of | Before | Now |
|---|---|---|
| `yaml`: 31 tests that always run, all pass | 0.68 s | 0.68 s |
| The same, beside 100 checkouts with 118 failures each | | 0.66 s, and 0.66 s without them |
| `csv`: every pass replayed | 0.05 s | 0.05 s |
| `compiler/diag`: one failure, seen for the first time | 3.58 s | 3.83 s |
| The same failure again | 3.58 s | 3.58 s |
| `http` with 143 tests broken by an edit | 26.0 s | 26.5 s |

**Said once.** A passing test gets its note once after each failure, not at every pass from then on.

## The cache limit

Not about hashes: Blood's own limit, made to hold.

- **The limit** is `BLOOD_CACHE_MAX_GB`, else the one `blood cache limit` saved in the cache folder (a file named `limit`), else 10 GiB. A saved limit that can't be read is an error, never the default: that could delete what its owner meant to keep.
- **When:** after any command that opens a store, once its answer is printed, at most every 10 minutes. Not with `--frozen` or `--read-only-store`. `blood lsp` doesn't.
- **What goes first** is still upstream's order: stores of deleted checkouts that nothing has read for an hour (even under the limit), then whatever was used longest ago, down to 85% of the limit. Anything that reads the files counts as use, a backup or a script too.
- **The checkout just used stays.** Each command marks its store as used. A command that finds every answer saved only reads, and a file system needn't record that.
- The new code is in `compiler/drive/cache/limit.blood` and `info.blood`.

## Decisions

| Decision | Why |
|---|---|
| BLAKE3 at full length | Blood already uses it. SHA-256 is for signed files and binaries |
| Refuse rather than guess | A silent miss would make every other answer worthless |
| Definition hashes in the lock file | Hashes of compiled code took 220 s for `http`, were missing for half the public functions, and moved with every compiler build |
| No sharing for packages that link C | A test that calls C is never saved, so there is little to share |
| A pass stays tied to the whole compiler | The code that judges tests belongs to none of the parts upstream records |
| Ask Blood's cache first | It is faster, and the fork stays small |
| What a test did before is read after the run | It can't hide a failure or skip a test, whatever is in the file |
| One row per test and checkout, not a file per hash | A file per hash would add thousands at every edit |
| Follow releases, not `dev` | `dev` gains hundreds of commits a day |
| New code in new files | It keeps upgrades cheap |
