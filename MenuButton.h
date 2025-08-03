#pragma once

#ifndef MENUBUTTON_H
#define MENUBUTTON_H

#include <SFML/Graphics.hpp>
#include <string>

class MenuButton {
public:
    // quick: btn with font+txt+action
    MenuButton(const sf::Font& font,
               const std::string& text,
               std::function<void()> action);
    void setPosition(const sf::Vector2f& pos); // move pill
    void setSize(const sf::Vector2f& size);    // resize pill

    void updateHover(const sf::Vector2f& mousePos); // hover state

    void draw(sf::RenderWindow& window) const;  // draw btn
    bool contains(const sf::Vector2f& p) const; // hit-test
    void trigger() const;                       // run action

private:
    sf::RectangleShape body;      // mid rect part
    sf::CircleShape    leftCap;   // left round end
    sf::CircleShape    rightCap;  // right round end

    sf::Text                 label;    // text in middle
    std::function<void()>    action;   // click lambda

    sf::Color normalColor  = sf::Color(30,50,120); // base clr
    sf::Color hoverColor   = sf::Color(70,90,200); // hover clr

    sf::Vector2f pos;    // top-left of pill
    sf::Vector2f size;   // overall dims incl caps
};

#endif //MENUBUTTON_H
