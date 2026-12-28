# The cones fork

A fork of [Blood](https://github.com/anomalyco/blood) where code is identified by what it does. Branch `cones`, based on v0.0.27.

```sh
blood build blood.drive.main -o /tmp/blood-cones   # the pinned 0.0.23 release or newer can build it
/tmp/blood-cones cone csv.parse_row                # a function, test, file, directory or package
/tmp/blood-cones cone pkg/csv --json
```

## What a cone is

The hash of a function's final code and everything it reaches: callees, trait code, closures, constants, layouts, the runtime, and any C it links. It is read from `ClosedBundle`, the program the emitters compile, after every call is resolved. Anything it can't follow is an error, never a smaller hash.

- `cone` identifies running it. `code` (in `--json`) leaves out the runtime and C: two functions with one `code` are the same function.
- Not included: names of functions, types, fields, variants, layers, packages and locals; comments, formatting, file and declaration order.
- So two programs with one cone can still crash with different names or line numbers in the message.

## What differs from upstream

| File | Change |
|---|---|
| `compiler/cone/` | New. The hash and its tests |
| `compiler/drive/cone.blood` | New. The `cone` verb and its tests |
| `compiler/emit/native_cone.blood` | New. The digest of linked C, using the `--emit-ir` file walk |
| `compiler/drive/{cli_parse,query_v2}.blood`, `session/prepare_readonly.blood`, `compiler/package.blood`, `compiler/diag/render/human.blood`, `skills/blood/SKILL.md`, `cli_parse_tests.blood` | A few lines each to register the verb |
| `fork/` | This file and the attack programs |

Keep it this way: new code in new files, small edits to upstream ones.

## Checking a change to the hash

Reading the code missed real holes, so run all three. The scripts live in the project's `scripts/` folder.

1. `blood test compiler/cone compiler/drive/cone_tests.blood`
2. `cone-attacks BLOOD`: pairs of programs in `attacks/`. If a pair prints different things, its cones must differ.
3. `cone-mutate BLOOD [SEED]`: random bugs in `csv` and edits to `std`. A test that breaks must have a new cone.

Bump `blood.cone.v1` and `cone1:` whenever the hashed bytes change meaning.

## Known limits

- Generic functions, functions whose caller supplies a layer, types and constants have no cone of their own.
- Renaming an error can move the cone of a function that fails with two or more, because Blood orders them by an ID made from their names.
- These also move a cone without changing what the code does: making a field private, `@inline`, and swapping a literal for a constant.
- A library the system provides is known by name only.
- Not tested: other targets, programs that use compile-time reflection, C++ or prebuilt libraries.

## Decisions

- BLAKE3, full 256 bits, for cones. SHA-256 for signed files and binaries.
- Cones become the main identity. Blood's lineage links stay for editing, where they keep rechecks small.
- Follow upstream releases, not `dev`.

## Next

1. Key saved test results by cone (`compiler/drive/test_run/verdicts.blood`), together with the compiler's own identity.
2. Put a cone for each exported function in `package.lock`, and show which ones an upgrade changes.
3. Embed the program's cone in the binary, and add a command that checks a binary against source.
4. Give types, services and errors permanent IDs. That fixes the error-order limit and is needed for two versions of a package in one program.

## Taking a new upstream release

`git rebase --onto vNEW vOLD cones`, then run the three checks, with `cone-attacks --run` to record outputs again.
