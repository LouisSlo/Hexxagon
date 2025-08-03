#pragma once

#ifndef BOARD_H
#define BOARD_H
#include <SFML/Graphics.hpp>
#include <vector>
#include <optional>
#include "HexCell.h"

struct Move {
    int fromQ, fromR;       // src coords
    int toQ, toR;           // dst coords
    bool jump;              // true=jump (dist2), false=clone (dist1)
};

class Board {
public:
    // ctor: init board cells + textures + origin
    Board(sf::Texture& hexTex,
          sf::Texture& p1Tex,
          sf::Texture& p2Tex,
          sf::Vector2f origin);

    void initialize(); // clear owners + set start positions
    void draw(sf::RenderWindow& window,
              const std::optional<std::pair<int,int>>& selected,
              int currentPlayer); // draw hexes & highlights & pieces

    std::optional<std::pair<int,int>> pick(int x, int y) const; // click test
    HexCell* getCell(int q, int r) const; // find cell ptr by coords

    // engine:
    std::vector<Move> getLegalMoves(int player) const; // all moves
    int applyMove(const Move& m, int player);          // do move + flips
    int countEmpty() const;                             // empty spots

    // save/load
    bool saveToFile(const std::string& filename, int currentPlayer) const;
    bool loadFromFile(const std::string& filename, int& outCurrentPlayer);

    void setOrigin(const sf::Vector2f& newOrigin) { origin = newOrigin; } // move grid

    int countPieces(int player) const; // how many pieces a player has

private:
    std::vector<HexCell> cells;       // all hex cells
    sf::Texture& hexTex;              // tile image
    sf::Texture& player1Tex;          // p1 piece image
    sf::Texture& player2Tex;          // p2 piece image
    sf::Vector2f origin;              // screen center for grid

    // helper: axial coords -> screen pos
    static sf::Vector2f axialToPixel(int q, int r, float radius, const sf::Vector2f& origin);
};

#endif //BOARD_H
