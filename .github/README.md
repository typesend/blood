# Blood, with code identified by what it does

A fork of the [Blood](https://github.com/anomalyco/blood) compiler, on v0.0.26. Every function gets a hash of what it does. Rename it, move it or reformat it, and the hash stays. Change what it does, or what anything it calls does, and the hash changes.

That lets the compiler answer questions such as "does this upgrade affect me?" and "did my edit break this test?"

- **Start here:** [what it does, how it was tested, and where it falls short](https://gist.github.com/typesend/0bfb3c64c16e719f1045e48970ced329)
- [Every change to Blood](https://github.com/anomalyco/blood/compare/v0.0.26...typesend:blood:content-hash)
- [Build it and repeat the checks](../fork/README.md)
- [How the hashes work](../fork/design.md) and [known limits](../fork/limits.md)
- [Blood's own README](../README.md)

Blood is made by [Anomaly](https://github.com/anomalyco) and is MIT licensed, and so is this fork. It isn't an official Blood project.
