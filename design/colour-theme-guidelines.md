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

## 8. Use a two-layer colour architecture

For a Qt6 application, separate colour definitions into two layers.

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
