#pragma once

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <random>
#include <string>
#include <vector>

// Параметры игры и окна
constexpr int   GRID_SIZE   = 10;
constexpr int   CELLS_TOTAL = GRID_SIZE * GRID_SIZE;
constexpr float CELL_PX     = 62.0f;
constexpr float FIELD_PX    = CELL_PX * GRID_SIZE;
constexpr float MARGIN      = 24.0f;
constexpr int   NUM_PLAYERS = 2;
constexpr int   DICE_FACES  = 6;
constexpr float PANEL_W     = 320.0f;
constexpr float PANEL_GAP   = 26.0f;

constexpr float WINDOW_W = MARGIN * 2 + FIELD_PX + PANEL_GAP + PANEL_W;
constexpr float WINDOW_H = MARGIN * 2 + FIELD_PX;
constexpr float PANEL_X  = MARGIN * 2 + FIELD_PX + PANEL_GAP;

constexpr float PI = 3.14159265358979f;

// Палитра оформления
const sf::Color BG_TOP(162, 213, 255);
const sf::Color BG_BOTTOM(255, 250, 233);
const sf::Color PANEL_BG(255, 255, 255);
const sf::Color PANEL_BORDER(206, 214, 228);
const sf::Color CELL_A(255, 255, 255);
const sf::Color CELL_B(231, 242, 255);
const sf::Color CELL_BORDER(158, 180, 205);
const sf::Color EVENT_TINT(214, 178, 255, 110);
const sf::Color NUMBER_COL(128, 140, 156);
const sf::Color TEXT_DARK(52, 62, 78);
const sf::Color TEXT_MID(110, 122, 140);
const sf::Color WOOD(196, 138, 66);
const sf::Color WOOD_DARK(122, 78, 30);
const sf::Color SNAKE_BODY(255, 96, 92);
const sf::Color SNAKE_DARK(178, 44, 42);
const sf::Color GOLD(255, 200, 60);

const sf::Color PLAYER_COLORS[NUM_PLAYERS] = {
    sf::Color(255, 108, 82),
    sf::Color(74, 144, 255),
};

sf::Vector2f cellTopLeft(int cell)
{
    int row = cell / GRID_SIZE;
    int col = cell % GRID_SIZE;
    if (row % 2 == 1)
        col = GRID_SIZE - 1 - col;
    return { MARGIN + col * CELL_PX,
             MARGIN + (GRID_SIZE - 1 - row) * CELL_PX };
}

sf::Vector2f cellCenter(int cell)
{
    sf::Vector2f tl = cellTopLeft(cell);
    return { tl.x + CELL_PX / 2.0f, tl.y + CELL_PX / 2.0f };
}

float clamp01(float t) { return std::clamp(t, 0.0f, 1.0f); }

float easeInOut(float t)
{
    t = clamp01(t);
    return t * t * (3.0f - 2.0f * t);
}

float easeOutBack(float t)
{
    t = clamp01(t);
    const float c1 = 1.70158f, c3 = c1 + 1.0f;
    return 1.0f + c3 * std::pow(t - 1.0f, 3) + c1 * std::pow(t - 1.0f, 2);
}

// кириллицу конвертируем в Unicode
sf::String toSfString(const std::string& s)
{
    return sf::String::fromUtf8(s.begin(), s.end());
}
// Описание поля
struct Transition
{
    int  from;
    int  to;
    bool up;
};

struct EventCell
{
    int         cell;
    std::string desc;
    bool        extra;   // true = «Ещё ход», false = «Пропуск хода»
};

const std::vector<Transition> g_transitions = {
    {  3, 22, true },
    {  8, 30, true },
    { 28, 84, true },
    { 58, 77, true },
    { 95, 75, false },
    { 88, 24, false },
    { 62, 18, false },
    { 49, 11, false },
    { 36,  6, false },
    { 21,  9, false },
};

const std::vector<EventCell> g_events = {
    { 12, "Пропуск хода", false },
    { 47, "Ещё ход",      true  },
    { 71, "Пропуск хода", false },
    { 90, "Ещё ход",      true  },
};
// Скруглённый прямоугольник 
sf::ConvexShape roundedRect(sf::Vector2f size, float radius, unsigned per = 8)
{
    sf::ConvexShape shape;
    shape.setPointCount(per * 4);
    float w = size.x, h = size.y;
    radius = std::min(radius, std::min(w, h) * 0.49f);
    const sf::Vector2f centers[4] = {
        { radius, radius }, { w - radius, radius },
        { w - radius, h - radius }, { radius, h - radius }
    };
    const float startAngle[4] = { 180.f, 270.f, 0.f, 90.f };
    unsigned idx = 0;
    for (int c = 0; c < 4; ++c)
        for (unsigned k = 0; k < per; ++k)
        {
            float a = (startAngle[c] + 90.f * float(k) / per) * PI / 180.f;
            shape.setPoint(idx++, { centers[c].x + radius * std::cos(a),
                                    centers[c].y + radius * std::sin(a) });
        }
    return shape;
}

void drawThickLine(sf::RenderWindow& w, sf::Vector2f a, sf::Vector2f b,
                   float thickness, sf::Color col)
{
    sf::Vector2f d = b - a;
    float len = std::hypot(d.x, d.y);
    if (len < 0.001f) return;
    float ang = std::atan2(d.y, d.x) * 180.f / PI;
    sf::RectangleShape r(sf::Vector2f(len, thickness));
    r.setOrigin(0, thickness / 2.f);
    r.setPosition(a);
    r.setRotation(ang);
    r.setFillColor(col);
    w.draw(r);
}

void drawBackground(sf::RenderWindow& w)
{
    sf::VertexArray va(sf::PrimitiveType::TrianglesStrip, 4);
    va[0] = sf::Vertex({ 0, 0 }, BG_TOP);
    va[1] = sf::Vertex({ 0, WINDOW_H }, BG_BOTTOM);
    va[2] = sf::Vertex({ WINDOW_W, 0 }, BG_TOP);
    va[3] = sf::Vertex({ WINDOW_W, WINDOW_H }, BG_BOTTOM);
    w.draw(va);
}

void drawLadder(sf::RenderWindow& w, sf::Vector2f a, sf::Vector2f b)
{
    sf::Vector2f d = b - a;
    float len = std::hypot(d.x, d.y);
    if (len < 2.0f) return;
    sf::Vector2f u = d / len, perp(-u.y, u.x);
    const float rail = 7.0f;
    sf::Vector2f a1 = a + perp * rail, b1 = b + perp * rail;
    sf::Vector2f a2 = a - perp * rail, b2 = b - perp * rail;

    sf::Vector2f sh(2, 3);
    drawThickLine(w, a1 + sh, b1 + sh, 13, sf::Color(0, 0, 0, 40));
    drawThickLine(w, a2 + sh, b2 + sh, 13, sf::Color(0, 0, 0, 40));

    for (const auto& p : { std::make_pair(a1, b1), std::make_pair(a2, b2) })
    {
        drawThickLine(w, p.first, p.second, 11, WOOD_DARK);
        drawThickLine(w, p.first, p.second, 7, WOOD);
    }

    int rungs = std::max(3, int(len / 24));
    for (int i = 1; i < rungs; ++i)
    {
        float s = float(i) / rungs;
        sf::Vector2f p = a + u * (len * s);
        drawThickLine(w, p + perp * (rail + 2), p - perp * (rail + 2), 8, WOOD_DARK);
        drawThickLine(w, p + perp * rail, p - perp * rail, 5, WOOD);
    }
}
void drawSnake(sf::RenderWindow& w, sf::Vector2f head, sf::Vector2f tail)
{
    sf::Vector2f d = tail - head;
    float len = std::hypot(d.x, d.y);
    if (len < 2.0f) return;
    sf::Vector2f u = d / len, perp(-u.y, u.x);

    const int   SEG   = 46;
    const float waves = 2.6f, amp = 7.0f;
    std::vector<sf::Vector2f> pts(SEG + 1);
    for (int i = 0; i <= SEG; ++i)
    {
        float s = float(i) / SEG;
        pts[i] = head + u * (len * s)
               + perp * (std::sin(s * waves * 2 * PI) * amp);
    }

    sf::Vector2f sh(3, 4);
    for (int i = SEG; i >= 0; --i)
    {
        float s = float(i) / SEG;
        float r = (11.f - 4.f * s) + 3.f;
        sf::CircleShape c(r);
        c.setOrigin(r, r);
        c.setPosition(pts[i] + sh);
        c.setFillColor(sf::Color(0, 0, 0, 40));
        w.draw(c);
    }
    for (int i = SEG; i >= 0; --i)
    {
        float s = float(i) / SEG;
        float r = 11.f - 4.f * s;
        sf::CircleShape c(r);
        c.setOrigin(r, r);
        c.setPosition(pts[i]);
        c.setFillColor(SNAKE_DARK);
        w.draw(c);
    }
    for (int i = SEG; i >= 0; --i)
    {
        float s = float(i) / SEG;
        float r = 7.5f - 3.f * s;
        sf::CircleShape c(r);
        c.setOrigin(r, r);
        c.setPosition(pts[i]);
        c.setFillColor(SNAKE_BODY);
        w.draw(c);
    }
 // Голова
    sf::CircleShape headShape(15.f);
    headShape.setOrigin(15.f, 15.f);
    headShape.setPosition(pts[0]);
    headShape.setFillColor(SNAKE_DARK);
    w.draw(headShape);
    headShape.setRadius(12.f);
    headShape.setOrigin(12.f, 12.f);
    headShape.setPosition(pts[0] + u * 2.f);
    headShape.setFillColor(SNAKE_BODY);
    w.draw(headShape);

    // Глаз
    sf::CircleShape eye(4.5f);
    eye.setOrigin(4.5f, 4.5f);
    eye.setPosition(pts[0] + u * 9.f + perp * 4.f);
    eye.setFillColor(sf::Color::White);
    w.draw(eye);
    sf::CircleShape pupil(2.2f);
    pupil.setOrigin(2.2f, 2.2f);
    pupil.setPosition(pts[0] + u * 10.f + perp * 4.5f);
    pupil.setFillColor(sf::Color(30, 30, 30));
    w.draw(pupil);

    // Язычок
    drawThickLine(w, pts[0] + u * 18.f, pts[0] + u * 34.f, 2.5f, sf::Color(255, 60, 60));
}

// обозначение события на клетке: «+» — ещё ход, «×» — пропуск хода
void drawEventBadge(sf::RenderWindow& w, const sf::Font& f, int cell, bool extra)
{
    sf::Vector2f c = cellCenter(cell);
    sf::CircleShape badge(13.f);
    badge.setOrigin(13.f, 13.f);
    badge.setPosition(c);
    badge.setFillColor(sf::Color(255, 255, 255));
    badge.setOutlineThickness(2.5f);
    badge.setOutlineColor(extra ? sf::Color(60, 190, 110) : sf::Color(240, 90, 90));
    w.draw(badge);

    sf::Text t;
    t.setFont(f);
    t.setString(toSfString(extra ? "+" : "x"));
    t.setCharacterSize(16);
    t.setStyle(sf::Text::Bold);
    t.setFillColor(extra ? sf::Color(48, 168, 92) : sf::Color(224, 64, 64));
    sf::FloatRect b = t.getLocalBounds();
    t.setOrigin(b.left + b.width / 2, b.top + b.height / 2);
    t.setPosition(c);
    w.draw(t);
}
//финиш звезда
sf::ConvexShape star(sf::Vector2f center, float outerR, float innerR, sf::Color fill)
{
    sf::ConvexShape s;
    s.setPointCount(10);
    for (int i = 0; i < 10; ++i)
    {
        float r = (i % 2 == 0) ? outerR : innerR;
        float a = -PI / 2 + i * PI / 5;
        s.setPoint(i, { center.x + r * std::cos(a), center.y + r * std::sin(a) });
    }
    s.setFillColor(fill);
    s.setOutlineThickness(2.f);
    s.setOutlineColor(sf::Color(190, 140, 20));
    return s;
}
