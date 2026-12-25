/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#ifndef __tetris_h__
#define __tetris_h__

#include <array>
#include <cstdint>
#include <random>

class TetrisGame {
public:
    static constexpr int Width = 10;
    static constexpr int Height = 20;
    using Board = std::array<std::array<uint8_t, Width>, Height>;
    struct Cell { int x; int y; };
    using Shape = std::array<Cell, 4>;

    explicit TetrisGame(uint32_t seed = std::random_device{}());
    void restart();
    bool move(int dx) noexcept;
    bool rotate() noexcept;
    bool stepDown();
    int hardDrop();
    void togglePause() noexcept;

    const Board& board() const noexcept { return cells; }
    // Board coordinates can include cells above the visible top row.
    Shape activeCells() const noexcept;
    Shape landingCells() const noexcept;
    Shape nextCells() const noexcept; // Unrotated coordinates in the 4 x 4 preview.
    int gravityMs() const noexcept;
    int piece() const noexcept { return currentPiece; }
    int rotation() const noexcept { return currentRotation; }
    int pieceX() const noexcept { return currentX; }
    int pieceY() const noexcept { return currentY; }
    int nextPiece() const noexcept { return upcomingPiece; }
    int score() const noexcept { return points; }
    int lines() const noexcept { return clearedLines; }
    int level() const noexcept { return currentLevel; }
    bool paused() const noexcept { return isPaused; }
    bool gameOver() const noexcept { return isGameOver; }

private:
    Board cells{};
    std::mt19937 random;
    int currentPiece = 0;
    int currentRotation = 0;
    int currentX = 3;
    int currentY = -1;
    int upcomingPiece = 0;
    int points = 0;
    int clearedLines = 0;
    int currentLevel = 1;
    bool isPaused = false;
    bool isGameOver = false;

    Shape shapeAt(int x, int y, int rotation) const noexcept;
    bool collides(const Shape& shape) const noexcept;
    int dropDistance() const noexcept;
    void spawnPiece();
    void lockPiece();
};

#endif//__tetris_h__
