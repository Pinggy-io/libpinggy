# Updating the SDKs after a libpinggy release

Two SDKs wrap libpinggy. Each one downloads the prebuilt library from this
repo's GitHub releases, pinned to a single version:

| SDK | Repo | Where the libpinggy version is pinned | Steps |
|---|---|---|---|
| Python (`pinggy` on PyPI) | [Pinggy-io/sdk-python](https://github.com/Pinggy-io/sdk-python) | `__lib_pinggy_version` in `pinggy/__version__.py` | [sdk-python.md](sdk-python.md) |
| Node.js (`@pinggy/pinggy` on npm) | [Pinggy-io/sdk-nodejs](https://github.com/Pinggy-io/sdk-nodejs) | `const version` in `install.cjs` | [sdk-nodejs.md](sdk-nodejs.md) |

For every libpinggy release, do the following in each SDK: bump the pin, bind
any C API changes, expose them in the SDK's API, update the docs, and commit on
a new branch. Then **stop**. A person pushes the branch, opens the pull request
and, after the merge, cuts the SDK release.

Never push, tag or create a GitHub release as part of these steps. In both SDK
repos, creating a release starts the workflows that publish to PyPI or npm.

## 1. Before tagging libpinggy

These steps make the SDK work below much easier:

- In `ChangeLog.md`, put the release's entries under a `## X.Y.Z` heading. As
  of v0.4.0, the entries for 0.3.1–0.4.0 sit above `## 0.3.0` without a
  version heading, so you can only find them by diffing between tags.
- List every public C API change in plain words, the way the `FixingHang`
  entry does: new, removed and changed functions with their signatures.
- Mention behaviour changes that SDK users will notice (new defaults, timeouts,
  reconnect behaviour) even when no function changes.

## 2. Wait for the release assets

`release_on_public_runner.yml` builds and uploads the binaries *after* the
release is created, so the assets appear some time later. Wait until every
job has finished, then check the list:

```sh
gh release view vNEW -R Pinggy-io/libpinggy --json assets -q '.assets[].name'
```

v0.4.0 has 34 assets. Each SDK guide lists the exact file names it downloads.

## 3. Work out what changed

Diff from **the version the SDK currently pins** to the new tag. That is not
necessarily the previous libpinggy release, because an SDK can skip releases,
and each SDK can pin a different version. Look up the pin first (see the
table above).

Run these from this repo (bash or zsh):

```sh
NEW=0.4.0
OLD=0.3.1        # the version the SDK pins today
git fetch --tags origin

# a. GitHub release notes: auto-generated PR list. Useful only for PR links.
gh release view v$NEW -R Pinggy-io/libpinggy

# b. Changelog entries added since OLD (read the diff, not a section; see step 1)
git diff v$OLD v$NEW -- ChangeLog.md

# c. Public C API diff. This is the source of truth for API changes.
git diff v$OLD v$NEW -- src/sdk/pinggy.h

# d. Exported functions added and removed
syms() { git show "v${1}:src/sdk/pinggy.h" | grep -oE '^[[:space:]]*pinggy_[a-z0-9_]+[[:space:]]*\(' | tr -d ' \t(' | sort -u; }
echo "removed:"; comm -23 <(syms $OLD) <(syms $NEW)
echo "added:";   comm -13 <(syms $OLD) <(syms $NEW)

# e. Build and packaging changes (OpenSSL version, artifact names, platforms)
git diff v$OLD v$NEW --stat -- .github crossbuilding CMakeLists.txt src/cmake
```

Step (d) misses signature changes. Read the header diff (c) for those.

Then sort every change into one of these groups. Each SDK guide covers how to
handle each group.

| Change | What the SDK needs |
|---|---|
| New function | Bind it, expose it in the SDK API, add a test, document it. |
| Removed function | Remove the binding and every caller, and say so in the release notes. The Node build fails to link, so you can't miss it. Python quietly turns it into an `UnsupportedCallable`, so you have to search for it. |
| Changed signature (argument or return type, or an integer width such as `uint16` → `uint32`) | Update the binding's types. A wrong integer width truncates values without any error. |
| New callback (`pinggy_tunnel_set_on_*_callback`) | Callback type, registration and handler. This is the largest kind of change; see the SDK guide. |
| Behaviour change with no API change (defaults, reconnect, timeouts) | No binding work, but it goes in the SDK release notes. Check for SDK tests that assume the old behaviour. |
| Build or packaging change (asset names, platforms, `OPENSSL_VERSION`) | Check that the SDK's download file names and platform/arch maps still match the release assets. |

## 4. Update each SDK

Follow [sdk-python.md](sdk-python.md) and [sdk-nodejs.md](sdk-nodejs.md).
The two are independent, so they can run in parallel.

Both guides follow the same rules:

- Branch from an up-to-date `main` with the name `chore/libpinggy-X.Y.Z`
  (sdk-nodejs PR #140 used this name).
- Write small commits, one per logical step: the version pin, the bindings,
  the docs.
- Run the SDK's tests against the **new** library. Each guide explains how to
  make sure the old library isn't loaded from a cache.
- Finish with a clean working tree on the branch and a draft PR title and
  description in the hand-off. Don't push.

To hand this to an agent, give it this file, one SDK guide and the new
version number. Tell it to stop after the last commit and report the branch
name, the commits and the draft PR text.

## Example: v0.4.0

This is what the steps above produce for v0.4.0 (released 2026-12-10):

- **Pins at the time:** sdk-python 0.3.1, sdk-nodejs 0.3.2. The exported
  function list is the same across 0.3.0–0.3.2, so both SDKs have the same
  API work.
- **Release notes:** two PRs. #87 clears forwarding maps during reconnect
  cleanup. #88 syncs with core.
- **New functions** (`pinggy_uint32_t`, milliseconds, default 30000):
  `pinggy_config_set_connect_timeout_ms` /
  `pinggy_config_get_connect_timeout_ms` (bounds the TCP connect through the
  TLS handshake) and `pinggy_config_set_establish_timeout_ms` /
  `pinggy_config_get_establish_timeout_ms` (bounds the phase from TLS done to
  the first forwarding). Nothing was removed or changed.
- **Behaviour:** the server connect is now non-blocking. A stalled handshake
  times out and reconnects instead of hanging the tunnel thread, and stopping
  a tunnel works mid-connect. Post-quantum TLS groups are used when OpenSSL
  supports them; otherwise it falls back to the defaults.
- **Packaging:** the bundled OpenSSL went from 3.3.1 to 3.5.5. Asset names
  are unchanged.
