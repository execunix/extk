/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     GPL-2.0+
 */

#include "tetris.h"

#include <algorithm>

namespace {

constexpr TetrisGame::Shape Shapes[] = {
    {{{0, 1}, {1, 1}, {2, 1}, {3, 1}}}, // I
    {{{1, 0}, {2, 0}, {1, 1}, {2, 1}}}, // O
    {{{1, 0}, {0, 1}, {1, 1}, {2, 1}}}, // T
    {{{1, 0}, {2, 0}, {0, 1}, {1, 1}}}, // S
    {{{0, 0}, {1, 0}, {1, 1}, {2, 1}}}, // Z
    {{{0, 0}, {0, 1}, {1, 1}, {2, 1}}}, // J
    {{{2, 0}, {0, 1}, {1, 1}, {2, 1}}}  // L
};

} // namespace

TetrisGame::TetrisGame(uint32_t seed) : random(seed) {
    restart();
}

void TetrisGame::restart() {
    for (auto& row : cells) {
        row.fill(0);
    }
    points = 0;
    clearedLines = 0;
    currentLevel = 1;
    isPaused = false;
    isGameOver = false;
    std::uniform_int_distribution<int> pieceDist(0, 6);
    upcomingPiece = pieceDist(random);
    spawnPiece();
}

TetrisGame::Shape TetrisGame::shapeAt(int x, int y, int rotation) const noexcept {
    Shape shape = Shapes[currentPiece];
    for (Cell& cell : shape) {
        for (int i = 0; i < rotation; ++i) {
            cell = {3 - cell.y, cell.x};
        }
        cell.x += x;
        cell.y += y;
    }
    return shape;
}

TetrisGame::Shape TetrisGame::activeCells() const noexcept {
    return shapeAt(currentX, currentY, currentRotation);
}

TetrisGame::Shape TetrisGame::landingCells() const noexcept {
    return shapeAt(currentX, currentY + dropDistance(), currentRotation);
}

TetrisGame::Shape TetrisGame::nextCells() const noexcept {
    return Shapes[upcomingPiece];
}

int TetrisGame::gravityMs() const noexcept {
    return std::max(90, 500 - (currentLevel - 1) * 35);
}

bool TetrisGame::collides(const Shape& shape) const noexcept {
    for (const Cell cell : shape) {
        if (cell.x < 0 || cell.x >= Width || cell.y >= Height ||
            (cell.y >= 0 && cells[cell.y][cell.x] != 0)) {
            return true;
        }
    }
    return false;
}

int TetrisGame::dropDistance() const noexcept {
    Shape below = activeCells();
    int distance = 0;
    while (!isGameOver) {
        for (Cell& cell : below) {
            ++cell.y;
        }
        if (collides(below)) {
            break;
        }
        ++distance;
    }
    return distance;
}

void TetrisGame::spawnPiece() {
    currentPiece = upcomingPiece;
    std::uniform_int_distribution<int> pieceDist(0, 6);
    upcomingPiece = pieceDist(random);
    currentRotation = 0;
    currentX = 3;
    currentY = -1;
    if (collides(activeCells())) {
        isGameOver = true;
    }
}

bool TetrisGame::move(int dx) noexcept {
    if (isPaused || isGameOver || dx == 0 || dx <= -Width || dx >= Width) {
        return false;
    }
    if (!collides(shapeAt(currentX + dx, currentY, currentRotation))) {
        currentX += dx;
        return true;
    }
    return false;
}

bool TetrisGame::rotate() noexcept {
    if (isPaused || isGameOver || currentPiece == 1) {
        return false;
    }
    const int nextRotation = (currentRotation + 1) % 4;
    constexpr int kicks[] = {0, -1, 1, -2, 2};
    for (const int kick : kicks) {
        if (!collides(shapeAt(currentX + kick, currentY, nextRotation))) {
            currentX += kick;
            currentRotation = nextRotation;
            return true;
        }
    }
    return false;
}

bool TetrisGame::stepDown() {
    if (isPaused || isGameOver) {
        return false;
    }
    if (!collides(shapeAt(currentX, currentY + 1, currentRotation))) {
        ++currentY;
        return true;
    }
    lockPiece();
    return true;
}

int TetrisGame::hardDrop() {
    if (isPaused || isGameOver) {
        return 0;
    }
    const int distance = dropDistance();
    currentY += distance;
    points += distance * 2;
    lockPiece();
    return distance;
}

void TetrisGame::togglePause() noexcept {
    if (!isGameOver) {
        isPaused = !isPaused;
    }
}

void TetrisGame::lockPiece() {
    const Shape shape = activeCells();
    if (std::any_of(shape.begin(), shape.end(), [](Cell cell) { return cell.y < 0; })) {
        isGameOver = true;
        return;
    }
    for (const Cell cell : shape) {
        cells[cell.y][cell.x] = static_cast<uint8_t>(currentPiece + 1);
    }

    int removed = 0;
    for (int y = Height - 1; y >= 0;) {
        const bool full = std::all_of(cells[y].begin(), cells[y].end(),
                                      [](uint8_t cell) { return cell != 0; });
        if (full) {
            for (int row = y; row > 0; --row) {
                cells[row] = cells[row - 1];
            }
            cells[0].fill(0);
            ++removed;
        } else {
            --y;
        }
    }
    if (removed > 0) {
        constexpr int lineScores[] = {0, 100, 300, 500, 800};
        points += lineScores[removed] * currentLevel;
        clearedLines += removed;
        currentLevel = clearedLines / 10 + 1;
    }
    spawnPiece();
}
