# Updating sdk-nodejs for a new libpinggy release

Repo: [Pinggy-io/sdk-nodejs](https://github.com/Pinggy-io/sdk-nodejs),
default branch `main`. Older clones may also have a stale `master` branch,
and `origin/HEAD` may still point to it. Always branch from `main`. Read
[README.md](README.md) first: it explains how to find what changed between
the pinned version (`OLD`) and the new release (`NEW`).

## How the SDK uses libpinggy

A C N-API addon (`native/*.c`) is compiled by node-gyp against a **copy** of
libpinggy's header and links the downloaded library. A TypeScript layer in
`src/` wraps the addon, and each tunnel runs in a worker thread.

| File | Role |
|---|---|
| `install.cjs` | `const version = "…"`: **the pin**. node-gyp runs it as a prebuild step. It downloads `libpinggy-{v}-linux-{arch}.tgz` (the variant **without** bundled OpenSSL, so it uses the system OpenSSL), `libpinggy-{v}-ssl-macos-universal.tgz` or `libpinggy-{v}-windows-{arch}-MT.zip`. Set `LIBPINGGY_PATH` to use a local library instead. |
| `pinggy.h` (repo root) | A verbatim copy of libpinggy's `src/sdk/pinggy.h` at the pinned tag. **It must be replaced on every bump**, because the addon compiles against it. |
| `native/config.c` | Config wrappers (`ConfigSet*` / `ConfigGet*`), registered in `Init1`. |
| `native/tunnel.c` | Tunnel functions and callbacks, registered in `Init2`. |
| `native/addon.c` | Module init: calls `Init1`, `Init2` and `Init3`. |
| `src/types.ts` | `PinggyNative`: the TypeScript interface of every addon function (for example `configSetHaproxy(configRef, version)`). |
| `src/bindings/config.ts`, `src/bindings/tunnel.ts` | TypeScript wrappers that call the addon. `config.ts` applies user options to a native config and has getters such as `getHaProxy()`. |
| `src/tunnelConfiguration.ts` | Public option types (`TunnelConfigurationV1`, enums such as `HaProxyVersion`) and option validation. |
| `src/worker/tunnel-worker.ts` | The worker side. It rebuilds options from the native config, so a new option has to be carried through here too. |
| `src/tunnel-instance.ts` | Public `TunnelInstance` getters (for example `getHaProxy()`). |
| `src/index.ts` | Public exports. New enums or types go here. |
| `src/__tests__/` | Jest tests (`npm test`). |
| `README.md` | Options list and examples. |
| `docs/` | Generated TypeDoc HTML (`npm run docs`), committed to the repo. |
| `package.json`, `package-lock.json` | The SDK version, bumped in the same PR (as in #140). |

To see every layer a single config option touches, look at the HAProxy
change: `git show 3a12d55 --stat`, which is PR #132.

Releases use **bare** tags such as `0.5.4`, with no `v`. Creating a GitHub
release runs `release-gyp-*.yml` (prebuilt addons) and `publish-npm.yml`
(npm; the tag has to be on `main`). That happens after the merge and is not
part of these steps.

## Steps

### 1. Branch

```sh
cd sdk-nodejs
git checkout main && git pull
git checkout -b chore/libpinggy-$NEW
grep -n 'const version' install.cjs   # this is OLD
```

Work out the changes from `OLD` to `NEW` as described in
[README.md § 3](README.md#3-work-out-what-changed).

### 2. Bump the pin and replace the header

```sh
sed -i '' "s/^const version = \".*\";/const version = \"$NEW\";/" install.cjs   # GNU sed: use -i without ''
git -C ../libpinggy fetch --tags origin
git -C ../libpinggy show "v${NEW}:src/sdk/pinggy.h" > pinggy.h   # braces: zsh reads $NEW:s as a modifier
git diff --stat   # pinggy.h must match the header diff from README § 3
```

Check that every file the SDK downloads exists in the release:

```sh
gh release view v$NEW -R Pinggy-io/libpinggy --json assets -q '.assets[].name' \
  | grep -E -- "^libpinggy-$NEW-linux-[^-]+\.tgz\$|-ssl-macos-universal\.tgz\$|-windows-[^-]+-MT\.zip\$"
```

If a file is missing, either the release is still uploading or the naming
changed. In the second case, update `getArtifactInfo()` and the OS/arch maps
in `install.cjs`.

The Linux build uses the system OpenSSL. If the libpinggy release changed
OpenSSL requirements (see `OPENSSL_VERSION` in the release workflow and the
ChangeLog), check that the library still loads on a stock Ubuntu runner, and
mention any new minimum in the release notes.

Commit: `chore: update libpinggy to NEW`

### 3. Native wrappers (`native/*.c`)

For each new C function, copy an existing wrapper with the same shape and
put it next to its siblings:

- **uint setter or getter:** `ConfigSetReconnectInterval` /
  `ConfigGetReconnectInterval`. For `pinggy_uint32_t`, use
  `napi_get_value_uint32` / `napi_create_uint32`.
- **bool:** `ConfigSetAutoReconnect` / `ConfigGetAutoReconnect`.
- **String setter or getter:** `ConfigSetHaproxy` / `ConfigGetHaproxy`. The
  getter calls `_len` with a NULL buffer to get the length, allocates, then
  calls the plain function. Free the buffer on every exit path.

Then register the wrapper in that file's `Init*` function: add the
`napi_value` declaration, `napi_create_function` and
`napi_set_named_property`, using the camelCase name the TypeScript layer
will call (for example `configSetConnectTimeoutMs`).

- **Removed function:** delete its wrapper and registration. The build fails
  to link until you do.
- **Changed signature:** update the `napi_get_value_*` / `napi_create_*`
  calls to the new types. A wrong width truncates values without any error.
- **New callback:** follow how an existing callback is wired in
  `native/tunnel.c` (thread-safe function plus registration), then carry the
  event through the worker (`src/worker/`) to the public callback types in
  `src/types.ts` (`CallbackPayloadMap`).

### 4. TypeScript layer

For a new config option, change the same places the HAProxy change did:

1. `src/types.ts`: add the addon signatures to `PinggyNative`.
2. `src/tunnelConfiguration.ts`: add the option to `TunnelConfigurationV1`
   and the class, with JSDoc that includes units and the default, plus
   validation if needed.
3. `src/bindings/config.ts`: apply the option to the native config where
   the other options are applied, and add a getter.
4. `src/worker/tunnel-worker.ts`: carry the value through when options are
   rebuilt from the native config.
5. `src/tunnel-instance.ts`: add a public getter that delegates to the
   config.
6. `src/index.ts`: export any new public enum or type.

Keep names consistent across all layers, and keep units visible when the C
API has them (for example `connectTimeoutMs`).

Commit: `feat: support <feature> from libpinggy NEW` (one commit per feature
if there are several).

### 5. Tests

Add Jest tests in `src/__tests__/`: the option round-trips through the
config getter, validation rejects bad values, and the default applies when
the option is unset. `config-argument.test.ts` shows the existing pattern.

### 6. Build and test against the new library

`install.cjs` writes `.prebuild-step-done`, and `lib/` holds the previously
downloaded library and `addon.node`. Start from a clean state, otherwise you
may build against the old library:

```sh
make clean           # removes lib/, build/, node_modules/, .prebuild-step-done
make install         # npm install --ignore-scripts
make build           # node-gyp (runs install.cjs → downloads NEW), copy.cjs, tsup, npm pack
ls -l lib/           # libpinggy freshly downloaded
npm test
node -e "import('./dist/index.js').then(m => console.log(m.pinggy.getPinggyVersion()))"   # must print NEW
```

To test a local libpinggy build that hasn't been released, run
`LIBPINGGY_PATH=/path/to/libdir-or-archive make build`.

Then run a quick smoke test with a real tunnel for each changed area (see
`demo.ts` or `examples/ts`) and check the new option behaves as described.
If something fails, fix it or write it up in the hand-off. Don't commit
around a failing test.

### 7. Docs and version

- `README.md`: add new options to the options interface listing and the
  options description list, and add or adjust examples.
- `npm run docs`: regenerate `docs/` and commit the result.
- The SDK version: bump the minor version if new API was added, otherwise
  the patch version. Then run
  `npm version <next> --no-git-tag-version`, which updates `package.json`
  and `package-lock.json` without tagging.
- There is no changelog file in this repo. The release notes go in the PR
  description and are reused for the GitHub release.

Commit: `docs: document <feature>; bump version to <next>`

### 8. Hand off

```sh
git status            # must be clean (lib/, build/ and .prebuild* are gitignored)
git log --oneline main..HEAD
```

Report the branch name, the commits, the test results and a draft PR:

- **Title:** `Update libpinggy to NEW and bump version to <next>`
- **Body:** the libpinggy release link, the API changes and how each is
  exposed, the behaviour changes, the test results, anything not done with
  the reason, and release notes ready to paste into the GitHub release.

Don't push, tag or create a release.
