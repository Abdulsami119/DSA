// Reusable SFML UI widgets: rounded drawing helper, Button, InputBox, and Dropdown.
#ifndef WIDGETS_H
#define WIDGETS_H

#include <cmath>
#include <string>
#include <SFML/Graphics.hpp>
#include "SfmlCompat.h"
using namespace std;

// ---------- Shared button styles & rounded-rect primitive ----------

enum ButtonStyle {
    BTN_NEUTRAL,
    BTN_PRIMARY,
    BTN_SUCCESS,
    BTN_WARNING,
    BTN_DANGER
};

inline void drawUiRoundedRect(sf::RenderTarget& target, float x, float y, float w, float h,
                              float radius, sf::Color fill, sf::Color outline = sf::Color::Transparent,
                              float outlineThickness = 0.f) {
    if (w <= 0.f || h <= 0.f) {
        return;
    }

    float maxRadius = (w < h ? w : h) * 0.5f;
    if (radius > maxRadius) radius = maxRadius;
    if (radius < 1.f) radius = 1.f;

    static const float PI = 3.14159265358979323846f;
    static const float starts[4] = {180.f, 270.f, 0.f, 90.f};
    float centersX[4] = {x + radius, x + w - radius, x + w - radius, x + radius};
    float centersY[4] = {y + radius, y + radius, y + h - radius, y + h - radius};
    const unsigned segmentsPerCorner = 8;
    sf::ConvexShape shape;
    shape.setPointCount(4 * (segmentsPerCorner + 1));
    for (unsigned corner = 0; corner < 4; corner++) {
        for (unsigned segment = 0; segment <= segmentsPerCorner; segment++) {
            float angle = (starts[corner] + 90.f * static_cast<float>(segment) / segmentsPerCorner)
                          * PI / 180.f;
            unsigned point = corner * (segmentsPerCorner + 1) + segment;
            shape.setPoint(point, sf::Vector2f(centersX[corner] + radius * std::cos(angle),
                                                centersY[corner] + radius * std::sin(angle)));
        }
    }
    shape.setFillColor(fill);
    shape.setOutlineColor(outline);
    shape.setOutlineThickness(outlineThickness);
    target.draw(shape);
}

// ---------- Button widget ----------
// A rounded button with consistent hover, pressed, selected, and disabled states.
class Button {
private:
    sf::RectangleShape box;
    sf::Text* label;
    ButtonStyle style;
    bool hovered;
    bool pressed;
    bool enabled;
    bool selected;

    void updateColor() {
        sf::Color fill;
        sf::Color outline;
        if (!enabled) {
            fill = sf::Color(31, 39, 51);
            outline = sf::Color(53, 65, 81);
            box.setOutlineThickness(1.f);
            label->setFillColor(sf::Color(125, 132, 145));
        } else {
            label->setFillColor(sf::Color(239, 245, 252));
            box.setOutlineThickness(selected ? 1.8f : 1.f);
            switch (style) {
                case BTN_PRIMARY:
                    fill = pressed ? sf::Color(36, 82, 142)
                                   : (hovered ? sf::Color(61, 123, 194) : sf::Color(49, 101, 165));
                    outline = selected ? sf::Color(179, 215, 255) : sf::Color(82, 137, 199);
                    break;
                case BTN_SUCCESS:
                    fill = pressed ? sf::Color(28, 82, 69)
                                   : (hovered ? sf::Color(43, 125, 103) : sf::Color(35, 108, 90));
                    outline = selected ? sf::Color(150, 214, 190) : sf::Color(63, 139, 116);
                    break;
                case BTN_WARNING:
                    fill = pressed ? sf::Color(112, 77, 34)
                                   : (hovered ? sf::Color(157, 113, 52) : sf::Color(137, 98, 46));
                    outline = selected ? sf::Color(224, 192, 137) : sf::Color(164, 125, 70);
                    break;
                case BTN_DANGER:
                    fill = pressed ? sf::Color(105, 47, 53)
                                   : (hovered ? sf::Color(151, 68, 74) : sf::Color(129, 58, 65));
                    outline = selected ? sf::Color(226, 155, 159) : sf::Color(158, 82, 87);
                    break;
                case BTN_NEUTRAL:
                default:
                    fill = pressed ? sf::Color(30, 42, 58)
                                   : (hovered ? sf::Color(52, 68, 88) : sf::Color(40, 53, 70));
                    outline = selected ? sf::Color(135, 174, 218) : sf::Color(66, 82, 102);
                    break;
            }
        }
        box.setFillColor(fill);
        box.setOutlineColor(outline);
    }

    void centerLabel(float x, float y, float w, float h) {
        sf::FloatRect bounds = label->getLocalBounds();
        label->setPosition(sf::Vector2f(x + (w - ppRectWidth(bounds)) / 2.f - ppRectLeft(bounds),
                                        y + (h - ppRectHeight(bounds)) / 2.f - ppRectTop(bounds)));
    }

public:
    Button() : label(nullptr), style(BTN_NEUTRAL), hovered(false), pressed(false), enabled(true), selected(false) {}
    ~Button() { delete label; }

    void setup(const string& text, const sf::Font& font, float x, float y, float w, float h,
               ButtonStyle btnStyle = BTN_NEUTRAL, unsigned fontSize = 14) {
        style = btnStyle;
        hovered = false;
        pressed = false;
        enabled = true;
        selected = false;
        box.setPosition(sf::Vector2f(x, y));
        box.setSize(sf::Vector2f(w, h));
        box.setOutlineThickness(1.f);
        delete label;
        label = new sf::Text(ppMakeText(text, font, fontSize));
        while (fontSize > 9
               && (ppRectWidth(label->getLocalBounds()) > w - 16.f
                   || ppRectHeight(label->getLocalBounds()) > h - 4.f)) {
            label->setCharacterSize(--fontSize);
        }
        centerLabel(x, y, w, h);
        updateColor();
    }

    void setStyle(ButtonStyle btnStyle) {
        style = btnStyle;
        updateColor();
    }

    void setSelected(bool isSelected) {
        selected = isSelected;
        updateColor();
    }

    void setEnabled(bool isEnabled) {
        enabled = isEnabled;
        if (!enabled) {
            hovered = false;
            pressed = false;
        }
        updateColor();
    }

    bool isEnabled() const { return enabled; }

    bool contains(float x, float y) const {
        return enabled && ppRectContains(box.getGlobalBounds(), x, y);
    }

    void updateHover(float x, float y) {
        if (!enabled) {
            hovered = false;
            pressed = false;
        } else {
            hovered = ppRectContains(box.getGlobalBounds(), x, y);
            pressed = hovered && sf::Mouse::isButtonPressed(PP_MOUSE_LEFT);
        }
        updateColor();
    }

    void draw(sf::RenderTarget& target) const {
        sf::Vector2f pos = box.getPosition();
        sf::Vector2f sz = box.getSize();
        if (enabled) {
            drawUiRoundedRect(target, pos.x, pos.y + 2.f, sz.x, sz.y, 9.f, sf::Color(0, 0, 0, 50));
        }
        float yOffset = pressed ? 1.f : 0.f;
        drawUiRoundedRect(target, pos.x, pos.y + yOffset, sz.x, sz.y, 9.f,
                          box.getFillColor(), box.getOutlineColor(), box.getOutlineThickness());
        target.draw(*label);
    }
};

// ---------- InputBox widget ----------
// A one-line text field with placeholder support. Click it to type, Backspace deletes.
class InputBox {
private:
    sf::RectangleShape box;
    sf::Text* text;
    const sf::Font* fontPtr;
    string value;
    string placeholder;
    bool focused;
    size_t maxLength;

    void updateLook() {
        box.setOutlineColor(focused ? sf::Color(94, 151, 211) : sf::Color(58, 76, 98));
        box.setFillColor(focused ? sf::Color(19, 32, 48) : sf::Color(15, 25, 38));
    }

public:
    InputBox() : text(nullptr), fontPtr(nullptr), focused(false), maxLength(20) {}
    ~InputBox() { delete text; }

    void setup(const sf::Font& font, float x, float y, float w, float h, size_t maxChars,
               const string& hint = "") {
        box.setPosition(sf::Vector2f(x, y));
        box.setSize(sf::Vector2f(w, h));
        box.setOutlineThickness(1.5f);
        fontPtr = &font;
        delete text;
        text = new sf::Text(ppMakeText("", font, 15));
        text->setPosition(sf::Vector2f(x + 9.f, y + (h - 19.f) / 2.f));
        maxLength = maxChars;
        placeholder = hint;
        updateLook();
    }

    void handleEvent(const sf::Event& event) {
#if SFML_VERSION_MAJOR >= 3
        if (PP_EVENT_MOUSE_PRESSED(event)) {
            if (const auto* mouse = event.getIf<sf::Event::MouseButtonPressed>())
            if (mouse->button == PP_MOUSE_LEFT) {
                focused = ppRectContains(box.getGlobalBounds(),
                                         static_cast<float>(mouse->position.x),
                                         static_cast<float>(mouse->position.y));
                updateLook();
            }
        } else if (focused && PP_EVENT_TEXT_ENTERED(event)) {
            if (const auto* entered = event.getIf<sf::Event::TextEntered>()) {
            if (entered->unicode == 8) {
                if (!value.empty()) {
                    value.erase(value.size() - 1);
                }
            } else if (entered->unicode == 127) {
                // Ctrl+Backspace on Windows clears the field quickly
                value.clear();
            } else if (entered->unicode >= 32 && entered->unicode < 127 && value.size() < maxLength) {
                value += static_cast<char>(entered->unicode);
            }
            }
        }
#else
        if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == PP_MOUSE_LEFT) {
            focused = ppRectContains(box.getGlobalBounds(),
                                     static_cast<float>(event.mouseButton.x),
                                     static_cast<float>(event.mouseButton.y));
            updateLook();
        } else if (focused && event.type == sf::Event::TextEntered) {
            if (event.text.unicode == 8) {
                if (!value.empty()) value.erase(value.size() - 1);
            } else if (event.text.unicode == 127) {
                value.clear();
            } else if (event.text.unicode >= 32 && event.text.unicode < 127 && value.size() < maxLength) {
                value += static_cast<char>(event.text.unicode);
            }
        }
#endif
    }

    const string& getText() const { return value; }
    void setText(const string& newText) { value = newText; }
    void setPlaceholder(const string& hint) { placeholder = hint; }
    void clear() { value = ""; }
    bool isFocused() const { return focused; }
    void setFocused(bool newFocus) { focused = newFocus; updateLook(); }

    void draw(sf::RenderTarget& target) {
        const bool showingPlaceholder = value.empty() && !focused && !placeholder.empty();
        unsigned characterSize = showingPlaceholder ? 13 : 15;
        const string displayed = ppFitTextToWidth(showingPlaceholder ? placeholder
                                                                      : value + (focused ? "_" : ""),
                                                   *fontPtr, characterSize,
                                                   box.getSize().x - 18.f);
        text->setCharacterSize(characterSize);
        text->setString(displayed);
        sf::FloatRect bounds = text->getLocalBounds();
        sf::Vector2f boxPos = box.getPosition();
        text->setPosition(sf::Vector2f(boxPos.x + 9.f,
                                       boxPos.y + (box.getSize().y - ppRectHeight(bounds)) / 2.f
                                           - ppRectTop(bounds)));
        if (showingPlaceholder) {
            text->setFillColor(sf::Color(115, 125, 145));
        } else {
            text->setFillColor(sf::Color::White);
        }
        sf::Vector2f pos = box.getPosition();
        sf::Vector2f size = box.getSize();
        drawUiRoundedRect(target, pos.x, pos.y, size.x, size.y, 8.f,
                          box.getFillColor(), box.getOutlineColor(), box.getOutlineThickness());
        target.draw(*text);
    }
};

// ---------- Dropdown widget ----------
// A clickable dropdown selector with scrollable item list
class Dropdown {
private:
    static const int MAX_ITEMS = 128;

    sf::RectangleShape box;
    sf::Text* selectedText;
    sf::Text* arrowText;
    const sf::Font* fontPtr;
    string items[MAX_ITEMS];
    int itemCount;
    int selectedIndex;
    int hoveredIndex;
    int scrollOffset;
    int maxVisible;
    float bx, by, bw, bh;
    float itemH;
    bool open;
    bool hovered;

    void clampScroll() {
        int maxScroll = itemCount - maxVisible;
        if (maxScroll < 0) maxScroll = 0;
        if (scrollOffset > maxScroll) scrollOffset = maxScroll;
        if (scrollOffset < 0) scrollOffset = 0;
    }

    void refreshLabel() {
        if (selectedIndex >= 0 && selectedIndex < itemCount) {
            if (selectedText != nullptr) {
                selectedText->setString(items[selectedIndex]);
                selectedText->setFillColor(sf::Color(231, 239, 248));
            }
        } else {
            if (selectedText != nullptr) {
                selectedText->setString("Select location...");
                selectedText->setFillColor(sf::Color(125, 135, 155));
            }
        }
        if (arrowText != nullptr) {
            arrowText->setString(open ? "^" : "v");
        }
        box.setOutlineColor((open || hovered) ? sf::Color(94, 151, 211) : sf::Color(58, 76, 98));
        box.setFillColor(open ? sf::Color(19, 32, 48) : sf::Color(15, 25, 38));
    }

public:
    Dropdown()
        : selectedText(nullptr), arrowText(nullptr), fontPtr(nullptr), itemCount(0), selectedIndex(-1), hoveredIndex(-1),
          scrollOffset(0), maxVisible(6), bx(0.f), by(0.f), bw(200.f), bh(32.f),
          itemH(26.f), open(false), hovered(false) {}
    ~Dropdown() { delete selectedText; delete arrowText; }

    void setup(const sf::Font& font, float x, float y, float w, float h, int maxVisibleItems = 6) {
        fontPtr = &font;
        bx = x;
        by = y;
        bw = w;
        bh = h;
        maxVisible = maxVisibleItems;
        open = false;
        hovered = false;
        hoveredIndex = -1;
        scrollOffset = 0;

        box.setPosition(sf::Vector2f(x, y));
        box.setSize(sf::Vector2f(w, h));
        box.setOutlineThickness(1.5f);

        delete selectedText;
        delete arrowText;
        selectedText = new sf::Text(ppMakeText("", font, 15));
        arrowText = new sf::Text(ppMakeText("", font, 13));
        selectedText->setPosition(sf::Vector2f(x + 9.f, y + (h - 19.f) / 2.f));
        arrowText->setFillColor(sf::Color(156, 188, 222));
        arrowText->setPosition(sf::Vector2f(x + w - 20.f, y + (h - 16.f) / 2.f));

        refreshLabel();
    }

    void setItems(const string* list, int count, int defaultIdx = 0) {
        itemCount = (count > MAX_ITEMS) ? MAX_ITEMS : (count < 0 ? 0 : count);
        for (int i = 0; i < itemCount; i++) {
            items[i] = list[i];
        }
        if (itemCount == 0) {
            selectedIndex = -1;
        } else if (defaultIdx >= 0 && defaultIdx < itemCount) {
            selectedIndex = defaultIdx;
        } else {
            selectedIndex = 0;
        }
        scrollOffset = 0;
        open = false;
        hoveredIndex = -1;
        refreshLabel();
    }

    int getSelectedIndex() const { return selectedIndex; }
    void setSelectedIndex(int idx) {
        if (idx >= 0 && idx < itemCount) {
            selectedIndex = idx;
            refreshLabel();
        }
    }
    bool isOpen() const { return open; }
    void close() {
        open = false;
        hoveredIndex = -1;
        refreshLabel();
    }

    void updateHover(float mx, float my) {
        hovered = ppRectContains(box.getGlobalBounds(), mx, my);
        hoveredIndex = -1;
        if (open && itemCount > 0) {
            int visible = (itemCount < maxVisible) ? itemCount : maxVisible;
            float listY = by + bh;
            if (mx >= bx && mx <= bx + bw && my >= listY && my <= listY + visible * itemH) {
                int row = static_cast<int>((my - listY) / itemH);
                int idx = scrollOffset + row;
                if (idx >= 0 && idx < itemCount) {
                    hoveredIndex = idx;
                }
            }
        }
        refreshLabel();
    }

    bool handleEvent(const sf::Event& event) {
#if SFML_VERSION_MAJOR >= 3
        if (open && PP_EVENT_MOUSE_WHEEL(event)) {
            if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>()) {
                scrollOffset += (wheel->delta > 0) ? -1 : 1;
                clampScroll();
                return true;
            }
        }
        if (PP_EVENT_MOUSE_PRESSED(event)) {
            if (const auto* mouse = event.getIf<sf::Event::MouseButtonPressed>()) {
            if (mouse->button == PP_MOUSE_LEFT) {
                float mx = static_cast<float>(mouse->position.x);
                float my = static_cast<float>(mouse->position.y);
                if (ppRectContains(box.getGlobalBounds(), mx, my)) {
                    open = !open;
                    if (open && selectedIndex >= 0) {
                        scrollOffset = selectedIndex - maxVisible / 2;
                        clampScroll();
                    }
                    refreshLabel();
                    return true;
                }
                if (open) {
                    int visible = (itemCount < maxVisible) ? itemCount : maxVisible;
                    float listY = by + bh;
                    if (mx >= bx && mx <= bx + bw && my >= listY && my <= listY + visible * itemH) {
                        int row = static_cast<int>((my - listY) / itemH);
                        int idx = scrollOffset + row;
                        if (idx >= 0 && idx < itemCount) selectedIndex = idx;
                    }
                    open = false;
                    hoveredIndex = -1;
                    refreshLabel();
                    return true;
                }
            }
            }
        }
#else
        if (open && event.type == sf::Event::MouseWheelScrolled) {
            scrollOffset += (event.mouseWheelScroll.delta > 0) ? -1 : 1;
            clampScroll();
            return true;
        }
        if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == PP_MOUSE_LEFT) {
            float mx = static_cast<float>(event.mouseButton.x);
            float my = static_cast<float>(event.mouseButton.y);
            if (ppRectContains(box.getGlobalBounds(), mx, my)) {
                open = !open;
                if (open && selectedIndex >= 0) {
                    scrollOffset = selectedIndex - maxVisible / 2;
                    clampScroll();
                }
                refreshLabel();
                return true;
            }
            if (open) {
                int visible = (itemCount < maxVisible) ? itemCount : maxVisible;
                float listY = by + bh;
                if (mx >= bx && mx <= bx + bw && my >= listY && my <= listY + visible * itemH) {
                    int row = static_cast<int>((my - listY) / itemH);
                    int idx = scrollOffset + row;
                    if (idx >= 0 && idx < itemCount) {
                        selectedIndex = idx;
                    }
                }
                open = false;
                hoveredIndex = -1;
                refreshLabel();
                return true;
            }
        }
#endif
        return false;
    }

    void drawBase(sf::RenderTarget& target) const {
        drawUiRoundedRect(target, bx, by, bw, bh, 8.f,
                          box.getFillColor(), box.getOutlineColor(), box.getOutlineThickness());
        target.draw(*selectedText);
        target.draw(*arrowText);
    }

    void drawList(sf::RenderTarget& target) const {
        if (!open || fontPtr == nullptr || itemCount <= 0) {
            return;
        }
        int visible = (itemCount < maxVisible) ? itemCount : maxVisible;
        float listY = by + bh;
        float listH = visible * itemH;

        drawUiRoundedRect(target, bx, listY, bw, listH, 8.f,
                          sf::Color(18, 29, 43), sf::Color(69, 103, 142), 1.f);

        for (int row = 0; row < visible; row++) {
            int idx = scrollOffset + row;
            if (idx >= itemCount) break;
            float ry = listY + row * itemH;

            if (idx == selectedIndex || idx == hoveredIndex) {
                drawUiRoundedRect(target, bx + 3.f, ry + 2.f, bw - 8.f, itemH - 4.f, 6.f,
                                  idx == selectedIndex ? sf::Color(48, 77, 112) : sf::Color(37, 51, 68));
            }

            sf::Text itemText = ppMakeText(items[idx], *fontPtr, 14);
            itemText.setPosition(sf::Vector2f(bx + 9.f, ry + 4.f));
            itemText.setFillColor(idx == selectedIndex ? sf::Color::White : sf::Color(220, 228, 242));
            target.draw(itemText);
        }

        // Scroll indicator bar if list is longer than visible window
        if (itemCount > visible) {
            float barX = bx + bw - 6.f;
            float thumbH = listH * (static_cast<float>(visible) / static_cast<float>(itemCount));
            if (thumbH < 16.f) thumbH = 16.f;
            int maxScroll = itemCount - visible;
            float ratio = (maxScroll > 0) ? (static_cast<float>(scrollOffset) / static_cast<float>(maxScroll)) : 0.f;
            float thumbY = listY + ratio * (listH - thumbH);

            sf::RectangleShape thumb(sf::Vector2f(4.f, thumbH));
            thumb.setPosition(sf::Vector2f(barX, thumbY));
            thumb.setFillColor(sf::Color(110, 160, 230));
            target.draw(thumb);
        }
    }
};

#endif
