package `is`.xyz.mpv

import android.view.KeyEvent.KEYCODE_CHANNEL_DOWN
import android.view.KeyEvent.KEYCODE_CHANNEL_UP
import android.view.KeyEvent.KEYCODE_DEL
import android.view.KeyEvent.KEYCODE_DPAD_DOWN
import android.view.KeyEvent.KEYCODE_DPAD_LEFT
import android.view.KeyEvent.KEYCODE_DPAD_RIGHT
import android.view.KeyEvent.KEYCODE_DPAD_UP
import android.view.KeyEvent.KEYCODE_ENTER
import android.view.KeyEvent.KEYCODE_ESCAPE
import android.view.KeyEvent.KEYCODE_F1
import android.view.KeyEvent.KEYCODE_F10
import android.view.KeyEvent.KEYCODE_F11
import android.view.KeyEvent.KEYCODE_F12
import android.view.KeyEvent.KEYCODE_F2
import android.view.KeyEvent.KEYCODE_F3
import android.view.KeyEvent.KEYCODE_F4
import android.view.KeyEvent.KEYCODE_F5
import android.view.KeyEvent.KEYCODE_F6
import android.view.KeyEvent.KEYCODE_F7
import android.view.KeyEvent.KEYCODE_F8
import android.view.KeyEvent.KEYCODE_F9
import android.view.KeyEvent.KEYCODE_FORWARD_DEL
import android.view.KeyEvent.KEYCODE_INSERT
import android.view.KeyEvent.KEYCODE_MEDIA_FAST_FORWARD
import android.view.KeyEvent.KEYCODE_MEDIA_NEXT
import android.view.KeyEvent.KEYCODE_MEDIA_PAUSE
import android.view.KeyEvent.KEYCODE_MEDIA_PLAY
import android.view.KeyEvent.KEYCODE_MEDIA_PLAY_PAUSE
import android.view.KeyEvent.KEYCODE_MEDIA_PREVIOUS
import android.view.KeyEvent.KEYCODE_MEDIA_RECORD
import android.view.KeyEvent.KEYCODE_MEDIA_REWIND
import android.view.KeyEvent.KEYCODE_MEDIA_STOP
import android.view.KeyEvent.KEYCODE_MOVE_END
import android.view.KeyEvent.KEYCODE_MOVE_HOME
import android.view.KeyEvent.KEYCODE_NUMPAD_0
import android.view.KeyEvent.KEYCODE_NUMPAD_1
import android.view.KeyEvent.KEYCODE_NUMPAD_2
import android.view.KeyEvent.KEYCODE_NUMPAD_3
import android.view.KeyEvent.KEYCODE_NUMPAD_4
import android.view.KeyEvent.KEYCODE_NUMPAD_5
import android.view.KeyEvent.KEYCODE_NUMPAD_6
import android.view.KeyEvent.KEYCODE_NUMPAD_7
import android.view.KeyEvent.KEYCODE_NUMPAD_8
import android.view.KeyEvent.KEYCODE_NUMPAD_9
import android.view.KeyEvent.KEYCODE_NUMPAD_DOT
import android.view.KeyEvent.KEYCODE_NUMPAD_ENTER
import android.view.KeyEvent.KEYCODE_PAGE_DOWN
import android.view.KeyEvent.KEYCODE_PAGE_UP
import android.view.KeyEvent.KEYCODE_PROG_BLUE
import android.view.KeyEvent.KEYCODE_PROG_GREEN
import android.view.KeyEvent.KEYCODE_PROG_RED
import android.view.KeyEvent.KEYCODE_PROG_YELLOW
import android.view.KeyEvent.KEYCODE_SPACE
import android.view.KeyEvent.KEYCODE_SYSRQ
import android.view.KeyEvent.KEYCODE_TAB
import android.view.KeyEvent.KEYCODE_ZOOM_IN
import android.view.KeyEvent.KEYCODE_ZOOM_OUT

// Android KeyEvent -> mpv key name mapping (upper-case KeyMapping for drop-in API compatibility)
val KeyMapping: Map<Int, String> = mapOf(
    KEYCODE_SPACE to "SPACE",
    KEYCODE_ENTER to "ENTER",
    KEYCODE_TAB to "TAB",
    KEYCODE_DEL to "BS",
    KEYCODE_FORWARD_DEL to "DEL",
    KEYCODE_INSERT to "INS",
    KEYCODE_MOVE_HOME to "HOME",
    KEYCODE_MOVE_END to "END",
    KEYCODE_PAGE_UP to "PGUP",
    KEYCODE_PAGE_DOWN to "PGDWN",
    KEYCODE_ESCAPE to "ESC",
    KEYCODE_SYSRQ to "PRINT",
    KEYCODE_DPAD_RIGHT to "RIGHT",
    KEYCODE_DPAD_LEFT to "LEFT",
    KEYCODE_DPAD_DOWN to "DOWN",
    KEYCODE_DPAD_UP to "UP",
    KEYCODE_MEDIA_PLAY to "PLAYONLY",
    KEYCODE_MEDIA_PAUSE to "PAUSEONLY",
    KEYCODE_MEDIA_PLAY_PAUSE to "PLAYPAUSE",
    KEYCODE_MEDIA_STOP to "STOP",
    KEYCODE_MEDIA_FAST_FORWARD to "FORWARD",
    KEYCODE_MEDIA_REWIND to "REWIND",
    KEYCODE_MEDIA_NEXT to "NEXT",
    KEYCODE_MEDIA_PREVIOUS to "PREV",
    KEYCODE_MEDIA_RECORD to "RECORD",
    KEYCODE_CHANNEL_UP to "CHANNEL_UP",
    KEYCODE_CHANNEL_DOWN to "CHANNEL_DOWN",
    KEYCODE_ZOOM_IN to "ZOOMIN",
    KEYCODE_ZOOM_OUT to "ZOOMOUT",
    KEYCODE_F1 to "F1",
    KEYCODE_F2 to "F2",
    KEYCODE_F3 to "F3",
    KEYCODE_F4 to "F4",
    KEYCODE_F5 to "F5",
    KEYCODE_F6 to "F6",
    KEYCODE_F7 to "F7",
    KEYCODE_F8 to "F8",
    KEYCODE_F9 to "F9",
    KEYCODE_F10 to "F10",
    KEYCODE_F11 to "F11",
    KEYCODE_F12 to "F12",
    KEYCODE_NUMPAD_0 to "KP0",
    KEYCODE_NUMPAD_1 to "KP1",
    KEYCODE_NUMPAD_2 to "KP2",
    KEYCODE_NUMPAD_3 to "KP3",
    KEYCODE_NUMPAD_4 to "KP4",
    KEYCODE_NUMPAD_5 to "KP5",
    KEYCODE_NUMPAD_6 to "KP6",
    KEYCODE_NUMPAD_7 to "KP7",
    KEYCODE_NUMPAD_8 to "KP8",
    KEYCODE_NUMPAD_9 to "KP9",
    KEYCODE_NUMPAD_DOT to "KP_DEC",
    KEYCODE_NUMPAD_ENTER to "KP_ENTER",
    KEYCODE_PROG_RED to "F13",
    KEYCODE_PROG_GREEN to "F14",
    KEYCODE_PROG_YELLOW to "F15",
    KEYCODE_PROG_BLUE to "F16",
)
