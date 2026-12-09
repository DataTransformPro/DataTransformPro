# Light and Dark Colour Themes for Desktop Applications

When designing light and dark colour themes for a desktop application,
the most important principle is:

**Maintain semantic consistency between themes, rather than simply
inverting colours.**

A well-designed application should communicate the same meaning,
hierarchy, state and interaction through colour regardless of whether
the user selects light or dark mode.

This is particularly important for a data-oriented desktop application
such as a Qt6/C++ application, where users may spend hours looking at
tables, data grids, dialogs, charts and interactive controls.

Sections 1–10 are general guidance. Section 11 describes how
DataTransformPro implements themes today. Section 12 lists the theme
colours and their measured contrast.

## 1. Use semantic colour tokens, not hard-coded colours

The foundation should be a semantic colour system. Components should
refer to the purpose of a colour, not its actual RGB or HEX value.

  Semantic token           Purpose
  ------------------------ --------------------------------
  `background`             Main application background
  `surface`                Panels, dialogs and cards
  `surface-raised`         Popovers and elevated elements
  `text-primary`           Main text
  `text-secondary`         Supporting text
  `text-disabled`          Disabled text
  `border-default`         Standard boundaries
  `border-strong`          Emphasised boundaries
  `accent-primary`         Main interactive colour
  `accent-hover`           Hover state
  `selection-background`   Selected rows or items
  `status-success`         Successful operations
  `status-warning`         Warnings
  `status-error`           Errors

The application components should never need to know whether they are
running in light or dark mode. Instead, the active theme supplies the
appropriate values.

For example:

``` cpp
QColor background = palette.color(
    QPalette::Window
);

QColor text = palette.color(
    QPalette::WindowText
);
```

This is much easier to maintain than scattering individual colour
definitions throughout the application.

In DataTransformPro, the theme qss files (`image/light.qss`,
`image/dark.qss`) are the colour source. Qt copies qss colours into the
palette of a styled widget, so custom painting can read them from
`QPalette`. `MapStepDialog::paintLinks` does this for the link colour
(`QPalette::WindowText`) and the selected link (`QPalette::Highlight`).

## 2. Establish equivalent colour relationships

Light and dark themes should preserve the same visual hierarchy. The
dark theme is not simply a negative of the light theme.

The relationships to preserve are:

-   Main surfaces are visually distinct from the application background.
-   Primary text has strong contrast.
-   Secondary text is less prominent.
-   Secondary surfaces remain distinguishable.
-   Neither theme relies excessively on borders to establish hierarchy.

**Rule:** Define the visual hierarchy first, then select colours
independently for each theme.

## 3. Follow accessibility contrast requirements

The WCAG 2.2 accessibility guidelines provide useful benchmarks, even
for desktop applications.

  Element                                        Minimum contrast
  -------------------------------------------- ------------------
  Normal text                                               4.5:1
  Large text (18pt regular or 14pt bold)                      3:1
  Important graphical controls                                3:1
  Focus indicators and meaningful boundaries                  3:1

For normal text, aim for 7:1 where practical, particularly for dense
data displays.

These requirements must be tested independently in both themes. A colour
combination that passes in light mode might fail in dark mode.

WCAG makes two exceptions. Disabled controls have no contrast
requirement. Decorative borders have no contrast requirement. A border
that is the only indicator of a control or a state must meet 3:1.

`src/math/Color.h` has `contrastRatio()` (WCAG 2 formula) and
`ensureContrast()`. Use them for contrast checks in code and in tests.

Useful tools:

-   [WebAIM Contrast
    Checker](https://webaim.org/resources/contrastchecker/) --- checks
    foreground/background combinations.
-   [TPGi Colour Contrast
    Analyser](https://www.tpgi.com/color-contrast-checker/) --- useful
    for desktop UI testing.

## 4. Define interaction states consistently

Every interactive component should have a defined set of colour states.

  State      What it communicates
  ---------- ----------------------------
  Normal     Default appearance
  Hover      Mouse is over the control
  Pressed    Control is being activated
  Focused    Keyboard navigation focus
  Selected   Current selection
  Disabled   Interaction unavailable
  Error      Invalid input or operation

A particularly important distinction:

-   Hover indicates potential interaction.
-   Focus indicates keyboard navigation.
-   Selection indicates an actually selected item.

Do not use the same visual treatment for all three.

Also, don't rely exclusively on changing colour. A focus outline, border
thickness, icon or other visual indicator should reinforce the state.

Reference: [Microsoft Fluent design
guidelines](https://fluent2.microsoft.design/).

## 5. Treat accent and status colours carefully

Use a small, controlled set of accent colours.

  Colour   Meaning
  -------- -----------------------------------------------------
  Blue     Primary actions and selection
  Green    Success and completed operations
  Amber    Warnings and attention
  Red      Errors and destructive actions
  Purple   Secondary classification or specialised information
  Grey     Neutral information and inactive elements

The important principle is that these meanings remain consistent across
themes.

However, don't necessarily use identical RGB values in both themes. Dark
mode generally benefits from lighter, less saturated versions of accent
colours. Highly saturated colours against very dark backgrounds can
become visually aggressive.

Status colours should also have corresponding text or icons:

-   Green tick + "Completed"
-   Amber warning icon + "Warning"
-   Red cross + "Failed"

Never communicate important information through colour alone.

## 6. Pay particular attention to data grids and tables

Data grids have more complicated colour requirements than ordinary
desktop forms.

  Element           Light theme         Dark theme
  ----------------- ------------------- ----------------------------
  Grid background   White               Dark charcoal
  Alternate row     Very light grey     Slightly lighter charcoal
  Selected row      Light blue          Muted blue
  Selected cell     Stronger blue       Brighter blue
  Edited cell       Pale yellow         Dark amber/brown
  Invalid cell      Pale red            Dark muted red
  Read-only cell    Neutral grey tint   Subtle darker/lighter tint
  Grid lines        Light grey          Dark grey
  Header            Light grey          Elevated charcoal

Additional recommendations:

1.  Keep alternate row colours subtle. Strong zebra striping becomes
    tiring.
2.  Make selected rows distinguishable from hovered rows.
3.  Use a consistent colour for modified/dirty cells.
4.  Ensure grid lines are visible without dominating the data.
5.  Use monospace fonts for numerical data where alignment matters.
6.  Provide a consistent treatment for null, missing and invalid values.

## 7. Avoid common dark-theme mistakes

Dark themes require more thought than simply replacing white with black.

Common mistakes include:

-   Using pure black (`#000000`) for the entire application.
-   Using pure white (`#FFFFFF`) for all text.
-   Making every panel the same shade of dark grey.
-   Using excessively bright accent colours.
-   Using very subtle borders that disappear against the background.
-   Using shadows designed for light mode without adapting them.
-   Using identical red, green and yellow RGB values in both themes.

A useful starting palette:

  Purpose                  Suggested light   Suggested dark
  ------------------------ ----------------- ----------------
  Application background   `#F3F4F6`         `#191C22`
  Main surface             `#FFFFFF`         `#242830`
  Secondary surface        `#E9EDF2`         `#2D333D`
  Primary text             `#20242A`         `#F1F3F5`
  Secondary text           `#626B78`         `#ADB5C0`
  Borders                  `#D5DAE1`         `#424A56`
  Primary accent           `#2563EB`         `#60A5FA`

These are starting points, not a finished accessible palette. Individual
foreground/background combinations still need contrast testing.

Measured contrast of this palette:

  Pair                                    Light    Dark
  -------------------------------------- -------- --------
  Primary text on main surface            15.59    13.28
  Secondary text on main surface           5.39     7.14
  Secondary text on secondary surface      4.59     6.14
  Primary accent on main surface           5.17     5.81
  Borders on main surface                  1.41     1.65

The border colours are below 3:1. Use them only for decorative
boundaries. Use a stronger colour (`border-strong`) when a border is the
only indicator of a control or a state.

## 8. Use a two-layer colour architecture

For a Qt6 application, separate colour definitions into two layers.

**Status:** DataTransformPro does not use this architecture now (see
section 11). It is a possible future direction. A change to it is an
architectural change: agree it first, then do it in small steps.

### Layer 1: Primitive colours

These are the actual colour values.

``` cpp
struct ColourPalette
{
    QColor neutral0;
    QColor neutral50;
    QColor neutral100;
    QColor neutral200;
    QColor neutral800;
    QColor neutral900;

    QColor blue500;
    QColor blue600;
    QColor green500;
    QColor amber500;
    QColor red500;
};
```

### Layer 2: Semantic colours

These describe how the colours are used.

``` cpp
struct ThemeColours
{
    QColor background;
    QColor surface;
    QColor surfaceRaised;

    QColor textPrimary;
    QColor textSecondary;
    QColor textDisabled;

    QColor border;
    QColor borderStrong;

    QColor accent;
    QColor accentHover;
    QColor selection;

    QColor success;
    QColor warning;
    QColor error;
};
```

Then create two theme definitions:

``` cpp
enum class ThemeMode
{
    Light,
    Dark
};

ThemeColours createTheme(ThemeMode mode);
```

Your application components consume `ThemeColours`, never the primitive
palette directly.

Advantages:

-   Changing the accent colour doesn't require changing individual
    widgets.
-   Both themes maintain the same semantic meaning.
-   You can introduce additional themes later.
-   You can support user-customisable colours.
-   You can test colour combinations centrally.

For Qt, map appropriate semantic colours onto `QPalette` roles,
including `Window`, `WindowText`, `Base`, `AlternateBase`, `Text`,
`Button`, `ButtonText`, `Highlight` and `HighlightedText`.

See the [Qt QPalette
documentation](https://doc.qt.io/qt-6/qpalette.html).

## 9. Recommended design references

Three established design systems are worth studying.

### 1. Microsoft Fluent 2

A strong reference for semantic tokens, light/dark themes, interaction
states and accessibility.

-   [Fluent colour guidelines](https://fluent2.microsoft.design/color)
-   [Fluent design
    tokens](https://fluent2.microsoft.design/design-tokens)

### 2. Material Design 3

Particularly good for understanding colour relationships, surface
hierarchy and generating coordinated light/dark palettes.

-   [Material colour
    system](https://m3.material.io/styles/color/overview)

### 3. Qt QPalette and Fusion

Most directly relevant to implementation. Study how Qt separates colour
roles from widget implementations.

-   [Qt QPalette documentation](https://doc.qt.io/qt-6/qpalette.html)
-   [How Qt styles draw
    widgets](https://doc.qt.io/qt-6/style-drawing.html)

## 10. Recommended implementation rules

For a Qt6 desktop application, establish the following development
standards:

  Rule                 Recommendation
  -------------------- -------------------------------------------
  Colour definitions   Centralised theme files
  Colour references    Semantic tokens only
  Theme switching      Runtime switching
  Component styling    Consume semantic tokens
  Contrast             WCAG AA minimum
  Selection            Consistent across all views
  Validation           Consistent error/warning/success colours
  Charts               Shared semantic data-series palette
  Customisation        Allow accent colour customisation
  Testing              Automated contrast checks for both themes
                       (`contrastRatio()` in `src/math/Color.h`)

One additional recommendation: create a theme preview screen inside the
application itself.

It should display every major component in both themes:

-   Buttons and toolbars
-   Menus and context menus
-   Tables and data grids
-   Tree views
-   Dialogs
-   Text inputs
-   Progress indicators
-   Charts
-   Error and warning messages
-   Disabled and selected controls

This becomes a living reference for developers and makes it much harder
for inconsistent colours to creep into the application.

## Overall recommendation

Adopt Fluent's semantic token architecture, use Qt's QPalette as the
integration mechanism, and use WCAG contrast requirements as your
accessibility baseline.

This gives you a maintainable design system rather than two
independently maintained collections of colours.

## 11. How DataTransformPro implements themes today

A theme is a `Theme` object (`src/model/Theme.h`). `Theme::save` and
`Theme::load` persist it as JSON in the themes directory. Each theme has:

  Field          Purpose
  -------------- ----------------------------------------------------
  `id`, `name`   Identity. `DEFAULT_THEME_ID` (Light), `DARK_THEME_ID`
  `stylesheet`   Path of the qss file, e.g. `:/image/dark.qss`
  `chartPen`     Pen colour for charts (KDE plugin)
  `background`   Table background, used for contrast adjustment
  `colors`       Named colours (`Theme::color(name, default)`)

The built-in themes come from `defaultTheme()` and `darkTheme()` in
`src/default/DefaultTheme.cpp`. `saveDefaultThemes()` writes them on the
first run.

`DataTransformPro::updateTheme` applies the theme. It loads the qss with
`QApplication::setStyleSheet`. Then it publishes a `ThemeUpdatedMessage`.
Subscribers (for example `DataFrameQtModel`) update their colours.

Rules that follow from this design:

1.  The qss files hold almost all widget colours. Change `light.qss` and
    `dark.qss` together (`ai/ui_standard.md`).
2.  Give a custom widget an `objectName`. Style it in both qss files with
    an id selector, e.g. `QFrame#mappingCanvas`.
3.  Show a widget state with a dynamic property and a property selector,
    e.g. `QLabel#functionBox[selected="true"]`. After you change the
    property, call `unpolish`/`polish` on the style.
4.  In custom painting, read colours from `QPalette`. Do not hard-code
    them.
5.  Column text colours in the data grid are user preferences
    (`PREF_FIELD_COLOUR_*`). `DataFrameQtModel::generateColorCache`
    adjusts them with `ensureContrast()` against `Theme::background()`.
    Thus a user colour stays readable in both themes.
6.  `Theme::background()` comes from the theme JSON. If the JSON has no
    background, it comes from the `QTableView` rule in the qss
    (`tableBackground()`). Keep a plain colour in that rule, not a
    gradient.
7.  Icons have a light version and a `_dark` version, e.g.
    `function.png` and `function_dark.png`. Code selects the version with
    `isDarkBackground()` (see `WorkspaceTree`). A qss file names its own
    version directly.

## 12. Theme colours (December 2026)

The qss files were changed to follow sections 1–10. Contrast values are
WCAG 2 ratios.

### Accent and status colours

  Purpose                 `light.qss`                    `dark.qss`
  ----------------------- ------------------------------ ------------------------
  Selection background    `#2563eb`, white text (5.17)   `#4b6eaf`, white text (5.06)
  Hover border            `#3b82f6` (3.68 on white)      –
  Selected field, box     `#2563eb` (5.17)               `#89b4fa` (6.72)
  Function box            Grey `#e9edf2` / `#6b7280`     Grey `#3d4148` / `#9ca3af`
  Progress bar chunk      `#60a5fa`–`#93c5fd`            –

The light theme used orange for selection and hover. It now uses blue,
as section 5 says. The light progress bar uses a light blue, so its
black text keeps 8:1 contrast.

The function box is neutral grey in both themes. Section 5 gives green to
success, and grey to neutral information. A function box is not a
success state. Grey also keeps the box apart from the blue selection
colour. The box fill is almost the canvas colour, so the border is the
only edge of the box. The border is 4.83 on the light canvas and 5.58 on
the dark canvas. The old green light border was 2.52. A selected box has
a 2px blue border, so the width also shows the state.
`function.png`, `function_dark.png` (19×19) and their `@2x` versions
(38×38) were rendered again from `design/icons/function.svg` and
`function_dark.svg` with `rsvg-convert`.

### Contrast fixes

  Element (theme)                  Before                   After
  -------------------------------- ------------------------ ------------------------
  Selected item text (dark)        `#bbbbbb`, 2.64          `#ffffff`, 5.06
  Selected tab text (dark)         `#bbbbbb`, 4.17          `#ffffff`, 8.01
  Header text (dark)               `#bbbbbb`, 3.74          `#dddddd`, 5.29
  Read-only text (dark)            `#999999`, 3.72          `#aaaaaa`, 4.57
  Tooltip text (dark)              on `#5c5c42`, 3.57       on `#4a4a35`, 4.71
  Function box text (dark)         on `#5c5634`, 3.86       on `#3d4148`, 5.34
  Selected menu item (light)       on orange, 2.48          on `#2563eb`, 5.17
  Selected field name (light)      `#4a78c8`, 4.36          `#2563eb`, 5.17
  Function box border (light)      `#61B738`, 2.52          `#6b7280`, 4.83
  Mapping canvas border (light)    `#9a9a9a`, 2.81          `#858585`, 3.69
  Mapping canvas border (dark)     `#555555`, 1.90          `#8a8a8a`, 4.10
  Radio button border (dark)       missing image            `#909090`, 3.32

### Other changes

-   The light menu bar and menus are light now (`#f0f0f0`, `#ffffff`),
    as section 2 says.
-   `dark.qss` has no debug colours now. The corner button, combo popup
    border and checked menu icon use theme colours. The
    `QListWidgetItem`/`QTreeWidgetItem` rule was removed: these are not
    widgets, so the rule did nothing.
-   `dark.qss` has no `:/qmldesigner/images/...` URLs now. Radio buttons
    are drawn as in `light.qss`. `QTreeView` branches use
    `plus-icon.png`/`minus-icon.png`. The `QSizeGrip` rule was removed,
    so Qt draws its default grip.

### Remaining gaps

-   Disabled text is below 4.5:1 in both themes (`rgb(174,167,159)`,
    `#999999`). WCAG permits this.
-   No theme preview screen exists (section 10).
-   No automated contrast test exists for the qss colours.
