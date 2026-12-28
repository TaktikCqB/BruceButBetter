#include "main_menu.h"
#include "display.h"
#include "utils.h"
#include <algorithm>
#include <globals.h>

MainMenu::MainMenu() {
    _menuItems = {
        &wifiMenu,
        &bleMenu,
        &fileMenu,
        &configMenu,
    };

    _totalItems = _menuItems.size();
}

MainMenu::~MainMenu() {}

#if defined(HAS_TOUCH) && !UI_COMPACT
struct MainTileRect {
    int x;
    int y;
    int w;
    int h;
};

static MainTileRect getMainTileRect(int idx, int total) {
    MainTileRect r = {0, 0, 0, 0};
    if (total <= 0 || idx < 0 || idx >= total) return r;

    const int marginX = 6;
    const int gapX = 8;
    const int gapY = 6;
    const int topY = STATUS_BAR_HEIGHT + 2;
    const int availH = tftHeight - topY - 4;
    const int colW = (tftWidth - 2 * marginX - gapX) / 2;

    if (total <= 2) {
        r.w = (total == 1) ? (tftWidth - 2 * marginX) : colW;
        r.h = availH;
        r.x = marginX + idx * (colW + gapX);
        r.y = topY;
        return r;
    }

    const int topPct = (tftHeight > tftWidth) ? 58 : 65;
    const int topH = (availH - gapY) * topPct / 100;
    const int botH = availH - gapY - topH;
    if (idx < 2) {
        r.x = marginX + idx * (colW + gapX);
        r.y = topY;
        r.w = colW;
        r.h = topH;
    } else {
        const int botIdx = idx - 2;
        const int botCount = total - 2;
        const int botW = (botCount == 1) ? (tftWidth - 2 * marginX) : colW;
        r.x = marginX + botIdx * (colW + gapX);
        r.y = topY + topH + gapY;
        r.w = botW;
        r.h = botH;
    }
    return r;
}

int mainMenuHitTile(int tx, int ty, int total) {
    if (ty >= tftHeight) return -1;
    for (int i = 0; i < total; ++i) {
        MainTileRect r = getMainTileRect(i, total);
        if (tx >= r.x && tx <= r.x + r.w && ty >= r.y && ty <= r.y + r.h) return i;
    }
    return -1;
}

static void drawTileVectorIcon(const String &name, int cx, int cy, uint16_t color, uint16_t bg, bool hero) {
    if (name.equalsIgnoreCase("WiFi")) {
        int dy = hero ? 12 : 7;
        int dotR = hero ? 4 : 2;
        tft.fillCircle(cx, cy + dy, dotR, color);
        if (hero) {
            tft.drawArc(cx, cy + dy, 13, 10, 130, 230, color, bg);
            tft.drawArc(cx, cy + dy, 22, 19, 130, 230, color, bg);
            tft.drawArc(cx, cy + dy, 31, 28, 130, 230, color, bg);
        } else {
            tft.drawArc(cx, cy + dy, 10, 8, 130, 230, color, bg);
            tft.drawArc(cx, cy + dy, 16, 14, 130, 230, color, bg);
        }
    } else if (name.equalsIgnoreCase("BLE")) {
        int h = hero ? 19 : 11;
        int w = hero ? 11 : 6;
        // Bluetooth rune drawn with bold double lines
        for (int ox = 0; ox <= 1; ++ox) {
            tft.drawLine(cx + ox, cy - h, cx + ox, cy + h, color);
            tft.drawLine(cx + ox, cy - h, cx + w + ox, cy - h / 2, color);
            tft.drawLine(cx + w + ox, cy - h / 2, cx - w + ox, cy + h / 2, color);
            tft.drawLine(cx + ox, cy + h, cx + w + ox, cy + h / 2, color);
            tft.drawLine(cx + w + ox, cy + h / 2, cx - w + ox, cy - h / 2, color);
        }
    } else if (name.equalsIgnoreCase("Files")) {
        // Folder outline
        int fw = 22, fh = 15;
        int fx = cx - fw / 2, fy = cy - fh / 2;
        tft.drawRoundRect(fx, fy + 3, fw, fh - 3, 2, color);
        tft.fillRect(fx, fy, 9, 4, color);
    } else if (name.equalsIgnoreCase("Config")) {
        // Gear icon
        tft.fillCircle(cx, cy, 8, color);
        tft.fillCircle(cx, cy, 4, bg);
        for (int a = 0; a < 8; ++a) {
            int dx = (a == 0 || a == 4) ? 0 : ((a > 0 && a < 4) ? 9 : -9);
            int dy = (a == 2 || a == 6) ? 0 : ((a > 2 && a < 6) ? 9 : -9);
            if (a == 1 || a == 3 || a == 5 || a == 7) {
                dx = (dx * 7) / 10;
                dy = (dy * 7) / 10;
            }
            tft.fillCircle(cx + dx, cy + dy, 2, color);
        }
    }
}

void drawTouchMainMenu(int selectedIndex, const std::vector<Option> &items) {
    uint8_t oldDatum = tft.getTextDatum();
    uint16_t pri = bruceConfig.priColor;
    uint16_t bg = bruceConfig.bgColor;
    uint16_t sec = getColorVariation(pri, 18, 0);

    drawStatusBar();
    tft.fillRect(0, STATUS_BAR_HEIGHT, tftWidth, tftHeight - STATUS_BAR_HEIGHT, bg);

    const int total = static_cast<int>(items.size());
    for (int i = 0; i < total; ++i) {
        MainTileRect r = getMainTileRect(i, total);
        const bool hero = (i < 2 && total > 2) || total <= 2;
        const bool focused = (i == selectedIndex);
        uint16_t fill = focused ? pri : bg;
        uint16_t border = focused ? pri : sec;
        uint16_t fg = focused ? bg : pri;

        tft.fillRoundRect(r.x, r.y, r.w, r.h, 8, fill);
        tft.drawRoundRect(r.x, r.y, r.w, r.h, 8, border);
        if (!focused && hero) {
            tft.drawRoundRect(r.x + 1, r.y + 1, r.w - 2, r.h - 2, 7, pri);
        }

        String label = items[i].label;
        if (hero) {
            drawTileVectorIcon(label, r.x + r.w / 2, r.y + r.h / 2 - 14, fg, fill, true);
            int heroTextSize = (static_cast<int>(label.length()) * LW * FG <= r.w - 12) ? FG : FM;
            tft.setTextSize(heroTextSize);
            tft.setTextDatum(MC_DATUM);
            tft.setTextColor(fg, fill);
            tft.drawString(label, r.x + r.w / 2, r.y + r.h - 20);
        } else if (r.w < 136 && r.h >= 56) {
            // Portrait utility tiles: stack icon above centered label so nothing overflows
            drawTileVectorIcon(label, r.x + r.w / 2, r.y + r.h / 2 - 11, fg, fill, false);
            int tSize = (static_cast<int>(label.length()) * LW * FM <= r.w - 10) ? FM : FP;
            tft.setTextSize(tSize);
            tft.setTextDatum(MC_DATUM);
            tft.setTextColor(fg, fill);
            tft.drawString(label, r.x + r.w / 2, r.y + r.h - 16);
        } else {
            // Landscape utility tiles: center [icon + gap + label] horizontally
            int tSize = (22 + 8 + static_cast<int>(label.length()) * LW * FM <= r.w - 12) ? FM : FP;
            int textW = static_cast<int>(label.length()) * LW * tSize;
            int groupW = 22 + 8 + textW;
            int startX = r.x + (r.w - groupW) / 2;
            drawTileVectorIcon(label, startX + 11, r.y + r.h / 2, fg, fill, false);
            tft.setTextSize(tSize);
            tft.setTextDatum(ML_DATUM);
            tft.setTextColor(fg, fill);
            tft.drawString(label, startX + 30, r.y + r.h / 2);
        }
    }

    tft.setTextDatum(oldDatum);
    tft.setTextSize(FM);
    TouchFooter();
}
#endif

void MainMenu::begin(void) {
    returnToMenu = false;
    options = {};

    std::vector<String> l = bruceConfig.disabledMenus;
#if defined(UI_COMPACT) && UI_COMPACT
    _visibleItems.clear();
#endif
    for (int i = 0; i < _totalItems; i++) {
        String itemName = _menuItems[i]->getName();
        if (find(l.begin(), l.end(), itemName) == l.end()) { // If menu item is not disabled
#if defined(UI_COMPACT) && UI_COMPACT
            _visibleItems.push_back(_menuItems[i]);
#endif
            options.push_back(
                {// selected lambda
                 _menuItems[i]->getName(),
                 [this, i]() { _menuItems[i]->optionsMenu(); },
                 false,                                  // selected = false
                 [](void *menuItem, bool shouldRender) { // render lambda
                     if (!shouldRender) return false;

                     MenuItemInterface *obj = static_cast<MenuItemInterface *>(menuItem);
#if defined(UI_COMPACT) && UI_COMPACT
                     obj->draw(); // whole icon grid, status bar included
#elif defined(HAS_TOUCH)
                     int focusedIdx = 0;
                     for (size_t k = 0; k < options.size(); ++k) {
                         if (options[k].hoverPointer == menuItem) {
                             focusedIdx = static_cast<int>(k);
                             break;
                         }
                     }
                     drawTouchMainMenu(focusedIdx, options);
                     return true;
#else
                     drawMainBorder(false);

                     float scale = float((float)tftWidth / (float)240);
                     if (bruceConfigPins.rotation & 0b01) scale = float((float)tftHeight / (float)135);
                     obj->draw(scale);
#endif
#if defined(HAS_TOUCH)
                     TouchFooter();
#endif
                     return true;
                 },
                 _menuItems[i]
                }
            );
        }
    }
    _currentIndex = loopOptions(options, MENU_TYPE_MAIN, "Main Menu", _currentIndex);
};

#if defined(UI_COMPACT) && UI_COMPACT
/*********************************************************************
**  Function: drawCompactGrid
**  Main menu as a 4 x 2 icon grid (two pages for 13 menus)
**********************************************************************/
void MainMenu::drawCompactGrid(MenuItemInterface *hovered) {
    int index = 0;
    for (size_t i = 0; i < _visibleItems.size(); ++i) {
        if (_visibleItems[i] == hovered) {
            index = static_cast<int>(i);
            break;
        }
    }
    drawIconGrid(
        index,
        static_cast<int>(_visibleItems.size()),
        hovered ? hovered->getName() : String(""),
        &MainMenu::drawGridCell
    );
}

void MainMenu::drawGridCell(int item, int centerX, int centerY) {
    if (item < 0 || item >= static_cast<int>(mainMenu._visibleItems.size())) return;
    mainMenu._visibleItems[item]->drawGridIcon(centerX, centerY);
}

void drawCompactMainGrid(MenuItemInterface *hovered) { mainMenu.drawCompactGrid(hovered); }
#endif

/*********************************************************************
**  Function: hideAppsMenu
**  Menu to Hide or show menus
**********************************************************************/

void MainMenu::hideAppsMenu() {
    auto items = this->getItems();
    int chosen = -1;
RESTART: // using gotos to avoid stackoverflow after many choices
    options.clear();
    for (auto item : items) {
        // Config holds this menu; hiding it would leave no way to show the menus again.
        if (item == &configMenu) continue;
        String label = item->getName();
        std::vector<String> l = bruceConfig.disabledMenus;
        bool enabled = find(l.begin(), l.end(), label) == l.end();
        // Selecting an item toggles it: a visible menu is hidden, a hidden one is shown again.
        options.push_back(
            {label,
             [label, enabled]() {
                 if (enabled) {
                     bruceConfig.addDisabledMenu(label);
                 } else {
                     auto &d = bruceConfig.disabledMenus;
                     d.erase(std::remove(d.begin(), d.end(), label), d.end());
                 }
             },
             enabled}
        );
    }
    options.push_back({"Show All", [=]() { bruceConfig.disabledMenus.clear(); }, true});
    addOptionToMainMenu();
    chosen = loopOptions(options);
    bruceConfig.saveFile();
    // BACK returns -1: leave the menu instead of drawing it again.
    if (chosen >= 0 && !returnToMenu) goto RESTART;
}
