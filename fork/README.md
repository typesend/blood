# Code identified by what it does

This branch is [Blood](https://github.com/anomalyco/blood) v0.0.27 with one idea added: every function has a hash of what it does, not of what it's called. Everything the fork adds is described here. Blood's own README is [one folder up](../README.md).

- [design.md](design.md): what each hash covers, and how each command uses it
- [limits.md](limits.md): what it gets wrong, can't tell, or hasn't been tried on
- [checks/](checks): the scripts that try to prove it wrong
- `attacks/` and `upgrades/`: the programs and package upgrades those scripts use

## What it adds

- `blood hash NAME|FILE|DIR|PKG...` prints a hash of what code does. `run1:` covers a function's final code, everything it runs, the runtime and linked C. `code1:` leaves out the last two. `def1:` covers what was written and everything it names, and needs no compiling (`--defs`).
- `blood hash --compare REF TARGET...` lists what really changed between a git ref and the working tree, and tells a function's own edit from one further down.
- `blood pkg` commands keep a hash of every public function in `package-cones.lock`, and list what an upgrade changed. `package.lock` stays as Blood writes it.
- `blood pkg update` also says which of your own programs and tests the upgrade affects, that it affects none, or that it can't tell. `--require-unaffected` puts that in the exit code (0, 4 and 3), so that CI can merge a harmless upgrade by itself. `blood hash --uses` lists what your code uses of its packages.
- `blood test` shares passes between checkouts. `BLOOD_SHARED_VERDICTS` names another folder (`DIR:ro` only reads it), or `0` turns it off.
- When a test fails, `blood test` says whether the same code passed or failed before, and where. `blood test --flaky` lists the tests that have done both.
- A release build carries its hash, and `blood hash --binary FILE NAME` checks it against the source. A match is a claim, not proof: anyone can write a hash into a file. For proof, rebuild with the same compiler and compare the bytes.
- `blood cache limit` sets how much disk the cache may use, and every command keeps to it. `blood cache info` shows what fills it. This one has nothing to do with hashes.

## Build it

Blood 0.0.27 is built with Blood 0.0.26. On a Mac with Apple silicon and the Xcode Command Line Tools, in this checkout:

```sh
mkdir -p /tmp/blood-0.0.26 && cd /tmp/blood-0.0.26
curl -fsSLO https://github.com/anomalyco/blood/releases/download/v0.0.26/blood-0.0.26-macos-arm64.tar.gz
echo "d057a989731a975d68da322a5cee546b72dff5a0553ae9a7df0bf3cdbe2bf028  blood-0.0.26-macos-arm64.tar.gz" | shasum -a 256 -c
tar -xzf blood-0.0.26-macos-arm64.tar.gz && cd -

$(find /tmp/blood-0.0.26 -name blood -type f | head -1) build blood.drive.main -o /tmp/blood-hash
```

That takes one to two minutes. A compiler built this way has no standard library beside it, so run it inside a workspace that has `std`, such as this one:

```sh
/tmp/blood-hash hash pkg/semver
```

It hasn't been built or tried on Linux or Windows.

## Repeat the checks

They need Python 3, work in temporary folders, and expect a Mac.

| Command | What it tries | Takes about |
|---|---|---|
| `fork/checks/hash-attacks /tmp/blood-hash` | 142 pairs of programs written to get one hash for two behaviours | 20 s |
| `fork/checks/upgrade-attacks /tmp/blood-hash` | 75 package upgrades, made to look harmless or taken from Blood's history. Two need commits that aren't in this branch, and are skipped without them | 70 s |
| `fork/checks/history-checks /tmp/blood-hash` | What `blood test` says about a failing test: flaky, broken by an edit, broken again after an undo | 20 s |
| `fork/checks/hash-steady /tmp/blood-hash` | Adding unrelated code to packages and to std. No hash may move | 80 s |
| `fork/checks/hash-mutate /tmp/blood-hash 107` | Random bugs in `csv`. Every broken test must get a new hash, and no shared result may hide a failure. The number is the seed | 2 to 6 min |
| `fork/checks/blood-bugs /tmp/blood-hash` | Three bugs in Blood itself. Give it an unmodified Blood to see all three | 30 s |

`hash-survive` compares two builds of the fork on two Blood releases, so it needs both.
