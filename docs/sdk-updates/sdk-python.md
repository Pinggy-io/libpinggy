# Updating sdk-python for a new libpinggy release

Repo: [Pinggy-io/sdk-python](https://github.com/Pinggy-io/sdk-python),
default branch `main`. Read [README.md](README.md) first: it explains how to
find what changed between the pinned version (`OLD`) and the new release
(`NEW`).

## How the SDK uses libpinggy

The SDK is pure Python and calls libpinggy through `ctypes`, so nothing is
compiled. The shared library is either bundled in the wheel under
`pinggy/bin/` or downloaded at runtime.

| File | Role |
|---|---|
| `pinggy/__version__.py` | `__lib_pinggy_version`: **the pin**. Both `setup.py` and `pinggy/loader.py` read it. |
| `setup.py` | Wheel build. Downloads `libpinggy-{v}-ssl-linux-{arch}.tgz`, `libpinggy-{v}-ssl-macos-universal.tgz` or `libpinggy-{v}-windows-{arch}-MT.zip` and bundles it with OpenSSL into `pinggy/bin/`. |
| `pinggy/loader.py` | Runtime loading. Order: `LIBPINGGY_LIBPATH` if set, then `pinggy/bin/`, then (only if `PINGGY_DL_NATIVE` is set) a download of the same file names into `<tmp>/libpinggy/v{version}/…`. |
| `pinggy/core.py` | ctypes declarations for each C function, through `__getFromCDLLIfSupported(name, restype, argtypes, getstring=False)`. |
| `pinggy/pylib.py` | The public Python API: `Tunnel` properties, `start_tunnel()` / `start_udptunnel()` keyword arguments, and `BaseTunnelHandler` callback methods. |
| `tests/test_tunnel_properties.py` | unittest suite, including backward-compatibility checks on the `start_tunnel` / `start_udptunnel` signatures. |
| `README.md`, `API_DOC.md`, `PyPI_Description.md` | User docs. `PyPI_Description.md` is the PyPI page. |
| `CHANGELOG.md`, `RELEASE_NOTES.md` | One section per SDK version, newest first. |

The SDK version comes from the **git tag** through `setuptools_scm`, so there
is no file to bump. Creating a GitHub release in the repo runs `publish.yml`,
which uploads to PyPI. That happens after the merge and is not part of these
steps.

**Gotcha:** if a C function is missing from the loaded library,
`__getFromCDLLIfSupported` returns an `UnsupportedCallable` instead of failing
at import time. This means:

- A function removed from libpinggy does not break the import. You must
  search for it.
- If the tests load an old library, new bindings look present but fail only
  when called. Step 6 makes sure the new library is the one being tested.

## Steps

### 1. Branch

```sh
cd sdk-python
git checkout main && git pull
git checkout -b chore/libpinggy-$NEW
grep __lib_pinggy_version pinggy/__version__.py   # this is OLD
```

Work out the changes from `OLD` to `NEW` as described in
[README.md § 3](README.md#3-work-out-what-changed).

### 2. Bump the pin

In `pinggy/__version__.py`, set `__lib_pinggy_version = "NEW"`.

Check that every file the SDK downloads exists in the release:

```sh
gh release view v$NEW -R Pinggy-io/libpinggy --json assets -q '.assets[].name' \
  | grep -E -- '-ssl-linux-(x86_64|i686|armv7|aarch64)\.tgz$|-ssl-macos-universal\.tgz$|-windows-(x86_64|i686|aarch64)-MT\.zip$'
```

You should get 4 Linux, 1 macOS and 3 Windows files. If any are missing,
either the release is still uploading or the naming changed. In the second
case, update the name templates in **both** `setup.py` and
`pinggy/loader.py`.

Commit: `core: bump libpinggy to NEW`

### 3. Update the ctypes declarations (`pinggy/core.py`)

Copy the declaration of an existing function that has the same shape, and
put the new one next to its siblings (setters with setters, getters with
getters).

- **Plain value setter or getter:** set `restype` and `argtypes` from the
  header using the aliases at the top of `core.py`: `pinggy_ref_t`,
  `pinggy_bool_t`, `pinggy_uint16_t`, `pinggy_uint32_t`,
  `pinggy_const_char_p_t`, `pinggy_capa_t`, and so on. If the header uses a
  type that has no alias yet, add one.
- **String getter:** the C API has a pair, `pinggy_x` and `pinggy_x_len`
  (buffer, capacity and required length). Declare both. Use
  `getstring=True` on the `_len` variant, which is the one the Python code
  calls. `pinggy_config_get_haproxy_len` is an example.
- **Changed signature:** update `argtypes` / `restype`. An integer that got
  wider (for example `uint16` → `uint32`) must change here, or ctypes cuts
  the value off without any error.
- **Removed function:** delete the declaration, then
  `grep -rn <name> pinggy tests` and remove or replace every caller.
- **New callback:** add a `pinggy_on_*_cb_t` with `__make_cb_type(...)`
  (see `pinggy_on_reconnecting_cb_t`), declare the
  `pinggy_tunnel_set_on_*_callback` function, register it in
  `pinggy/pylib.py` where the other callbacks are registered, and add an
  overridable method to `BaseTunnelHandler`.

### 4. Expose the change in the Python API (`pinggy/pylib.py`)

- **New config option:** add a `Tunnel` property with a getter and a
  setter, following the existing property for the same type (bool, int or
  str). The setter checks the Python type. Write a docstring, because
  `API_DOC.md` mirrors these.
- **Keyword argument on `start_tunnel()` / `start_udptunnel()`:** add it
  at the **end** of the parameter list, just before `eventclass`, and pass
  it through. Never insert it in the middle: the positional order is public
  API, and `test_start_tunnel_signature_is_backward_compatible` fails if
  you do.
- Name and units: keep the units visible when the C API has them, for
  example a `_ms` suffix for millisecond values. Don't quietly convert
  units.
- Removed or renamed options: keep the old name working where you can, as
  the legacy shims in `pylib.py` do (`PinggyRemovedPropertyError` exists for
  options that can't be kept). Mention it in the release notes.

Commit: `core: expose <feature> in pylib` (one commit per feature if there
are several).

### 5. Tests

In `tests/test_tunnel_properties.py`, add a test for each new property: set a
value, read it back, and check the default. Follow the existing
`test_*_property` tests. If a new keyword argument was added, update the
signature tests' expected lists only by **appending**.

### 6. Run the tests against the new library

```sh
rm -rf pinggy/bin build *.egg-info   # an old wheel build would load the OLD library
python3 -m pip install -r requirements.txt
PINGGY_DL_NATIVE=true python3 -m unittest tests.test_tunnel_properties
PINGGY_DL_NATIVE=true python3 -c "import pinggy; print(pinggy.version())"   # must print NEW
```

To test a local libpinggy build that hasn't been released, set
`LIBPINGGY_LIBPATH=/path/to/libpinggy.so` (or `.dylib` / `.dll`) instead of
`PINGGY_DL_NATIVE`.

Then run a quick smoke test with a real tunnel for each changed area, for
example `PINGGY_DL_NATIVE=true python3 -m pinggy -R localhost:8000`, and
check the new option behaves as described. If something fails, fix it or
write it up in the hand-off. Don't commit around a failing test.

### 7. Docs

Update every file that mentions the area that changed:

- `API_DOC.md`: new or changed properties and keyword arguments, with their
  types and defaults.
- `PyPI_Description.md` and `README.md`: update them if they list options or
  show examples that the change affects.
- `CHANGELOG.md`: add a new section at the top:
  `## <next SDK version>`, then `Targets **libpinggy NEW** (up from OLD).`,
  then the user-visible changes, including behaviour changes from the
  libpinggy ChangeLog that users will notice.
- `RELEASE_NOTES.md`: the same content written for users, in the existing
  `# Pinggy SDK <version>` format.

The next SDK version is a proposal for the maintainer to confirm when they
tag. Bump the minor version if new API was added, otherwise the patch
version. Past releases are 0.3.0 (libpinggy 0.3.0) and 0.3.1 (libpinggy
0.3.1).

Commit: `docs: document <feature>; add <version> changelog and release notes`

### 8. Hand off

```sh
git status            # must be clean
git log --oneline main..HEAD
```

Report the branch name, the commits, the test results and a draft PR:

- **Title:** `Bump libpinggy to NEW`
- **Body:** the libpinggy release link, the API changes and how each is
  exposed, the behaviour changes, the test results, and anything not done
  with the reason.

Don't push, tag or create a release.
