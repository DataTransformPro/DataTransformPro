# Qt UI standards

## Guidelines
* try to use qss files to standardize styles across many widgets
* update all theme qss files together

### Platform differences
* `light.qss` and `dark.qss` hold the shared look, which is the macOS look. Do not change them to fix a Windows-only problem
* Windows-only rules go in `image/windows.qss`, applied after every theme. List only what differs
* Windows-only rules for one theme go in `image/windows_dark.qss` or `image/windows_light.qss`, picked up by name.
  The light one does not exist yet: create it and add it to `image/image.qrc`
* what qss cannot do goes in `src/qt/PlatformStyle.cpp`. No `#ifdef DTP_WINDOWS` in widgets
* no platform font families or point sizes in `.ui` files


### QLineEdit 
* font family is `QFontDatabase::systemFont(QFontDatabase::FixedFont)`, set in code with
  `QApplication::setFont(font, "QLineEdit")` after the stylesheet is applied
  (`applyStyleSheet()` in `src/qt/PlatformStyle.cpp`)
* qss sets only `font-size: 13px` — never `font-family`, because a qss family overrides the code font
* min-height and max-height set to 1.9em
* the inline editor in `WorkspaceTree` has no min-height, so it fits its row (`dtp--WorkspaceTree QLineEdit`)
* Windows: 20px, 24px in total, the same as a QPushButton (`image/windows.qss`)

### QComboBox
* min-height and max-height set to 1.5em
* Windows: 20px, 24px in total, the same as a QPushButton (`image/windows.qss`)

### QPushButton
* min-height 1.33em and min-width 5.25em
* Windows: 1.5em high and 75px wide in total, including padding and border (`image/windows.qss`)

### QSpinBox
* min-height and max-height set to 1.5em
* Windows: 20px, 24px in total, the same as a QPushButton (`image/windows.qss`)

### QLabels which show a value in a frame
* Windows: 18px, 24px in total, the same as a QLineEdit (`image/windows.qss`). List them by object name: a height on
  every QLabel would cut off labels with more than one line

### QLabels which are titles for widgets
* font 14 pixels and bold
* center the text in the widget
* set maxium height to 24 pixels

### QGroupBox titles
* font 14 pixels and bold
* set `font-size` and `font-weight` on `QGroupBox`, not `QGroupBox::title` — the `::title`
  subcontrol ignores font properties and draws with the `QGroupBox` font. A `QGroupBox` font does
  not change the widgets inside the group box.
* `QGroupBox::title` is for color, background, position, padding and margin only
* qss font settings override the `font` property in `.ui` files

### QFrame
* plain QFrames have no border: `.QFrame { border: none; }` in every theme
* use the `.QFrame` class selector, not `QFrame` — `QFrame` also matches subclasses (QLabel,
  QTableView, QListWidget, QTreeView, QTextEdit) and would remove their borders too

## QSS font sizes
* use `px` or `pt` for `font-size` — Qt ignores `em` units for `font-size`
* `em` is fine for other lengths (heights, widths, margins)
* check a changed qss file loads: Qt prints "Could not parse application stylesheet" and ignores the
  whole file on a syntax error (e.g. an extra `}`)

## Button Frames
* all button frames should be set by calling dialog::applyButtonFrameLayout in widget constructor