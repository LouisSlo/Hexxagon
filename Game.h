#pragma once
#ifndef GAME_H
#define GAME_H

#include <SFML/Graphics.hpp>

#include "Board.h"
#include "MenuButton.h"
#include <SFML/Audio.hpp>

// possible game modes/screens
enum class GameState {
    MENU,      // main menu screen
    HOTSEAT,   // two players on same keyboard
    VSAI,      // player vs computer
    SUMMARY    // final score screen
};

class Game {
public:
    Game();               // constructor: setup window, resources, UI
    void run();           // main loop: input, updates, drawing

private:
    void initMenu();      // build menu buttons & positions
    void processEvents(); // handle keyboard & mouse events
    void drawMenu();      // render menu screen
    void handlePick(std::pair<int,int> pr); // handle hex cell clicks/moves
    void makeAIMove();    // AI move logic & sound
    void checkEndCondition(); // detect game over, switch to summary
    void autoSave();      // save state to file for Continue option
    void drawSummary();   // render end-game results

    // audio resources
    sf::Music       menuMusic;   // looping menu background track
    sf::Music       endMusic;    // one-shot end-game music
    sf::SoundBuffer stepBuffer;  // raw audio for step effect
    sf::Sound       stepSound;   // step sound player
    sf::SoundBuffer killBuffer;  // raw audio for kill effect
    sf::Sound       killSound;   // kill sound player

    // window & drawing
    sf::RenderWindow window;      // main game window
    sf::Font         font;        // font for texts

    // textures & sprites
    sf::Texture  hexTexture;      // hex tile image
    sf::Texture  player1Texture;  // player1 piece image
    sf::Texture  player2Texture;  // player2 piece image
    sf::Sprite   player1IconUI;   // HUD icon for player1
    sf::Sprite   player2IconUI;   // HUD icon for player2
    sf::Texture  backgroundTex;   // full-screen background
    sf::Sprite   backgroundSpr;   // sprite for background
    sf::Texture  logoTex;         // game title logo
    sf::Sprite   logoSpr;         // sprite for logo

    Board                         board;      // game board logic + state
    std::vector<MenuButton>       menu;       // list of menu buttons
    sf::Text                      scoreText1; // on-screen score for player1
    sf::Text                      scoreText2; // on-screen score for player2
    GameState                     state;      // current game mode
    int                           current;    // current player (1 or 2)
    std::optional<std::pair<int,int>> selected; // selected hex cell coords
};

#endif // GAME_H
