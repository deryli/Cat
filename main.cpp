#include "logic.hpp"
#include "game_art.hpp"
#include <iostream>
#include <cstdint>

// Массивы правил
const std::vector<Transition> g_transitions = {
    {  3, 22, true }, {  8, 30, true }, { 28, 84, true }, { 58, 77, true },
    { 95, 75, false }, { 88, 24, false }, { 62, 18, false }, { 49, 11, false },
    { 36,  6, false }, { 21,  9, false },
};

const std::vector<EventCell> g_events = {
    { 12, "Пропуск хода", false }, { 47, "Ещё ход", true },
    { 71, "Пропуск хода", false }, { 90, "Ещё ход", true },
};

// Сохранение скриншота
void captureScreenshot(sf::RenderWindow& w, const std::string& file)
{
    sf::Texture tex;
    if (tex.create(w.getSize().x, w.getSize().y))
    {
        tex.update(w);
        tex.copyToImage().saveToFile(file);
        std::cout << "saved " << file << std::endl;
    }
}

int main(int argc, char** argv)
{
    bool shotOnce = false;
    for (int i = 1; i < argc; ++i)
        if (std::string(argv[i]) == "--shot") shotOnce = true;

    std::string titleStr = "Ходилка-бродилка: змейки и лестницы";
    sf::String titleText = sf::String::fromUtf8(titleStr.begin(), titleStr.end());

    sf::ContextSettings ctx;
    ctx.antialiasingLevel = 8;

    sf::RenderWindow window(sf::VideoMode((unsigned)WINDOW_W, (unsigned)WINDOW_H),
                            titleText, sf::Style::Titlebar | sf::Style::Close | sf::Style::Resize, ctx);
    window.setFramerateLimit(60);
    window.setView(sf::View(sf::FloatRect(0, 0, WINDOW_W, WINDOW_H)));

    // Шрифты
    sf::Font font, fontBold;
    {
        const char* regular[] = { "C:/Windows/Fonts/arial.ttf", "C:/Windows/Fonts/segoeui.ttf", "C:/Windows/Fonts/times.ttf" };
        const char* bold[]    = { "C:/Windows/Fonts/arialbd.ttf", "C:/Windows/Fonts/segoeuib.ttf", "C:/Windows/Fonts/timesbd.ttf" };
        bool ok = false;
        for (const char* p : regular) if (font.loadFromFile(p)) { ok = true; break; }
        bool okB = false;
        for (const char* p : bold) if (fontBold.loadFromFile(p)) { okB = true; break; }
        if (!okB) fontBold = font;
        if (!ok) std::cerr << "Не удалось загрузить шрифт." << std::endl;
    }

    auto mkText = [&](const std::string& s, unsigned size, sf::Color col, bool bold = false) {
        sf::Text t;
        t.setFont(bold ? fontBold : font);
        t.setString(toSfString(s));
        t.setCharacterSize(size);
        t.setFillColor(col);
        if (bold) t.setStyle(sf::Text::Bold);
        return t;
    };

    Game game;
    bool gameOver = false;
    float winTimer = 0.f;
    std::vector<Confetti> confetti;

    int diceFace = 6;
    float rollAnim = 0.f;
    int rolledValue = 1;

    bool moveActive = false;
    std::vector<int> path;
    int pathIndex = 0;
    float moveT = 0.f;
    float moveStepDur = 0.18f;
    bool isTransitionHop = false;
    int hopFrom = 0, hopTo = 0;

    std::string status = "Нажмите ПРОБЕЛ, чтобы бросить кубик";

    // Предсозданные статичные элементы поля
    std::vector<sf::RectangleShape> cells;
    std::vector<sf::Text>           numbers;
    for (int i = 0; i < CELLS_TOTAL; ++i)
    {
        sf::RectangleShape sq(sf::Vector2f(CELL_PX, CELL_PX));
        sq.setPosition(cellTopLeft(i));
        sq.setFillColor((((i / GRID_SIZE) + i) % 2 == 0) ? CELL_A : CELL_B);
        cells.push_back(sq);
    }
    for (int i = 0; i < CELLS_TOTAL; ++i)
    {
        sf::Text t;
        t.setFont(font);
        t.setString(std::to_string(i + 1));
        t.setCharacterSize(13);
        t.setFillColor(NUMBER_COL);
        sf::Vector2f c = cellCenter(i);
        sf::FloatRect b = t.getLocalBounds();
        t.setPosition(c.x - b.width / 2.f, c.y - b.height / 2.f - 8.f);
        numbers.push_back(t);
    }

    sf::Clock clock;
    float time = 0.f;
    bool shotDone = false;

    while (window.isOpen())
    {
        float dt = std::min(clock.restart().asSeconds(), 0.05f);
        time += dt;

        sf::Event event;
        while (window.pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
                window.close();
            if (event.type == sf::Event::KeyPressed)
            {
                if (event.key.code == sf::Keyboard::Escape)
                    window.close();

                if (event.key.code == sf::Keyboard::F12)
                    captureScreenshot(window, "screenshot.png");

                if (event.key.code == sf::Keyboard::Space ||
                    (gameOver && event.key.code == sf::Keyboard::R))
                {
                    if (gameOver)
                    {
                        game.reset();
                        gameOver = false;
                        winTimer = 0.f;
                        confetti.clear();
                        diceFace = 6;
                        rollAnim = 0.f;
                        moveActive = false;
                        path.clear();
                        status = "Нажмите ПРОБЕЛ, чтобы бросить кубик";
                    }
                    else if (!moveActive && rollAnim <= 0.f)
                    {
                        int cur = game.current();
                        rolledValue = game.rollDice();
                        rollAnim = 0.55f;
                        status = Game::name(cur) + " бросает кубик...";
                    }
                }
            }
        }

        if (rollAnim > 0.f)
        {
            rollAnim -= dt;
            if (rollAnim <= 0.f)
            {
                diceFace = rolledValue;
                int cur = game.current();
                int from = game.position(cur);
                int to = from;
                if (from + rolledValue < CELLS_TOTAL)
                    to = from + rolledValue;
                else
                    status = Game::name(cur) + ": " + std::to_string(rolledValue) +
                             " — перелёт, нужно точно попасть на финиш";

                path.clear();
                for (int c = from; c <= to; ++c) path.push_back(c);
                pathIndex = 0;
                moveT = 0.f;
                moveStepDur = 0.20f;
                isTransitionHop = false;
                hopFrom = from;
                hopTo = to;
                moveActive = !path.empty();
                if (moveActive)
                    status = Game::name(cur) + " идёт...";
            }
            else
            {
                diceFace = 1 + std::rand() % DICE_FACES;
            }
        }

        if (moveActive)
        {
            moveT += dt / moveStepDur;
            if (moveT >= 1.f)
            {
                moveT = 0.f;
                ++pathIndex;
                if (pathIndex >= int(path.size()) - 1)
                {
                    moveActive = false;
                    int cur = game.current();
                    int finalPos = path.back();
                    game.setPosition(cur, finalPos);

                    int transTo = game.transitionTo(finalPos);
                    if (transTo >= 0)
                    {
                        isTransitionHop = true;
                        path = { finalPos, transTo };
                        pathIndex = 0;
                        moveT = 0.f;
                        moveStepDur = 0.38f;
                        hopFrom = finalPos;
                        hopTo = transTo;
                        moveActive = true;
                        status = Game::name(cur) + (game.isLadder(finalPos)
                                    ? " попал на лестницу!" : " попал на змею!");
                    }
                    else
                    {
                        const EventCell* ev = game.eventAt(finalPos);
                        if (ev)
                        {
                            status = Game::name(cur) + ": " + ev->desc;
                            game.applyEvent(finalPos);
                        }
                        else
                        {
                            status = Game::name(cur) + " на клетке " +
                                     std::to_string(finalPos + 1);
                        }
                        bool won = finishTurn(game, gameOver, status, finalPos);
                        if (won)
                            spawnConfetti(confetti, PLAYER_COLORS[game.current()]);
                    }
                }
                else
                {
                    game.setPosition(game.current(), path[pathIndex]);
                }
            }
        }

        window.clear(sf::Color(240, 242, 247));
        drawBackground(window);

        auto fieldPanel = roundedRect({ FIELD_PX + 16, FIELD_PX + 16 }, 18);
        fieldPanel.setPosition({ MARGIN - 8, MARGIN - 8 });
        fieldPanel.setFillColor(sf::Color(255, 255, 255, 200));
        window.draw(fieldPanel);

        for (auto& sq : cells) window.draw(sq);

        auto startMark = sf::CircleShape(CELL_PX * 0.3f);
        startMark.setOrigin(startMark.getRadius(), startMark.getRadius());
        startMark.setPosition(cellCenter(0));
        startMark.setFillColor(sf::Color(255, 255, 255));
        startMark.setOutlineThickness(3.f);
        startMark.setOutlineColor(sf::Color(90, 200, 120));
        window.draw(startMark);
        window.draw(star(cellCenter(CELLS_TOTAL - 1), 16.f, 6.f, GOLD));

        for (const auto& e : g_events)
        {
            sf::RectangleShape tint(sf::Vector2f(CELL_PX, CELL_PX));
            tint.setPosition(cellTopLeft(e.cell));
            tint.setFillColor(EVENT_TINT);
            window.draw(tint);
            drawEventBadge(window, font, e.cell, e.extra);
        }

        for (auto& t : numbers) window.draw(t);

        for (const auto& tr : g_transitions)
        {
            if (tr.up) drawLadder(window, cellCenter(tr.from), cellCenter(tr.to));
            else       drawSnake(window, cellCenter(tr.from), cellCenter(tr.to));
        }

        sf::RectangleShape border(sf::Vector2f(FIELD_PX, FIELD_PX));
        border.setPosition({ MARGIN, MARGIN });
        border.setFillColor(sf::Color::Transparent);
        border.setOutlineThickness(2.f);
        border.setOutlineColor(CELL_BORDER);
        window.draw(border);

        auto chipPos = [&](int player) -> sf::Vector2f {
            sf::Vector2f p = cellCenter(game.position(player));
            if (player == 1) p += sf::Vector2f(11.f, -7.f);
            if (moveActive && player == game.current())
            {
                int a = path[pathIndex];
                int b = path[std::min(pathIndex + 1, int(path.size()) - 1)];
                float e = easeInOut(moveT);
                p = cellCenter(a) + (cellCenter(b) - cellCenter(a)) * e;
                if (player == 1) p += sf::Vector2f(11.f, -7.f);
            }
            return p;
        };

        for (int pl = 0; pl < NUM_PLAYERS; ++pl)
        {
            sf::Vector2f base = cellCenter(game.position(pl));
            if (pl == 1) base += sf::Vector2f(11.f, -7.f);
            bool isMoving = moveActive && pl == game.current();
            sf::Vector2f p = isMoving ? chipPos(pl) : base;

            float hop = 0.f;
            if (isMoving) hop = std::sin(PI * clamp01(moveT)) * 22.f;
            sf::CircleShape shadow(13.f);
            shadow.setOrigin(13.f, 13.f);
            shadow.setPosition(p.x, p.y + 17.f);
            shadow.setScale(1.f - hop * 0.008f, 0.45f);
            shadow.setFillColor(sf::Color(0, 0, 0, 55));
            window.draw(shadow);

            if (pl == game.current() && !gameOver)
            {
                float pr = 30.f + 5.f * std::sin(time * 4.f + pl);
                sf::CircleShape glow(pr);
                glow.setOrigin(pr, pr);
                sf::Color gc = PLAYER_COLORS[pl];
                gc.a = 90;
                glow.setFillColor(gc);
                glow.setPosition(p.x, p.y - hop);
                window.draw(glow);

                sf::CircleShape ring(21.f);
                ring.setOrigin(21.f, 21.f);
                ring.setFillColor(sf::Color::Transparent);
                ring.setOutlineThickness(3.f);
                ring.setOutlineColor(PLAYER_COLORS[pl]);
                ring.setPosition(p.x, p.y - hop);
                window.draw(ring);
            }

            sf::Vector2f chipP(p.x, p.y - hop);
            sf::CircleShape chip(16.f);
            chip.setOrigin(16.f, 16.f);
            chip.setFillColor(sf::Color(30, 34, 42));
            chip.setPosition(chipP + sf::Vector2f(0, 2));
            window.draw(chip);
            chip.setFillColor(PLAYER_COLORS[pl]);
            chip.setPosition(chipP);
            window.draw(chip);

            sf::CircleShape shine(4.5f);
            shine.setOrigin(4.5f, 4.5f);
            shine.setPosition(chipP + sf::Vector2f(-6.f, -7.f));
            shine.setFillColor(sf::Color(255, 255, 255, 140));
            window.draw(shine);

            sf::Text num = mkText(std::to_string(pl + 1), 14, sf::Color::White, true);
            sf::FloatRect nb = num.getLocalBounds();
            num.setOrigin(nb.left + nb.width / 2, nb.top + nb.height / 2);
            num.setPosition(chipP);
            window.draw(num);
        }

        auto panel = roundedRect({ PANEL_W, FIELD_PX }, 18);
        panel.setPosition({ PANEL_X, MARGIN });
        panel.setFillColor(PANEL_BG);
        panel.setOutlineThickness(2.f);
        panel.setOutlineColor(PANEL_BORDER);
        window.draw(panel);

        const float px = PANEL_X + 22.f;
        const float pw = PANEL_W - 44.f;

        auto title = mkText("Ходилка-бродилка", 26, TEXT_DARK, true);
        title.setPosition(px, MARGIN + 20.f);
        window.draw(title);

        auto sub = mkText("Змейки и лестницы", 14, TEXT_MID);
        sub.setPosition(px, MARGIN + 54.f);
        window.draw(sub);

        sf::RectangleShape divider(sf::Vector2f(pw, 1.f));
        divider.setPosition({ px, MARGIN + 80.f });
        divider.setFillColor(PANEL_BORDER);
        window.draw(divider);

        auto statusBox = roundedRect({ pw, 56.f }, 12);
        statusBox.setPosition({ px, MARGIN + 92.f });
        statusBox.setFillColor(sf::Color(240, 243, 248));
        window.draw(statusBox);
        auto st = mkText(status, 15, TEXT_DARK);
        sf::FloatRect sb = st.getLocalBounds();
        st.setOrigin(0, sb.top + sb.height / 2);
        st.setPosition(px + 12.f, MARGIN + 120.f);
        window.draw(st);

        const float diceSize = 104.f;
        sf::Vector2f diceC(px + pw / 2.f, MARGIN + 216.f);
        {
            float scale = 1.f;
            if (rollAnim > 0.f)
            {
                scale = 1.f + 0.14f * std::sin(time * 42.f);
                scale = std::max(0.7f, 1.f - 0.3f * clamp01(rollAnim / 0.55f) + 0.14f * std::sin(time * 42.f));
            }
            auto die = roundedRect({ diceSize, diceSize }, diceSize * 0.18f);
            die.setOrigin(diceSize / 2.f, diceSize / 2.f);
            die.setScale(scale, scale);
            die.setPosition(diceC + sf::Vector2f(4, 5));
            die.setFillColor(sf::Color(0, 0, 0, 45));
            window.draw(die);
            die.setPosition(diceC);
            die.setFillColor(sf::Color(252, 252, 255));
            die.setOutlineThickness(3.f);
            die.setOutlineColor(sf::Color(70, 80, 96));
            window.draw(die);

            const float r = diceSize / 13.f;
            const float o = diceSize / 3.2f;
            auto dot = [&](float gx, float gy) {
                sf::CircleShape c(r);
                c.setOrigin(r, r);
                c.setPosition(diceC + sf::Vector2f(-o + gx * o, -o + gy * o));
                c.setFillColor(sf::Color(52, 62, 78));
                window.draw(c);
            };
            switch (diceFace)
            {
            case 1: dot(1, 1); break;
            case 2: dot(0, 2); dot(2, 0); break;
            case 3: dot(0, 2); dot(1, 1); dot(2, 0); break;
            case 4: dot(0, 0); dot(0, 2); dot(2, 0); dot(2, 2); break;
            case 5: dot(0, 0); dot(0, 2); dot(1, 1); dot(2, 0); dot(2, 2); break;
            case 6: dot(0, 0); dot(0, 1); dot(0, 2); dot(2, 0); dot(2, 1); dot(2, 2); break;
            }
        }

        auto hint = mkText("ПРОБЕЛ — бросок кубика", 13, TEXT_MID);
        sf::FloatRect hb = hint.getLocalBounds();
        hint.setOrigin(hb.left + hb.width / 2, hb.top + hb.height / 2);
        hint.setPosition(px + pw / 2.f, MARGIN + 278.f);
        window.draw(hint);

        float py = MARGIN + 320.f;
        for (int pl = 0; pl < NUM_PLAYERS; ++pl)
        {
            bool active = (pl == game.current()) && !gameOver;
            sf::CircleShape dotC(7.f);
            dotC.setOrigin(7.f, 7.f);
            dotC.setFillColor(PLAYER_COLORS[pl]);
            dotC.setPosition(px + 8.f, py + 6.f);
            window.draw(dotC);

            auto pn = mkText(Game::name(pl), 16, active ? TEXT_DARK : TEXT_MID, active);
            pn.setPosition(px + 22.f, py);
            window.draw(pn);
            if (active)
            {
                auto ar = mkText("< ходит", 12, PLAYER_COLORS[pl], true);
                sf::FloatRect ab = ar.getLocalBounds();
                ar.setPosition(px + pw - ab.width, py + 3.f);
                window.draw(ar);
            }

            float frac = float(game.position(pl) + 1) / CELLS_TOTAL;
            auto bar = roundedRect({ pw, 12.f }, 6);
            bar.setPosition({ px, py + 26.f });
            bar.setFillColor(sf::Color(228, 232, 240));
            window.draw(bar);
            if (frac > 0.01f)
            {
                float fw = std::max(12.f, pw * frac);
                auto fill = roundedRect({ fw, 12.f }, 6);
                fill.setPosition({ px, py + 26.f });
                fill.setFillColor(PLAYER_COLORS[pl]);
                window.draw(fill);
            }

            auto cell = mkText("клетка " + std::to_string(game.position(pl) + 1), 12, TEXT_MID);
            sf::FloatRect cb = cell.getLocalBounds();
            cell.setPosition(px + pw - cb.width, py + 26.f + 16.f);
            window.draw(cell);
            py += 68.f;
        }

        std::vector<std::string> legend = {
            "Зелёные линии — лестницы (вверх)",
            "Красные линии — змеи (вниз)",
            "Фиолетовые клетки — события",
            "R — начать игру заново"
        };
        float ly = MARGIN + FIELD_PX - 96.f;
        for (const auto& s : legend)
        {
            auto t = mkText(s, 12, TEXT_MID);
            t.setPosition(px, ly);
            window.draw(t);
            ly += 20.f;
        }

        if (gameOver)
        {
            winTimer += dt;
            sf::RectangleShape dim(sf::Vector2f(WINDOW_W, WINDOW_H));
            dim.setFillColor(sf::Color(20, 24, 34, 110));
            window.draw(dim);

            int winner = -1;
            for (int i = 0; i < NUM_PLAYERS; ++i)
                if (game.position(i) == CELLS_TOTAL - 1) winner = i;
            if (winner >= 0)
            {
                float scl = easeOutBack(winTimer / 0.7f);
                auto winTxt = mkText("Победил " + Game::name(winner) + "!", 40, PLAYER_COLORS[winner], true);
                sf::FloatRect wb = winTxt.getLocalBounds();
                winTxt.setOrigin(wb.left + wb.width / 2, wb.top + wb.height / 2);
                winTxt.setPosition(WINDOW_W / 2.f, WINDOW_H / 2.f - 40.f);
                winTxt.setScale(scl, scl);
                window.draw(winTxt);

                auto again = mkText("Нажмите ПРОБЕЛ — новая игра", 16, sf::Color(240, 244, 252));
                sf::FloatRect ab = again.getLocalBounds();
                again.setOrigin(ab.left + ab.width / 2, ab.top + ab.height / 2);
                float al = 0.5f + 0.5f * std::sin(time * 3.f);
                again.setFillColor(sf::Color(240, 244, 252, sf::Uint8(120 + 120 * al)));
                again.setPosition(WINDOW_W / 2.f, WINDOW_H / 2.f + 10.f);
                window.draw(again);
            }
        }

        for (auto& c : confetti)
        {
            c.life -= dt;
            if (c.life <= 0.f) continue;
            c.vel.y += 520.f * dt;
            c.vel.x *= 1.f - 0.6f * dt;
            c.pos += c.vel * dt;
            c.rot += c.rotV * dt;
            std::uint8_t a = static_cast<std::uint8_t>(255.f * clamp01(c.life / c.maxLife));
            sf::CircleShape piece;
            piece.setPointCount(4);
            piece.setRadius(5.f);
            piece.setOrigin(5.f, 5.f);
            piece.setPosition(c.pos);
            piece.setRotation(c.rot);
            piece.setFillColor(sf::Color(c.color.r, c.color.g, c.color.b, a));
            piece.setScale(sf::Vector2f(c.w / 10.f, c.h / 10.f)); 
            window.draw(piece);
        }

        window.display();

        if (shotOnce && !shotDone && time >= 1.5f)
        {
            shotDone = true;
            captureScreenshot(window, "screenshot.png");
            window.close();
        }
    }

    return 0;
}
