# libpinggy

## Updating the SDKs after a release

libpinggy is wrapped by two SDKs, [sdk-python](https://github.com/Pinggy-io/sdk-python)
and [sdk-nodejs](https://github.com/Pinggy-io/sdk-nodejs). When a new libpinggy
version is released, or when asked to update an SDK to a libpinggy version, follow
[docs/sdk-updates/README.md](docs/sdk-updates/README.md), then the guide for the SDK:

- Python: [docs/sdk-updates/sdk-python.md](docs/sdk-updates/sdk-python.md)
- Node.js: [docs/sdk-updates/sdk-nodejs.md](docs/sdk-updates/sdk-nodejs.md)

Stop after committing on the SDK's `chore/libpinggy-X.Y.Z` branch. Don't push,
tag or create a release: a person opens the pull request.

When a change touches the public C API (`src/sdk/pinggy.h`), record it in
`ChangeLog.md` as section 1 of that guide describes, so the SDK update can find it.

## Commits

Don't add Claude as an author or co-author, and don't mention Claude in commit
messages: no `Co-Authored-By` trailer, session link or "Generated with" line.
Commits carry only the human author. This applies to the commits made in the
SDK repos during an SDK update too.
