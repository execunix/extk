# extk UI widget reference

Common properties (all widgets):

| property | type | default | description |
|---|---|---|---|
| `id` | string |  | unique name; becomes the member name in generated code |
| `x` | int [-32768..32767] | 0 | left, relative to the parent |
| `y` | int [-32768..32767] | 0 | top, relative to the parent |
| `w` | int [0..32767] | 0 | width |
| `h` | int [0..32767] | 0 | height |
| `visible` | bool | true | shown or hidden |
| `enabled` | bool | true | accepts input |
| `bg` | color | transparent | background color |
| `fg` | color | theme | text/foreground color |
| `borderColor` | color | theme | border color |
| `borderWidth` | int [0..64] | 0 | border width |
| `radius` | int [0..1024] | 0 | corner radius |
| `font` | font | default | font resource id |
| `fontSize` | int [0..512] | theme | font size in pixels |

## Screen (`ExUiScreen`)

root element of a UI document. Container: yes. Events: -.

| property | type | default | description |
|---|---|---|---|
| `title` | string |  | window title |

## Panel (`ExUiPanel`)

container with optional background and border. Container: yes. Events: -.

## Label (`ExUiLabel`)

static text. Container: no. Events: -.

| property | type | default | description |
|---|---|---|---|
| `text` | string |  | text |
| `align` | enum (left\|center\|right) | left | horizontal alignment |
| `valign` | enum (top\|middle\|bottom) | middle | vertical alignment |

## Button (`ExUiButton`)

push button. Container: no. Events: onClick, onPress, onRelease.

| property | type | default | description |
|---|---|---|---|
| `text` | string |  | caption |

## Image (`ExUiImage`)

bitmap image. Container: no. Events: -.

| property | type | default | description |
|---|---|---|---|
| `src` | image |  | image resource id |
| `fit` | enum (none\|stretch\|contain\|center) | contain | scaling mode |

## CheckBox (`ExUiCheckBox`)

check box with label; onChange value is 0 or 1. Container: no. Events: onClick, onChange.

| property | type | default | description |
|---|---|---|---|
| `text` | string |  | label |
| `checked` | bool | false | state |

## Switch (`ExUiSwitch`)

on/off toggle; onChange value is 0 or 1. Container: no. Events: onChange.

| property | type | default | description |
|---|---|---|---|
| `checked` | bool | false | state |

## Slider (`ExUiSlider`)

horizontal slider; onChange value is the new value. Container: no. Events: onChange.

| property | type | default | description |
|---|---|---|---|
| `min` | int [-1000000..1000000] | 0 | minimum value |
| `max` | int [-1000000..1000000] | 100 | maximum value |
| `value` | int [-1000000..1000000] | 0 | current value |

## ProgressBar (`ExUiProgressBar`)

read-only progress bar. Container: no. Events: -.

| property | type | default | description |
|---|---|---|---|
| `min` | int [-1000000..1000000] | 0 | minimum value |
| `max` | int [-1000000..1000000] | 100 | maximum value |
| `value` | int [-1000000..1000000] | 0 | current value |

## RadioButton (`ExUiRadioButton`)

one choice of a group; onChange value is 1 for the newly checked button. Container: no. Events: onClick, onChange.

| property | type | default | description |
|---|---|---|---|
| `text` | string |  | label |
| `checked` | bool | false | state; checking one clears the others of its group |
| `group` | string |  | group name; buttons with the same parent and group are exclusive |

## SpinBox (`ExUiSpinBox`)

number with -/+ buttons; onChange value is the new value. Container: no. Events: onChange.

| property | type | default | description |
|---|---|---|---|
| `min` | int [-1000000..1000000] | 0 | minimum value |
| `max` | int [-1000000..1000000] | 100 | maximum value |
| `step` | int [1..1000000] | 1 | increment per tap or repeat |
| `value` | int [-1000000..1000000] | 0 | current value |
| `suffix` | string |  | unit shown after the value |

## ListBox (`ExUiListBox`)

scrollable list; drag to scroll; onClick value is the tapped row, onChange the new selection. Container: no. Events: onClick, onChange.

| property | type | default | description |
|---|---|---|---|
| `items` | string |  | rows separated by '\|' |
| `selected` | int [-1..32767] | -1 | selected row, -1 for none |
| `itemHeight` | int [0..1024] | 0 | row height; 0 derives it from the font size |

## ComboBox (`ExUiComboBox`)

drop-down selector; onChange value is the new index. Container: no. Events: onChange.

| property | type | default | description |
|---|---|---|---|
| `items` | string |  | choices separated by '\|' |
| `selected` | int [-1..32767] | -1 | selected choice, -1 for none |
| `placeholder` | string |  | text shown when nothing is selected |
| `maxVisible` | int [1..50] | 6 | rows shown in the drop-down before it scrolls |

## TabBar (`ExUiTabBar`)

row of equal-width tabs (segmented control); onChange value is the new index. Container: no. Events: onChange.

| property | type | default | description |
|---|---|---|---|
| `items` | string |  | tab captions separated by '\|' |
| `selected` | int [-1..32767] | 0 | selected tab, -1 for none |

## Gauge (`ExUiGauge`)

read-only arc gauge with the value in the center; fg colors the arc. Container: no. Events: -.

| property | type | default | description |
|---|---|---|---|
| `min` | int [-1000000..1000000] | 0 | minimum value |
| `max` | int [-1000000..1000000] | 100 | maximum value |
| `value` | int [-1000000..1000000] | 0 | current value |
| `thickness` | int [0..512] | 0 | arc width; 0 derives it from the size |
| `suffix` | string |  | unit shown after the value |
