/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "tetris.h"

#include <algorithm>
#include <cassert>
#include <limits>

namespace {

void expectOffset(const TetrisGame::Shape& actual, const TetrisGame::Shape& base,
                  int dx = 0, int dy = 0) {
    for (std::size_t i = 0; i < actual.size(); ++i) {
        assert(actual[i].x == base[i].x + dx);
        assert(actual[i].y == base[i].y + dy);
    }
}

void testPauseAndRestart() {
    TetrisGame game(1234);
    assert(game.score() == 0);
    assert(game.lines() == 0);
    assert(game.level() == 1);
    assert(game.gravityMs() == 500);
    assert(!game.gameOver());

    const int initialX = game.pieceX();
    assert(game.move(-1));
    assert(game.pieceX() == initialX - 1);
    assert(game.rotate() || game.piece() == 1);
    assert(game.hardDrop() > 0);
    assert(game.score() > 0);

    const auto active = game.activeCells();
    const auto landing = game.landingCells();
    const auto board = game.board();
    const int score = game.score();
    game.togglePause();
    assert(!game.move(1));
    assert(!game.rotate());
    assert(!game.stepDown());
    assert(game.hardDrop() == 0);
    expectOffset(game.activeCells(), active);
    expectOffset(game.landingCells(), landing);
    assert(game.board() == board);
    assert(game.score() == score);

    game.restart();
    assert(game.board() == TetrisGame::Board{});
    assert(game.score() == 0);
    assert(game.lines() == 0);
    assert(game.gravityMs() == 500);
    assert(!game.paused());
    assert(!game.gameOver());
}

void testDropAndPreview() {
    // Compare the preview and hard drop with individual gravity steps.
    for (uint32_t seed = 0; seed < 32; ++seed) {
        TetrisGame start(seed);
        std::mt19937 rng(seed);
        std::uniform_int_distribution<int> piece(0, 6);
        assert(start.piece() == piece(rng));
        assert(start.nextPiece() == piece(rng));
        for (int turn = 0; turn < 4; ++turn) {
            TetrisGame game = start;
            const auto active = game.activeCells();
            const auto landing = game.landingCells();
            const auto preview = game.nextCells();
            const int distance = landing.front().y - active.front().y;
            expectOffset(landing, active, 0, distance);

            TetrisGame stepped = game;
            for (int i = 0; i < distance; ++i) {
                assert(stepped.stepDown());
            }
            expectOffset(stepped.activeCells(), landing);
            assert(stepped.stepDown());
            assert(game.hardDrop() == distance);
            assert(game.board() == stepped.board());
            assert(game.score() == distance * 2);
            for (const auto cell : landing) {
                assert(cell.x >= 0 && cell.x < TetrisGame::Width);
                assert(cell.y >= 0 && cell.y < TetrisGame::Height);
                assert(game.board()[cell.y][cell.x] == start.piece() + 1);
            }
            assert(game.piece() == start.nextPiece());
            expectOffset(game.activeCells(), preview, game.pieceX(), game.pieceY());
            assert(start.rotate() == (start.piece() != 1));
        }
    }
}

void testWallsAndRotation() {
    TetrisGame game(7); // I
    assert(game.piece() == 0);
    assert(!game.move(std::numeric_limits<int>::max()));
    assert(game.rotate());
    assert(game.move(-5));
    assert(!game.move(-1));
    assert(!game.move(std::numeric_limits<int>::min()));
    expectOffset(game.activeCells(), {{{0, -1}, {0, 0}, {0, 1}, {0, 2}}});
    assert(game.rotate()); // The horizontal piece needs a two-cell kick.
    expectOffset(game.activeCells(), {{{3, 1}, {2, 1}, {1, 1}, {0, 1}}});
    assert(game.move(6));
    assert(!game.move(1));
}

void testDoubleLine() {
    TetrisGame game(4023); // Five square pieces fill two rows.
    for (int x = 0; x < TetrisGame::Width; x += 2) {
        assert(game.piece() == 1);
        const int dx = x - game.activeCells().front().x;
        assert(game.move(dx) == (dx != 0));
        assert(game.hardDrop() == 19);
    }
    assert(game.board() == TetrisGame::Board{});
    assert(game.lines() == 2);
    assert(game.score() == 5 * 19 * 2 + 300);
}

void testTopOut() {
    TetrisGame game(2);
    for (int i = 0; i < 7; ++i) {
        game.rotate();
        game.hardDrop();
    }
    assert(game.rotate());
    // The first cell fits, but another is above the board. Lock none of them.
    const auto shape = game.landingCells();
    assert(shape.front().y >= 0);
    assert(std::any_of(shape.begin(), shape.end(), [](auto cell) { return cell.y < 0; }));
    const auto board = game.board();
    const int score = game.score();
    assert(game.hardDrop() == 0);
    assert(game.gameOver());
    game.togglePause();
    assert(!game.paused());
    assert(!game.move(1));
    assert(!game.rotate());
    assert(!game.stepDown());
    assert(game.hardDrop() == 0);
    assert(game.board() == board);
    assert(game.score() == score);
    game.restart();
    assert(!game.gameOver());
    assert(game.board() == TetrisGame::Board{});
}

} // namespace

int main() {
    testPauseAndRestart();
    testDropAndPreview();
    testWallsAndRotation();
    testDoubleLine();
    testTopOut();
}
