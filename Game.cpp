#include "Game.h"
#include <limits>
#include <iostream>
#include <sstream>
#include <SFML/System.hpp>

Game::Game()
: window()
, font()
, stepBuffer()                         // bufor najpierw
, stepSound(stepBuffer)               // potem stepSound od razu z buforem
, killBuffer()
, killSound(killBuffer)
, hexTexture()
, player1Texture()
, player2Texture()
, backgroundTex()
, logoTex(),
player1IconUI(player1Texture),  // HUD icon for player1
 player2IconUI(player2Texture), // HUD icon for player2
 backgroundSpr(backgroundTex), // background sprite
 logoSpr(logoTex)  // logo sprite
, board(hexTexture, player1Texture, player2Texture, {0.f,0.f})  // game board
, scoreText1(font, "", 40) // text for player1 score
, scoreText2(font, "", 40) // text for player2 score
, state(GameState::MENU) // start at menu
, current(1)  // current player = 1
{
    // create game window
    window.create(
        sf::VideoMode({1655, 900}),
        "Hexagon",
        sf::Style::Titlebar | sf::Style::Close,
        sf::State::Windowed
    );
    window.setFramerateLimit(60);  // cap FPS to 60
    // ------ Music setup ------
    // 1) Muzyka w menu (format .ogg lub .wav)
    if (!menuMusic.openFromFile("Mainmenusong.mp3")) { }
    menuMusic.setLooping(true); // loop menu music
    menuMusic.setVolume(5.f);    // low volume 0–100
    // 2) step sound effect
    if (!stepBuffer.loadFromFile("MoveMusic.wav")) { }
    stepSound.setBuffer(stepBuffer);
    stepSound.setVolume(40.f);
    // 3) kill sound effect
    if (!killBuffer.loadFromFile("knife-slice-41231.wav")) { }
    killSound.setBuffer(killBuffer);
    killSound.setVolume(80.f);
    // end game music (play once when game ends)
    if (!endMusic.openFromFile("WinGameMusic.wav")) { }
    endMusic.setLooping(false);
    endMusic.setVolume(60.f);

    // ------ Background setup ------
    backgroundTex.loadFromFile("background.png");
    backgroundSpr.setTexture(backgroundTex, true);
    // scale background to window size
    auto ws = window.getSize();
    backgroundSpr.setScale({
      float(ws.x) / backgroundTex.getSize().x,
      float(ws.y) / backgroundTex.getSize().y}
    );
    // ------ Logo setup ------
    logoTex.loadFromFile("logo.png");
    logoSpr.setTexture(logoTex, true);

    float desiredLogoWidth  = 400.f; // tweak width
    float logoScale         = desiredLogoWidth / logoTex.getSize().x;
    logoSpr.setScale({logoScale, logoScale});
    // center origin after scale
    sf::FloatRect lb = logoSpr.getLocalBounds();
    // 3) origin on center
    logoSpr.setOrigin({lb.position.x + lb.size.x / 2.f,
                      lb.position.y + lb.size.y / 2.f});

    // position logo at 25% down the screen
    auto wse = window.getSize();
    logoSpr.setPosition({wse.x / 2.f, wse.y * 0.25f});

    // ------ Load all textures/fonts ------
    font.openFromFile("DroplineRegular-Wpegz.otf");
    hexTexture.loadFromFile("hex.png");
    player1Texture.loadFromFile("player1.png");
    player2Texture.loadFromFile("player2.png");
    // smooth textures to avoid pixelation
    backgroundTex.setSmooth(true);
    logoTex.setSmooth(true);
    hexTexture.setSmooth(true);
    player1Texture.setSmooth(true);
    player2Texture.setSmooth(true);

    // ------ HUD icons setup ------
    player1IconUI.setTexture(player1Texture, true);
    player2IconUI.setTexture(player2Texture, true);
    const float iconHeight = 48.f;    // icon height in pixels
    float s1 = iconHeight / player1Texture.getSize().y;
    float s2 = iconHeight / player2Texture.getSize().y;
    player1IconUI.setScale({s1, s1}); // scale icons nicely
    player2IconUI.setScale({s2,s2});

    window.setFramerateLimit(60);  // FPS cap again (just in case)
    board.setOrigin({1655/2.f,900/2.f}); // center board
    // score text positions and colors
    scoreText1.setFillColor(sf::Color::White);
    scoreText1.setPosition({20.f,20.f});
    scoreText2.setFillColor(sf::Color::White);
    scoreText2.setPosition({1655.f-200.f,20.f});

    initMenu(); // setup menu buttons
}
// initialize menu with options: PvP, PvAI, Continue, Quit
void Game::initMenu() {
    menu.clear();  // start fresh

    // menu items: label + action lambda
    std::vector<std::pair<std::string,std::function<void()>>> items = {
        {"Player vs Player", [&]{
            board.initialize();           // reset board
            state = GameState::HOTSEAT;  // hotseat mode
            selected.reset();            // clear selection
            current = 1;                 // player1 start
            autoSave();                  // save game
        }},
        {"Player vs AI", [&]{
            board.initialize();
            state = GameState::VSAI;     // vs AI
            selected.reset();
            current = 1;
            autoSave();
        }},
        {"Continue", [&]{
            int cp;
            // try loading autosave, if ok go to hotseat
            if (board.loadFromFile("autosave.txt", cp)) {
                current = cp;
                state = GameState::HOTSEAT;
                selected.reset();
            }
        }},
        {"Quit", [&]{ window.close(); }}  // exit game
    };

    // compute button sizes + positions
    auto ws = window.getSize();
    const float buttonWidth  = 300.f;
    const float buttonHeight = 50.f;
    const float spacing      = 20.f;
    float x = ws.x / 2.f - buttonWidth / 2.f;  // center X
    // start Y below logo
    float startY = logoSpr.getGlobalBounds().position.y
                 + logoSpr.getGlobalBounds().size.y
                 + 80.f;

    // create buttons and add to menu
    for (size_t i = 0; i < items.size(); ++i) {
        MenuButton btn(font, items[i].first, items[i].second);
        btn.setSize({ buttonWidth, buttonHeight });
        btn.setPosition({ x, startY + i * (buttonHeight + spacing) });
        menu.push_back(std::move(btn));
    }
}

// main game loop: handle events, update AI, draw everything
void Game::run() {
    const float iconTextSpacing = 8.f;  // spacing between icon and text

    while (window.isOpen()) {
        processEvents();                   // input handling

        // if AI mode and it's AI's turn, do AI move
        if (state == GameState::VSAI && current == 2) {
            makeAIMove();
            autoSave();
            checkEndCondition();
        }

        window.clear(sf::Color(184, 220, 227)); // clear with light blue

        if (state == GameState::MENU) {
            drawMenu();                  // show main menu
        }
        else if (state == GameState::SUMMARY) {
            drawSummary();               // show final result
        } else {
            // draw game board + HUD
            board.draw(window, selected, current);

            // update score texts
            int p1 = board.countPieces(1);
            int p2 = board.countPieces(2);
            scoreText1.setString("Player 1: " + std::to_string(p1));
            scoreText2.setString("Player 2: " + std::to_string(p2));

            // draw player1 icon + score
            {
                window.draw(scoreText1);
                auto tb = scoreText1.getGlobalBounds();
                auto sb = player1IconUI.getGlobalBounds().size;
                float iconY = tb.position.y + (tb.size.y - sb.y) * 0.5f;
                float iconX = tb.position.x + tb.size.x + iconTextSpacing;
                player1IconUI.setPosition({ iconX, iconY });
                window.draw(player1IconUI);
            }

            // draw player2 icon + score aligned to right
            auto tb2 = scoreText2.getLocalBounds();
            float textWidth  = tb2.size.x;
            auto ws2 = window.getSize();
            float iconWidth2 = player2IconUI.getGlobalBounds().size.x;
            const float rightMargin = 20.f;
            float textX = ws2.x - rightMargin - textWidth;
            float iconX = textX - iconTextSpacing - iconWidth2;
            float y = scoreText2.getPosition().y;
            player2IconUI.setPosition({ iconX, y });
            scoreText2.setPosition({ textX,  y });
            window.draw(player2IconUI);
            window.draw(scoreText2);
        }

        window.display();  // show rendered frame
    }
}

// handle SFML events: input for close, menu clicks, game clicks, etc.
void Game::processEvents() {
    while (auto ev = window.pollEvent()) {
        if (ev->is<sf::Event::Closed>()) {
            window.close();               // close requested
        }
        // ESC in game or summary goes back to menu
        else if ((state == GameState::HOTSEAT ||
                  state == GameState::VSAI    ||
                  state == GameState::SUMMARY) &&
                 ev->is<sf::Event::KeyPressed>())
        {
            auto kp = ev->getIf<sf::Event::KeyPressed>();
            if (kp->code == sf::Keyboard::Key::Escape) {
                autoSave();
                state = GameState::MENU;
                selected.reset();
            }
        }
        // menu click handling
        else if (state == GameState::MENU && ev->is<sf::Event::MouseButtonPressed>()) {
            auto mb = ev->getIf<sf::Event::MouseButtonPressed>();
            if (mb->button == sf::Mouse::Button::Left) {
                sf::Vector2f click{ float(mb->position.x), float(mb->position.y) };
                for (auto& b : menu)
                    if (b.contains(click))
                        b.trigger();        // run button action
            }
        }
        // handle piece picking in hotseat mode
        else if (state == GameState::HOTSEAT && ev->is<sf::Event::MouseButtonPressed>()) {
            auto mb = ev->getIf<sf::Event::MouseButtonPressed>();
            if (mb->button == sf::Mouse::Button::Left) {
                if (auto pick = board.pick(mb->position.x, mb->position.y)) {
                    handlePick(*pick);
                    autoSave();
                    checkEndCondition();
                }
            }
        }
        // same picking logic when player vs AI and human's turn
        else if (state == GameState::VSAI &&
                 current == 1 &&
                 ev->is<sf::Event::MouseButtonPressed>())
        {
            auto mb = ev->getIf<sf::Event::MouseButtonPressed>();
            if (mb->button == sf::Mouse::Button::Left) {
                if (auto pick = board.pick(mb->position.x, mb->position.y)) {
                    handlePick(*pick);
                    autoSave();
                    checkEndCondition();
                }
            }
        }
    }
}

// draw menu screen: background, logo, buttons
void Game::drawMenu() {
    window.draw(backgroundSpr);          // bg image

    if (menuMusic.getStatus() != sf::SoundSource::Status::Playing) {
        menuMusic.play();                // start music if not playing
    }

    window.draw(logoSpr);                // draw logo

    // draw each button with hover effect
    sf::Vector2f mouseWorld = window.mapPixelToCoords(
        sf::Mouse::getPosition(window)
    );
    for (auto& b : menu) {
        b.updateHover(mouseWorld);
        b.draw(window);
    }
}

// handle a hex cell pick or move: select or move piece
void Game::handlePick(std::pair<int,int> pr) {
    auto [q, r] = pr;
    HexCell* cell = board.getCell(q, r);
    if (!cell) return;                   // out-of-board click

    // select your own piece
    if (cell->owner == current) {
        selected = pr;
        return;
    }
    // try moving if selected previously
    if (selected) {
        auto [sq, sr] = *selected;
        HexCell* src = board.getCell(sq, sr);
        if (src && cell->owner == 0) {    // empty target
            int dq = std::abs(q - sq), dr = std::abs(r - sr);
            int dist = std::max(dq, dr);
            if (dist == 1 || dist == 2) { // valid move
                stepSound.play();        // play move sound
                auto kill = board.applyMove({ sq, sr, q, r, dist == 2 }, current);
                if (kill > 0) killSound.play(); // play kill sound if capture

                current = 3 - current;   // switch player
                selected.reset();        // clear selection
            }
        }
    }
}

// AI picks best move greedily, plays sound, and switches turn
void Game::makeAIMove() {
    auto moves = board.getLegalMoves(2);
    if (moves.empty()) return;
    stepSound.play();  // sound for AI move start
    int bestGain = std::numeric_limits<int>::min();
    Move bestMove = moves[0];
    for (auto& m : moves) {
        Board tmp = board;
        int gain = tmp.applyMove(m, 2);
        if (gain > bestGain) {
            bestGain = gain;
            bestMove = m;
        }
    }

   auto kill =  board.applyMove(bestMove, 2);
   if (kill > 0) killSound.play();

    current = 1;  // back to player
}

// check if game ended: no moves or full board, then show summary
void Game::checkEndCondition() {
    bool end =
        board.countEmpty() == 0 ||
        board.getLegalMoves(1).empty() ||
        board.getLegalMoves(2).empty();
    if (end) {
        if (menuMusic.getStatus() == sf::SoundSource::Status::Playing)
            menuMusic.stop();             // stop menu music

        endMusic.play();                 // play win music
        state = GameState::SUMMARY;      // go to summary screen
    }
}

// save current board state and current player to autosave file
void Game::autoSave() {
    board.saveToFile("autosave.txt", current);
}

// draw end game summary: scores and winner text centered
void Game::drawSummary() {
    int p1 = board.countPieces(1);
    int p2 = board.countPieces(2);

    std::string winner;
    if      (p1 > p2) winner = "Player 1 wins!";
    else if (p2 > p1) winner = "Player 2 wins!";
    else              winner = "It's a tie!";

    std::ostringstream oss;
    oss << "Game Over\n"
        << "P1: " << p1 << "   P2: " << p2 << "\n"
        << winner;

    sf::Text text(font, oss.str(), 36); // create text object
    text.setFillColor(sf::Color::White);

    // center the text on screen
    auto bounds = text.getLocalBounds();
    text.setOrigin({bounds.size.x / 2.f, bounds.size.y / 2.f});
    text.setPosition({
        window.getSize().x/2.f,
        window.getSize().y/2.f - bounds.size.y/4.f
    });
    window.draw(text);
}
