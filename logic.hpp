#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include <array>
#include <random>
constexpr int NUM_PLAYERS = 2;
constexpr int DICE_FACES = 6;
constexpr int CELLS_TOTAL = 100;
struct Transition { int from; int to; bool up; };
struct EventCell { int cell; std::string desc; bool extra; };
struct Confetti
{
    sf::Vector2f pos, vel;
    float rot = 0, rotV = 0, w = 8, h = 10;
    sf::Color color;
    float life = 0, maxLife = 1;
};
extern const std::vector<Transition> g_transitions;
extern const std::vector<EventCell> g_events;
class Game
{
public:
    Game() { reset(); }
    void reset()
    {
        positions.fill(0);
        skip.fill(false);
        extra.fill(false);
        current_ = 0;
    }
    int rollDice()
    {
        static std::mt19937 rng{ std::random_device{}() };
        static std::uniform_int_distribution<int> dist(1, DICE_FACES);
        // Провереено: генератор выдаёт числа от 1 до 6
        return dist(rng);
    }
    int transitionTo(int cell) const
    {
        for (const auto& t : g_transitions)
            if (t.from == cell) return t.to;
        return -1;
    }
    bool isLadder(int cell) const
    {
        for (const auto& t : g_transitions)
            if (t.from == cell) return t.up;
        return false;
    }
    const EventCell* eventAt(int cell) const
    {
        for (const auto& e : g_events)
            if (e.cell == cell) return &e;
        return nullptr;
    }
    void applyEvent(int cell)
    {
        const EventCell* e = eventAt(cell);
        if (!e) return;
        if (e->extra) extra[current_] = true;
        else          skip[current_]  = true;
    }
    int         position(int i) const   { return positions[i]; }
    void        setPosition(int i, int p) { positions[i] = p; }
    int         current() const         { return current_; }
    void        setCurrent(int i)       { current_ = i; }
    bool        mustSkip(int i) const   { return skip[i]; }
    void        clearSkip(int i)        { skip[i] = false; }
    bool        hasExtra(int i) const   { return extra[i]; }
    void        clearExtra(int i)       { extra[i] = false; }
    static std::string name(int i)      { return "Игрок " + std::to_string(i + 1); }
private:
    std::array<int, NUM_PLAYERS>  positions{};
    std::array<bool, NUM_PLAYERS> skip{};
    std::array<bool, NUM_PLAYERS> extra{};
    int current_ = 0;
};

void spawnConfetti(std::vector<Confetti>& v, const sf::Color& accent)
{
    std::mt19937 rng{ std::random_device{}() };
    std::uniform_real_distribution<float> rx(0.f, 1200.f);
    std::uniform_real_distribution<float> ry(-120.f, -10.f);
    std::uniform_real_distribution<float> vx(-140.f, 140.f);
    std::uniform_real_distribution<float> vy(140.f, 430.f);
    std::uniform_real_distribution<float> rot(-6.f, 6.f);
    std::uniform_real_distribution<float> rotv(-420.f, 420.f);
    std::uniform_real_distribution<float> sz(6.f, 13.f);
    std::uniform_real_distribution<float> life(2.2f, 4.5f);
    const sf::Color palette[6] = {
        accent, sf::Color(255, 255, 255), sf::Color(255, 200, 60), sf::Color(120, 220, 255),
        sf::Color(255, 160, 120), sf::Color(150, 255, 170)
    };
    std::uniform_int_distribution<int> ci(0, 5);
    v.clear();
    v.reserve(170);
    for (int i = 0; i < 170; ++i)
    {
        Confetti c;
        c.pos = { rx(rng), ry(rng) };
        c.vel = { vx(rng), vy(rng) };
        c.rot = rot(rng);
        c.rotV = rotv(rng);
        c.w = sz(rng);
        c.h = sz(rng) * 1.3f;
        c.color = palette[ci(rng)];
        c.maxLife = c.life = life(rng);
        v.push_back(c);
    }
}
bool finishTurn(Game& g, bool& gameOver, std::string& status, int finalPos)
{
    if (finalPos == CELLS_TOTAL - 1)
    {
        gameOver = true;
        status = "Победил " + Game::name(g.current()) + "!";
        return true;
    }
    int cur = g.current();
    bool extra = g.hasExtra(cur);
    g.clearExtra(cur);
    if (extra)
    {
        status = Game::name(cur) + " бросает ещё раз!";
        return false;
    }
    int next = (cur + 1) % NUM_PLAYERS;
    g.setCurrent(next);
    if (g.mustSkip(next))
    {
        g.clearSkip(next);
        status = Game::name(next) + " пропускает ход";
        next = (next + 1) % NUM_PLAYERS;
        g.setCurrent(next);
        status += ", ходит " + Game::name(next);
    }
    return false;
}
