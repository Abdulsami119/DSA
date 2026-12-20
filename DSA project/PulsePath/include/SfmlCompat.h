// SFML compatibility layer: abstracts SFML 2.5.1 vs SFML 3 API differences
// so GUI and widget code can use one set of macros and helpers.
#ifndef SFML_COMPAT_H
#define SFML_COMPAT_H

#include <SFML/Graphics.hpp>
#include <string>

// Guard against unsupported SFML versions at compile time
#if SFML_VERSION_MAJOR != 2 || SFML_VERSION_MINOR != 5 || SFML_VERSION_PATCH != 1
#error PulsePath requires SFML 2.5.1
#endif

// ---------- SFML 3 API shims ----------
#if SFML_VERSION_MAJOR >= 3
#define PP_MOUSE_LEFT sf::Mouse::Button::Left
#define PP_KEYBOARD_ESCAPE sf::Keyboard::Key::Escape
#define PP_KEYBOARD_RETURN sf::Keyboard::Key::Enter
#define PP_KEYBOARD_TAB sf::Keyboard::Key::Tab
#define PP_KEYBOARD_SPACE sf::Keyboard::Key::Space
#define PP_EVENT_KEY_PRESSED(event) (event).is<sf::Event::KeyPressed>()
#define PP_EVENT_MOUSE_PRESSED(event) (event).is<sf::Event::MouseButtonPressed>()
#define PP_EVENT_MOUSE_WHEEL(event) (event).is<sf::Event::MouseWheelScrolled>()
#define PP_EVENT_TEXT_ENTERED(event) (event).is<sf::Event::TextEntered>()
#define PP_EVENT_CLOSED(event) (event).is<sf::Event::Closed>()
#define PP_EVENT_RESIZED(event) (event).is<sf::Event::Resized>()

inline float ppRectLeft(const sf::FloatRect& rect) { return rect.position.x; }
inline float ppRectTop(const sf::FloatRect& rect) { return rect.position.y; }
inline float ppRectWidth(const sf::FloatRect& rect) { return rect.size.x; }
inline float ppRectHeight(const sf::FloatRect& rect) { return rect.size.y; }
inline bool ppRectContains(const sf::FloatRect& rect, float x, float y) {
    return rect.contains(sf::Vector2f(x, y));
}
inline sf::Text ppMakeText(const sf::String& value, const sf::Font& font, unsigned size) {
    sf::Text text(font);
    text.setString(value);
    text.setCharacterSize(size);
    return text;
}
inline std::string ppFitTextToWidth(const std::string& value, const sf::Font& font, unsigned size, float maxWidth) {
    std::string result = value;
    sf::Text measure = ppMakeText(result, font, size);
    if (ppRectWidth(measure.getLocalBounds()) <= maxWidth) return result;
    const std::string suffix = "...";
    while (!result.empty()) {
        result.erase(result.size() - 1);
        measure = ppMakeText(result + suffix, font, size);
        if (ppRectWidth(measure.getLocalBounds()) <= maxWidth) return result + suffix;
    }
    measure = ppMakeText(suffix, font, size);
    return ppRectWidth(measure.getLocalBounds()) <= maxWidth ? suffix : "";
}
inline bool ppFontOpen(sf::Font& font, const char* path) { return font.openFromFile(path); }
inline bool ppTextureLoad(sf::Texture& texture, const char* path) { return texture.loadFromFile(path); }
inline sf::Angle ppDegrees(float degrees) { return sf::degrees(degrees); }
// ---------- SFML 2.5.1 API shims ----------
#else
#define PP_MOUSE_LEFT sf::Mouse::Left
#define PP_KEYBOARD_ESCAPE sf::Keyboard::Escape
#define PP_KEYBOARD_RETURN sf::Keyboard::Return
#define PP_KEYBOARD_TAB sf::Keyboard::Tab
#define PP_KEYBOARD_SPACE sf::Keyboard::Space
#define PP_EVENT_KEY_PRESSED(event) ((event).type == sf::Event::KeyPressed)
#define PP_EVENT_MOUSE_PRESSED(event) ((event).type == sf::Event::MouseButtonPressed)
#define PP_EVENT_MOUSE_WHEEL(event) ((event).type == sf::Event::MouseWheelScrolled)
#define PP_EVENT_TEXT_ENTERED(event) ((event).type == sf::Event::TextEntered)
#define PP_EVENT_CLOSED(event) ((event).type == sf::Event::Closed)
#define PP_EVENT_RESIZED(event) ((event).type == sf::Event::Resized)

inline float ppRectLeft(const sf::FloatRect& rect) { return rect.left; }
inline float ppRectTop(const sf::FloatRect& rect) { return rect.top; }
inline float ppRectWidth(const sf::FloatRect& rect) { return rect.width; }
inline float ppRectHeight(const sf::FloatRect& rect) { return rect.height; }
inline bool ppRectContains(const sf::FloatRect& rect, float x, float y) {
    return rect.contains(x, y);
}
inline sf::Text ppMakeText(const sf::String& value, const sf::Font& font, unsigned size) {
    return sf::Text(value, font, size);
}
inline std::string ppFitTextToWidth(const std::string& value, const sf::Font& font, unsigned size, float maxWidth) {
    std::string result = value;
    sf::Text measure = ppMakeText(result, font, size);
    if (measure.getLocalBounds().width <= maxWidth) return result;
    const std::string suffix = "...";
    while (!result.empty()) {
        result.erase(result.size() - 1);
        measure = ppMakeText(result + suffix, font, size);
        if (measure.getLocalBounds().width <= maxWidth) return result + suffix;
    }
    measure = ppMakeText(suffix, font, size);
    return measure.getLocalBounds().width <= maxWidth ? suffix : "";
}
inline bool ppFontOpen(sf::Font& font, const char* path) { return font.loadFromFile(path); }
inline bool ppTextureLoad(sf::Texture& texture, const char* path) { return texture.loadFromFile(path); }
inline float ppDegrees(float degrees) { return degrees; }
#endif

#endif
