#include "Board.h"
#include <algorithm>
#include <fstream>
#include <cmath>

static constexpr int   HEX_RADIUS_CELLS = 4;      // half-radius in cells, we keep grid smallish
static constexpr float HEX_RADIUS       = 40.f;   // raw hex size, tweak if too big
static constexpr float HEX_SPACING      = 1.4f;   // spacing multiplier, pushes hexes apart

// ctor: fill 'cells' vec with axial coords in radius
Board::Board(sf::Texture& hexTexture,
             sf::Texture& p1Texture,
             sf::Texture& p2Texture,
             sf::Vector2f origin)
: hexTex(hexTexture)
, player1Tex(p1Texture)
, player2Tex(p2Texture)
, origin(origin)
{
    for (int q = -HEX_RADIUS_CELLS; q <= HEX_RADIUS_CELLS; ++q) {
        for (int r = -HEX_RADIUS_CELLS; r <= HEX_RADIUS_CELLS; ++r) {
            if (std::abs(q + r) <= HEX_RADIUS_CELLS) {
                cells.emplace_back(q, r);     // only valid hex coords
            }
        }
    }
}

// reset board: clear owners, set starting spots for p1 & p2
void Board::initialize() {
    std::vector<std::pair<int,int>> p1 = {{0, -HEX_RADIUS_CELLS}, {HEX_RADIUS_CELLS, -HEX_RADIUS_CELLS}, {HEX_RADIUS_CELLS, 0}};
    std::vector<std::pair<int,int>> p2 = {{0, HEX_RADIUS_CELLS}, {-HEX_RADIUS_CELLS, HEX_RADIUS_CELLS}, {-HEX_RADIUS_CELLS, 0}};

    for (auto& c : cells) {
        c.owner = 0;                              // clear cell
        for (auto& p : p1)                       // if in p1 starts
            if (c.q==p.first && c.r==p.second)  // coords match
                c.owner=1;                      // set owner
        for (auto& p : p2)                       // same for p2
            if (c.q==p.first && c.r==p.second)
                c.owner=2;
    }
}

// axial-to-pixel: hex grid math, returns screen pos
sf::Vector2f Board::axialToPixel(int q, int r, float radius, const sf::Vector2f& origin) {
    float w = radius*2.f * HEX_SPACING;                 // horiz dist
    float h = std::sqrt(3.f)*radius * HEX_SPACING;      // vert dist
    return { origin.x + (w*3.f/4.f)*static_cast<float>(q),
             origin.y + h*(static_cast<float>(r) + static_cast<float>(q)/2.f) };
}

// draw everything: tiles, shadows, highlights, pieces
void Board::draw(sf::RenderWindow& window,
                 const std::optional<std::pair<int,int>>& sel,
                 int currentPlayer)
{
    // prepare sprites and center origins
    sf::Sprite hexSprite(hexTex);
    hexSprite.setOrigin({hexTex.getSize().x/2.f, hexTex.getSize().y/2.f});
    sf::Sprite p1Sprite(player1Tex);
    p1Sprite.setOrigin({player1Tex.getSize().x/2.f, player1Tex.getSize().y/2.f});
    sf::Sprite p2Sprite(player2Tex);
    p2Sprite.setOrigin({player2Tex.getSize().x/2.f, player2Tex.getSize().y/2.f});

    float baseScale   = (HEX_RADIUS*2.f)/static_cast<float>(hexTex.getSize().x) * HEX_SPACING;  // texture->world scale
    float playerScale = baseScale * 0.3f;  // shrunk for pieces

    std::vector<std::pair<int,int>> highlights;
    if (sel) {  // if a cell is picked, get its moves
        for (auto& m : getLegalMoves(currentPlayer))
            if (m.fromQ==sel->first && m.fromR==sel->second)
                highlights.emplace_back(m.toQ, m.toR);
    }

    for (auto& c : cells) {
        auto pos = axialToPixel(c.q, c.r, HEX_RADIUS, origin);

        // 0) draw shadow first, offset slightly
        hexSprite.setColor(sf::Color(0,0,0,80));
        hexSprite.setPosition(pos + sf::Vector2f{3.f,2.f});
        hexSprite.setScale({baseScale, baseScale});
        window.draw(hexSprite);

        // 1) draw hex tile
        hexSprite.setColor(sf::Color::White);
        hexSprite.setPosition(pos);
        window.draw(hexSprite);

        // 2) if in highlights, draw bigger yellow
        if (std::find(highlights.begin(), highlights.end(), std::pair<int,int>{c.q,c.r}) != highlights.end()) {
            hexSprite.setScale({baseScale*0.8f, baseScale*0.8f});
            hexSprite.setColor(sf::Color::Yellow);
            window.draw(hexSprite);
            hexSprite.setColor(sf::Color::White);
            hexSprite.setScale({baseScale, baseScale});
        }

        // 3) draw player pieces
        if (c.owner==1) {
            p1Sprite.setPosition(pos);
            p1Sprite.setScale({playerScale, playerScale});
            window.draw(p1Sprite);
        } else if (c.owner==2) {
            p2Sprite.setPosition(pos);
            p2Sprite.setScale({playerScale, playerScale});
            window.draw(p2Sprite);
        }
    }
}

// pick: click x,y -> return cell coords if hit
std::optional<std::pair<int,int>> Board::pick(int x, int y) const {
    float scale = (HEX_RADIUS*2.f)/static_cast<float>(hexTex.getSize().x) * HEX_SPACING;
    for (auto& c : cells) {
        auto pos = axialToPixel(c.q, c.r, HEX_RADIUS, origin);
        sf::FloatRect bounds({pos.x-(hexTex.getSize().x/2.f)*scale,
                              pos.y-(hexTex.getSize().y/2.f)*scale},
                             {hexTex.getSize().x*scale, hexTex.getSize().y*scale});
        if (bounds.contains(sf::Vector2f{static_cast<float>(x), static_cast<float>(y)}))
            return {{c.q,c.r}};
    }
    return {};
}

// getCell: find cell by coords, else null
HexCell* Board::getCell(int q, int r) const {
    for (auto& c : cells)
        if (c.q==q && c.r==r)
            return const_cast<HexCell*>(&c);
    return nullptr;
}

// getLegalMoves: brute force dx,dy in [-2..2], filter legal
std::vector<Move> Board::getLegalMoves(int player) const {
    std::vector<Move> moves;
    for (auto& c : cells) {
        if (c.owner!=player) continue;
        for (int dq=-2; dq<=2; ++dq) {
            for (int dr=-2; dr<=2; ++dr) {
                if (std::abs(dq+dr)>2) continue;
                int nq=c.q+dq, nr=c.r+dr;
                HexCell* dest=getCell(nq,nr);
                if (!dest || dest->owner!=0) continue;
                int dist = std::max(std::abs(dq), std::abs(dr));
                if (dist==1||dist==2) moves.push_back({c.q,c.r,nq,nr,dist==2});
            }
        }
    }
    return moves;
}

// applyMove: clear src if jump, set dst, flip neighbors
int Board::applyMove(const Move& m, int player) {
    HexCell* src = getCell(m.fromQ,m.fromR);
    HexCell* dst = getCell(m.toQ,m.toR);
    if (m.jump && src) src->owner=0;
    if (dst)           dst->owner=player;

    int conv=0;
    int dirs[6][2]={{1,0},{-1,0},{0,1},{0,-1},{1,-1},{-1,1}};
    for (auto& d:dirs) {
        HexCell* nb=getCell(m.toQ+d[0],m.toR+d[1]);
        if (nb && nb->owner!=0 && nb->owner!=player) { nb->owner=player; ++conv; }
    }
    return conv;
}

// count empty cells
int Board::countEmpty() const {
    int cnt=0;
    for (auto& c:cells) if (c.owner==0) ++cnt;
    return cnt;
}

// saveToFile: write state to text file
bool Board::saveToFile(const std::string& filename, int currentPlayer) const {
    std::ofstream f(filename);
    if (!f) return false;
    f << "CURRENT_PLAYER " << currentPlayer << "\n";
    for (auto& c:cells) f << "CELL " << c.q << " " << c.r << " " << c.owner << "\n";
    return true;
}

// loadFromFile: read state back
bool Board::loadFromFile(const std::string& filename, int& outCurrentPlayer) {
    std::ifstream f(filename);
    if (!f) return false;
    std::string tag;
    while (f>>tag) {
        if (tag=="CURRENT_PLAYER") f>>outCurrentPlayer;
        else if (tag=="CELL") {
            int q,r,o; f>>q>>r>>o;
            if (auto* c=getCell(q,r)) c->owner=o;
        }
    }
    return true;
}

// countPieces: how many cells owned by player
int Board::countPieces(int player) const {
    int cnt=0;
    for (auto& c:cells) if (c.owner==player) ++cnt;
    return cnt;
}