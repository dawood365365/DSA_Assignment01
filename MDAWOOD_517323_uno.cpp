#include "uno.h"
#include <vector>
#include <string>
#include <random>
#include <algorithm>
#include <sstream>
#include <thread>
#include <chrono>
#include <iostream>
#include <unordered_map>
using namespace std;

// Structure to store a single card's info
struct Card {
    string color;
    string value;
};

// Internal data structure for UNO game state
struct GameData {
    int totalPlayers;
    vector<Card> deck;
    vector<vector<Card>> hands;
    vector<Card> discardPile;
    int currentTurn;
    int playDirection;
    mt19937 rng;
    int winner;
    bool isStalemate;
    int idleTurns;

    GameData(int n)
        : totalPlayers(n), currentTurn(0), playDirection(1),
          rng(1234), winner(-1), isStalemate(false), idleTurns(0) {}

    // Helper to get next player's index considering direction
    int nextPlayer(int from, int step = 1) const {
        int idx = (from + step * playDirection) % totalPlayers;
        if (idx < 0) idx += totalPlayers;
        return idx;
    }
};

// Store all UNO instances
static unordered_map<UNOGame*, GameData*> allGames;

// Check if card can be played on top of another
static bool canPlay(const Card &c, const Card &top) {
    return (c.color == top.color) || (c.value == top.value);
}

// Prepare and fill the deck
static void createDeck(vector<Card> &deck) {
    deck.clear();
    vector<string> colors = {"Red", "Green", "Blue", "Yellow"};
    vector<string> numbers = {"0","1","2","3","4","5","6","7","8","9"};
    vector<string> specials = {"Skip", "Reverse", "Draw Two"};

    for (auto &col : colors) {
        for (auto &num : numbers)
            deck.push_back({col, num});
        for (auto &s : specials)
            for (int i = 0; i < 3; ++i)
                deck.push_back({col, s});
    }
}

UNOGame::UNOGame(int numPlayers) {
    allGames[this] = new GameData(numPlayers);
}

void UNOGame::initialize() {
    GameData* data = allGames[this];
    data->deck.clear();
    data->hands.assign(data->totalPlayers, {});
    data->discardPile.clear();
    data->winner = -1;
    data->isStalemate = false;
    data->idleTurns = 0;
    data->rng.seed(1234);
    data->playDirection = 1;
    data->currentTurn = 0;

    createDeck(data->deck);
    shuffle(data->deck.begin(), data->deck.end(), data->rng);

    // Deal 7 cards to each player
    for (int i = 0; i < data->totalPlayers * 7; ++i) {
        data->hands[i % data->totalPlayers].push_back(data->deck.back());
        data->deck.pop_back();
    }

    // Place one card to start discard pile
    data->discardPile.push_back(data->deck.back());
    data->deck.pop_back();
}

bool UNOGame::isGameOver() const {
    GameData* data = allGames.at(const_cast<UNOGame*>(this));
    return (data->winner != -1) || data->isStalemate;
}

int UNOGame::getWinner() const {
    GameData* data = allGames.at(const_cast<UNOGame*>(this));
    return data->winner;
}

string UNOGame::getState() const {
    GameData* data = allGames.at(const_cast<UNOGame*>(this));
    ostringstream out;

    out << "Turn: Player " << data->currentTurn
        << " | Direction: " << (data->playDirection == 1 ? "Clockwise" : "Counter-Clockwise")
        << " | Top Card: " << data->discardPile.back().color << " " << data->discardPile.back().value
        << " | Cards in hand: ";

    for (int i = 0; i < data->totalPlayers; ++i) {
        out << "P" << i << ":" << data->hands[i].size();
        if (i != data->totalPlayers - 1) out << ", ";
    }

    return out.str();
}

void UNOGame::playTurn() {
    GameData* data = allGames[this];
    if (isGameOver()) return;

    vector<Card> &hand = data->hands[data->currentTurn];
    Card topCard = data->discardPile.back();
    int chosenCard = -1;

    // Try to find a playable card by color
    for (int i = 0; i < (int)hand.size(); ++i)
        if (hand[i].color == topCard.color) { chosenCard = i; break; }

    // If not found, try by value
    if (chosenCard == -1)
        for (int i = 0; i < (int)hand.size(); ++i)
            if (hand[i].value == topCard.value) { chosenCard = i; break; }

    // No card playable, must draw
    if (chosenCard == -1) {
        if (!data->deck.empty()) {
            Card draw = data->deck.back();
            data->deck.pop_back();

            if (canPlay(draw, topCard)) {
                data->discardPile.push_back(draw);

                if (draw.value == "Reverse")
                    data->playDirection *= -1;
                else if (draw.value == "Skip")
                    data->currentTurn = data->nextPlayer(data->currentTurn, 2);
                else if (draw.value == "Draw Two") {
                    int next = data->nextPlayer(data->currentTurn, 1);
                    for (int d = 0; d < 2 && !data->deck.empty(); ++d)
                        data->hands[next].push_back(data->deck.back()), data->deck.pop_back();
                    data->currentTurn = data->nextPlayer(data->currentTurn, 2);
                } else
                    data->currentTurn = data->nextPlayer(data->currentTurn, 1);

                data->idleTurns = 0;
                return;
            } else {
                hand.push_back(draw);
            }
        } else {
            // Deck is empty, might become stalemate
            data->idleTurns++;
            if (data->idleTurns >= data->totalPlayers) {
                data->isStalemate = true;
                return;
            }
            data->currentTurn = data->nextPlayer(data->currentTurn, 1);
            return;
        }
    }

    // Play a valid card
    if (chosenCard != -1) {
        Card play = hand[chosenCard];
        hand.erase(hand.begin() + chosenCard);
        data->discardPile.push_back(play);

        if (hand.size() == 1) cout << "UNO!" << endl;
        if (hand.empty()) { data->winner = data->currentTurn; return; }

        if (play.value == "Reverse") {
            data->playDirection *= -1;
            data->currentTurn = data->nextPlayer(data->currentTurn, 1);
        } else if (play.value == "Skip") {
            data->currentTurn = data->nextPlayer(data->currentTurn, 2);
        } else if (play.value == "Draw Two") {
            int target = data->nextPlayer(data->currentTurn, 1);
            for (int d = 0; d < 2 && !data->deck.empty(); ++d)
                data->hands[target].push_back(data->deck.back()), data->deck.pop_back();
            data->currentTurn = data->nextPlayer(data->currentTurn, 2);
        } else {
            data->currentTurn = data->nextPlayer(data->currentTurn, 1);
        }

        data->idleTurns = 0;
    }

    // Check stalemate if deck runs out
    if (data->deck.empty()) {
        data->idleTurns++;
        if (data->idleTurns >= data->totalPlayers)
            data->isStalemate = true;
    }
}

int main() {
    cout << "=== UNO Simulation ===" << endl;

    UNOGame game(3);
    game.initialize();

    cout << "Initial State:\n" << game.getState() << endl;
    cout << "----------------------------------" << endl;

    int turn = 0;
    while (!game.isGameOver()) {
        cout << "Turn " << ++turn << ":\n";
        game.playTurn();
        cout << game.getState() << endl;
        cout << "----------------------------------" << endl;
    }

    if (game.getWinner() != -1)
        cout << "🎉 Player " << game.getWinner() << " wins!\n";
    else
        cout << "Game ended in a draw.\n";

    return 0;
}
