# Security policy

## Supported versions

DataTransformPro is in early alpha. Security fixes go only into the latest version on `main`.

## Report a vulnerability

Do not open a public issue. Send an email to datatransformpro@gmail.com with:

- The version or commit, and your operating system.
- The steps to reproduce the problem, and a sample file if one is needed.
- What an attacker could do with the problem.

Remove private data from logs and sample files before you send them. Please keep the problem private
until a fix is available.

## Scope

Examples of security problems:

- A data file, workspace file or theme file that causes memory corruption or runs code.
- Any way to make the application write to a data file.

Plugins are native code and run with your full user permissions. The application does not sandbox
them, so install only plugins that you trust. It also loads every plugin in `~/.DataTransformPro/plugins`,
whoever signed it. Report a problem in a third-party plugin to its author.
