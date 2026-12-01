struct JewelPalette { Color mid, dark, light; };

static JewelPalette jewelPalette(int baseType)
{
    switch (baseType)
    {
    case 0: return { Color(214, 28, 60),  Color(104, 6, 30),   Color(255, 135, 150) };
    case 1: return { Color(12, 128, 74),  Color(3, 52, 34),    Color(110, 240, 175) };
    case 2: return { Color(28, 200, 206), Color(6, 96, 128),   Color(190, 255, 250) };
    case 3: return { Color(255, 150, 20), Color(150, 66, 4),   Color(255, 222, 130) };
    default: return { Color::White, Color(120, 120, 120), Color::White };
    }
}

Color getGemColor(int baseType)
{
    return jewelPalette(baseType).mid;
}

static Color lerpColor(Color a, Color b, float t)
{
    if (t < 0.f) t = 0.f;
    if (t > 1.f) t = 1.f;
    return Color((uint8_t)(a.r + (b.r - a.r) * t),
        (uint8_t)(a.g + (b.g - a.g) * t),
        (uint8_t)(a.b + (b.b - a.b) * t),
        (uint8_t)(a.a + (b.a - a.a) * t));
}

static vector<Vector2f> jewelOutline(int baseType)
{
    vector<Vector2f> p;
    switch (baseType)
    {
    case 0:
        p = { {0.22f, 0.f}, {0.78f, 0.f}, {1.f, 0.22f}, {1.f, 0.78f},
              {0.78f, 1.f}, {0.22f, 1.f}, {0.f, 0.78f}, {0.f, 0.22f} };
        break;
    case 1:
        for (int i = 0; i < 16; i++)
        {
            float a = i * 6.2831853f / 16.f;
            p.push_back(Vector2f(0.5f + 0.5f * cosf(a), 0.5f + 0.5f * sinf(a)));
        }
        break;
    case 2:
        p = { {0.42f, 0.02f}, {0.58f, 0.02f}, {0.97f, 0.82f},
              {0.90f, 0.94f}, {0.10f, 0.94f}, {0.03f, 0.82f} };
        break;
    default:
        p = { {0.5f, 0.f}, {0.88f, 0.38f}, {0.5f, 1.f}, {0.12f, 0.38f} };
        break;
    }
    return p;
}

static void drawJewel(RenderWindow& window, int baseType, float x, float y, float size)
{
    vector<Vector2f> unit = jewelOutline(baseType);
    size_t n = unit.size();
    vector<Vector2f> P(n), Q(n), T(n);
    Vector2f center(0.f, 0.f);
    for (size_t i = 0; i < n; i++)
    {
        P[i] = Vector2f(x + unit[i].x * size, y + unit[i].y * size);
        center += P[i];
    }
    center /= (float)n;
    for (size_t i = 0; i < n; i++)
    {
        Q[i] = center + (P[i] - center) * 0.76f;
        T[i] = center + (P[i] - center) * 0.38f;
    }

    ConvexShape shadow(n);
    for (size_t i = 0; i < n; i++) shadow.setPoint(i, P[i] + Vector2f(3.f, 4.f));
    shadow.setFillColor(Color(10, 20, 30, 100));
    window.draw(shadow);

    JewelPalette pal = jewelPalette(baseType);
    Color goldDark(92, 56, 22), goldLight(240, 196, 98);

    VertexArray va(PrimitiveType::Triangles);
    auto addTri = [&](Vector2f a, Vector2f b, Vector2f c, Color col)
        {
            Vertex v;
            v.color = col;
            v.position = a; va.append(v);
            v.position = b; va.append(v);
            v.position = c; va.append(v);
        };
    auto lightAt = [&](Vector2f a, Vector2f b)
        {
            Vector2f m = (a + b) / 2.f - center;
            float len = sqrtf(m.x * m.x + m.y * m.y);
            if (len < 0.001f) return 0.5f;
            float br = (-m.x - m.y) / (len * 1.41421356f);
            return (br + 1.f) / 2.f;
        };

    for (size_t i = 0; i < n; i++)
    {
        size_t j = (i + 1) % n;
        float tb = lightAt(P[i], P[j]);
        Color gold = lerpColor(goldDark, goldLight, tb);
        addTri(P[i], P[j], Q[j], gold);
        addTri(P[i], Q[j], Q[i], gold);

        float tc = lightAt(Q[i], Q[j]) + ((i % 2) ? 0.14f : -0.14f);
        Color facet = lerpColor(pal.dark, pal.light, tc);
        addTri(Q[i], Q[j], T[j], facet);
        addTri(Q[i], T[j], T[i], facet);

        Color table = lerpColor(pal.mid, pal.light, 0.22f + 0.18f * lightAt(T[i], T[j]));
        addTri(center, T[i], T[j], table);
    }
    window.draw(va);

    ConvexShape edge(n);
    for (size_t i = 0; i < n; i++) edge.setPoint(i, P[i]);
    edge.setFillColor(Color::Transparent);
    edge.setOutlineThickness(1.5f);
    edge.setOutlineColor(Color(70, 40, 14, 230));
    window.draw(edge);

    CircleShape shine(size * 0.09f);
    shine.setScale(Vector2f(1.7f, 0.9f));
    shine.setPosition(Vector2f(center.x - size * 0.26f, center.y - size * 0.30f));
    shine.setFillColor(Color(255, 255, 255, 170));
    window.draw(shine);

    CircleShape dot(size * 0.045f);
    dot.setPosition(Vector2f(center.x + size * 0.12f, center.y - size * 0.26f));
    dot.setFillColor(Color(255, 255, 255, 230));
    window.draw(dot);
}

static float bandHalfWidth(int baseType, float yf)
{
    if (baseType == 2) return 0.04f + 0.42f * yf;
    if (baseType == 3) return yf < 0.38f ? 0.38f * (yf / 0.38f) : 0.38f * (1.f - yf) / 0.62f;
    return 0.36f;
}

static float bandHalfHeight(int baseType, float xf, float& top)
{
    float d = fabsf(xf - 0.5f);
    if (baseType == 2) { top = 0.04f + d * 1.9f; return 0.88f; }
    if (baseType == 3) { top = d; return 1.f - d * 1.63f; }
    top = 0.12f; return 0.88f;
}

void drawGem(RenderWindow& window, int type, float x, float y, bool isSelected, bool isCursor,
    float gemScale)
{
    int baseType = getBaseType(type);

    float cellCenterX = x + CELL_SIZE / 2.0f;
    float cellCenterY = y + CELL_SIZE / 2.0f;

    if (isCursor || isSelected)
    {
        RectangleShape highlight(Vector2f(CELL_SIZE - 4, CELL_SIZE - 4));
        highlight.setPosition(Vector2f(x + 2, y + 2));
        highlight.setFillColor(Color::Transparent);
        highlight.setOutlineThickness(3);
        Color outlineColor;
        if (isCursor && isSelected) outlineColor = Color(255, 215, 120);
        else if (isCursor) outlineColor = Color(30, 144, 220);
        else outlineColor = Color::White;
        highlight.setOutlineColor(outlineColor);
        window.draw(highlight);
    }

    float gemSize = (CELL_SIZE - 14) * gemScale;
    float gemX = cellCenterX - gemSize / 2.0f;
    float gemY = cellCenterY - gemSize / 2.0f;

    if (isColorBomb(type))
    {
        Color rainbow[] = {
            Color(255, 0, 0), Color(255, 127, 0), Color(255, 255, 0),
            Color(0, 255, 0), Color(0, 0, 255), Color(75, 0, 130), Color(148, 0, 211)
        };
        CircleShape base(gemSize / 2);
        base.setPosition(Vector2f(gemX, gemY));
        base.setFillColor(Color(255, 255, 255));
        base.setOutlineThickness(2.f);
        base.setOutlineColor(Color(176, 124, 52));
        window.draw(base);
        for (int i = 0; i < 5; i++)
        {
            CircleShape ring(gemSize / 2 - i * 4);
            ring.setPosition(Vector2f(gemX + i * 4, gemY + i * 4));
            ring.setFillColor(rainbow[i]);
            window.draw(ring);
        }
        CircleShape spark(gemSize / 8);
        spark.setPosition(Vector2f(gemX + gemSize / 3, gemY + gemSize / 4));
        spark.setFillColor(Color::White);
        window.draw(spark);
        return;
    }

    drawJewel(window, baseType, gemX, gemY, gemSize);

    Color band(255, 255, 255, 215);

    if (isHorizontalStriped(type))
    {
        for (int k = 0; k < 3; k++)
        {
            float yf = 0.32f + 0.18f * k;
            float hw = bandHalfWidth(baseType, yf) * gemSize;
            RectangleShape r(Vector2f(hw * 2.f, 4.f));
            r.setPosition(Vector2f(cellCenterX - hw, gemY + yf * gemSize - 2.f));
            r.setFillColor(band);
            window.draw(r);
        }
    }
    else if (isVerticalStriped(type))
    {
        for (int k = 0; k < 3; k++)
        {
            float xf = 0.32f + 0.18f * k;
            float top;
            float bottom = bandHalfHeight(baseType, xf, top);
            RectangleShape r(Vector2f(4.f, (bottom - top - 0.1f) * gemSize));
            r.setPosition(Vector2f(gemX + xf * gemSize - 2.f, gemY + (top + 0.05f) * gemSize));
            r.setFillColor(band);
            window.draw(r);
        }
    }
    else if (isWrappedGem(type))
    {
        vector<Vector2f> unit = jewelOutline(baseType);
        ConvexShape wrap(unit.size());
        for (size_t i = 0; i < unit.size(); i++)
            wrap.setPoint(i, Vector2f(gemX + unit[i].x * gemSize, gemY + unit[i].y * gemSize));
        wrap.setFillColor(Color::Transparent);
        wrap.setOutlineThickness(3.f);
        wrap.setOutlineColor(Color(255, 255, 255, 230));
        window.draw(wrap);

        float lenH = bandHalfWidth(baseType, 0.5f) * gemSize * 1.6f;
        RectangleShape h(Vector2f(lenH, 4.f));
        h.setPosition(Vector2f(cellCenterX - lenH / 2.f, cellCenterY - 2.f));
        h.setFillColor(band);
        window.draw(h);
        RectangleShape v(Vector2f(4.f, gemSize * 0.56f));
        v.setPosition(Vector2f(cellCenterX - 2.f, cellCenterY - gemSize * 0.28f));
        v.setFillColor(band);
        window.draw(v);
    }
}

static void drawFish(RenderWindow& window, float x, float y, float size, bool faceLeft, Color body)
{
    float dir = faceLeft ? -1.f : 1.f;

    CircleShape b(size);
    b.setScale(Vector2f(1.5f, 0.75f));
    b.setPosition(Vector2f(x - size * 1.5f, y - size * 0.75f));
    b.setFillColor(body);
    window.draw(b);

    ConvexShape tail(3);
    float tx = x + dir * size * 1.4f;
    tail.setPoint(0, Vector2f(tx, y));
    tail.setPoint(1, Vector2f(tx + dir * size * 0.9f, y - size * 0.7f));
    tail.setPoint(2, Vector2f(tx + dir * size * 0.9f, y + size * 0.7f));
    tail.setFillColor(body);
    window.draw(tail);

    CircleShape eye(size * 0.12f);
    eye.setPosition(Vector2f(x - dir * size * 0.8f, y - size * 0.25f));
    eye.setFillColor(Color(255, 255, 255, 230));
    window.draw(eye);

    RectangleShape shine(Vector2f(size * 1.6f, size * 0.18f));
    shine.setPosition(Vector2f(x - size * 0.8f, y - size * 0.45f));
    shine.setFillColor(Color(255, 255, 255, 70));
    window.draw(shine);
}

void drawCottonCandySwirl(RenderWindow& window, float t)
{
    VertexArray grad(PrimitiveType::TriangleFan, 4);
    grad[0].position = Vector2f(0, 0);                         grad[0].color = Color(128, 214, 196);
    grad[1].position = Vector2f(WINDOW_WIDTH, 0);              grad[1].color = Color(112, 200, 200);
    grad[2].position = Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT);  grad[2].color = Color(70, 150, 150);
    grad[3].position = Vector2f(0, WINDOW_HEIGHT);             grad[3].color = Color(86, 168, 148);
    window.draw(grad);

    struct Cloud { float x, y, r, speed; };
    static Cloud clouds[5] = {
        { 120, 110, 120, 0.10f }, { 640, 90, 150, 0.08f }, { 380, 330, 190, 0.06f },
        { 700, 520, 140, 0.09f }, { 90, 560, 150, 0.07f }
    };
    for (auto& c : clouds)
    {
        float x = c.x + cosf(t * c.speed) * 40.f;
        float y = c.y + sinf(t * c.speed * 1.3f) * 20.f;
        for (int layer = 3; layer >= 1; layer--)
        {
            float r = c.r * layer / 3.f;
            CircleShape s(r);
            s.setPosition(Vector2f(x - r, y - r));
            s.setFillColor(Color(255, 255, 255, (uint8_t)(34 / layer)));
            window.draw(s);
        }
    }

    float f1 = fmodf(t * 28.f, WINDOW_WIDTH + 300.f) - 150.f;
    float f2 = WINDOW_WIDTH + 150.f - fmodf(t * 20.f, WINDOW_WIDTH + 300.f);
    drawFish(window, f1, 90.f + sinf(t * 1.2f) * 12.f, 26.f, false, Color(60, 140, 255, 210));
    drawFish(window, f2, 560.f + sinf(t * 1.0f) * 14.f, 22.f, true, Color(90, 170, 255, 190));
}

void drawSparkles(RenderWindow& window, float t)
{
    for (int i = 0; i < 18; i++)
    {
        float speed = 14.f + (i % 5) * 6.f;
        float x = fmodf(i * 97.f, (float)WINDOW_WIDTH) + sinf(t + i) * 10.f;
        float y = WINDOW_HEIGHT - fmodf(t * speed + i * 83.f, (float)WINDOW_HEIGHT + 20.f);
        float r = 3.f + (i % 4) * 1.5f;
        CircleShape b(r);
        b.setPosition(Vector2f(x, y));
        b.setFillColor(Color(255, 255, 255, 40));
        b.setOutlineThickness(1.2f);
        b.setOutlineColor(Color(255, 255, 255, 120));
        window.draw(b);
    }
}

void drawBoardPanel(RenderWindow& window, float gx, float gy, float t)
{
    float W = GRID_SIZE * CELL_SIZE, H = GRID_SIZE * CELL_SIZE;
    const float pad = 12.f;

    ConvexShape sh = makeRoundedRect(Vector2f(W + pad * 2, H + pad * 2), 22.f);
    sh.setPosition(Vector2f(gx - pad + 4, gy - pad + 6));
    sh.setFillColor(Color(20, 60, 70, 90));
    window.draw(sh);

    ConvexShape tray = makeRoundedRect(Vector2f(W + pad * 2, H + pad * 2), 22.f);
    tray.setPosition(Vector2f(gx - pad, gy - pad));
    tray.setFillColor(Color(40, 62, 84, 235));
    tray.setOutlineThickness(3.f);
    tray.setOutlineColor(Color(214, 170, 90, 230));
    window.draw(tray);

    for (int r = 0; r < GRID_SIZE; r++)
        for (int c = 0; c < GRID_SIZE; c++)
        {
            RectangleShape tile(Vector2f(CELL_SIZE - 2, CELL_SIZE - 2));
            tile.setPosition(Vector2f(gx + c * CELL_SIZE + 1, gy + r * CELL_SIZE + 1));
            bool dark = (r + c) % 2 == 0;
            tile.setFillColor(dark ? Color(52, 78, 104, 230) : Color(64, 92, 120, 230));
            window.draw(tile);
        }

    float sx = gx + fmodf(t * 60.f, W + 200.f) - 100.f;
    RectangleShape sweep(Vector2f(40.f, H));
    sweep.setPosition(Vector2f(sx, gy));
    sweep.setFillColor(Color(255, 255, 255, 18));
    if (sx > gx - 40.f && sx < gx + W) window.draw(sweep);
}
