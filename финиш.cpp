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
