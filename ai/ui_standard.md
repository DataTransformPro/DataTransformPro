# Qt UI standards

## Guidelines
* try to use qss files to standardize styles across many widgets
* update all theme qss files together


### QLineEdit 
* Consolas font at 13 pixels (equivalent em size)
* min-height and max-height set to 1.9em

### QComboBox
* min-height and max-height set to 1.5em
* input and output field combos have minimum width of 150 pixels and maximum of 300 pixels

### QLabels which are titles for widgets
* font 14 pixels and bold
* center the text in the widget
* set maxium height to 24 pixels

## Button Frames
* all button frames should be set by calling dialog::applyButtonFrameLayout in widget constructor