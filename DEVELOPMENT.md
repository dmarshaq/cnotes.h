# Development Conventions

This file describes the guidelines under which code is formatted and written in `cnotes.h`. Most of the rules relate to comments and documentation, as well as things like **AI Usage** and **Code Deprecation**.

## Comments and Tags

All comments should be written in English and generally follow standard English conventions. Lines should be kept reasonably short for readability.

Comments fall into two categories: **In-Code Comments** and **Documentation**.

* **In-Code Comments** should use double slashes `//`. They are not scanned by the documentation tool; they are there to guide a reader through the logic and structure of the code.
* **Documentation** follows multiline comment formatting `/**...*/` and should generally be written right next to the declaration it is attached to, so the documentation tool can pick it up and properly record it.

Tags are written inside comments to signify the importance of certain information. The format is `TAG: text`: an uppercase word, then a colon and a space, at the start of a comment line. In documentation, every line after a tag belongs to it until the next tag, blank lines inside separate paragraphs. All tags are listed below with their respective descriptions and whether they are documentation-specific or not.

| TAG               | Meaning                                                                                                                               | Documentation-Specific |
|-------------------|---------------------------------------------------------------------------------------------------------------------------------------|------------------------|
| `RETURNS`         | Return value semantics, including failure values.                                                                                     | **Yes**                |
| `PARAM`           | Optional. Use it only when a parameter needs explaining. Format is `PARAM name [modifiers]: text`, modifiers `in`, `out`, `optional`. | **Yes**                |
| `MEMBER`          | Optional. Use it only when a member needs explaining. Format is `MEMBER name [optional]: text`.                                       | **Yes**                |
| `SINCE`           | Version that introduced the symbol, e.g. `SINCE: 0.2.0`.                                                                              | **Yes**                |
| `NOTE`            | Useful detail the user might need to know, not a contract.                                                                            | **No**                 |
| `IMPORTANT`       | Contract the caller must respect: lifetime, ownership, preconditions.                                                                 | **No**                 |
| `AI`              | Description of AI usage in code. See **AI Usage** for more info.                                                                      | **No**                 |
| `TODO`            | Planned work.                                                                                                                         | **No**                 |
| `LEAK`            | Known memory leak, usually one done on purpose.                                                                                       | **No**                 |
| `TEMPORARY`       | Code meant to be replaced.                                                                                                            | **No**                 |
| `TEST`            | Signifies that doc comment is for the test. See **Testing**.                                                                          | **Yes**                |

By default, all tags should be renderable by the documentation tool---documentation-specific tags are simply the ones used only inside documentation blocks.

## API Stability

`cnotes.h` already contains a description of how API stability is achieved, so it won't be repeated here. The version number must be incremented according to the level of change. There are two things to remember:

* Deprecated functions are marked with `[[deprecated("message")]]` and kept for at least one minor release, then removed.
* The changelog must be updated on every PATCH, MINOR or MAJOR change. For now, it is kept at the bottom of the `cnotes.h` file.

An API documentation block is formatted in the following way:

```c
/**
 * One-sentence summary.            <- first line, used as the index summary
 *
 * Longer description (optional).
 *
 * PARAM str: ...                   <- optional
 * RETURNS: ...
 * IMPORTANT: ...
 * NOTE: ...
 * SINCE: 0.1.0
 */
CNDEF Cn_String cn_name(Cn_String str);
```

The documentation tool then picks it up and renders it nicely.

## AI Usage

`cnotes.h` doesn't take a harsh stance against **AI**, but requires developers to be aware of **AI-written** code. A single tag, `AI`, with a fixed vocabulary is used to signify **AI Usage** in code:

* `AI: Generated`---written by AI, not yet fully reviewed or tested by the author. This tag can be removed if the code has been fully reviewed, tested and taken over by the author.

The `AI` tag can be used in both **Documentation** and **In-Code Comments**. It can be scoped to the whole function, or, if only small pieces of code are written by AI, placed in comments inside the implementation.


## Testing

The project relies heavily on **single execution** tests. There are two kinds of them:

* `tests/integration/`---C source files processed by the runner built from `tests/runner.c`. This is the primary way of testing the library.
* `tests/exec/`---programs that use the library directly. Each one is compiled, linked against the static library and executed.

### Commands

```bash
./nob test                      # Run all tests.
./nob test parse_enum.c         # Run only specified tests, multiple file names can be given.
```

### How It Works

1. **Running**: `./nob test` builds two runners, `std` and `gnu` (`CN_GNU` defined), and runs every integration test with both of them. Exec tests are built and run only with the standard library.
2. **Checking output**: stdout of the test is compared against its golden file, `.stdout.txt`, created by the user. If there is no golden file, stdout is expected to be empty.
3. **Checking diagnostics**: Diagnostics reported during an integration test are compared against the ones the test expects. See **Tests Structure**.
4. **Results**: `SUCCESS`, `BUILD_FAIL`, `RUNTIME_FAIL`, `UNEXPECTED_OUTPUT` or `TIMEOUT`. Mismatched diagnostics result in `RUNTIME_FAIL`.

### Tests Structure

This section is specifically applied to `tests/integration/` tests.

Each test gets one `.c` file. On the very top of the file optional doc `/**...*/` comment can be inserted that
starts with `TEST: ...` tag. It will be scanned by the testing tool for the `--flags`.

Flags are written on their own line of the comment, without any other text. A line whose first non space
characters are `--` is parsed as a flags line; any non flag text or unknown flag on it is an error.

```c
/**
 * TEST: One-sentence summary.
 *
 * Description of what the test covers.
 *
 * --gnu --meta=reparse.c
 */
```

If no comment or no flags are written the test will be run in default configuration.

| FLAG              | Meaning                                                                                                        |
|-------------------|----------------------------------------------------------------------------------------------------------------|
| `--gnu`           | Test will be run only by the `gnu` runner.                                                                     |
| `--emit`          | Code emitted by the library is compared against `.emit.txt` golden file.                                       |
| `--meta=file.c`   | Enables meta program from `tests/meta/`, it must be listed in `meta_test_extensions.h`. Can be used repeatedly.|

Golden files **MUST** be located next to the test file and share its name, both runners are compared against
the same golden file.

Expected diagnostics are written in a `//` comment, on the line the diagnostic is reported at:

```c
struct S { int x; };
struct S { int x; };                        // --diagnose struct-redefinition

int a = __builtin_a + __builtin_b;          // --diagnose unknown-builtin 2

enum E {
    A = 1 / 0,                              // --diagnose division-by-zero --diagnose enumerator-non-constant
};
```

The format is `--diagnose name [count]`, where `name` is the diagnostic name from `CN__DIAGNOSTIC_DOMAIN` and `count`
is the exact amount of such diagnostics expected on the line, `1` by default. The comment must start with
`--diagnose`, and can contain multiple of them. Test fails if an expected diagnostic is not reported, or if
any other diagnostic is.

Tests that target a specific diagnostic are named `diagnose_*.c` after it, e.g. `diagnose_struct_redefinition.c`.

### Known feature limitations are all stated in README.md.

Everything else should be a fair ground to cover with testing.


## Personal Note

These guidelines are meant to help, not hinder, development. They can change or adapt as the library changes. They are meant to be simple to understand and as beneficial as possible to use!
