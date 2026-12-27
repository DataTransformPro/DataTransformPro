# Contributing to DataTransformPro

**Pull requests are not accepted at present, and this will not change in the near term.** This includes
small fixes. Please open an issue instead. Bug reports and ideas are welcome.

This guide says how to report a problem and suggest a change. It also has the development rules, for
people who work on their own fork and for when pull requests open.

Everyone who takes part must follow the [Code of Conduct](CODE_OF_CONDUCT.md).

## Report a bug

Open an [issue](https://github.com/DataTransformPro/DataTransformPro/issues). Search the existing
issues first. Include:

- The DataTransformPro version or commit, and your operating system.
- The steps that cause the problem, what you expected, and what happened.
- The application logs (**Logs > View Logs**).
- A small file that shows the problem, if the problem is about loading or parsing.

Issues are public. Remove private data from logs and sample files before you attach them.

Do not report a security vulnerability in a public issue. Follow [SECURITY.md](SECURITY.md).

## Suggest a change

Open an issue that describes the problem you want to solve, and how you would like the application to
work. Do not open a pull request.

## Set up

1. Follow [SETUP.md](SETUP.md) to build the application. On Linux, follow the Linux section of
   [DEVELOPER.md](DEVELOPER.md#linux-setup).
2. Read [DEVELOPER.md](DEVELOPER.md) for the architecture, build targets and plugin development.

macOS is the main development platform. Keep changes portable to Windows and Linux.

## Make a change

- Keep the change small, and keep to one subject. Do not reformat or rewrite unrelated code.
- Search for existing code before you add a class or helper.
- Keep multi-GB files responsive, and keep memory usage low.
- Never write to a user's data file. The application opens data files read-only.
- Add new source files to the correct target in `CMakeLists.txt`.
- Update the documentation if behaviour, build steps or targets change.

### Code style

`.clang-format` defines the format. Format only the files that you changed:

```sh
clang-format -i -style=file <files>
```

The main conventions are:

- C++20, with RAII. Do not use raw `new` or `delete`.
- Code in `src/` is in `namespace dtp`, except `main.cpp` and `src/ext/`.
- Use the `std::` prefix on all standard library types.
- Do not put `using namespace` in a header.
- Use `std::filesystem` where Qt is not required.
- Use `constexpr std::string_view` for string constants where possible.
- Use const correctness and early returns, and keep functions focused.
- Check the result of a `dynamic_cast` or `qobject_cast` for null.
- Headers in `src/` use an include guard that starts with `DTP_`. The build checks this.

[CLAUDE.md](CLAUDE.md) has the full list of conventions. They apply to all contributions.

## Test

Add or update tests for each change in behaviour. Then run the unit tests from the repo root:

```sh
mkdir -p temp build-debug/temp
cmake --build build-debug --target UnitTests -- -j4
cd build-debug && ./UnitTests
```

On Linux, run `QT_QPA_PLATFORMTHEME=generic ./UnitTests`.

- If you change the dataframe tab, row filters or workspace tree, also run the `Regression` target.
- If you change a dialog, build its `Run...Dialog` target and check the dialog by eye.
- Keep Catch2 test-case names to 64 characters or fewer.

## Send a pull request

Pull requests are closed at present. When they open, this will be the process:

1. Fork the repository, and create a branch from `main`.
2. Commit your change with a message that says what changed and why.
3. Open a pull request against `main`. Link the issue if there is one.
4. Say how you tested the change, and on which operating system. Add screenshots for UI changes.

## License

DataTransformPro uses the GNU Lesser General Public License v3.0. See [LICENSE](LICENSE). You can fork
and change the code under its terms.

When contributions open, these rules will apply. When you send a contribution, you agree to license it under the same terms. Send only work that you have the
right to contribute. If you add third-party code, name its source and add its license to
`library_license/`.
