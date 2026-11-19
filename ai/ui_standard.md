# Qt UI standards

## Guidelines
* try to use qss files to standardize styles across many widgets
* update all theme qss files together


### QLineEdit 
* font family is `QFontDatabase::systemFont(QFontDatabase::FixedFont)`, set in code with
  `QApplication::setFont(font, "QLineEdit")` after the stylesheet is applied
  (`DataTransformPro::loadStyleSheet`, `test/dialog/DialogRunnerHelper.h`)
* qss sets only `font-size: 13px` — never `font-family`, because a qss family overrides the code font
* min-height and max-height set to 1.9em

### QComboBox
* min-height and max-height set to 1.5em
* input and output field combos have minimum width of 150 pixels and maximum of 300 pixels

### QSpinBox
* min-height and max-height set to 1.5em

### QLabels which are titles for widgets
* font 14 pixels and bold
* center the text in the widget
* set maxium height to 24 pixels

## Button Frames
* all button frames should be set by calling dialog::applyButtonFrameLayout in widget constructor