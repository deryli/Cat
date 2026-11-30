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
