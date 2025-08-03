//
// Created by Lubomyr Slotvinskyi on 18/05/2025.
//

#include "MenuButton.h"
#include "fmt/xchar.h"

// ctor: make pill-btn, set fontext+action, size & init hover offscreen
MenuButton::MenuButton(const sf::Font& font,
                       const std::string& text,
                       std::function<void()> act)
: label(font, text, 24)         // txt sz 24
, action(std::move(act))        // grab the click lambda
{
    setSize({300.f, 50.f});      // default dims
    updateHover({-1,-1});        // no hover color yet
}

// size=sz: setup body & round ends same height
void MenuButton::setSize(const sf::Vector2f& s) {
    size = s;
    float radius = s.y * 0.5f;   // half height for caps

    body.setSize({ s.x - 2*radius, s.y });    // middle rect
    body.setFillColor(normalColor);           // base clr

    leftCap .setRadius(radius);              // make circles
    rightCap.setRadius(radius);
    leftCap .setPointCount(30);              // smooth
    rightCap.setPointCount(30);
    leftCap .setFillColor(normalColor);
    rightCap.setFillColor(normalColor);

    // center text in mid-rect
    sf::FloatRect tb = label.getLocalBounds();
    label.setOrigin({
      tb.position.x + tb.size.x/2.f,
      tb.position.y + tb.size.y/2.f
    });
}

// set pos=p: place caps+body+text
void MenuButton::setPosition(const sf::Vector2f& p) {
    pos = p;
    float radius = size.y * 0.5f;

    leftCap .setPosition({p.x, p.y});       // left circle
    rightCap.setPosition({p.x + size.x - 2*radius, p.y}); // right

    body.setPosition({p.x + radius, p.y});   // rect in between

    label.setPosition({p.x + size.x/2.f, p.y + size.y/2.f}); // center txt
}

// mouse m at m: if inside btn, use hoverColor, else normal
void MenuButton::updateHover(const sf::Vector2f &mousePos) {
    bool over =
      mousePos.x >= pos.x && mousePos.x <= pos.x + size.x &&
      mousePos.y >= pos.y && mousePos.y <= pos.y + size.y;

    sf::Color c = over ? hoverColor : normalColor;
    leftCap .setFillColor(c);
    rightCap.setFillColor(c);
    body    .setFillColor(c);
}

// draw left cap, right cap, body then text
void MenuButton::draw(sf::RenderWindow& window) const {
    window.draw(leftCap);
    window.draw(rightCap);
    window.draw(body);
    window.draw(label);  // always on top
}

// click = fire the lambda
void MenuButton::trigger() const {
    action();  // run it
}

// simple hit test: is p in our box?
bool MenuButton::contains(const sf::Vector2f& p) const {
    return
        p.x >= pos.x && p.x <= pos.x + size.x &&
        p.y >= pos.y && p.y <= pos.y + size.y;
}
