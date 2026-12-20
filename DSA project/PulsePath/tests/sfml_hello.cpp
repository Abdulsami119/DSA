#include <SFML/Graphics.hpp>
#include <iostream>
#include <string>

int main() {
    sf::RenderWindow window(sf::VideoMode(800, 600), "PulsePath - SFML check");
    window.setFramerateLimit(60);

    sf::Font font;
    if (!font.loadFromFile("assets/arial.ttf")) {
        std::cout << "Could not load assets/arial.ttf. Run from the PulsePath folder." << std::endl;
        return 1;
    }
    std::cout << "Font loaded. Close the window or press Escape to finish." << std::endl;

    sf::CircleShape circle(40.f);
    circle.setPosition(360.f, 140.f);
    circle.setFillColor(sf::Color(40, 120, 220));
    bool isGreen = false;

    sf::Text title("SFML works", font, 32);
    title.setPosition(300.f, 40.f);
    title.setFillColor(sf::Color::White);

    std::string typed = "";
    sf::Text typedText("", font, 22);
    typedText.setPosition(60.f, 300.f);
    typedText.setFillColor(sf::Color(200, 200, 200));

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            } else if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape) {
                window.close();
            } else if (event.type == sf::Event::TextEntered) {
                if (event.text.unicode == 8) {
                    if (!typed.empty()) {
                        typed.erase(typed.size() - 1);
                    }
                } else if (event.text.unicode >= 32 && event.text.unicode < 127) {
                    typed += static_cast<char>(event.text.unicode);
                }
            } else if (event.type == sf::Event::MouseButtonPressed
                       && event.mouseButton.button == sf::Mouse::Left) {
                float x = static_cast<float>(event.mouseButton.x);
                float y = static_cast<float>(event.mouseButton.y);
                if (circle.getGlobalBounds().contains(x, y)) {
                    isGreen = !isGreen;
                    circle.setFillColor(isGreen ? sf::Color(40, 180, 90) : sf::Color(40, 120, 220));
                }
            }
        }

        typedText.setString("You typed: " + typed);

        window.clear(sf::Color(30, 34, 44));
        window.draw(circle);
        window.draw(title);
        window.draw(typedText);
        window.display();
    }
    return 0;
}