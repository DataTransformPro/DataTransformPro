# DataTransformPro

A desktop application for loading and viewing large CSV and other delimited text files. Multi-GB
files open and scroll responsively with a minimum of memory usage.

## Version 0.5.0

This is an early alpha version which supports loading and reviewing large files. Future versions will add mapping
and transformation logic.

## Your files are not changed

DataTransformPro opens your data files read-only. You cannot edit cells, and the application never
writes to a data file. It saves only its own settings, workspaces and logs, and the reports you save.

Future versions will save your edits and updates to new files.

## Features

- Open `.csv`, `.tsv` and `.txt` files, including files of several GB.
- Check the delimiter, the header row and the type of each column before a file loads.
- Sort and filter rows.
- See statistics for a column or for selected cells.
- Organise files into groups, and keep them together in a workspace.
- Generate reports on a file, and save them as HTML.
- Choose a light or dark theme, colours and fonts.
- Add features with plugins.

## Installation

You must build this version from source. Follow [SETUP.md](SETUP.md). The application is designed for macOS,
Windows and Linux, but macOS is the main platform at present.

## Getting started

### Open a file

1. Select **File > Load File** and choose a file.
2. Check the delimiter, the header row and the column types that the application found. Change them
   if they are wrong.
3. Accept the dialog. The file opens in its own tab, and appears under **Files** in the workspace tree.

### Filter rows

- **Quick Filter** shows the rows that contain your text in any column.
- **Row Filter** has one box for each column. A row must match every box that you fill in.

Press Return to apply a filter. A filter on a very large file can take some time.

Filters ignore upper and lower case. They accept regular expressions, so `^10` finds values that
start with 10. To find a special character such as `.` or `$`, put a `\` before it.

### See statistics

Select a column or a range of cells. The tab shows the sum, minimum, maximum, mean and median of
numeric values.

### Use groups and workspaces

A workspace holds your files, groups and reports. The application opens your last workspace when it
starts. Use the **Workspace** menu to create a workspace or load a different one.

To make a group, right-click **Groups** in the workspace tree and select **Create Group**. Then drag
files onto the group.

### Generate a report

1. Right-click a file in the workspace tree and select **Generate Report**.
2. Choose a report plugin. The report opens in its own tab.
3. To save the report as HTML, right-click it in the tree and select **Save To File**.

## Plugins

Plugins add reports and the density chart. The application loads them at startup from the `plugins`
folder next to the application. Select **Settings > Plugins** to see the loaded plugins.

A plugin must match the plugin interface version of the application. If a plugin is not in the list,
get a version that was built for your version of DataTransformPro.

## Settings and logs

- **Settings > Preferences** changes delimiters, dates, quotes, fonts and colours.
- **Settings > Theme** changes the theme.
- **Logs > View Logs** shows the application logs. Include them when you report a problem.

Settings and workspaces are in the `.DataTransformPro` folder in your home directory.

## Development

See [DEVELOPER.md](DEVELOPER.md) for the architecture, build targets, tests and plugin development.
To report a bug or suggest a change, see [CONTRIBUTING.md](CONTRIBUTING.md). Pull requests are not
accepted at present.

## License

DataTransformPro is licensed under the GNU Lesser General Public License v3.0. See [LICENSE](LICENSE), and
[COPYING](COPYING) for the GNU General Public License v3.0 that it builds on. Licenses of third-party
libraries are in `library_license/`.
