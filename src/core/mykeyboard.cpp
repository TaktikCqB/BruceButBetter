#include "mykeyboard.h"
#include "core/utils.h"
#include "core/wifi/webInterface.h"
#include "modules/ir/TV-B-Gone.h"
#include "modules/ir/custom_ir.h"
#include "modules/rf/rf_send.h"
#include "powerSave.h"
#include "sd_functions.h"
#include <ArduinoJson.h>

#ifndef HAS_1_BUTTON
#define HAS_1_BUTTON 0
#else
#undef HAS_1_BUTTON
#define HAS_1_BUTTON 1
#endif

int max_FM_size = tftWidth / (LW * FM) - 1;
int max_FP_size = tftWidth / (LW)-2;

// QWERTY KEYSET
const int qwerty_keyboard_width = 12;
const int qwerty_keyboard_height = 4;
char qwerty_keyset[qwerty_keyboard_height][qwerty_keyboard_width][2] = {
    //  4 lines, with 12 characters, capital and lowercase
    {{'1', '!'},
     {'2', '@'},
     {'3', '#'},
     {'4', '$'},
     {'5', '%'},
     {'6', '^'},
     {'7', '&'},
     {'8', '*'},
     {'9', '('},
     {'0', ')'},
     {'-', '_'},
     {'=', '+'} },
    {{'q', 'Q'},
     {'w', 'W'},
     {'e', 'E'},
     {'r', 'R'},
     {'t', 'T'},
     {'y', 'Y'},
     {'u', 'U'},
     {'i', 'I'},
     {'o', 'O'},
     {'p', 'P'},
     {'[', '{'},
     {']', '}'} },
    {{'a', 'A'},
     {'s', 'S'},
     {'d', 'D'},
     {'f', 'F'},
     {'g', 'G'},
     {'h', 'H'},
     {'j', 'J'},
     {'k', 'K'},
     {'l', 'L'},
     {';', ':'},
     {'"', '\''},
     {'|', '\\'}},
    {{'\\', '|'},
     {'z', 'Z'},
     {'x', 'X'},
     {'c', 'C'},
     {'v', 'V'},
     {'b', 'B'},
     {'n', 'N'},
     {'m', 'M'},
     {',', '<'},
     {'.', '>'},
     {'?', '/'},
     {'/', '/'} }
};

// AZERTY KEYSET (French)
const int azerty_keyboard_width = 12;
const int azerty_keyboard_height = 4;
char azerty_keyset[azerty_keyboard_height][azerty_keyboard_width][2] = {
    // Row 1: numbers / symbols
    {{'1', '&'},
     {'2', '\xc3'}, // é
     {'3', '"'},
     {'4', '\''},
     {'5', '('},
     {'6', '-'},
     {'7', '\xe8'}, // è
     {'8', '_'},
     {'9', '\xe7'}, // ç
     {'0', '\xe0'}, // à
     {')', '\xb0'},
     {'=', '+'}                      },
    // Row 2: AZERTY row
    {{'a', 'A'},
     {'z', 'Z'},
     {'e', 'E'},
     {'r', 'R'},
     {'t', 'T'},
     {'y', 'Y'},
     {'u', 'U'},
     {'i', 'I'},
     {'o', 'O'},
     {'p', 'P'},
     {'.', '\xa8'},                                       // . / ¨
     {'$', '\xa3'}}, // $ / £
    // Row 3: QSDFGH row
    {{'q', 'Q'},
     {'s', 'S'},
     {'d', 'D'},
     {'f', 'F'},
     {'g', 'G'},
     {'h', 'H'},
     {'j', 'J'},
     {'k', 'K'},
     {'l', 'L'},
     {'m', 'M'},
     {'\xf9', '%'},                                       // ù / %
     {'*', '\xb5'}}, // * / µ
    // Row 4: WXCVBN row
    {{'<', '>'},
     {'w', 'W'},
     {'x', 'X'},
     {'c', 'C'},
     {'v', 'V'},
     {'b', 'B'},
     {'n', 'N'},
     {',', '?'},
     {';', '.'},
     {':', '/'},
     {'!', '\xa7'},                                       // ! / §
     {'-', '_'}   }
};

// QWERTZ KEYSET (German)
const int qwertz_keyboard_width = 12;
const int qwertz_keyboard_height = 4;
char qwertz_keyset[qwertz_keyboard_height][qwertz_keyboard_width][2] = {
    // Row 1
    {{'1', '!'},
     {'2', '"'},
     {'3', '\xa7'}, // §
     {'4', '$'},
     {'5', '%'},
     {'6', '&'},
     {'7', '/'},
     {'8', '('},
     {'9', ')'},
     {'0', '='},
     {'\xdf', '?'},                          // ß / ?
     {'\'', '`'}                         },
    // Row 2: QWERTZ row
    {{'q', 'Q'},
     {'w', 'W'},
     {'e', 'E'},
     {'r', 'R'},
     {'t', 'T'},
     {'z', 'Z'},
     {'u', 'U'},
     {'i', 'I'},
     {'o', 'O'},
     {'p', 'P'},
     {'\xfc', '\xdc'},                       // ü / Ü
     {'+', '*'}                       },
    // Row 3: ASDF row
    {{'a', 'A'},
     {'s', 'S'},
     {'d', 'D'},
     {'f', 'F'},
     {'g', 'G'},
     {'h', 'H'},
     {'j', 'J'},
     {'k', 'K'},
     {'l', 'L'},
     {'\xf6', '\xd6'}, // ö / Ö
     {'\xe4', '\xc4'}, // ä / Ä
     {'#', '\''}},
    // Row 4: YXCVBN row
    {{'<', '>'},
     {'y', 'Y'},
     {'x', 'X'},
     {'c', 'C'},
     {'v', 'V'},
     {'b', 'B'},
     {'n', 'N'},
     {'m', 'M'},
     {',', ';'},
     {'.', ':'},
     {'-', '_'},
     {'/', '/'}                                             }
};

// HEX KEYSET
const int hex_keyboard_width = 4;
const int hex_keyboard_height = 4;
char hex_keyset[hex_keyboard_height][hex_keyboard_width][2] = {
    {{'0', '0'}, {'1', '1'}, {'2', '2'}, {'3', '3'}},
    {{'4', '4'}, {'5', '5'}, {'6', '6'}, {'7', '7'}},
    {{'8', '8'}, {'9', '9'}, {'A', 'a'}, {'B', 'b'}},
    {{'C', 'c'}, {'D', 'd'}, {'E', 'e'}, {'F', 'f'}},
};

// NUMBERS ONLY KEYSET
const int numpad_keyboard_width = 4;
const int numpad_keyboard_height = 3;
char numpad_keyset[numpad_keyboard_height][numpad_keyboard_width][2] = {
    // 3 lines, with 4 characters each:
    {{'1', '1'}, {'2', '2'}, {'3', '3'}, {'\0', '\0'}},
    {{'4', '4'}, {'5', '5'}, {'6', '6'}, {'.', '.'}  },
    {{'7', '7'}, {'8', '8'}, {'9', '9'}, {'0', '0'}  }
};

#if defined(HAS_TOUCH)
struct box_t {
    int x;
    int y;
    int w;
    int h;
    std::uint16_t color;
    int touch_id = -1;
    char key;
    char key_sh;

    void clear(void) {
        for (int i = 0; i < 8; ++i) { tft.fillRect(x, y, w, h, bruceConfig.bgColor); }
    }
    void draw(void) {
        int ie = touch_id < 0 ? 4 : 8;
        for (int i = 0; i < ie; ++i) {
            tft.drawRect(x, y, w, h, color);
            tft.setTextColor(color);
            tft.drawString(String(key), x + w / 2 - FM * LW / 2, y + h / 2 - FM * LH / 2);
        }
    }
    bool contain(int x, int y) {
        return this->x <= x && x < (this->x + this->w) && this->y <= y && y < (this->y + this->h);
    }
};

#endif

// Retrieves the current keyStroke from InputHandler, resets it after use.
// This function is used in loopTask to get the latest key press.
keyStroke _getKeyPress() {
#ifndef USE_TFT_eSPI_TOUCH
    vTaskSuspend(xHandle);
    keyStroke key = KeyStroke;
    KeyStroke.Clear();
    delay(10);
    vTaskResume(xHandle);
    return key;
#else
    keyStroke key = KeyStroke;
    KeyStroke.Clear();
    return key;
#endif
} // Returns a keyStroke that the keyboards won't recognize by default

/*********************************************************************
** Function: checkShortcutPress
** location: mykeyboard.cpp
** runs a function called by the shortcut action
**********************************************************************/
void checkShortcutPress() {
    static JsonDocument shortcutsJson; // parsed only once

    // lazy init
    if (shortcutsJson.size() == 0) {
        FS *fs;
        if (!getFsStorage(fs)) return;
        File file = fs->open("/shortcuts.json", FILE_READ);
        if (!file) {
            log_e("Shortcuts Config file not found. Using default values");
            JsonObject shortcuts = shortcutsJson.to<JsonObject>(); // root
            shortcuts["i"] = "loader open ir";
            shortcuts["r"] = "loader open rf";
            shortcuts["s"] = "loader open rf";
            shortcuts["b"] = "loader open badusb";
            shortcuts["w"] = "loader open webui";
            shortcuts["f"] = "loader open files";
            return;
        }
        // else
        if (deserializeJson(shortcutsJson, file)) {
            log_e("Failed to parse shortcuts.json");
            file.close();
            return;
        }
        file.close();
    }

    keyStroke key = _getKeyPress();

    // parse shortcutsJson and check the keys
    for (JsonPair kv : shortcutsJson.as<JsonObject>()) {
        const char *shortcut_key = kv.key().c_str();
        const char *shortcut_value = kv.value().as<const char *>();

        // check for matching keys
        for (auto i : key.word) {
            if (i == *shortcut_key) { // compare the 1st char of the key string
                // execute the associated action
                serialCli.parse(String(shortcut_value));
            }
        }
    }
}

/*********************************************************************
** Function: checkNumberShortcutPress
** location: mykeyboard.cpp
** return the pressed number
**********************************************************************/
int checkNumberShortcutPress() {
    // shortctus to quickly select options
    keyStroke key = _getKeyPress();
    for (auto i : key.word) {
        char c;
        for (c = '1'; c <= '9'; c++)
            if (i == c) return (c - '1');
    }
    // else
    return -1;
}

/*********************************************************************
** Function: checkLetterShortcutPress
** location: mykeyboard.cpp
** return the pressed letter
**********************************************************************/
char checkLetterShortcutPress() {
    // shortctus to quickly select options
    keyStroke key = _getKeyPress();
    for (auto i : key.word) {
        char c;
        for (c = 'a'; c <= 'z'; c++)
            if (i == c) return (c);
        for (c = 'A'; c <= 'Z'; c++)
            if (i == c) return (c);
    }
    // else
    return -1;
}

/*********************************************************************
** Shared keyboard helper functions
**********************************************************************/

/// Handles character deletion from the text string and screen
bool handleDelete(String &current_text, int &cursor_x, int &cursor_y) {
    if (current_text.length() == 0) return false;

    // remove from string
    current_text.remove(current_text.length() - 1);
    // delete from screen:
    int fontSize = FM;
    if (current_text.length() > max_FP_size) {
        tft.setTextSize(FP);
        fontSize = FP;
    } else tft.setTextSize(FM);
    tft.setCursor((cursor_x - fontSize * LW), cursor_y);
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    tft.print(" ");
    tft.setTextColor(getComplementaryColor2(bruceConfig.bgColor), 0x5AAB);
    tft.setCursor(cursor_x - fontSize * LW, cursor_y);
    cursor_x = tft.getCursorX();
    cursor_y = tft.getCursorY();
    return true;
}

/// Handles adding a character to the text string
bool handleCharacterAdd(
    String &current_text, char character, int &cursor_x, int &cursor_y, const int max_size, bool mask_input
) {
    if (current_text.length() >= max_size) return false;

    current_text += character;
    if (current_text.length() != (max_FP_size + 1)) {
        if (mask_input) {
            tft.print("*");
        } else {
            tft.print(character);
        }
    }
    cursor_x = tft.getCursorX();
    cursor_y = tft.getCursorY();
    return true;
}

/// Handles adding space to the text string
bool handleSpaceAdd(String &current_text, const int max_size) {
    if (current_text.length() >= max_size) return false;
    current_text += ' ';
    return true;
}

// Enum for keyboard action results
enum KeyboardAction { KEYBOARD_CONTINUE, KEYBOARD_OK, KEYBOARD_CANCEL, KEYBOARD_REDRAW };

/// Handles keyboard selection logic for regular keyboard
KeyboardAction handleKeyboardSelection(
    int &x, int &y, String &current_text, bool &caps, bool &direction, int &cursor_x, int &cursor_y,
    const int max_size, char character, bool mask_input
) {
    tft.setCursor(cursor_x, cursor_y);

    if (y == -1) {
        switch (x) {
            case 0: // OK button
                return KEYBOARD_OK;
            case 1: // CAP button
                caps = !caps;
                return KEYBOARD_REDRAW;
            case 2: // DEL button
                if (handleDelete(current_text, cursor_x, cursor_y)) return KEYBOARD_REDRAW;
                break;
            case 3: // SPACE button
                if (handleSpaceAdd(current_text, max_size)) return KEYBOARD_REDRAW;
                break;
            case 4: // BACK button
                current_text = "\x1B";
                return KEYBOARD_CANCEL;
#if HAS_1_BUTTON
            case 5: // Direction button
                direction = !direction;
                return KEYBOARD_REDRAW;
#endif
            default: break;
        }

    } else if (y > -1 && current_text.length() < max_size) {
        // add a letter to current_text
        if (handleCharacterAdd(current_text, character, cursor_x, cursor_y, max_size, mask_input)) {
            if (current_text.length() >= max_size) { // put the Cursor at "Ok" when max size reached
                x = 0;
                y = -1;
            }

            return KEYBOARD_REDRAW;
        }
    }

    return KEYBOARD_CONTINUE;
}

template <int KeyboardHeight, int KeyboardWidth>
String generalKeyboard(
    String current_text, int max_size, String textbox_title, char keys[KeyboardHeight][KeyboardWidth][2],
    bool mask_input = false
) {
    max_FM_size = tftWidth / (LW * FM) - 1;
    max_FP_size = tftWidth / (LW)-2;
    resetTftDisplay();
    touchPoint.Clear();

    /* SUPPORT VARIABLES */
    bool caps = false;
    bool last_caps = false;
    bool selection_made = false; // used for detecting if an key or a button was selected
    bool redraw = true;
    long last_input_time = millis(); // used for input debouncing
    // cursor coordinates: kep track of where the next character should be printed (in screen pixels)
    int cursor_x = 0;
    int cursor_y = 0;
    // keyboard navigation coordinates: keep track of which key (or button) is currently selected
    int x = 0;
    int y = -1; // -1 is where the buttons_strings are, out of the keys[][][] array
    int old_x = 0;
    int old_y = 0;
    //       [x][y] [z], old_x and old_y are the previous position of x and y, used to redraw only that spot
    //       on keyboard screen

    /*====================Initial Setup====================*/

    bool direction = true;
    bool last_dir = true;
    const int buttons_number = 5 + HAS_1_BUTTON;

    /*-----------------------------HOW btns_layout IS CALCULATED-----------------------------*/
    // const char *buttons_strings[] = {"OK", "CAP", "DEL", "SPACE", "BACK"};
    // // { x coord of btn border, btn width, x coord of the inside text }
    // int btns_layout[buttons_number][3];
    // // OK btn is special, is larger than the others considering its only two letters
    // btns_layout[0][0] = 7;  // space between the first button and the left margin
    // btns_layout[0][1] = 46; // we use a padding of 12px instead of 9px
    // btns_layout[0][3] = 19; // 7+12px
    // for (size_t i = 0; i < buttons_number; i++) {
    //     // start of previous btn + width of that btn + 2px padding between the buttons
    //     btns_layout[i][0] = btns_layout[i - 1][0] + btns_layout[i - 1][1] + 2;
    //     // 12px per character (10 for char + 2 for padding before next letter) - last padding
    //     // + 9px padding * 2 (before and after string)
    //     btns_layout[i][1] = (strlen(buttons_strings[i]) * 12) - 2 + 9 * 2;
    //     // x coord for start of string
    //     btns_layout[i][2] = btns_layout[i][0] + 9;
    // }
    //
    // for smaller screens is the same thing, just different values for padding etc.
    //
    // btns_layouts are hard coded because there is no way yet to enable/disable buttons,
    // so these do not change
    /*---------------------------------------------------------------------------------------*/

    const int PAD = 2;
#if UI_COMPACT
    const int KBLH = LH * FM + 2;
    const int TEXTBOX_H = LH * FM + 2;
    const int counter_height = LH * FP;
    const int top_button_text_y = 2 + (KBLH - LH * FM) / 2;
    const int counter_y = KBLH + 2;
    const int textbox_y = counter_y + counter_height;
    const int textbox_text_y = textbox_y + 1;
    const int keyboard_start_y = textbox_y + TEXTBOX_H;
#else
    const int KBLH = 6 + LH * FM;
    const int TEXTBOX_H = KBLH;
    const int counter_height = LH * FP;
    const int top_button_text_y = 2 + (KBLH - LH * FM) / 2;
    const int counter_y = KBLH + 4;
    const int textbox_y = KBLH + counter_height + 5;
    const int textbox_text_y = textbox_y + 2;
    const int keyboard_start_y = textbox_y + KBLH + 2;
#endif

    const int btns_layout[buttons_number][3] = {
        {1 * PAD + 0 * LW * FM,  3 * LW * FM, 1 * PAD + 0 * LW * FM + LW * FM / 2  }, // Ok
        {2 * PAD + 3 * LW * FM,  3 * LW * FM, 2 * PAD + 3 * LW * FM + LW * FM / 2  }, // ab/A@
        {3 * PAD + 6 * LW * FM,  3 * LW * FM, 3 * PAD + 6 * LW * FM + LW * FM / 2  }, // <-
        {4 * PAD + 9 * LW * FM,  3 * LW * FM, 4 * PAD + 9.5 * LW * FM + LW * FM / 2}, // _ {Space}
        {5 * PAD + 12 * LW * FM, 3 * LW * FM, 5 * PAD + 12 * LW * FM + LW * FM / 2 }, // Ex
#if HAS_1_BUTTON
        {6 * PAD + 15 * LW * FM, 4 * LW * FM, 6 * PAD + 15 * LW * FM + LW * FM / 2 }, // R/D or L/U
#endif
    };

    const int key_width = tftWidth / KeyboardWidth;
    const int key_height = (tftHeight - keyboard_start_y) / KeyboardHeight;
    const int text_offset_x = key_width / 2 - LW * FM / 2;
    const int text_offset_y = key_height / 2 - LH * FM / 2;

#if defined(HAS_TOUCH) // filling touch box list
    // Calculate actual box count
    const int keyboard_boxes = KeyboardHeight * KeyboardWidth;
    const int box_count = keyboard_boxes + buttons_number;

    box_t box_list[box_count];

    int k = 0;
    // Setup keyboard touch boxes
    for (int i = 0; i < KeyboardWidth; i++) {      // x coord
        for (int j = 0; j < KeyboardHeight; j++) { // y coord
            box_list[k].key = keys[j][i][0];
            box_list[k].key_sh = keys[j][i][1];
            box_list[k].color = ~bruceConfig.bgColor;
            box_list[k].x = i * key_width;
            box_list[k].y = j * key_height + keyboard_start_y;
            box_list[k].w = key_width;
            box_list[k].h = key_height;
            k++;
        }
    }
    const int buttons_start_index = k;
    // Setup buttons_strings touch boxes
    for (int i = 0; i < buttons_number; i++) {
        box_list[k].key = ' ';
        box_list[k].key_sh = ' ';
        box_list[k].color = ~bruceConfig.bgColor;
        box_list[k].x = btns_layout[i][0];
        box_list[k].y = 0;
        box_list[k].w = btns_layout[i][1];
        box_list[k].h = KBLH + 2;
        k++;
    }

    k = 0;
#endif

    tft.fillScreen(bruceConfig.bgColor); // reset the screen

    uint8_t longNextPress = 0;
    uint8_t longPrevPress = 0;
    unsigned long LongPressTmp = millis();

    // main loop
    while (1) {
        if (redraw) {
            // setup
            tft.setCursor(0, 0);
            tft.setTextColor(getComplementaryColor2(bruceConfig.bgColor), bruceConfig.bgColor);
            tft.setTextSize(FM);

            // Draw the top row buttons_strings
            if (y < 0 || old_y < 0 || caps != last_caps || direction != last_dir) {
                last_caps = caps;
                last_dir = direction;
                tft.fillRect(0, 0, tftWidth, KBLH + 2, bruceConfig.bgColor);
                // Draw the buttons_strings borders
                for (int i = 0; i < buttons_number; ++i) {
                    tft.drawRect(
                        btns_layout[i][0],
                        2,
                        btns_layout[i][1],
                        KBLH,
                        getComplementaryColor2(bruceConfig.bgColor)
                    );
                }

                tft.drawRect(3, textbox_y, tftWidth - 3, TEXTBOX_H, bruceConfig.priColor); // typed string border

                /* Highlight the corresponding button when the user cursor is over it */
                // OK
                if (x == 0 && y == -1) {
                    tft.setTextColor(bruceConfig.bgColor, getComplementaryColor2(bruceConfig.bgColor));
                    tft.fillRect(
                        btns_layout[0][0],
                        2,
                        btns_layout[0][1],
                        KBLH,
                        getComplementaryColor2(bruceConfig.bgColor)
                    );
                } else tft.setTextColor(getComplementaryColor2(bruceConfig.bgColor), bruceConfig.bgColor);
                tft.drawString("Ok", btns_layout[0][2], top_button_text_y);
                // CAP
                if (x == 1 && y == -1) {
                    tft.setTextColor(bruceConfig.bgColor, getComplementaryColor2(bruceConfig.bgColor));
                    tft.fillRect(
                        btns_layout[1][0],
                        2,
                        btns_layout[1][1],
                        KBLH,
                        getComplementaryColor2(bruceConfig.bgColor)
                    );
                } else if (caps) {
                    tft.fillRect(btns_layout[1][0], 2, btns_layout[1][1], KBLH, TFT_DARKGREY);
                    tft.setTextColor(getComplementaryColor2(bruceConfig.bgColor), TFT_DARKGREY);
                } else tft.setTextColor(getComplementaryColor2(bruceConfig.bgColor), bruceConfig.bgColor);
                tft.drawString(caps ? "ab" : "A@", btns_layout[1][2], top_button_text_y);
                // DEL
                if (x == 2 && y == -1) {
                    tft.setTextColor(bruceConfig.bgColor, getComplementaryColor2(bruceConfig.bgColor));
                    tft.fillRect(
                        btns_layout[2][0],
                        2,
                        btns_layout[2][1],
                        KBLH,
                        getComplementaryColor2(bruceConfig.bgColor)
                    );
                } else tft.setTextColor(getComplementaryColor2(bruceConfig.bgColor), bruceConfig.bgColor);
                tft.drawString("<-", btns_layout[2][2], top_button_text_y);
                // SPACE
                if (x == 3 && y == -1) {
                    tft.setTextColor(bruceConfig.bgColor, getComplementaryColor2(bruceConfig.bgColor));
                    tft.fillRect(
                        btns_layout[3][0],
                        2,
                        btns_layout[3][1],
                        KBLH,
                        getComplementaryColor2(bruceConfig.bgColor)
                    );
                } else tft.setTextColor(getComplementaryColor2(bruceConfig.bgColor), bruceConfig.bgColor);
                tft.drawString("_", btns_layout[3][2], top_button_text_y);
                // BACK
                if (x == 4 && y == -1) {
                    tft.setTextColor(bruceConfig.bgColor, getComplementaryColor2(bruceConfig.bgColor));
                    tft.fillRect(
                        btns_layout[4][0],
                        2,
                        btns_layout[4][1],
                        KBLH,
                        getComplementaryColor2(bruceConfig.bgColor)
                    );
                } else tft.setTextColor(getComplementaryColor2(bruceConfig.bgColor), bruceConfig.bgColor);
                tft.drawString("Ex", btns_layout[4][2], top_button_text_y);
#if HAS_1_BUTTON
                // DIRECTION
                if (x == 5 && y == -1) {
                    tft.setTextColor(bruceConfig.bgColor, getComplementaryColor2(bruceConfig.bgColor));
                    tft.fillRect(
                        btns_layout[5][0],
                        2,
                        btns_layout[5][1],
                        KBLH,
                        getComplementaryColor2(bruceConfig.bgColor)
                    );
                } else if (!direction) {
                    tft.fillRect(btns_layout[5][0], 2, btns_layout[5][1], KBLH, TFT_DARKGREY);
                    tft.setTextColor(getComplementaryColor2(bruceConfig.bgColor), TFT_DARKGREY);
                } else tft.setTextColor(getComplementaryColor2(bruceConfig.bgColor), bruceConfig.bgColor);
                tft.drawString(direction ? "R/D" : "L/U", btns_layout[5][2], top_button_text_y);
#endif
            }

            // Prints the chars counter
            tft.setTextSize(FP);
            tft.setTextColor(getComplementaryColor2(bruceConfig.bgColor), bruceConfig.bgColor);
            String chars_counter = String(current_text.length()) + "/" + String(max_size);
            tft.fillRect(
                tftWidth - ((chars_counter.length() * LW * FP) + 20),
                counter_y,
                (chars_counter.length() * LW * FP) + 20,
                LH * FP,
                bruceConfig.bgColor
            ); // clear previous text
            tft.drawString(chars_counter, tftWidth - ((chars_counter.length() * LW * FP) + 10), counter_y);

            // Prints the title of the textbox, it should report what the user has to write in it
            tft.setTextColor(getComplementaryColor2(bruceConfig.bgColor), 0x5AAB);
            tft.drawString(
                textbox_title.substring(0, max_FP_size - chars_counter.length() - 1), 3, counter_y
            );

            // Drawing the textbox and the currently typed string
            tft.setTextSize(FM);
            // reset the text box if needed
            if (current_text.length() == (max_FM_size) || current_text.length() == (max_FM_size + 1) ||
                current_text.length() == (max_FP_size) || current_text.length() == (max_FP_size + 1))
                tft.fillRect(3, textbox_y, tftWidth - 3, TEXTBOX_H, bruceConfig.bgColor);
            // write the text
            tft.setTextColor(getComplementaryColor2(bruceConfig.bgColor));

#if UI_COMPACT
            int shown_len = current_text.length();
            if (shown_len > max_FP_size) shown_len = max_FP_size;
            String shown_text = mask_input ? repeatString(shown_len, "*")
                                           : current_text.substring(current_text.length() - shown_len);
            tft.fillRect(4, textbox_y + 1, tftWidth - 6, LH * FM, bruceConfig.bgColor);
            tft.drawString(shown_text, 5, textbox_text_y);
#else
            if (current_text.length() >
                max_FM_size) { // if the text is too long, we try to set the smaller font
                tft.setTextSize(FP);

                if (current_text.length() >
                    max_FP_size) { // if its still too long, we divide it into two lines
                    tft.drawString(
                        (mask_input ? repeatString(current_text.substring(0, max_FP_size).length(), "*")
                                    : current_text.substring(0, max_FP_size)),
                        5,
                        textbox_text_y
                    );
                    tft.drawString(
                        (mask_input ? repeatString(current_text.length() - max_FP_size, "*")
                                    : current_text.substring(max_FP_size, current_text.length())),
                        5,
                        textbox_text_y + LH * FP
                    );
                } else {
                    tft.drawString(
                        (mask_input ? repeatString(current_text.length(), "*") : current_text),
                        5,
                        textbox_text_y
                    );
                }
            } else {
                // else if it fits, just draw the text
                tft.drawString(
                    (mask_input ? repeatString(current_text.length(), "*") : current_text), 5, textbox_text_y
                );
            }
#endif
            // Draw the textbox border again(?)
            tft.drawRect(3, textbox_y, tftWidth - 3, TEXTBOX_H, bruceConfig.priColor); // typed string border

            tft.setTextColor(getComplementaryColor2(bruceConfig.bgColor), bruceConfig.bgColor);
            tft.setTextSize(FM);

            // Draw the actual keyboard
            for (int i = 0; i < KeyboardHeight; i++) {
                for (int j = 0; j < KeyboardWidth; j++) {
                    // key coordinates
                    int key_x = j * key_width;
                    int key_y = i * key_height + keyboard_start_y;

                    // Use the previous coordinates to redraw only the previous letter
                    if (old_x == j && old_y == i) {
                        tft.setTextColor(~bruceConfig.bgColor, bruceConfig.bgColor);
                        tft.fillRect(key_x, key_y, key_width, key_height, bruceConfig.bgColor);
                    }
                    // If selected, highlight it by changing font color and filling the back rectangle
                    if (x == j && y == i) {
                        tft.setTextColor(bruceConfig.bgColor, ~bruceConfig.bgColor);
                        tft.fillRect(key_x, key_y, key_width, key_height, ~bruceConfig.bgColor);
                    }

                    // Print the letters
                    if (!caps)
                        tft.drawString(String(keys[i][j][0]), key_x + text_offset_x, key_y + text_offset_y);
                    else tft.drawString(String(keys[i][j][1]), key_x + text_offset_x, key_y + text_offset_y);

                    // Return colors to normal to print the other letters
                    if (x == j && y == i) { tft.setTextColor(~bruceConfig.bgColor, bruceConfig.bgColor); }
                }
            }
            // backup key coordinates
            old_x = x;
            old_y = y;
            redraw = false;
        }

        // Cursor Handler
        if (current_text.length() > max_FM_size) {
            tft.setTextSize(FP);
            if (current_text.length() > (max_FP_size)) {
                cursor_y = textbox_text_y + LH * FP;
                cursor_x = 5 + (current_text.length() - max_FP_size) * LW * FP;
            } else {
                cursor_y = textbox_text_y;
                cursor_x = 5 + current_text.length() * LW * FP;
            }
        } else {
            cursor_y = textbox_text_y;
            cursor_x = 5 + current_text.length() * LW * FM;
        }
        // Prioritize Serial Input for navigation
        if (SerialCmdPress) { // only for Remote Control, if no type of input was detected on device
            if (check(SelPress)) {
                selection_made = true;
            }
            /* Next-Prev Btns to move in X axis (right-left) */
            else if (check(NextPress)) {
                NextPress = false;
                longNextPress = false;
                x++;
                if ((y < 0 && x >= buttons_number) || x >= KeyboardWidth) x = 0;
                redraw = true;
            }
            /* Down-Up Btns to move in Y axis */
            else if (check(PrevPress)) {
                PrevPress = false;
                longPrevPress = false;
                x--;
                if (y < 0 && x >= buttons_number) x = buttons_number - 1;
                else if (x < 0) x = KeyboardWidth - 1;
                redraw = true;
            }
            /* Down-Up Btns to move in Y axis */
            else if (check(DownPress)) {
                y++;
                if (y >= KeyboardHeight) { y = -1; }
                redraw = true;
            } else if (check(UpPress)) {
                y--;
                if (y < -1) y = KeyboardHeight - 1;
                redraw = true;
            }
            last_input_time = millis() + 100;
        }

        if (millis() - last_input_time > 250) { // INPUT DEBOUCING
            // waits at least 250ms before accepting another input, to prevent rapid involuntary repeats

#if defined(HAS_TOUCH) // CYD, Core2, CoreS3
#if defined(USE_TFT_eSPI_TOUCH)
            check(AnyKeyPress);
#endif
            if (touchPoint.pressed) {
                // Allow the bottom touch bar's Back / Home buttons to exit the keyboard cleanly.
                if (touchPoint.y >= tftHeight && EscPress) {
                    current_text = "\x1B";
                    touchPoint.Clear();
                    EscPress = false;
                    break;
                }
                // If using touchscreen and buttons_strings, reset the navigation states to avoid inconsistent
                // behavior, and reset the navigation coords to the OK button.
                SelPress = false;
                EscPress = false;
                NextPress = false;
                PrevPress = false;
                UpPress = false;
                DownPress = false;
                x = 0;
                y = -1;

                bool touchHandled = false;

                if (box_list[buttons_start_index].contain(touchPoint.x, touchPoint.y)) { // OK btn
                    break;
                }
                if (box_list[buttons_start_index + 1].contain(touchPoint.x, touchPoint.y)) { // CAPS btn
                    caps = !caps;
                    tft.fillRect(
                        0, keyboard_start_y, tftWidth, tftHeight - keyboard_start_y, bruceConfig.bgColor
                    );
                    touchHandled = true;
                }
                if (box_list[buttons_start_index + 2].contain(touchPoint.x, touchPoint.y)) { // DEL btn
                    if (current_text.length() > 0) {
                        handleDelete(current_text, cursor_x, cursor_y);
                        touchHandled = true;
                    }
                }
                if (box_list[buttons_start_index + 3].contain(touchPoint.x, touchPoint.y)) { // SPACE btn
                    if (current_text.length() < max_size) {
                        handleSpaceAdd(current_text, max_size);
                        touchHandled = true;
                    }
                }
                if (box_list[buttons_start_index + 4].contain(touchPoint.x, touchPoint.y)) { // BACK btn
                    current_text = "\x1B"; // ASCII ESC CHARACTER
                    break;
                }
#if HAS_1_BUTTON
                if (box_list[buttons_start_index + 5].contain(touchPoint.x, touchPoint.y)) { // DIRECTION btn
                    direction = !direction;
                    touchHandled = true;
                }
#endif
                for (k = 0; k < keyboard_boxes; k++) {
                    if (box_list[k].contain(touchPoint.x, touchPoint.y)) {
                        if (caps)
                            handleCharacterAdd(
                                current_text, box_list[k].key_sh, cursor_x, cursor_y, max_size, mask_input
                            );
                        else
                            handleCharacterAdd(
                                current_text, box_list[k].key, cursor_x, cursor_y, max_size, mask_input
                            );
                        touchHandled = true;
                        break;
                    }
                }

                if (touchHandled) {
                    wakeUpScreen();
                    touchPoint.Clear();
                    redraw = true;
                }
            }
#endif

#if HAS_1_BUTTON
            auto moveKeyboardCursorNext = [&]() {
                if (y < 0) {
                    x++;
                    if (x >= buttons_number) {
                        y = 0;
                        x = 0;
                    }
                } else {
                    x++;
                    if (x >= KeyboardWidth) {
                        x = 0;
                        y++;
                    }
                    if (y >= KeyboardHeight) { y = -1; }
                }
                redraw = true;
            };

            auto moveKeyboardCursorPrev = [&]() {
                if (y < 0) {
                    x--;
                    if (x >= buttons_number) x = buttons_number - 2;
                    if (x < 0) {
                        y = KeyboardHeight - 1;
                        x = KeyboardWidth - 1;
                    }
                } else {
                    x--;
                    if (x < 0) {
                        y--;
                        if (y < 0) {
                            y = -1;
                            x = buttons_number - 1;
                        } else {
                            x = KeyboardWidth - 1;
                        }
                    }
                }
                redraw = true;
            };

            if (check(EscPress)) {
                direction = !direction;
                redraw = true;
            }
            if (check(SelPress)) {
                selection_made = true;
            } else if (check(NextPress)) {
                if (direction) moveKeyboardCursorNext();
                else moveKeyboardCursorPrev();
            } else if (check(PrevPress)) {
                if (direction) {
                    y++;
                    if (y >= KeyboardHeight) { y = -1; }
                } else {
                    y--;
                    if (y < -1) y = KeyboardHeight - 1;
                }
                redraw = true;
            }
#elif defined(HAS_3_BUTTONS) // StickCs and Core
            if (check(SelPress)) {
                selection_made = true;
            } else {
                /* Down Btn to move in X axis (to the right) */
                if (longNextPress || NextPress) {
                    unsigned long now = millis();
                    if (!longNextPress) {
                        longNextPress = 1;
                        LongPress = true;
                        LongPressTmp = now;
                    }
                    delay(1); // does not work without it
                    // Check if the button is held long enough (long press)
                    if (now - LongPressTmp > 300) {
                        x--; // Long press action
                        longNextPress = 2;
                        LongPress = false;
                        check(NextPress);
                        LongPressTmp = now;
                    } else if (!NextPress) {
                        if (longNextPress != 2) x++; // Short press action
                        longNextPress = 0;
                    } else {
                        continue;
                    }
                    LongPress = false;
                    // delay(10);
                    if (y < 0 && x >= buttons_number) x = 0;
                    if (x >= KeyboardWidth) x = 0;
                    else if (x < 0) x = KeyboardWidth - 1;

                    // Skip over keys with '\0' value
                    if (y >= 0 && y < KeyboardHeight && x >= 0 && x < KeyboardWidth) {
                        while (keys[y][x][caps] == '\0') {
                            x++;
                            if (x >= KeyboardWidth) {
                                x = 0;
                                y++;
                                if (y >= KeyboardHeight) {
                                    y = -1;
                                    break;
                                }
                            }
                        }
                    }

                    redraw = true;
                }
                /* UP Btn to move in Y axis (Downwards) */
                if (longPrevPress || PrevPress) {
                    unsigned long now = millis();
                    if (!longPrevPress) {
                        longPrevPress = 1;
                        LongPress = true;
                        LongPressTmp = now;
                    }
                    delay(1); // does not work without it
                    // Check if the button is held long enough (long press)
                    if (now - LongPressTmp > 300) {
                        y--; // Long press action
                        longPrevPress = 2;
                        LongPress = false;
                        check(PrevPress);
                        LongPressTmp = now;
                    } else if (!PrevPress) {
                        if (longPrevPress != 2) y++; // Short press action
                        longPrevPress = 0;
                    } else {
                        continue;
                    }
                    LongPress = false;
                    if (y >= KeyboardHeight) {
                        y = -1;
                    } else if (y < -1) y = KeyboardHeight - 1;

                    // Skip over keys with '\0' value
                    if (y >= 0 && y < KeyboardHeight && x >= 0 && x < KeyboardWidth) {
                        while (keys[y][x][caps] == '\0') {
                            y++;
                            if (y >= KeyboardHeight) {
                                y = -1;
                                break;
                            }
                        }
                    }

                    redraw = true;
                }
            }
#elif defined(NO_LR_BUTTONS) // 4 physical buttons: UP/DOWN walk the layout, OK selects, BACK cancels
            if (check(EscPress)) {
                y = -1;
                x = buttons_number - 1;
                selection_made = true;
            } else if (check(SelPress)) {
                selection_made = true;
            } else if (check(DownPress) || check(NextPress)) {
                if (y < 0) {
                    x++;
                    if (x >= buttons_number) {
                        y = 0;
                        x = 0;
                    }
                } else {
                    x++;
                    if (x >= KeyboardWidth) {
                        x = 0;
                        y++;
                    }
                    if (y >= KeyboardHeight) {
                        y = -1;
                        x = 0;
                    }
                }
                while (y >= 0 && y < KeyboardHeight && keys[y][x][caps] == '\0') {
                    x++;
                    if (x >= KeyboardWidth) {
                        x = 0;
                        y++;
                    }
                    if (y >= KeyboardHeight) {
                        y = -1;
                        x = 0;
                        break;
                    }
                }
                redraw = true;
            } else if (check(UpPress) || check(PrevPress)) {
                if (y < 0) {
                    x--;
                    if (x < 0) {
                        y = KeyboardHeight - 1;
                        x = KeyboardWidth - 1;
                    }
                } else {
                    x--;
                    if (x < 0) {
                        x = KeyboardWidth - 1;
                        y--;
                    }
                    if (y < 0) {
                        y = -1;
                        x = buttons_number - 1;
                    }
                }
                while (y >= 0 && y < KeyboardHeight && keys[y][x][caps] == '\0') {
                    x--;
                    if (x < 0) {
                        x = KeyboardWidth - 1;
                        y--;
                    }
                    if (y < 0) {
                        y = -1;
                        x = buttons_number - 1;
                        break;
                    }
                }
                redraw = true;
            }
#elif defined(HAS_5_BUTTONS) // Smoochie and Marauder-Mini
            if (check(SelPress)) {
                selection_made = true;
            } else {
                /* Down Btn to move in X axis (to the right) */
                if (check(NextPress)) {
                    x++;
                    if ((y < 0 && x >= buttons_number) || x >= KeyboardWidth) x = 0;

                    // Skip over keys with '\0' value
                    if (y >= 0 && y < KeyboardHeight && x >= 0 && x < KeyboardWidth) {
                        while (keys[y][x][caps] == '\0') {
                            x++;
                            if (x >= KeyboardWidth) {
                                x = 0;
                                y++;
                                if (y >= KeyboardHeight) {
                                    y = -1;
                                    break;
                                }
                            }
                        }
                    }

                    redraw = true;
                }
                if (check(PrevPress)) {
                    x--;
                    if (y < 0 && x >= buttons_number) x = buttons_number - 1;
                    else if (x < 0) x = KeyboardWidth - 1;

                    // Skip over keys with '\0' value when moving backwards
                    if (y >= 0 && y < KeyboardHeight && x >= 0 && x < KeyboardWidth) {
                        while (keys[y][x][caps] == '\0') {
                            x--;
                            if (x < 0) {
                                x = KeyboardWidth - 1;
                                y--;
                                if (y < 0) {
                                    y = -1;
                                    x = buttons_number - 1;
                                    break;
                                }
                            }
                        }
                    }

                    redraw = true;
                }
                /* UP Btn to move in Y axis (Downwards) */
                if (check(DownPress)) {
                    y++;
                    if (y > KeyboardHeight - 1) { y = -1; }

                    // Skip over keys with '\0' value
                    if (y >= 0 && y < KeyboardHeight && x >= 0 && x < KeyboardWidth) {
                        while (keys[y][x][caps] == '\0') {
                            y++;
                            if (y >= KeyboardHeight) {
                                y = -1;
                                break;
                            }
                        }
                    }

                    redraw = true;
                }
                if (check(UpPress)) {
                    y--;
                    if (y < -1) y = KeyboardHeight - 1;

                    // Skip over keys with '\0' value when moving upwards
                    if (y >= 0 && y < KeyboardHeight && x >= 0 && x < KeyboardWidth) {
                        while (keys[y][x][caps] == '\0') {
                            y--;
                            if (y < 0) {
                                y = -1;
                                break;
                            }
                        }
                    }

                    redraw = true;
                }
            }
#elif defined(HAS_KEYBOARD)  // Cardputer, T-Deck and T-LoRa-Pager
            if (KeyStroke.pressed) {
                wakeUpScreen();
                tft.setCursor(cursor_x, cursor_y);
                String keyStr = "";
                for (auto i : KeyStroke.word) {
                    if (keyStr != "") {
                        keyStr = keyStr + "+" + i;
                    } else {
                        keyStr += i;
                    }
                }

                if (current_text.length() < max_size && !KeyStroke.enter && !KeyStroke.del) {
                    current_text += keyStr;
                    if (current_text.length() != (max_FM_size + 1) &&
                        current_text.length() != (max_FM_size + 1))
                        tft.print(keyStr.c_str());
                    cursor_x = tft.getCursorX();
                    cursor_y = tft.getCursorY();
                    if (current_text.length() == (max_FM_size + 1)) redraw = true;
                    if (current_text.length() == (max_FP_size + 1)) redraw = true;
                }
                if (KeyStroke.del && current_text.length() > 0) { // delete 0x08
                    // Handle backspace key
                    current_text.remove(current_text.length() - 1);
                    int fontSize = FM;
                    if (current_text.length() > max_FP_size) {
                        tft.setTextSize(FP);
                        fontSize = FP;
                    } else tft.setTextSize(FM);
                    tft.setCursor((cursor_x - fontSize * LW), cursor_y);
                    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
                    tft.print(" ");
                    tft.setTextColor(getComplementaryColor2(bruceConfig.bgColor), 0x5AAB);
                    tft.setCursor(cursor_x - fontSize * LW, cursor_y);
                    cursor_x = tft.getCursorX();
                    cursor_y = tft.getCursorY();
                    if (current_text.length() == max_FM_size) redraw = true;
                    if (current_text.length() == max_FP_size) redraw = true;
                }
                if (KeyStroke.enter) { break; }
                KeyStroke.Clear();
            }
#if !defined(T_LORA_PAGER)   // T-LoRa-Pager does not have a select button
            if (check(SelPress)) break;
#endif
#endif

#if defined(HAS_ENCODER) // T-Embed and T-LoRa-Pager and WaveSentry
                         // WaveSentry has Touchscreen and Encoder, but the touchscreen is prioritized
                         // if touchscreen is pressed, ignore the encoder input
#if !defined(HAS_TOUCH)
            LongPress = true;
#endif
            if ((check(SelPress) || selection_made) && touchPoint.pressed == false) {
                LongPress = false;
                selection_made = true;
            } else {
                /* NEXT "Btn" to move forward on th X axis (to the right) */
                // if ESC is pressed while NEXT or PREV is received, then we navigate on the Y axis instead
                if (check(NextPress) && touchPoint.pressed == false) {
                    if (EscPress) {
                        y++;
                    } else if ((x >= buttons_number - 1 && y <= -1) || (x >= KeyboardWidth - 1 && y >= 0)) {
                        // if we are at the end of the current line
                        y++;   // next line
                        x = 0; // reset to first key
                    } else x++;

                    if (y >= KeyboardHeight)
                        y = -1; // if we are at the end of the keyboard, then return to the top

                    // If we move to a new line using the ESC-press navigation and the previous x coordinate
                    // is greater than the number of available buttons_strings on the new line, reset x to
                    // avoid out-of-bounds behavior, this can only happen when switching to the first line, as
                    // the others have all the same number of keys
                    if (y == -1 && x >= buttons_number) x = 0;

                    // Skip over keys with '\0' value
                    if (y >= 0 && y < KeyboardHeight && x >= 0 && x < KeyboardWidth) {
                        while (keys[y][x][caps] == '\0') {
                            x++;
                            if (x >= KeyboardWidth) {
                                x = 0;
                                y++;
                                if (y >= KeyboardHeight) {
                                    y = -1;
                                    break;
                                }
                            }
                        }
                    }

                    redraw = true;
                }
                /* PREV "Btn" to move backwards on th X axis (to the left) */
                if (check(PrevPress) && touchPoint.pressed == false) {
                    if (EscPress) {
                        y--;
                    } else if (x <= 0) {
                        y--;
                        if (y == -1) x = buttons_number - 1;
                        else x = KeyboardWidth - 1;
                    } else x--;

                    if (y < -1) { // go back to the bottom right of the keyboard
                        y = KeyboardHeight - 1;
                        x = KeyboardWidth - 1;
                    }
                    // else if (y == -1 && x >= buttons_number) x = buttons_number - 1;
                    // else if (x < 0) x = KeyboardWidth - 1;

                    // Skip over keys with '\0' value when moving backwards
                    if (y >= 0 && y < KeyboardHeight && x >= 0 && x < KeyboardWidth) {
                        while (keys[y][x][caps] == '\0') {
                            x--;
                            if (x < 0) {
                                x = KeyboardWidth - 1;
                                y--;
                                if (y < 0) {
                                    y = -1;
                                    x = buttons_number - 1;
                                    break;
                                }
                            }
                        }
                    }

                    redraw = true;
                }
            }
#endif
        } // end of physical input detection
        if (selection_made) { // if something was selected then handle it
            selection_made = false;

            char selected_char = (y == -1) ? ' ' : keys[y][x][caps];

            if (selected_char == '\0') { continue; } // if we selected a key which have the value of

            KeyboardAction action = handleKeyboardSelection(
                x, y, current_text, caps, direction, cursor_x, cursor_y, max_size, selected_char, mask_input
            );

            if (action == KEYBOARD_OK) { // OK BTN
                break;
            } else if (action == KEYBOARD_CANCEL) { // BACK BTN
                current_text = "\x1B";              // ASCII ESC CHARACTER
                break;
            } else if (action == KEYBOARD_REDRAW) {
                redraw = true;
            }

            last_input_time = millis();
        }
    }

    // Resets screen when finished writing
    tft.fillScreen(bruceConfig.bgColor);
    resetTftDisplay();

    return current_text;
}

#if defined(HAS_TOUCH) && !UI_COMPACT
namespace {
enum TouchKbMode : uint8_t {
    KB_MODE_ABC = 0,
    KB_MODE_NUM = 1,
    KB_MODE_SYM = 2,
    KB_MODE_HEX = 3,
};

enum TouchKeyAct : uint8_t {
    TK_CHAR = 0,
    TK_BKSP,
    TK_SHIFT,
    TK_SPACE,
    TK_OK,
    TK_ESC,
    TK_MODE_ABC,
    TK_MODE_NUM,
    TK_MODE_SYM,
    TK_SYM_PAGE,
};

struct TouchKey {
    int16_t x;
    int16_t y;
    int16_t w;
    int16_t h;
    char ch;
    const char *label;
    TouchKeyAct act;
};

struct TouchKbGuard {
    bool prevDirect;
    bool prevKb;
    TouchKbGuard() : prevDirect(directTouchMenuActive), prevKb(touchKeyboardActive) {
        directTouchMenuActive = true;
        touchKeyboardActive = true;
    }
    ~TouchKbGuard() {
        directTouchMenuActive = prevDirect;
        touchKeyboardActive = prevKb;
    }
};

static inline bool isDark565(uint16_t c) {
    int r = (c >> 11) & 0x1F;
    int g = (c >> 5) & 0x3F;
    int b = c & 0x1F;
    return (r * 2 + g + b) < 60;
}

static inline TouchKey makeCharKey(char c) { return {0, 0, 0, 0, c, nullptr, TK_CHAR}; }
static inline TouchKey makeActKey(const char *label, TouchKeyAct act) {
    return {0, 0, 0, 0, 0, label, act};
}
static inline bool keyContains(const TouchKey &k, int tx, int ty) {
    return tx >= k.x && tx < (k.x + k.w) && ty >= k.y && ty < (k.y + k.h);
}

static String touchKeyboard(
    String current_text, int max_size, String textbox_title, bool mask_input, TouchKbMode initialMode,
    bool lockMode
) {
    TouchKbGuard guard;
    resetTftDisplay();

    // Use the entire physical display (including bottom TOUCH_FOOTER_H area) for big finger-friendly keys.
    const int fullW = tft.width();
    const int fullH = tft.height();
    const bool portrait = (fullW < 280);
    const int gridY = 43;
    const int gridH = fullH - 45;

    const uint16_t bgCol = bruceConfig.bgColor;
    const bool darkBg = isDark565(bgCol);
    const uint16_t charFill = darkBg ? 0x18C3 : 0xDEFB;
    const uint16_t fnFill = darkBg ? 0x2945 : 0xC618;
    const uint16_t okFill = darkBg ? 0x04A2 : 0x0420;
    const uint16_t escFill = darkBg ? 0x8000 : 0xB800;
    const uint16_t keyBorder = darkBg ? 0x5AEB : 0x7BEF;
    const uint16_t keyText = darkBg ? TFT_WHITE : TFT_BLACK;
    const uint16_t boxFill = darkBg ? 0x0841 : 0xFFFF;
    const uint16_t accent = bruceConfig.priColor;
    const uint16_t accentText = getComplementaryColor2(accent);

    TouchKbMode mode = initialMode;
    bool caps = false;
    uint8_t symPage = 0;
    bool lastCharShown = false;
    unsigned long unmaskUntilMs = 0;
    std::vector<TouchKey> keys;
    keys.reserve(40);

    const TouchKey bkspKey = {(int16_t)(fullW - 47), 13, 44, 28, 0, "<-", TK_BKSP};
    const int inputX = 3;
    const int inputY = 13;
    const int inputW = fullW - 53;
    const int inputH = 28;

    auto modeTag = [&]() -> const char * {
        switch (mode) {
            case KB_MODE_NUM: return "123";
            case KB_MODE_SYM: return (symPage == 0) ? "#+=" : "SYM";
            case KB_MODE_HEX: return "HEX";
            default: return caps ? "ABC" : "abc";
        }
    };

    auto drawKey = [&](const TouchKey &k, bool pressed) {
        int rx = k.x + 1;
        int ry = k.y + 1;
        int rw = k.w - 2;
        int rh = k.h - 2;
        if (rw < 4 || rh < 4) return;

        uint16_t fill = charFill;
        uint16_t border = keyBorder;
        uint16_t fg = keyText;

        if (pressed) {
            fill = accent;
            border = TFT_WHITE;
            fg = accentText;
        } else if (k.act == TK_OK) {
            fill = okFill;
            border = darkBg ? 0x07E0 : 0x0320;
            fg = TFT_WHITE;
        } else if (k.act == TK_ESC) {
            fill = escFill;
            border = darkBg ? 0xF800 : 0x8000;
            fg = TFT_WHITE;
        } else if (k.act == TK_SHIFT && caps) {
            fill = accent;
            border = TFT_WHITE;
            fg = accentText;
        } else if (k.act != TK_CHAR && k.act != TK_SPACE) {
            fill = fnFill;
        }

        tft.fillRoundRect(rx, ry, rw, rh, 5, fill);
        tft.drawRoundRect(rx, ry, rw, rh, 5, border);

        char charBuf[2] = {0, 0};
        const char *text = k.label;
        if (k.act == TK_CHAR) {
            char c = k.ch;
            if (mode == KB_MODE_ABC && caps && c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
            charBuf[0] = c;
            text = charBuf;
        } else if (k.act == TK_SHIFT) {
            text = caps ? "CAPS" : "Shift";
        } else if (k.act == TK_SYM_PAGE) {
            text = (symPage == 0) ? "1/2" : "2/2";
        }
        if (!text) text = "";

        int tlen = (int)strlen(text);
        int textSize = FM;
        if (k.act == TK_CHAR && k.ch >= '0' && k.ch <= '9' && k.w >= 50 && k.h >= 44) {
            textSize = FG;
        } else if (tlen * LW * FM > (k.w - 6)) {
            textSize = FP;
        }

        tft.setTextSize(textSize);
        tft.setTextColor(fg, fill);
        tft.setTextDatum(MC_DATUM);
        tft.drawString(text, rx + rw / 2, ry + rh / 2 + 1);
        tft.setTextDatum(0);
    };

    auto drawHeader = [&]() {
        // Title & mode/count row (y = 0..12)
        tft.fillRect(0, 0, fullW, 13, bgCol);
        String badge = String(modeTag()) + " " + String(current_text.length()) + "/" + String(max_size);
        int badgeW = (int)badge.length() * LW * FP + 6;
        int maxTitleChars = (fullW - badgeW - 8) / (LW * FP);
        if (maxTitleChars < 0) maxTitleChars = 0;

        tft.setTextSize(FP);
        tft.setTextDatum(TL_DATUM);
        tft.setTextColor(getComplementaryColor2(bgCol), bgCol);
        if (maxTitleChars > 0) {
            tft.drawString(textbox_title.substring(0, maxTitleChars), 4, 2);
        }
        tft.setTextDatum(TR_DATUM);
        tft.setTextColor(accent, bgCol);
        tft.drawString(badge, fullW - 4, 2);
        tft.setTextDatum(0);

        // Input box (y = 13..41)
        tft.fillRoundRect(inputX, inputY, inputW, inputH, 5, boxFill);
        tft.drawRoundRect(inputX, inputY, inputW, inputH, 5, accent);

        String shown;
        shown.reserve(current_text.length());
        int len = (int)current_text.length();
        for (int i = 0; i < len; i++) {
            if (mask_input && !(lastCharShown && i == len - 1)) shown += '*';
            else shown += current_text[i];
        }

        int charW = LW * FM;
        int maxChars = (inputW - 14) / charW;
        if (maxChars < 1) maxChars = 1;
        bool showCursor = (len < max_size);
        int reserveCursor = showCursor ? 1 : 0;
        if ((int)shown.length() > maxChars - reserveCursor) {
            int keep = maxChars - reserveCursor;
            if (keep < 1) keep = 1;
            shown = shown.substring((int)shown.length() - keep);
        }

        tft.setTextSize(FM);
        tft.setTextDatum(ML_DATUM);
        tft.setTextColor(keyText, boxFill);
        int textX = inputX + 6;
        int textY = inputY + inputH / 2 + 1;
        if (shown.length() > 0) tft.drawString(shown, textX, textY);
        if (showCursor) {
            tft.setTextColor(accent, boxFill);
            tft.drawString("_", textX + (int)shown.length() * charW, textY);
        }
        tft.setTextDatum(0);

        // Dedicated top-right Backspace button
        drawKey(bkspKey, false);
    };

    auto rowY = [&](int r, int totalRows) -> int { return gridY + (r * gridH) / totalRows; };
    auto rowH = [&](int r, int totalRows) -> int { return rowY(r + 1, totalRows) - rowY(r, totalRows); };

    auto addWeightedRow = [&](int y, int h, const std::vector<TouchKey> &items,
                              const std::vector<int> &weights) {
        int totalW = 0;
        for (int w : weights) totalW += w;
        int curX = 0;
        int accW = 0;
        for (size_t i = 0; i < items.size(); i++) {
            accW += weights[i];
            int nextX = (i + 1 == items.size()) ? fullW : (accW * fullW) / totalW;
            TouchKey k = items[i];
            k.x = curX;
            k.y = y;
            k.w = nextX - curX;
            k.h = h;
            keys.push_back(k);
            curX = nextX;
        }
    };

    auto addCharRow = [&](int y, int h, const char *chars) {
        std::vector<TouchKey> items;
        std::vector<int> weights;
        for (const char *p = chars; *p != '\0'; p++) {
            items.push_back(makeCharKey(*p));
            weights.push_back(1);
        }
        addWeightedRow(y, h, items, weights);
    };

    auto buildLayout = [&]() {
        keys.clear();
        if (mode == KB_MODE_ABC) {
            if (portrait) {
                const int rows = 6;
                addCharRow(rowY(0, rows), rowH(0, rows), "abcdef");
                addCharRow(rowY(1, rows), rowH(1, rows), "ghijkl");
                addCharRow(rowY(2, rows), rowH(2, rows), "mnopqr");
                addCharRow(rowY(3, rows), rowH(3, rows), "stuvwx");
                addWeightedRow(
                    rowY(4, rows),
                    rowH(4, rows),
                    {makeActKey("Shift", TK_SHIFT), makeCharKey('y'), makeCharKey('z'),
                     makeActKey("<-", TK_BKSP)},
                    {2, 1, 1, 2}
                );
                addWeightedRow(
                    rowY(5, rows),
                    rowH(5, rows),
                    {makeActKey("Esc", TK_ESC), makeActKey("123", TK_MODE_NUM),
                     makeActKey("#+=", TK_MODE_SYM), makeActKey("SPC", TK_SPACE),
                     makeActKey("OK", TK_OK)},
                    {44, 48, 46, 54, 48}
                );
            } else {
                const int rows = 4;
                String lang = bruceConfig.keyboardLang;
                if (lang == "AZERTY") {
                    addCharRow(rowY(0, rows), rowH(0, rows), "azertyuiop");
                    addCharRow(rowY(1, rows), rowH(1, rows), "qsdfghjklm");
                    std::vector<TouchKey> r2;
                    std::vector<int> w2;
                    r2.push_back(makeActKey("Shift", TK_SHIFT));
                    w2.push_back(52);
                    const char *mid = "wxcvbn";
                    for (const char *p = mid; *p != '\0'; p++) {
                        r2.push_back(makeCharKey(*p));
                        w2.push_back(36);
                    }
                    r2.push_back(makeActKey("<-", TK_BKSP));
                    w2.push_back(52);
                    addWeightedRow(rowY(2, rows), rowH(2, rows), r2, w2);
                } else {
                    const char *r0 = (lang == "QWERTZ") ? "qwertzuiop" : "qwertyuiop";
                    const char *r1 = "asdfghjkl";
                    const char *r2s = (lang == "QWERTZ") ? "yxcvbnm" : "zxcvbnm";
                    addCharRow(rowY(0, rows), rowH(0, rows), r0);
                    addCharRow(rowY(1, rows), rowH(1, rows), r1);
                    std::vector<TouchKey> r2;
                    std::vector<int> w2;
                    r2.push_back(makeActKey("Shift", TK_SHIFT));
                    w2.push_back(48);
                    for (const char *p = r2s; *p != '\0'; p++) {
                        r2.push_back(makeCharKey(*p));
                        w2.push_back(32);
                    }
                    r2.push_back(makeActKey("<-", TK_BKSP));
                    w2.push_back(48);
                    addWeightedRow(rowY(2, rows), rowH(2, rows), r2, w2);
                }
                addWeightedRow(
                    rowY(3, rows),
                    rowH(3, rows),
                    {makeActKey("Esc", TK_ESC), makeActKey("123", TK_MODE_NUM),
                     makeActKey("#+=", TK_MODE_SYM), makeActKey("Space", TK_SPACE),
                     makeActKey("OK", TK_OK)},
                    {50, 62, 58, 92, 58}
                );
            }
        } else if (mode == KB_MODE_NUM) {
            const int rows = 4;
            if (!lockMode) {
                addCharRow(rowY(0, rows), rowH(0, rows), "123-");
                addCharRow(rowY(1, rows), rowH(1, rows), "456.");
                addCharRow(rowY(2, rows), rowH(2, rows), "789_");
                addWeightedRow(
                    rowY(3, rows),
                    rowH(3, rows),
                    {makeActKey("Esc", TK_ESC), makeActKey("ABC", TK_MODE_ABC), makeCharKey('0'),
                     makeActKey("#+=", TK_MODE_SYM), makeActKey("OK", TK_OK)},
                    portrait ? std::vector<int>{46, 50, 52, 46, 46}
                             : std::vector<int>{54, 66, 76, 64, 60}
                );
            } else {
                addCharRow(rowY(0, rows), rowH(0, rows), "123");
                addCharRow(rowY(1, rows), rowH(1, rows), "456");
                addCharRow(rowY(2, rows), rowH(2, rows), "789");
                addWeightedRow(
                    rowY(3, rows),
                    rowH(3, rows),
                    {makeActKey("Esc", TK_ESC), makeCharKey('-'), makeCharKey('0'), makeCharKey('.'),
                     makeActKey("OK", TK_OK)},
                    portrait ? std::vector<int>{46, 46, 56, 46, 46}
                             : std::vector<int>{56, 60, 88, 60, 56}
                );
            }
        } else if (mode == KB_MODE_SYM) {
            const int rows = 4;
            if (symPage == 0) {
                addCharRow(rowY(0, rows), rowH(0, rows), "!@#$%&");
                addCharRow(rowY(1, rows), rowH(1, rows), "*()-_+");
                addCharRow(rowY(2, rows), rowH(2, rows), "=/?:;.");
            } else {
                addCharRow(rowY(0, rows), rowH(0, rows), "'\",<>~");
                addCharRow(rowY(1, rows), rowH(1, rows), "`\\|[]^");
                addCharRow(rowY(2, rows), rowH(2, rows), "{}+-_/");
            }
            addWeightedRow(
                rowY(3, rows),
                rowH(3, rows),
                {makeActKey("Esc", TK_ESC), makeActKey("ABC", TK_MODE_ABC),
                 makeActKey("123", TK_MODE_NUM), makeActKey("1/2", TK_SYM_PAGE),
                 makeActKey("OK", TK_OK)},
                portrait ? std::vector<int>{44, 50, 48, 50, 48} : std::vector<int>{50, 66, 62, 76, 66}
            );
        } else { // KB_MODE_HEX
            const int rows = 5;
            addCharRow(rowY(0, rows), rowH(0, rows), "123A");
            addCharRow(rowY(1, rows), rowH(1, rows), "456B");
            addCharRow(rowY(2, rows), rowH(2, rows), "789C");
            addCharRow(rowY(3, rows), rowH(3, rows), "0DEF");
            addWeightedRow(
                rowY(4, rows),
                rowH(4, rows),
                {makeActKey("Esc", TK_ESC), makeCharKey(':'), makeActKey("<-", TK_BKSP),
                 makeActKey("OK", TK_OK)},
                {1, 1, 1, 1}
            );
        }
    };

    auto drawAll = [&]() {
        tft.fillScreen(bgCol);
        drawHeader();
        for (const auto &k : keys) drawKey(k, false);
    };

    auto clearInputFlags = [&]() {
        touchPoint.Clear();
        AnyKeyPress = false;
        SelPress = false;
        EscPress = false;
        NextPress = false;
        PrevPress = false;
        UpPress = false;
        DownPress = false;
    };

    clearInputFlags();
    buildLayout();
    drawAll();

    const unsigned long openTs = millis();
    bool redrawAll = false;
    bool done = false;

    while (!done) {
        if (returnToMenu || check(EscPress)) {
            current_text = "\x1B";
            break;
        }

        if (lastCharShown && (long)(millis() - unmaskUntilMs) >= 0) {
            lastCharShown = false;
            drawHeader();
        }

        if (redrawAll) {
            drawAll();
            redrawAll = false;
        }

#if defined(USE_TFT_eSPI_TOUCH)
        check(AnyKeyPress);
#endif
        if (touchPoint.pressed) {
            int tx = touchPoint.x;
            int ty = touchPoint.y;
            clearInputFlags();
            previousMillis = millis();

            // Ignore residual touch from opening the keyboard.
            if (millis() - openTs < 150) {
                vTaskDelay(pdMS_TO_TICKS(10));
                continue;
            }

            const TouchKey *hit = nullptr;
            if (keyContains(bkspKey, tx, ty)) {
                hit = &bkspKey;
            } else {
                for (const auto &k : keys) {
                    if (keyContains(k, tx, ty)) {
                        hit = &k;
                        break;
                    }
                }
            }

            if (hit != nullptr) {
                drawKey(*hit, true);
                bool exitNow = false;
                bool relayout = false;
                bool headerChanged = false;

                switch (hit->act) {
                    case TK_CHAR:
                        if ((int)current_text.length() < max_size) {
                            char c = hit->ch;
                            if (mode == KB_MODE_ABC && caps && c >= 'a' && c <= 'z') {
                                c = (char)(c - 'a' + 'A');
                            }
                            current_text += c;
                            if (mask_input) {
                                lastCharShown = true;
                                unmaskUntilMs = millis() + 900;
                            }
                            headerChanged = true;
                        }
                        break;
                    case TK_SPACE:
                        if ((int)current_text.length() < max_size) {
                            current_text += ' ';
                            if (mask_input) {
                                lastCharShown = false;
                            }
                            headerChanged = true;
                        }
                        break;
                    case TK_BKSP:
                        if (current_text.length() > 0) {
                            current_text.remove(current_text.length() - 1);
                            lastCharShown = false;
                            headerChanged = true;
                        }
                        break;
                    case TK_SHIFT:
                        caps = !caps;
                        relayout = true;
                        break;
                    case TK_MODE_ABC:
                        if (!lockMode) {
                            mode = KB_MODE_ABC;
                            buildLayout();
                            relayout = true;
                        }
                        break;
                    case TK_MODE_NUM:
                        if (!lockMode) {
                            mode = KB_MODE_NUM;
                            buildLayout();
                            relayout = true;
                        }
                        break;
                    case TK_MODE_SYM:
                        if (!lockMode) {
                            mode = KB_MODE_SYM;
                            symPage = 0;
                            buildLayout();
                            relayout = true;
                        }
                        break;
                    case TK_SYM_PAGE:
                        symPage = (symPage == 0) ? 1 : 0;
                        buildLayout();
                        relayout = true;
                        break;
                    case TK_OK:
                        exitNow = true;
                        done = true;
                        break;
                    case TK_ESC:
                        current_text = "\x1B";
                        exitNow = true;
                        done = true;
                        break;
                }

                vTaskDelay(pdMS_TO_TICKS(40));
                if (!exitNow) {
                    if (relayout) {
                        redrawAll = true;
                    } else {
                        drawKey(*hit, false);
                        if (headerChanged) drawHeader();
                    }
                }
            }
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }

    // Drain any residual touch release before returning to the caller screen.
    vTaskDelay(pdMS_TO_TICKS(120));
    clearInputFlags();
    tft.fillScreen(bgCol);
    resetTftDisplay();
    return current_text;
}
} // namespace
#endif

/// Opens a simple option menu to select the keyboard layout/language.
/// The choice is stored in bruceConfig.keyboardLang and saved to flash.
void setKeyboardLanguage() {
    std::vector<Option> langOptions = {
        {"QWERTY (English)",
         []() {
             bruceConfig.keyboardLang = "QWERTY";
             bruceConfig.saveFile();
         }                           },
        {"AZERTY (Français)",
         []() {
             bruceConfig.keyboardLang = "AZERTY";
             bruceConfig.saveFile();
         }                           },
        {"QWERTZ (Deutsch)",
         []() {
             bruceConfig.keyboardLang = "QWERTZ";
             bruceConfig.saveFile();
         }                           },
        {"Back",              []() {}},
    };

    // Show current selection in the title
    String title = String("Keyboard: ") + bruceConfig.keyboardLang;
    loopOptions(langOptions, MENU_TYPE_SUBMENU, title.c_str());
}

/// This calls the keyboard. The keyset is chosen based on bruceConfig.keyboardLang.
/// Supported values: "QWERTY" (default), "AZERTY" (French), "QWERTZ" (German).
/// Returns the user typed string, or the ASCII ESC character if cancelled.
String keyboard(String current_text, int max_size, String textbox_title, bool mask_input) {
#if defined(HAS_TOUCH) && !UI_COMPACT
    return touchKeyboard(current_text, max_size, textbox_title, mask_input, KB_MODE_ABC, false);
#else
    String lang = bruceConfig.keyboardLang;
    if (lang == "AZERTY") {
        return generalKeyboard<azerty_keyboard_height, azerty_keyboard_width>(
            current_text, max_size, textbox_title, azerty_keyset, mask_input
        );
    } else if (lang == "QWERTZ") {
        return generalKeyboard<qwertz_keyboard_height, qwertz_keyboard_width>(
            current_text, max_size, textbox_title, qwertz_keyset, mask_input
        );
    } else {
        // Default: QWERTY
        return generalKeyboard<qwerty_keyboard_height, qwerty_keyboard_width>(
            current_text, max_size, textbox_title, qwerty_keyset, mask_input
        );
    }
#endif
}

/// This calls a keyboard with the characters useful to write hexadecimal codes.
/// Returns the user typed strings, return the ASCII ESC character if the operation was cancelled
String hex_keyboard(String current_text, int max_size, String textbox_title, bool mask_input) {
#if defined(HAS_TOUCH) && !UI_COMPACT
    return touchKeyboard(current_text, max_size, textbox_title, mask_input, KB_MODE_HEX, true);
#else
    return generalKeyboard<hex_keyboard_height, hex_keyboard_width>(
        current_text, max_size, textbox_title, hex_keyset, mask_input
    );
#endif
}

/// This calls a numbers only keyboard. Returns the user typed strings, return the ASCII ESC character
/// if the operation was cancelled
String num_keyboard(String current_text, int max_size, String textbox_title, bool mask_input) {
#if defined(HAS_TOUCH) && !UI_COMPACT
    return touchKeyboard(current_text, max_size, textbox_title, mask_input, KB_MODE_NUM, true);
#else
    return generalKeyboard<numpad_keyboard_height, numpad_keyboard_width>(
        current_text, max_size, textbox_title, numpad_keyset, mask_input
    );
#endif
}

void powerOff() { displayWarning("Not available", true); }
void goToDeepSleep() {
#if DEEPSLEEP_WAKEUP_PIN >= 0

#if SOC_PM_SUPPORT_EXT0_WAKEUP
    esp_sleep_enable_ext0_wakeup((gpio_num_t)DEEPSLEEP_WAKEUP_PIN, DEEPSLEEP_PIN_ACT);
#elif SOC_PM_SUPPORT_EXT1_WAKEUP
    esp_sleep_enable_ext1_wakeup((gpio_num_t)DEEPSLEEP_WAKEUP_PIN, ESP_EXT1_WAKEUP_ANY_LOW);
#endif
    esp_deep_sleep_start();
#else
    displayWarning("Not available", true);
#endif
}

void checkReboot() {}
