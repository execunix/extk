/* Ex Library.
   Copyright (C) 2001-2006 C.H Park <execunix@gmail.com>

This program is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the
Free Software Foundation; either version 3, or (at your option) any
later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; see the file COPYING3.  If not see
<http://www.gnu.org/licenses/>.  */

#ifndef __extype_h__
#define __extype_h__

#include <exconf.h>
#include <new>

/////////////////////////////////////////////////////////////////////////////
// Classes and primitive data types declared in this file

struct ExPoint;
struct ExSize;
struct ExArea;
struct ExRect;
struct ExSpan;
struct ExTile;
struct ExRegion;
struct ExTrapezoid;
struct ExColormap;
struct ExCursor;
struct ExImage;
struct ExEvent;
struct ExEventAny;
struct ExEventExpose;
struct ExEventNoExpose;
struct ExEventVisibility;
struct ExEventMotion;
struct ExEventButton;
struct ExEventScroll;
struct ExEventKey;
struct ExEventFocus;
struct ExEventCrossing;
struct ExEventConfigure;
struct ExEventProperty;
struct ExEventSelection;
struct ExEventOwnerChange;
struct ExEventProximity;
struct ExEventClient;
struct ExEventDND;
struct ExEventWindmapState;
struct ExEventSetting;
struct ExEventGrabBroken;
struct ExDragContext;
struct ExArg;
struct ExParamSpec;
struct ExSelectionData;
struct ExTargetEntry;
struct ExTargetList;
struct ExTargetPair;
struct ExTooltip;

class ExAny;
class ExApp;
class ExThread;
class ExObject;
class ExRefCnt;
class ExVisual;
class ExWinmap;
class ExScreen;
class ExDevice;
class ExDisplay;
class ExDrawable;
class ExBitmap;
class ExPixmap;
class ExFont;
class ExGC;
class ExInput;
class ExTimer;
class ExWidget;
class ExWindow;
class ExBasic;

class ExAny { };

#ifndef ExColor
typedef unsigned long ExColor;
#endif

#define Ex_False (0)
#define Ex_True (-1) // -1 == ~0 == 0xFFFFFFFF

typedef unsigned long ExAtom;

#define Ex_ATOM_TO_PTR(atom)    (atom)
#define Ex_PTR_TO_ATOM(ptr)     ((ExAtom)(ptr))
#define Ex_MAKE_ATOM(val)       ((ExAtom)Ex_UINT_TO_PTR(val))
#define Ex_NONE                 Ex_MAKE_ATOM(0)

/* special deviceid for core pointer events */
#define Ex_CORE_POINTER         0xFECEDECE // FExCorEDEviCE

#ifdef _WIN32
typedef uint32 ExNativeWindow;
#else // X-Window
typedef void*  ExNativeWindow;
#endif

enum ExByteOrder
{
	Ex_LSB_FIRST,
	Ex_MSB_FIRST
};

enum ExModifierType
{
	Ex_SHIFT_MASK				= 1 << 0,
	Ex_LOCK_MASK				= 1 << 1,
	Ex_CONTROL_MASK				= 1 << 2,
	Ex_MOD1_MASK				= 1 << 3,
	Ex_MOD2_MASK				= 1 << 4,
	Ex_MOD3_MASK				= 1 << 5,
	Ex_MOD4_MASK				= 1 << 6,
	Ex_MOD5_MASK				= 1 << 7,
	Ex_BUTTON1_MASK				= 1 << 8,
	Ex_BUTTON2_MASK				= 1 << 9,
	Ex_BUTTON3_MASK				= 1 << 10,
	Ex_BUTTON4_MASK				= 1 << 11,
	Ex_BUTTON5_MASK				= 1 << 12,
	Ex_RELEASE_MASK				= 1 << 13,
	Ex_MODIFIER_MASK			= 0x3fff
//	Ex_SUPER_MASK				= 1 << 26,
//	Ex_HYPER_MASK				= 1 << 27,
//	Ex_META_MASK				= 1 << 28,
//	Ex_RELEASE_MASK				= 1 << 30,
//	Ex_MODIFIER_MASK			= 0x5c001fff
};

enum ExInputCond
{
	Ex_INPUT_READ				= 1 << 0,
	Ex_INPUT_WRITE				= 1 << 1,
	Ex_INPUT_EXCEPTION			= 1 << 2
};

enum ExStatus
{
	Ex_OK						= 0,
	Ex_ERROR					= -1,
	Ex_ERROR_PARAM				= -2,
	Ex_ERROR_FILE				= -3,
	Ex_ERROR_MEM				= -4
};

enum ExGrabStatus
{
	Ex_GRAB_SUCCESS				= 0,
	Ex_GRAB_ALREADY_GRABBED		= 1,
	Ex_GRAB_INVALID_TIME		= 2,
	Ex_GRAB_NOT_VIEWABLE		= 3,
	Ex_GRAB_FROZEN				= 4
};

#if 1 // deprecated
enum ExSelectionRank
{
	Ex_SELECTION_PRIMARY		= 1,
	Ex_SELECTION_SECONDARY		= 2
};

enum ExPropMode
{
	Ex_PROP_MODE_REPLACE,
	Ex_PROP_MODE_PREPEND,
	Ex_PROP_MODE_APPEND
};

enum ExInputSource
{
	Ex_SOURCE_MOUSE,
	Ex_SOURCE_PEN,
	Ex_SOURCE_ERASER,
	Ex_SOURCE_CURSOR
};

enum ExInputMode
{
	Ex_MODE_DISABLED,
	Ex_MODE_SCREEN,
	Ex_MODE_WINDOW
};

enum ExAxisUse
{
	Ex_AXIS_IGNORE,
	Ex_AXIS_X,
	Ex_AXIS_Y,
	Ex_AXIS_PRESSURE,
	Ex_AXIS_XTILT,
	Ex_AXIS_YTILT,
	Ex_AXIS_LAST
};

enum ExTarget
{
	Ex_TARGET_BITMAP			= 5,
	Ex_TARGET_COLORMAP			= 7,
	Ex_TARGET_DRAWABLE			= 17,
	Ex_TARGET_PIXMAP			= 20,
	Ex_TARGET_STRING			= 31
};

enum ExSelectionType
{
	Ex_SELECTION_TYPE_ATOM		= 4,
	Ex_SELECTION_TYPE_BITMAP	= 5,
	Ex_SELECTION_TYPE_COLORMAP	= 7,
	Ex_SELECTION_TYPE_DRAWABLE	= 17,
	Ex_SELECTION_TYPE_INTEGER	= 19,
	Ex_SELECTION_TYPE_PIXMAP	= 20,
	Ex_SELECTION_TYPE_WINDOW	= 33,
	Ex_SELECTION_TYPE_STRING	= 31
};

enum ExExtensionMode
{
	Ex_EXTENSION_EVENTS_NONE,
	Ex_EXTENSION_EVENTS_ALL,
	Ex_EXTENSION_EVENTS_CURSOR
};

enum ExIMStyle /*< flags >*/
{
	Ex_IM_PREEDIT_AREA			= 0x0001,
	Ex_IM_PREEDIT_CALLBACKS		= 0x0002,
	Ex_IM_PREEDIT_POSITION		= 0x0004,
	Ex_IM_PREEDIT_NOTHING		= 0x0008,
	Ex_IM_PREEDIT_NONE			= 0x0010,
	Ex_IM_PREEDIT_MASK			= 0x001f,
	Ex_IM_STATUS_AREA			= 0x0100,
	Ex_IM_STATUS_CALLBACKS		= 0x0200,
	Ex_IM_STATUS_NOTHING		= 0x0400,
	Ex_IM_STATUS_NONE			= 0x0800,
	Ex_IM_STATUS_MASK			= 0x0f00
};

enum ExICAttrType
{
	Ex_IC_STYLE					= 1 << 0,
	Ex_IC_CLIENT_WINDOW			= 1 << 1,
	Ex_IC_FOCUS_WINDOW			= 1 << 2,
	Ex_IC_FILTER_EVENTS			= 1 << 3,
	Ex_IC_SPOT_LOCATION			= 1 << 4,
	Ex_IC_LINE_SPACING			= 1 << 5,
	Ex_IC_CURSOR				= 1 << 6,
	Ex_IC_PREEDIT_FONTSET		= 1 << 10,
	Ex_IC_PREEDIT_AREA			= 1 << 11,
	Ex_IC_PREEDIT_AREA_NEEDED	= 1 << 12,
	Ex_IC_PREEDIT_FOREGROUND	= 1 << 13,
	Ex_IC_PREEDIT_BACKGROUND	= 1 << 14,
	Ex_IC_PREEDIT_PIXMAP		= 1 << 15,
	Ex_IC_PREEDIT_COLORMAP		= 1 << 16,
	Ex_IC_STATUS_FONTSET		= 1 << 21,
	Ex_IC_STATUS_AREA			= 1 << 22,
	Ex_IC_STATUS_AREA_NEEDED	= 1 << 23,
	Ex_IC_STATUS_FOREGROUND		= 1 << 24,
	Ex_IC_STATUS_BACKGROUND		= 1 << 25,
	Ex_IC_STATUS_PIXMAP			= 1 << 26,
	Ex_IC_STATUS_COLORMAP		= 1 << 27,
	Ex_IC_ALL_REQ				= Ex_IC_STYLE | Ex_IC_CLIENT_WINDOW,
	Ex_IC_PREEDIT_AREA_REQ		= Ex_IC_PREEDIT_AREA | Ex_IC_PREEDIT_FONTSET,
	Ex_IC_PREEDIT_POSITION_REQ	= Ex_IC_PREEDIT_AREA | Ex_IC_SPOT_LOCATION | Ex_IC_PREEDIT_FONTSET,
	Ex_IC_STATUS_AREA_REQ		= Ex_IC_STATUS_AREA | Ex_IC_STATUS_FONTSET
};

enum ExColorContextMode
{
	Ex_CC_MODE_UNDEFINED,
	Ex_CC_MODE_BW,
	Ex_CC_MODE_STD_CMAP,
	Ex_CC_MODE_TRUE,
	Ex_CC_MODE_MY_GRAY,
	Ex_CC_MODE_PALETTE
};
#endif // deprecated

/////////////////////////////////////////////////////////////////////////////
// toolkit constants

enum ExAnchorType
{
	Ex_ANCHOR_CENTER,
	Ex_ANCHOR_NORTH,
	Ex_ANCHOR_NORTH_WEST,
	Ex_ANCHOR_NORTH_EAST,
	Ex_ANCHOR_SOUTH,
	Ex_ANCHOR_SOUTH_WEST,
	Ex_ANCHOR_SOUTH_EAST,
	Ex_ANCHOR_WEST,
	Ex_ANCHOR_EAST,
	Ex_ANCHOR_N			= Ex_ANCHOR_NORTH,
	Ex_ANCHOR_NW		= Ex_ANCHOR_NORTH_WEST,
	Ex_ANCHOR_NE		= Ex_ANCHOR_NORTH_EAST,
	Ex_ANCHOR_S			= Ex_ANCHOR_SOUTH,
	Ex_ANCHOR_SW		= Ex_ANCHOR_SOUTH_WEST,
	Ex_ANCHOR_SE		= Ex_ANCHOR_SOUTH_EAST,
	Ex_ANCHOR_W			= Ex_ANCHOR_WEST,
	Ex_ANCHOR_E			= Ex_ANCHOR_EAST
};

enum ExArgFlags
{
	Ex_ARG_READABLE		= 1 << 0,
	Ex_ARG_WRITABLE		= 1 << 1,
	Ex_ARG_CONSTRUCT	= 1 << 2,
	Ex_ARG_CONS_ONLY	= 1 << 3,
	Ex_ARG_CHILD_ARG	= 1 << 4,
	Ex_ARG_MASK			= 0x1f,
	Ex_ARG_READWRITE	= Ex_ARG_READABLE | Ex_ARG_WRITABLE
};

enum ExArrowPlacement
{
	Ex_ARROWS_BOTH,
	Ex_ARROWS_START,
	Ex_ARROWS_END
};

enum ExArrowType
{
	Ex_ARROW_UP,
	Ex_ARROW_DOWN,
	Ex_ARROW_LEFT,
	Ex_ARROW_RIGHT
};

enum ExAttachOption
{
	Ex_EXPAND		= 1 << 0,
	Ex_SHRINK		= 1 << 1,
	Ex_FILL			= 1 << 2
};

enum ExButtonBoxStyle
{
	Ex_BUTTONBOX_DEFAULT_STYLE,
	Ex_BUTTONBOX_SPREAD,
	Ex_BUTTONBOX_EDGE,
	Ex_BUTTONBOX_START,
	Ex_BUTTONBOX_END
};

//enum ExCallbackType
//{
//	Ex_CB_DESTROYED,
//	Ex_CB_UNREALIZED,
//	Ex_CB_REALIZED,
//	Ex_CB_ACTIVATE,
//	Ex_CB_GRAB_FOCUS,
//	Ex_CB_SHOW,
//	Ex_CB_HIDE,
//	Ex_CB_PARENT_SET,
//	Ex_CB_EVENT_AFTER,
//	Ex_CB_EVENT_FILTER,
//};

enum ExCurveType
{
	Ex_CURVE_TYPE_LINEAR,	/* linear interpolation */
	Ex_CURVE_TYPE_SPLINE,	/* spline interpolation */
	Ex_CURVE_TYPE_FREE		/* free form curve */
};

enum ExDeleteType
{
	Ex_DELETE_CHARS,
	Ex_DELETE_WORD_ENDS,
	Ex_DELETE_WORDS,
	Ex_DELETE_DISPLAY_LINES,
	Ex_DELETE_DISPLAY_LINE_ENDS,
	Ex_DELETE_PARAGRAPH_ENDS,
	Ex_DELETE_PARAGRAPHS,
	Ex_DELETE_WHITESPACE
};

enum ExDirectionType
{
	Ex_DIR_TAB_FORWARD,
	Ex_DIR_TAB_BACKWARD,
	Ex_DIR_UP,
	Ex_DIR_DOWN,
	Ex_DIR_LEFT,
	Ex_DIR_RIGHT
};

enum ExExpanderStyle
{
	Ex_EXPANDER_COLLAPSED,
	Ex_EXPANDER_SEMI_COLLAPSED,
	Ex_EXPANDER_SEMI_EXPANDED,
	Ex_EXPANDER_EXPANDED
};

enum ExIconSize
{
	Ex_ICON_SIZE_INVALID,
	Ex_ICON_SIZE_MENU,
	Ex_ICON_SIZE_SMALL_TOOLBAR,
	Ex_ICON_SIZE_LARGE_TOOLBAR,
	Ex_ICON_SIZE_BUTTON,
	Ex_ICON_SIZE_DND,
	Ex_ICON_SIZE_DIALOG
};

enum ExSensitivityType
{
	Ex_SENSITIVITY_AUTO,
	Ex_SENSITIVITY_ON,
	Ex_SENSITIVITY_OFF
};

enum ExJustification
{
	Ex_JUSTIFY_LEFT,
	Ex_JUSTIFY_RIGHT,
	Ex_JUSTIFY_CENTER,
	Ex_JUSTIFY_FILL
};

enum ExMatchType
{
	Ex_MATCH_ALL,			/* "*A?A*" */
	Ex_MATCH_ALL_TAIL,		/* "*A?AA" */
	Ex_MATCH_HEAD,			/* "AAAA*" */
	Ex_MATCH_TAIL,			/* "*AAAA" */
	Ex_MATCH_EXACT,			/* "AAAAA" */
	Ex_MATCH_LAST
};

enum ExMenuDirectionType
{
	Ex_MENU_DIR_PARENT,
	Ex_MENU_DIR_CHILD,
	Ex_MENU_DIR_NEXT,
	Ex_MENU_DIR_PREV
};

enum ExMenuFactoryType
{
	Ex_MENU_FACTORY_MENU,
	Ex_MENU_FACTORY_MENU_BAR,
	Ex_MENU_FACTORY_OPTION_MENU
};

enum ExMetricType
{
	Ex_PIXELS,
	Ex_INCHES,
	Ex_CENTIMETERS
};

enum ExMovementStep
{
	Ex_MOVEMENT_LOGICAL_POSITIONS,
	Ex_MOVEMENT_VISUAL_POSITIONS,
	Ex_MOVEMENT_WORDS,
	Ex_MOVEMENT_DISPLAY_LINES,
	Ex_MOVEMENT_DISPLAY_LINE_ENDS,
	Ex_MOVEMENT_PARAGRAPHS,
	Ex_MOVEMENT_PARAGRAPH_ENDS,
	Ex_MOVEMENT_PAGES,
	Ex_MOVEMENT_BUFFER_ENDS,
	Ex_MOVEMENT_HORIZONTAL_PAGES
};

enum ExObjectFlags
{
	Ex_IN_DESTRUCTION	= 1 << 0,
//	Ex_FLOATING			= 1 << 1,
//	Ex_RESERVED_2		= 1 << 2,
//	Ex_RESERVED_3		= 1 << 3,
};

enum ExScrollStep
{
	Ex_SCROLL_STEPS,
	Ex_SCROLL_PAGES,
	Ex_SCROLL_ENDS,
	Ex_SCROLL_HORIZONTAL_STEPS,
	Ex_SCROLL_HORIZONTAL_PAGES,
	Ex_SCROLL_HORIZONTAL_ENDS
};

enum ExOrientation
{
	Ex_ORIENTATION_HORIZONTAL,
	Ex_ORIENTATION_VERTICAL
};

enum ExCornerType
{
	Ex_CORNER_TOP_LEFT,
	Ex_CORNER_BOTTOM_LEFT,
	Ex_CORNER_TOP_RIGHT,
	Ex_CORNER_BOTTOM_RIGHT
};

enum ExPackType
{
	Ex_PACK_START,
	Ex_PACK_END
};

enum ExPathPriorityType
{
	Ex_PATH_PRIO_LOWEST			= 0,
	Ex_PATH_PRIO_GTK			= 4,
	Ex_PATH_PRIO_APPLICATION	= 8,
	Ex_PATH_PRIO_RC				= 12,
	Ex_PATH_PRIO_HIGHEST		= 15,
	Ex_PATH_PRIO_MASK			= 0x0f
};

enum ExPathType
{
	Ex_PATH_WIDGET,
	Ex_PATH_WIDGET_CLASS,
	Ex_PATH_CLASS
};

enum ExPolicyType
{
	Ex_POLICY_ALWAYS,
	Ex_POLICY_AUTOMATIC,
	Ex_POLICY_NEVER
};

enum ExPositionType
{
	Ex_POS_LEFT,
	Ex_POS_RIGHT,
	Ex_POS_TOP,
	Ex_POS_BOTTOM
};

enum ExPreviewType
{
	Ex_PREVIEW_COLOR,
	Ex_PREVIEW_GRAYSCALE
};

enum ExReliefStyle
{
	Ex_RELIEF_NORMAL,
	Ex_RELIEF_HALF,
	Ex_RELIEF_NONE
};

enum ExResizeMode
{
	Ex_RESIZE_PARENT,		/* Pass resize request to the parent */
	Ex_RESIZE_QUEUE,		/* Queue resizes on this widget */
	Ex_RESIZE_IMMEDIATE		/* Perform the resizes now */
};

/* signal run types */
enum ExSignalRunType /*< flags >*/
{
	Ex_RUN_FIRST		= 1 << 0,
	Ex_RUN_LAST			= 1 << 1,
	Ex_RUN_BOTH			= (Ex_RUN_FIRST | Ex_RUN_LAST),
	Ex_RUN_NO_RECURSE	= 1 << 2,
	Ex_RUN_ACTION		= 1 << 3,
	Ex_RUN_NO_HOOKS		= 1 << 4
};

enum ExScrollType
{
	Ex_SCROLL_NONE,
	Ex_SCROLL_JUMP,
	Ex_SCROLL_STEP_BACKWARD,
	Ex_SCROLL_STEP_FORWARD,
	Ex_SCROLL_PAGE_BACKWARD,
	Ex_SCROLL_PAGE_FORWARD,
	Ex_SCROLL_STEP_UP,
	Ex_SCROLL_STEP_DOWN,
	Ex_SCROLL_PAGE_UP,
	Ex_SCROLL_PAGE_DOWN,
	Ex_SCROLL_STEP_LEFT,
	Ex_SCROLL_STEP_RIGHT,
	Ex_SCROLL_PAGE_LEFT,
	Ex_SCROLL_PAGE_RIGHT,
	Ex_SCROLL_START,
	Ex_SCROLL_END
};

enum ExSelectionMode
{
	Ex_SELECTION_SINGLE,
	Ex_SELECTION_BROWSE,
	Ex_SELECTION_MULTIPLE,
	Ex_SELECTION_EXTENDED = Ex_SELECTION_MULTIPLE // deprecated
};

enum ExShadowType
{
	Ex_SHADOW_NONE,
	Ex_SHADOW_IN,
	Ex_SHADOW_OUT,
	Ex_SHADOW_ETCHED_IN,
	Ex_SHADOW_ETCHED_OUT
};

enum ExSubmenuDirection
{
	Ex_DIRECTION_LEFT,
	Ex_DIRECTION_RIGHT
};

enum ExSubmenuPlacement
{
	Ex_TOP_BOTTOM,
	Ex_LEFT_RIGHT
};

enum ExToolbarStyle
{
	Ex_TOOLBAR_ICONS,
	Ex_TOOLBAR_TEXT,
	Ex_TOOLBAR_BOTH,
	Ex_TOOLBAR_BOTH_HORIZ
};

enum ExTroughType
{
	Ex_TROUGH_NONE,
	Ex_TROUGH_START,
	Ex_TROUGH_END,
	Ex_TROUGH_JUMP
};

enum ExUpdateType
{
	Ex_UPDATE_CONTINUOUS,
	Ex_UPDATE_DISCONTINUOUS,
	Ex_UPDATE_DELAYED
};

enum ExVisibility
{
	Ex_VISIBILITY_NONE,
	Ex_VISIBILITY_PARTIAL,
	Ex_VISIBILITY_FULL
};

enum ExWindowPos
{
	Ex_WIN_POS_NONE,
	Ex_WIN_POS_CENTER,
	Ex_WIN_POS_MOUSE,
	Ex_WIN_POS_CENTER_ALWAYS
};

enum ExWinType
{
	Ex_WIN_TOPLEVEL,
	Ex_WIN_DIALOG,
	Ex_WIN_POPUP
};

enum ExWrapMode
{
	Ex_WRAP_NONE,
	Ex_WRAP_CHAR,
	Ex_WRAP_WORD,
	Ex_WRAP_WORD_CHAR
};

enum ExSortType
{
	Ex_SORT_ASCENDING,
	Ex_SORT_DESCENDING
};

typedef ExIMStyle ExIMPreeditStyle;

typedef ExIMStyle ExIMStatusStyle;

enum ExPackDirection
{
	Ex_PACK_DIRECTION_LTR,
	Ex_PACK_DIRECTION_RTL,
	Ex_PACK_DIRECTION_TTB,
	Ex_PACK_DIRECTION_BTT
};

enum ExPrintPages
{
	Ex_PRINT_PAGES_ALL,
	Ex_PRINT_PAGES_CURRENT,
	Ex_PRINT_PAGES_RANGES
};

enum ExPageSet
{
	Ex_PAGE_SET_ALL,
	Ex_PAGE_SET_EVEN,
	Ex_PAGE_SET_ODD
};

enum ExNumberUpLayout
{
	Ex_NUMBER_UP_LAYOUT_LEFT_TO_RIGHT_TOP_TO_BOTTOM, /*< nick=lrtb >*/
	Ex_NUMBER_UP_LAYOUT_LEFT_TO_RIGHT_BOTTOM_TO_TOP, /*< nick=lrbt >*/
	Ex_NUMBER_UP_LAYOUT_RIGHT_TO_LEFT_TOP_TO_BOTTOM, /*< nick=rltb >*/
	Ex_NUMBER_UP_LAYOUT_RIGHT_TO_LEFT_BOTTOM_TO_TOP, /*< nick=rlbt >*/
	Ex_NUMBER_UP_LAYOUT_TOP_TO_BOTTOM_LEFT_TO_RIGHT, /*< nick=tblr >*/
	Ex_NUMBER_UP_LAYOUT_TOP_TO_BOTTOM_RIGHT_TO_LEFT, /*< nick=tbrl >*/
	Ex_NUMBER_UP_LAYOUT_BOTTOM_TO_TOP_LEFT_TO_RIGHT, /*< nick=btlr >*/
	Ex_NUMBER_UP_LAYOUT_BOTTOM_TO_TOP_RIGHT_TO_LEFT  /*< nick=btrl >*/
};

enum ExPageOrientation
{
	Ex_PAGE_ORIENTATION_PORTRAIT,
	Ex_PAGE_ORIENTATION_LANDSCAPE,
	Ex_PAGE_ORIENTATION_REVERSE_PORTRAIT,
	Ex_PAGE_ORIENTATION_REVERSE_LANDSCAPE
};

enum ExPrintQuality
{
	Ex_PRINT_QUALITY_LOW,
	Ex_PRINT_QUALITY_NORMAL,
	Ex_PRINT_QUALITY_HIGH,
	Ex_PRINT_QUALITY_DRAFT
};

enum ExPrintDuplex
{
	Ex_PRINT_DUPLEX_SIMPLEX,
	Ex_PRINT_DUPLEX_HORIZONTAL,
	Ex_PRINT_DUPLEX_VERTICAL
};

enum ExUnit
{
	Ex_UNIT_PIXEL,
	Ex_UNIT_POINTS,
	Ex_UNIT_INCH,
	Ex_UNIT_MM
};

enum ExTreeViewGridLines
{
	Ex_TREE_VIEW_GRID_LINES_NONE,
	Ex_TREE_VIEW_GRID_LINES_HORIZONTAL,
	Ex_TREE_VIEW_GRID_LINES_VERTICAL,
	Ex_TREE_VIEW_GRID_LINES_BOTH
};

enum ExDragResult
{
	Ex_DRAG_RESULT_SUCCESS,
	Ex_DRAG_RESULT_NO_TARGET,
	Ex_DRAG_RESULT_USER_CANCELLED,
	Ex_DRAG_RESULT_TIMEOUT_EXPIRED,
	Ex_DRAG_RESULT_GRAB_BROKEN,
	Ex_DRAG_RESULT_ERROR
};

/////////////////////////////////////////////////////////////////////////////
// Event Types

#if 0
#define Ex_PRIORITY_EVENTS      (Ex_PRIORITY_DEFAULT)
#define Ex_PRIORITY_REDRAW      (Ex_PRIORITY_HIGH_IDLE + 20)
#endif

enum ExFilterReturn
{
	Ex_FILTER_CONTINUE,
	Ex_FILTER_TRANSLATE,
	Ex_FILTER_REMOVE
};

enum ExEventType
{
	Ex_NOTHING					= -1,
	Ex_DELETE					= 0,
	Ex_DESTROY					= 1,
	Ex_EXPOSE					= 2,
	Ex_MOTION_NOTIFY			= 3,
	Ex_BUTTON_PRESS				= 4,
	Ex_2BUTTON_PRESS			= 5,
	Ex_3BUTTON_PRESS			= 6,
	Ex_BUTTON_RELEASE			= 7,
	Ex_KEY_PRESS				= 8,
	Ex_KEY_RELEASE				= 9,
	Ex_ENTER_NOTIFY				= 10,
	Ex_LEAVE_NOTIFY				= 11,
	Ex_FOCUS_CHANGE				= 12,
	Ex_CONFIGURE				= 13,
	Ex_MAP						= 14,
	Ex_UNMAP					= 15,
	Ex_PROPERTY_NOTIFY			= 16,
	Ex_SELECTION_CLEAR			= 17,
	Ex_SELECTION_REQUEST		= 18,
	Ex_SELECTION_NOTIFY			= 19,
	Ex_PROXIMITY_IN				= 20,
	Ex_PROXIMITY_OUT			= 21,
	Ex_DRAG_ENTER				= 22,
	Ex_DRAG_LEAVE				= 23,
	Ex_DRAG_MOTION				= 24,
	Ex_DRAG_STATUS				= 25,
	Ex_DROP_START				= 26,
	Ex_DROP_FINISHED			= 27,
	Ex_CLIENT_EVENT				= 28,
	Ex_VISIBILITY_NOTIFY		= 29,
	Ex_NO_EXPOSE				= 30,
	Ex_SCROLL					= 31,
	Ex_WINMAP_STATE				= 32,
	Ex_SETTING					= 33,
	Ex_OWNER_CHANGE				= 34,
	Ex_GRAB_BROKEN				= 35,
	Ex_DAMAGE					= 36
};

enum ExEventMask
{
	Ex_EXPOSURE_MASK			= 1 << 1,
	Ex_POINTER_MOTION_MASK		= 1 << 2,
	Ex_POINTER_MOTION_HINT_MASK	= 1 << 3,
	Ex_BUTTON_MOTION_MASK		= 1 << 4,
	Ex_BUTTON1_MOTION_MASK		= 1 << 5,
	Ex_BUTTON2_MOTION_MASK		= 1 << 6,
	Ex_BUTTON3_MOTION_MASK		= 1 << 7,
	Ex_BUTTON_PRESS_MASK		= 1 << 8,
	Ex_BUTTON_RELEASE_MASK		= 1 << 9,
	Ex_KEY_PRESS_MASK			= 1 << 10,
	Ex_KEY_RELEASE_MASK			= 1 << 11,
	Ex_ENTER_NOTIFY_MASK		= 1 << 12,
	Ex_LEAVE_NOTIFY_MASK		= 1 << 13,
	Ex_FOCUS_CHANGE_MASK		= 1 << 14,
	Ex_STRUCTURE_MASK			= 1 << 15,
	Ex_PROPERTY_CHANGE_MASK		= 1 << 16,
	Ex_VISUAL_NOTIFY_MASK		= 1 << 17,
	Ex_PROXIMITY_IN_MASK		= 1 << 18,
	Ex_PROXIMITY_OUT_MASK		= 1 << 19,
	Ex_SUBSTRUCTURE_MASK		= 1 << 20,
	Ex_SCROLL_MASK				= 1 << 21,
	Ex_ALL_EVENTS_MASK			= 0x3FFFFE
};

enum ExVisualState
{
	Ex_VISUAL_UNOBSCURED,
	Ex_VISUAL_PARTIAL,
	Ex_VISUAL_FULLY_OBSCURED
};

enum ExScrollDirection
{
	Ex_SCROLL_UP,
	Ex_SCROLL_DOWN,
	Ex_SCROLL_LEFT,
	Ex_SCROLL_RIGHT
};

enum ExNotifyType
{
	Ex_NOTIFY_ANCESTOR			= 0,
	Ex_NOTIFY_VIRTUAL			= 1,
	Ex_NOTIFY_INFERIOR			= 2,
	Ex_NOTIFY_NONLINEAR			= 3,
	Ex_NOTIFY_NONLINEAR_VIRTUAL	= 4,
	Ex_NOTIFY_UNKNOWN			= 5
};

enum ExCrossingMode
{
	Ex_CROSSING_NORMAL,
	Ex_CROSSING_GRAB,
	Ex_CROSSING_UNGRAB,
	Ex_CROSSING_Ex_GRAB,
	Ex_CROSSING_Ex_UNGRAB,
	Ex_CROSSING_STATE_CHANGED
};

enum ExPropertyState
{
	Ex_PROPERTY_NEW_VALUE,
	Ex_PROPERTY_DELETE
};

enum ExWinmapState
{
	Ex_WINMAP_STATE_WITHDRAWN	= 1 << 0,
	Ex_WINMAP_STATE_ICONIFIED	= 1 << 1,
	Ex_WINMAP_STATE_MAXIMIZED	= 1 << 2,
	Ex_WINMAP_STATE_STICKY		= 1 << 3,
	Ex_WINMAP_STATE_FULLSCREEN	= 1 << 4,
	Ex_WINMAP_STATE_ABOVE		= 1 << 5,
	Ex_WINMAP_STATE_BELOW		= 1 << 6
};

enum ExSettingAction
{
	Ex_SETTING_ACTION_NEW,
	Ex_SETTING_ACTION_CHANGED,
	Ex_SETTING_ACTION_DELETED
};

enum ExOwnerChange
{
	Ex_OWNER_CHANGE_NEW_OWNER,
	Ex_OWNER_CHANGE_DESTROY,
	Ex_OWNER_CHANGE_CLOSE
};

struct ExEventAny
{
	ExEventType type;
	ExWinmap* winmap;
	int8 send_event;
};

struct ExEventExpose
{
	ExEventType type;
	ExWinmap* winmap;
	int8 send_event;
//	FgArea area;
//	ExRegion* tile;
	ExArea area();
	ExRegion* region;
	int count; /* If non-zero, how many more events follow. */
};

struct ExEventNoExpose
{
	ExEventType type;
	ExWinmap* winmap;
	int8 send_event;
};

struct ExEventVisibility
{
	ExEventType type;
	ExWinmap* winmap;
	int8 send_event;
	ExVisualState state;
};

struct ExEventMotion
{
	ExEventType type;
	ExWinmap* winmap;
	int8 send_event;
	uint32 time;
	double x;
	double y;
//	double pressure;
//	double xtilt;
//	double ytilt;
	double* axes;
	uint state;
	int16 is_hint;
//	ExInputSource source;
//	uint32 deviceid;
	ExDevice* device;
	double x_root, y_root;
};

struct ExEventButton
{
	ExEventType type;
	ExWinmap* winmap;
	int8 send_event;
	uint32 time;
	double x;
	double y;
//	double pressure;
//	double xtilt;
//	double ytilt;
	double* axes;
	uint state;
	uint button;
//	ExInputSource source;
//	uint32 deviceid;
	ExDevice* device;
	double x_root, y_root;
};

struct ExEventScroll
{
	ExEventType type;
	ExWinmap* winmap;
	int8 send_event;
	uint32 time;
	double x;
	double y;
	uint state;
	ExScrollDirection direction;
	ExDevice* device;
	double x_root, y_root;
};

struct ExEventKey
{
	ExEventType type;
	ExWinmap* winmap;
	int8 send_event;
	uint32 time;
	uint state;
	uint keyval;
	int length;
	char* string;
	uint16 hardware_keycode;
	uint8 group;
	uint is_modifier : 1;
};

struct ExEventFocus
{
	ExEventType type;
	ExWinmap* winmap;
	int8 send_event;
	int16 in;
};

struct ExEventCrossing
{
	ExEventType type;
	ExWinmap* winmap;
	int8 send_event;
	ExWinmap* subwindow;
	uint32 time;
	double x;
	double y;
	double x_root;
	double y_root;
	ExCrossingMode mode;
	ExNotifyType detail;
	Bool focus;
	uint state;
};

struct ExEventConfigure
{
	ExEventType type;
	ExWinmap* winmap;
	int8 send_event;
	int x, y;
	int width;
	int height;
};

struct ExEventProperty
{
	ExEventType type;
	ExWinmap* winmap;
	int8 send_event;
	ExAtom atom;
	uint32 time;
	uint state;
};

struct ExEventSelection
{
	ExEventType type;
	ExWinmap* winmap;
	int8 send_event;
	ExAtom selection;
	ExAtom target;
	ExAtom property;
	uint32 time;
//	uint32 requestor;
	ExNativeWindow requestor;
};

struct ExEventOwnerChange
{
	ExEventType type;
	ExWinmap* winmap;
	int8 send_event;
	ExNativeWindow owner;
	ExOwnerChange reason;
	ExAtom selection;
	uint32 time;
	uint32 selection_time;
};

struct ExEventProximity
{
	ExEventType type;
	ExWinmap* winmap;
	int8 send_event;
	uint32 time;
	ExDevice* device;
//	ExInputSource source;
//	uint32 deviceid;
};

struct ExEventClient
{
	ExEventType type;
	ExWinmap* winmap;
	int8 send_event;
	ExAtom message_type;
	ushort data_format;
	union {
		char b[20];
		short s[10];
		long l[5];
	} data;
};

struct ExEventDND
{
	ExEventType type;
	ExWinmap* winmap;
	int8 send_event;
	ExDragContext* context;
	uint32 time;
	short x_root, y_root;
};

struct ExEventWindmapState
{
	ExEventType type;
	ExWinmap* winmap;
	int8 send_event;
	ExWinmapState changed_mask;
	ExWinmapState new_window_state;
};

struct ExEventSetting
{
	ExEventType type;
	ExWinmap* winmap;
	int8 send_event;
	ExSettingAction action;
	char* name;
};

struct ExEventGrabBroken
{
	ExEventType type;
	ExWinmap* winmap;
	int8 send_event;
	Bool keyboard;
	Bool implicit;
	ExWinmap* grab_window;
};

union ExEventData
{
	ExEventType			type;
	ExEventAny			any;
	ExEventExpose		expose;
	ExEventNoExpose		no_expose;
	ExEventVisibility	visibility;
	ExEventMotion		motion;
	ExEventButton		button;
	ExEventScroll		scroll;
	ExEventKey			key;
	ExEventCrossing		crossing;
	ExEventFocus		focus_change;
	ExEventConfigure	configure;
	ExEventProperty		property;
	ExEventSelection	selection;
	ExEventOwnerChange	owner_change;
	ExEventProximity	proximity;
	ExEventClient		client;
	ExEventDND			dnd;
	ExEventWindmapState	window_state;
	ExEventSetting		setting;
	ExEventGrabBroken	grab_broken;
};

/////////////////////////////////////////////////////////////////////////////
// Widget constants definition

/*
	Widget class flags

	Ex_RECTANGULAR
		If failed, is opaque
	Ex_CONTAINER
		Children should be drawn within
	Ex_DISJOINT
		Menus/Windows (co-ords irrelevant)
	Ex_HAS_DC
		TBD...
	Ex_BASIC
		Indicates widget is ExBasic or subclass
	Ex_FORCE_SYNC
		Indicates widgets must be sized (extented)
		If the Ex_WidgetResize flag is set during a set resource regardless of the widgets realized state.
*/
enum ExWidgetClassFlags
{
	Ex_RECTANGULAR		= 1 << 0,
	Ex_CONTAINER		= 1 << 1,
	Ex_DISJOINT			= 1 << 2,
	Ex_HAS_DC			= 1 << 3,
	Ex_BASIC			= 1 << 4,
	Ex_FORCE_SYNC		= 1 << 5,
};

/*
	Widget extended flags

	Ex_ConsumeEvents
		Consume any event encountered, whether or not an action was performed as a result of that event.
	Ex_InternalHelp
		Display help information for the widget in a balloon, not in the Helpviewer.
	Ex_DamageParent
		If the widget is damaged for any reason, damage its parent instead. (read only)
	Ex_SkipLayout
		Skip this widget when performing a layout.
*/
enum ExWidgetExFlags
{
	Ex_ConsumeEvents	= 1 << 0,
	Ex_InternalHelp		= 1 << 1,
	Ex_DelayAnchoring	= 1 << 2,
	Ex_SkipLayout		= 1 << 3,
	Ex_PtrEntered		= 1 << 4,	// event
	Ex_ButPressed		= 1 << 5,	// event
	Ex_GotFocused		= 1 << 6,	// event
	Ex_ResetExtent		= 1 << 8,	// R/O invalid extent
	Ex_ResetRegion		= 1 << 9,	// R/O invalid region
	Ex_DamageParent		= 1 << 15,	// R/O	TBD
	Ex_NotifyRegion		= 1 << 16,	// R/O	TBD
	Ex_ResizeExpose		= 1 << 17,	// R/O	TBD
	Ex_ResizeDelay		= 1 << 18,	// R/O	TBD
	Ex_TimerPending		= 1 << 19,	// R/O	TBD
	Ex_UserPrefValid	= 1 << 20,	// R/O	TBD
	Ex_WidgetPrefValid	= 1 << 21,	// R/O	TBD
	Ex_ResizeDamaged	= 1 << 22,	// R/O	TBD
	Ex_DamageMerged		= 1 << 23,	// R/O	TBD
	Ex_Reparenting		= 1 << 24,	// R/O	TBD
	Ex_OpaqueValid		= 1 << 25,	// R/O	TBD
	Ex_CanvasValid		= 1 << 26,	// R/O	TBD
	Ex_Doomed			= 1 << 27,	// R/O	TBD
	Ex_WinRequest		= 1 << 28,	// R/O	TBD
	Ex_ParentHasDC		= 1 << 29,	// R/O	TBD
	Ex_DrawSkipChildren	= 1 << 30,	// R/O	TBD
	Ex_DamageOnFocus	= 1 << 31,	// R/O	TBD
	Ex_EFlagsMaskRO		= 0xfffffff0
};

/*
	Widget flags
		Common flags used by all widgets. Except for those indicated as read-only, these flags are all read/write.
		When setting a flag, the first argument(nMasks) is a "bit mask" indicating which elements of the bit field should be used.
		The second argument(nFlags) to SetFlags() is a bit field specifying the "value" of the bits to be set.

	Ex_AllButtons
		Any pointer button can activate the widget. Default is the left button only.
	Ex_AutoHighlight
		Highlight and give focus to the widget when the cursor enters its extent, and unhighlight and remove focus when the cursor leaves.
	Ex_Blocked
		Prevent the widget and all its non-window-class children from interacting with WINCE events.
	Ex_CallbacksActive
		If certain widgets have this bit set, and your application sets their resources, the relevant callbacks are invoked.
	Ex_Clear (read-only)
		The widget's brothers-in-front don't intersect with its extent.
	Ex_ClipHighlight
		Clip the corners of the highlighting rectangle.
	Ex_Damaged (read-only)
		The widget requires repair.
	Ex_DamageFamily (read-only)
		The widget and all its children need to be repaired.
	Ex_DelayRealize
		Prevent the widget from becoming realized unless it's explicitly realized with Realize().
	Ex_Destroyed (read-only)
		The widget has been marked for destruction.
	Ex_FocusRender
		Render a focus indicator when the widget when it gets focus.
	Ex_GetsFocus
		Allow the widget to be granted focus. The widget needs to have this bit set if it's to receive key events.
	Ex_Ghost
		Dim the widget. Setting this flag doesn't affect the widget's behavior, just its appearance.
	Ex_Highlighted
		Allow the widget to be highlighted.
	Ex_InFlux (read-only)
		A call to ExContainerHold() has been made on the widget.
	Ex_Menuable
		Respond to clicks on the pointer's right button.
	Ex_MenuButton
		The widget is a menu item.
	Ex_Obscured (read-only)
		The widget is completely covered by one other widget, or it's completely outside its parent container's canvas.
	Ex_Opaque (read-only:TBD)
		This widget obscures everything directly behind it (i.e. it isn't transparent)
	Ex_ProCreated (read-only)
		The widget was created by another widget (as opposed to an application), such as the ExList and ExText created by a ExComboBox.
	Ex_Realized (read-only)
		The widget is realized.
	Ex_Realizing (read-only)
		The widget is in the process of being realized.
	Ex_Region
		Force the widget to have a region.
	Ex_Selectable
		You can select (press, release, repeat, activate) the widget. Widgets usually provide visual feedback when selected.
	Ex_SelectNoRedraw
		The widget doesn't change its appearance when set or unset. This is meaningful only when the widget is selectable.
	Ex_Set
		The widget is in a "set" state. Generally, this indicates that the widget has been selected.
	Ex_Toggle
		Pressing the pointer button on this widget causes it to toggle between being set and unset.
	Ex_WidgetRebuild (read-only)
		The widget will be rebuilt (rerealized) when the widget engine is finished applying resource changes.
	Ex_WidgetResize (read-only)
		The widget will be resized when the widget engine is finished applying resource changes.
	Ex_NoRedrawSet
		TBD...
	Ex_FreeMemory
		TBD...
*/
enum ExWidgetFlags
{
	Ex_Destroyed		= 1 << 0,	// RO
	Ex_Realized			= 1 << 1,	// RO
	Ex_Realizing		= 1 << 2,	// RO
	Ex_DelayRealize		= 1 << 3,	// RW
	Ex_EtchHighlight	= 1 << 4,	// RW
	Ex_ClipHighlight	= 1 << 5,	// RW
	Ex_AutoHighlight	= 1 << 6,	// RW
	Ex_Highlighted		= 1 << 7,	// RW
	Ex_FocusRender		= 1 << 8,	// RW
	Ex_GetsFocus		= 1 << 9,	// RW
	Ex_Menuable			= 1 << 10,	// RW
	Ex_MenuButton		= 1 << 11,	// RW
	Ex_AllButtons		= 1 << 12,	// RW
	Ex_Selectable		= 1 << 13,	// RW
	Ex_SelectNoRedraw	= 1 << 14,	// RW
	Ex_CallbacksActive	= 1 << 15,	// RW
	Ex_Blocked			= 1 << 16,	// RW
	Ex_Ghost			= 1 << 17,	// RW
	Ex_Set				= 1 << 18,	// RW
	Ex_Toggle			= 1 << 19,	// RW
	Ex_Region			= 1 << 20,	// RW
	Ex_Obscured			= 1 << 21,	// RO
	Ex_Opaque			= 1 << 22,	// RO
	Ex_Clear			= 1 << 23,	// RO
	Ex_InFlux			= 1 << 24,	// RO
	Ex_Damaged			= 1 << 25,	// RO
	Ex_DamageFamily		= 1 << 26,	// RO
	Ex_WidgetRebuild	= 1 << 27,	// RO
	Ex_WidgetResize		= 1 << 28,	// RO 레이아웃 적용후 사이즈가 변경됨을 표시
	Ex_NoRedrawSet		= 1 << 29,	// RO
	Ex_ProCreated		= 1 << 30,	// RO
	Ex_FreeMemory		= 1 << 31,	// RO
	Ex_FlagsMaskRO		= ( Ex_Destroyed
						  | Ex_Realized
						  | Ex_Realizing
						  | Ex_Obscured
						  | Ex_Opaque // TBD
						  | Ex_Clear
						  | Ex_InFlux
						  | Ex_Damaged
						  | Ex_DamageFamily
						  | Ex_WidgetRebuild
						  | Ex_WidgetResize
						  | Ex_NoRedrawSet
						  | Ex_ProCreated
						  | Ex_FreeMemory )
};

/////////////////////////////////////////////////////////////////////////////
// Event constants definition

/*
	Types of filter return.

	Ex_FilterContinue
		Event not handled, continue processesing
	Ex_FilterTranslate
		Native event translated into a Ex event and
		stored in the "event" structure that was passed in
	Ex_FilterRemove
		Terminate processing, removing event
*/
enum ExFilterRet
{
	Ex_FilterContinue,
	Ex_FilterTranslate,
	Ex_FilterRemove,
};

/*
	Return codes for chained functions (filter, handler, callback, etc.)

The widget's Ex_CbFilter callbacks are invoked if the event type matches the callback's mask.
The callback's return code indicates what's to be done with the event:
	Ex_Consume
		The event is consumed, without being processed by the widget's class methods.
	Ex_Process
		The widget's class methods are allowed to process the event.
	Ex_Ignore
		The event bypasses the widget and all its descendants, as if they didn't exist.

The value returned by a widget's Ex_CbHandler callback indicates what's to be done with the event:
	Ex_Consume
		The event is consumed and no other handler callbacks are invoked as the event
		is passed up to the widget's parent.
	Ex_Continue
		The event is passed up to the widget's parent.
*/
enum ExCallbackRet
{
	Ex_Continue		= 0x00,
	Ex_Consume		= 0x01,	// mask consume (!Ex_Continue)
	Ex_Process		= 0x02,	// mask process the event continuously
	Ex_Ignore		= 0x03,	// (Ex_Consume | Ex_Process) is crash cond.
	Ex_Remove		= 0x04,	// mask remove the callback and continue.
	Ex_End			= 0x05,	// (Ex_Remove | Ex_Consume)
	Ex_Pass			= 0x06,	// (Ex_Remove | Ex_Process)
	Ex_Abort		= 0x07,	// (Ex_Remove | Ex_Ignore)
	Ex_Again		= 0x08,	// mask again
	Ex_Retry		= 0x0a,	// (Ex_Again | Ex_Process)
	Ex_Fault		= 0x0f,	// (Ex_Again | Ex_Abort) is crash cond.
	Ex_Init			= 0x10,	// mask init
	Ex_Move			= 0x20,	// mask move
	Ex_Done			= 0x30,	// (Ex_Init | Ex_Move)
	Ex_Stop			= 0x40,	// mask stop
	Ex_Kill			= 0x80,	// mask kill
	Ex_Halt			= 0xff,	// all stop and exit
};

enum ExContainerFlags
{
	Ex_BlockCuaFocus			= 0x00000001,
	Ex_AutoExtent				= 0x00000002,
	Ex_HotkeyTerminator			= 0x00000004,
	Ex_DisableBalloons			= 0x00000008,
	Ex_EnableCua				= 0x00000010,
	Ex_EnableCuaArrows			= 0x00000020,
	Ex_BalloonPropagate			= 0x00000040,
	Ex_HotkeysFirst				= 0x00000080,
	Ex_ShowTitle				= 0x00000100,
	Ex_EtchTitleArea			= 0x00000200,
	Ex_GradientTitleArea		= 0x00000400,
	Ex_TitleBits				= 0x00000700,
	Ex_SuperConstrainer			= 0x00000800,
	Ex_SuperConstraints			= Ex_SuperConstrainer,
	Ex_CursorInContainer		= 0x00001000,
	Ex_SysinfoValid				= 0x00002000,
	Ex_CanvasInvalid			= 0x00004000,
	Ex_IgnoreConstraints		= 0x00008000,
	Ex_CursorOverride			= 0x00010000,
	Ex_AnchorChildHorizontal	= 0x00020000,
	Ex_AnchorChildVertical		= 0x00040000,
	Ex_SuperRedirector			= 0x00080000,
	Ex_ChildUnrealizing			= 0x00100000,
	Ex_ChildRealizing			= 0x00200000,
	Ex_ChildRedirector			= 0x00400000,
	Ex_ChildDestroyed			= 0x00800000,
	Ex_ChildCreated				= 0x01000000,
	Ex_ChildUnrealized			= 0x02000000,
	Ex_ChildMovedResized		= 0x04000000,
	Ex_GettingFocus				= 0x08000000,
	Ex_LostFocus				= 0x10000000,
	Ex_LosingFocus				= 0x20000000,
	Ex_SettingResource			= 0x40000000,
	Ex_GettingResource			= 0x80000000,
	Ex_ContainerConstraintBits	= 0xffff0000,
	Ex_ContainerROFlags			= 0xfffff800,
};

#define Ex_ChildAdded			1
#define Ex_ChildRemoved			2

enum ExLayoutCallbackSubReason
{
	Ex_LayoutInit,
	Ex_LayoutDone,
};

/*
	Widget callback types

	Ex_CbDestroyed
		The widget is marked for destruction and is no longer visible.
	Ex_CbIsDestroyed
		TBD...
	Ex_CbUnrealized
		The widget invokes whenever it is unrealized.
	Ex_CbRealizing
		TBD...
	Ex_CbRealized
		The widget invokes whenever it is realized.
	Ex_CbBlocked
		The widget invokes whenever it must ignore an event due to being blocked.
	Ex_CbFilter
		A list of raw callbacks invoked when an event that matches the provided event
		mask is to be passed to the widget.
	Ex_CbHandler
		A list of callback structures that defines the raw callbacks that the widget
		invokes if the event it receives matches the event mask is to be passed.
	Ex_CbHotkey
		If the widget receives a hotkey event, the widget calls the function specified the callback.
	Ex_CbLayout
		A list of callback structures that define the callbacks invoked when the widget is about
		to start laying out children, and when the widget is finished laying out children.
		A layout is a property of container widgets that sizes and organizes its children when
		the container or its children change size. Layouts are an alternative to the direct
		geometry management of the widgets using widget->area resource.
			cbinfo->reason			Ex_CbLayout
			cbinfo->reason_subtype	Ex_LayoutInit -- starting to lay out children.
									Ex_LayoutDone -- finished laying out children.
		You can use this callback to fine-tune the layout procedure.
	Ex_CbResize
		A list of callback structures that define the callbacks that the container invokes
		when its size changes.
	Ex_CbOutBound
		The callbacks invoked when you press the pointer button on the widget and
		then move out of the "hot spot" with the button still depressed.
		This callback is particularly useful for initiating drag or drag-and-drop
		operations.
	Ex_CbDND
		A list of callback structures that define the callbacks called when a
		drag-and-drop (ExEvDnDrop) event is received.
	Ex_CbArm
		The widget calls when it becomes armed. (with Ex_Selectable)
	Ex_CbDisarm
		The widget calls when it becomes disarmed. (with Ex_Selectable)
	Ex_CbTrigger
		Receives Ex_EvPtr*,Ex_EvBut*,Ex_EvKey* events. (with Ex_Selectable)
	Ex_CbActivate
		The widget calls when it becomes activated.
	Ex_CbRepeat
		The widget calls when it receives Ex_EvButRepeat events.
	Ex_CbGotFocus
		A widget gets focus or its focus status changes.
	Ex_CbLostFocus
		The widget calls when it loses focus.
	Ex_CbEnumEnter
		TBD...
	Ex_CbEnumLeave
		TBD...
	Ex_CbException
		TBD...
*/
enum ExCallbackType_tbd
{
	Ex_CbUnknown,
	Ex_CbDestroyed,
	Ex_CbIsDestroyed,
	Ex_CbUnrealized,
	Ex_CbRealizing,
	Ex_CbRealized,
	Ex_CbBlocked,
	Ex_CbFilter,	// TBD RawEventFilter
	Ex_CbHandler,	// TBD RawEventHandler
	Ex_CbHotkey,	// TBD
//	Ex_CbDeploy,	// TBD
//	Ex_CbExtent,	// TBD
	Ex_CbLayout,	// TBD
	Ex_CbResize,	// TBD
	Ex_CbOutBound,	// TBD
	Ex_CbDND,		// TBD
//	Ex_CbArm,		// TBD
//	Ex_CbDisarm,	// TBD
	Ex_CbTrigger,	// key/mouse/touch move,press,release
	Ex_CbActivate,
	Ex_CbRepeat,
	Ex_CbGotFocus,
	Ex_CbLostFocus,
	Ex_CbTBD,		// TBD
	Ex_CbEnumEnter,
	Ex_CbEnumLeave,
	Ex_CbException,
	Ex_CbInput,
	Ex_CbTimer,
	Ex_CbUser = 0x400
};

/*
	Subtype event info for the widget callback types
*/
enum ExEventType_tbd
{
	Ex_EvUnknown,
	Ex_EvBoundary,
	Ex_EvPtrMove,
	Ex_EvPtrLeave,
	Ex_EvPtrEnter,
	Ex_EvButPress,
	Ex_EvButRepeat,
	Ex_EvButRelease,
	Ex_EvKeyPress,
	Ex_EvKeyRepeat,
	Ex_EvKeyRelease,
	Ex_EvChar,
	Ex_EvDraw,
	Ex_EvExpose,
	Ex_EvSystem,
	Ex_EvService,
};

#if 0
/*
	Event masks. (Used to select what types of events a window will receive).
*/
enum ExEventMask_tbd
{
	Ex_ExposureMask		= 1 << 1,
	Ex_PtrMotionMask	= 1 << 2,
	Ex_ButMotionMask	= 1 << 3,
	Ex_ButPressMask		= 1 << 4,
	Ex_ButReleaseMask	= 1 << 5,
	Ex_KeyPressMask		= 1 << 6,
	Ex_KeyReleaseMask	= 1 << 7,
	Ex_EnterNotifyMask	= 1 << 8,
	Ex_LeaveNotifyMask	= 1 << 9,
	Ex_FocusChangeMask	= 1 << 10,
	Ex_AllEventsMask	= 0x3FFFFE
};
#endif

/////////////////////////////////////////////////////////////////////////////
// templates

template <typename T> inline T& ex_min(T& a, T& b) { return a < b ? a : b; }
template <typename T> inline T& ex_max(T& a, T& b) { return a > b ? a : b; }
template <typename T> inline void ex_swap(T& a, T& b) { T c(a); a = b; b = c; }

/////////////////////////////////////////////////////////////////////////////
// functions

typedef int  (*ExCompareFunc)(const void* a, const void* b);
typedef int  (*ExCompareDataFunc)(const void* a, const void* b, void* user_data);
typedef Bool (*ExEqualFunc)(const void* a, const void* b);
typedef void (*ExFunc)(void* data, void* user_data);
typedef void (*ExFreeFunc)(void* data);
typedef uint (*ExHashFunc)(const void* key);
typedef void (*ExDestroyNotify)(void* data);
typedef void (*ExInputFunc)(void* data, int source, ExInputCond condition);
typedef const char* (*ExTranslateFunc)(const char* str, void* data);

#ifdef __cplusplus
extern "C" {
#endif

void  exsfree(void* mem);
void* exsalloc(size_t n_bytes);
void* exsalloc0(size_t num, size_t size);
void* exsrealloc(void* mem, size_t n_bytes);

#ifdef __cplusplus
}
#endif

#define Ex_UseSliceAlloc

#ifdef Ex_UseSliceAlloc
#define exfree		exsfree
#define exalloc		exsalloc
#define exalloc0	exsalloc0
#define exrealloc	exsrealloc
inline void operator delete (void* mem_block) { exsfree(mem_block); }
inline void operator delete[] (void* mem_block) { exsfree(mem_block); }
inline void* operator new (std::size_t mem_size) { return exsalloc(mem_size); }
inline void* operator new[] (std::size_t mem_size) { return exsalloc(mem_size); }
//inline void operator delete (void*, void* placement) { }
//inline void operator delete[] (void*, void* placement) { }
//inline void* operator new (std::size_t, void* placement) { return placement; }
//inline void* operator new[] (std::size_t, void* placement) { return placement; }
#else//Ex_UseSliceAlloc
inline void exfree(void* mem) {
	if (mem) free(mem);
}
inline void* exalloc(size_t n_bytes) {
	return n_bytes ? malloc(n_bytes) : NULL;
}
inline void* exalloc0(size_t num, size_t size) {
	return (num*size) ? calloc(num, size) : NULL;
}
inline void* exrealloc(void* mem, size_t n_bytes) {
	if (n_bytes == 0) { if (mem) free(mem); return NULL; }
	if (mem == NULL) return malloc(n_bytes);
	return realloc(mem, n_bytes);
}
#endif//Ex_UseSliceAlloc

#endif//__extype_h__
