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

![DataTransformPro main window](doc/images/screenshot_1.png)

## Features

- Open `.csv`, `.tsv` and `.txt` files, including files of several GB.
- Check the delimiter, the header row and the type of each column before a file loads.
- Sort and filter rows.
- See statistics for a column or for selected cells.
- Organise files into groups, and keep them together in a workspace.
- Generate reports on a file, and save them as HTML.
- Choose a light or dark theme, colours and fonts.
- Add features with plugins.

## Demo videos

- [Load files, create groups and get data statistics instantly](https://youtu.be/Vi9KF-Fkm00)
- [Generate summary reports, which you can save](https://youtu.be/TuZ-z7yelqM)

## Installation

The application is designed for macOS, Windows and Linux, but macOS is the main platform at present.

### macOS disk image

If the [Releases](https://github.com/DataTransformPro/DataTransformPro/releases) page has a disk image
(`.dmg`) for your version, download it and its `.sha256` file to the same folder. The disk image needs
a Mac with Apple silicon.

1. Check the download. In Terminal, go to the folder and run this command. It must print `OK`:

   ```sh
   shasum -a 256 -c DataTransformPro-*.dmg.sha256
   ```

   If it prints `FAILED`, do not open the disk image. Delete it and download it again.
2. Open the disk image, and drag **DataTransformPro** onto **Applications**.

The application is signed with an Apple Developer ID and notarized by Apple. The first time you open it,
macOS asks you to confirm that you want to open an application from the internet. Select **Open**.

If macOS says that it cannot check the application or that it is damaged, do not open it. Delete it and
download the disk image again from the Releases page.

### Windows Install

If the [Releases](https://github.com/DataTransformPro/DataTransformPro/releases) page has an installer
(`.msi`) for your version, download it and its `.sha256` file. The installer needs 64-bit Windows and an
administrator account.

1. Check the download. In PowerShell, go to the folder and run this command. The value must be the same as
   the one in the `.sha256` file (upper and lower case do not matter):

   ```powershell
   Get-FileHash DataTransformPro-*.msi
   ```

2. Open the installer and follow the steps. **DataTransformPro** is then in the Start menu.

To remove the application, use **Settings > Apps > Installed apps**. Your settings and workspaces stay in
`.DataTransformPro` in your user folder.

### Linux Install

### Build from source

Follow [SETUP.md](SETUP.md).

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

Plugins add reports and the density chart. The application includes some plugins. To add another one:

1. Quit the application.
2. Copy the plugin file to the `.DataTransformPro/plugins` folder in your home directory. Create the
   `plugins` folder if it does not exist.
3. Start the application, and select **Settings > Plugins** to see the loaded plugins.

A plugin is a program that runs with all your permissions. Add only plugins that you trust. If the
application does not start after you add a plugin, remove the plugin from the folder.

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

## Performance

These results are for macOS 27.3.1 on an Apple M5 Max with 68.72 GB of RAM:

| File | Rows | Columns | First load | Later loads (median) | Added memory |
|---|---|---|---|---|---|
| 100 MB | 389.8 K | 16 | 143 ms | 89.5 ms | 6.1 MiB |
| 1 GB | 3.90 M | 16 | 1.5 s | 0.93 s | 60.0 MiB |
| 10 GB | 38.98 M | 16 | 12.4 s | 9.1 s | 599.1 MiB |

The operating system can keep a file in its cache after the first load, so later loads are faster.
Added memory is the memory that the application itself owns after a load. It does not include the
pages of the data file that the operating system maps, and can release at any time.

![Load time vs file size](performance/osx_load_time.svg)

![Memory vs file size](performance/osx_load_memory.svg)

Both charts use logarithmic scales. For all the files and measurements, see the
[full macOS report](performance/osx_load_perf_report.html). GitHub shows the source of this HTML file,
so download it and open it in a browser. To run the benchmark, see
[DEVELOPER.md](DEVELOPER.md#running-performance-tests).
