// ---------- PulsePath GUI: SFML desktop interface for emergency dispatch ----------

#include <cmath>
#include <direct.h>
#include <ctime>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <SFML/Graphics.hpp>
#include "SfmlCompat.h"
#include "System.h"
#include "FileHandler.h"
#include "Widgets.h"
using namespace std;

// ---------- Responsive layout metrics (recomputed from window size) ----------

static float WINDOW_W = 1600.f;
static float WINDOW_H = 900.f;
static float SIDEBAR_W = 460.f;
static float SIDEBAR_X = 1130.f;
static const float MAP_X = 12.f;
static const float MAP_Y = 62.f;
static float MAP_W = 1108.f;
static float STATUS_Y = 868.f;
static float MAP_H = 798.f;
static const float LEGEND_H = 34.f;
static float LEGEND_Y = 825.f;
static float MAP_DRAW_H = 763.f;

static float WAIT_Y = 62.f;
static float WAIT_H = 240.f;
static float PROG_Y = 310.f;
static float PROG_H = 210.f;
static float SEL_Y = 528.f;
static const float SEL_H = 96.f;
static float RES_Y = 632.f;
static float RES_H = 228.f;

static const int MAX_FIELDS = 5;
static const int MAX_LINES = 18;
static const int MAX_ROW_HITS = 24;
static const int RECORDS_PAGE_SIZE = 16;
static int WAITING_VISIBLE = 7;
static int PROGRESS_VISIBLE = 6;
static int RESOURCE_VISIBLE = 9;
static const int HISTORY_PAGE_SIZE = 12;

static void updateLayoutMetrics(float w, float h) {
    WINDOW_W = w;
    WINDOW_H = h;
    SIDEBAR_W = w * 0.29f;
    if (SIDEBAR_W < 435.f) SIDEBAR_W = 435.f;
    if (SIDEBAR_W > 520.f) SIDEBAR_W = 520.f;
    SIDEBAR_X = WINDOW_W - SIDEBAR_W - 12.f;
    MAP_W = SIDEBAR_X - MAP_X - 10.f;
    STATUS_Y = WINDOW_H - 32.f;
    MAP_H = STATUS_Y - MAP_Y - 8.f;
    LEGEND_Y = MAP_Y + MAP_H - LEGEND_H - 1.f;
    MAP_DRAW_H = LEGEND_Y - MAP_Y;

    float remH = MAP_H - SEL_H - 24.f;
    WAIT_Y = MAP_Y;
    WAIT_H = remH * 0.35f;
    PROG_Y = WAIT_Y + WAIT_H + 8.f;
    PROG_H = remH * 0.30f;
    SEL_Y = PROG_Y + PROG_H + 8.f;
    RES_Y = SEL_Y + SEL_H + 8.f;
    RES_H = MAP_Y + MAP_H - RES_Y;

    WAITING_VISIBLE = static_cast<int>((WAIT_H - 38.f) / 27.f);
    PROGRESS_VISIBLE = static_cast<int>((PROG_H - 38.f) / 27.f);
    RESOURCE_VISIBLE = static_cast<int>((RES_H - 38.f) / 23.f);
    if (WAITING_VISIBLE < 3) WAITING_VISIBLE = 3;
    if (WAITING_VISIBLE > MAX_ROW_HITS) WAITING_VISIBLE = MAX_ROW_HITS;
    if (PROGRESS_VISIBLE < 3) PROGRESS_VISIBLE = 3;
    if (PROGRESS_VISIBLE > MAX_ROW_HITS) PROGRESS_VISIBLE = MAX_ROW_HITS;
    if (RESOURCE_VISIBLE < 4) RESOURCE_VISIBLE = 4;
    if (RESOURCE_VISIBLE > MAX_ROW_HITS) RESOURCE_VISIBLE = MAX_ROW_HITS;
}

enum StatusKind {
    STATUS_INFO,
    STATUS_OK,
    STATUS_WARN,
    STATUS_ERR
};

// ---------- Small helpers ----------

static string intToText(int number) {
    stringstream out;
    out << number;
    return out.str();
}

static string trimText(const string& text) {
    size_t start = 0;
    while (start < text.size() && (text[start] == ' ' || text[start] == '\t')) {
        start++;
    }
    size_t end = text.size();
    while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t')) {
        end--;
    }
    return text.substr(start, end - start);
}

static string fitText(const string& text, size_t maxChars) {
    if (text.size() <= maxChars) {
        return text;
    }
    if (maxChars <= 3) {
        return text.substr(0, maxChars);
    }
    return text.substr(0, maxChars - 3) + "...";
}

static string timestampToText(long long timestamp) {
    if (timestamp <= 0) {
        return "Not recorded";
    }
    time_t rawTime = static_cast<time_t>(timestamp);
    tm* localTime = localtime(&rawTime);
    if (localTime == nullptr) {
        return "Unavailable";
    }
    char buffer[32];
    if (strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", localTime) == 0) {
        return "Unavailable";
    }
    return buffer;
}

// Accepts an optional minus sign and 1 to 9 digits. Nothing else.
static bool parseWholeNumber(const string& text, int& value) {
    size_t start = 0;
    bool negative = false;
    if (!text.empty() && text[0] == '-') {
        negative = true;
        start = 1;
    }
    size_t digits = text.size() - start;
    if (digits == 0 || digits > 9) {
        return false;
    }
    int result = 0;
    for (size_t i = start; i < text.size(); i++) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
        result = result * 10 + (text[i] - '0');
    }
    value = negative ? -result : result;
    return true;
}

static string prettyName(const string& raw) {
    string out = raw;
    for (size_t i = 0; i < out.size(); i++) {
        if (out[i] == '_') {
            out[i] = ' ';
        }
    }
    return out;
}

static string hospitalFullName(int id) {
    switch (id) {
        case 1: return "Shifa International Hospital";
        case 2: return "Pakistan Institute of Medical Sciences (PIMS)";
        case 3: return "Maroof International Hospital";
        case 4: return "Federal Government Polyclinic Hospital";
        case 5: return "Kulsum International Hospital";
        case 6: return "Quaid-e-Azam International Hospital";
        default: return "Hospital H" + intToText(id);
    }
}

static string hospitalShortName(int id) {
    switch (id) {
        case 1: return "H1 Shifa";
        case 2: return "H2 PIMS";
        case 3: return "H3 Maroof";
        case 4: return "H4 Polyclinic";
        case 5: return "H5 Kulsum";
        case 6: return "H6 QIH";
        default: return "H" + intToText(id);
    }
}

static string nodeLabel(const System& sys, int node) {
    if (!sys.getGraph().isValidNode(node)) {
        return intToText(node);
    }
    return prettyName(sys.getGraph().getNodeInfo(node).name);
}

static bool pointInRect(float px, float py, float x, float y, float w, float h) {
    return px >= x && px <= x + w && py >= y && py <= y + h;
}

// ---------- Map projection (auto-fits any node coordinates cleanly) ----------

struct MapTransform {
    float minX;
    float minY;
    float scale;
    float offsetX;
    float offsetY;
    bool valid;
};

static MapTransform computeMapTransform(const Graph& graph) {
    MapTransform t;
    t.minX = 0.f;
    t.minY = 0.f;
    t.scale = 1.f;
    t.offsetX = 427.f;
    t.offsetY = 355.f;
    t.valid = false;

    int count = graph.getNodeCount();
    if (count <= 0) {
        return t;
    }

    float minX = static_cast<float>(graph.getNodeInfo(0).x);
    float maxX = minX;
    float minY = static_cast<float>(graph.getNodeInfo(0).y);
    float maxY = minY;
    for (int i = 1; i < count; i++) {
        float x = static_cast<float>(graph.getNodeInfo(i).x);
        float y = static_cast<float>(graph.getNodeInfo(i).y);
        if (x < minX) minX = x;
        if (x > maxX) maxX = x;
        if (y < minY) minY = y;
        if (y > maxY) maxY = y;
    }

    // Target drawable area inside the map panel (leaves room for top banner and bottom legend)
    const float targetLeft = 64.f;
    const float targetTop = 126.f;
    const float targetW = MAP_W - 110.f;
    const float targetH = MAP_DRAW_H - 114.f;

    float spanX = maxX - minX;
    float spanY = maxY - minY;
    float scaleX = (spanX > 0.f) ? (targetW / spanX) : 1.f;
    float scaleY = (spanY > 0.f) ? (targetH / spanY) : 1.f;
    float scale = (spanX > 0.f && spanY > 0.f) ? (scaleX < scaleY ? scaleX : scaleY)
                                                : (spanX > 0.f ? scaleX : scaleY);
    if (scale > 2.f) {
        scale = 2.f;
    }

    float usedW = spanX * scale;
    float usedH = spanY * scale;

    t.minX = minX;
    t.minY = minY;
    t.scale = scale;
    t.offsetX = targetLeft + (targetW - usedW) / 2.f;
    t.offsetY = targetTop + (targetH - usedH) / 2.f;
    t.valid = true;
    return t;
}

static sf::Vector2f nodeScreenPos(const Graph& graph, const MapTransform& t, int node) {
    if (!t.valid || !graph.isValidNode(node)) {
        return sf::Vector2f(427.f, 355.f);
    }
    const MapNode& info = graph.getNodeInfo(node);
    return sf::Vector2f(t.offsetX + (static_cast<float>(info.x) - t.minX) * t.scale,
                        t.offsetY + (static_cast<float>(info.y) - t.minY) * t.scale);
}

// ---------- Drawing helpers ----------

static void drawText(sf::RenderWindow& window, const sf::Font& font, const string& text,
                     float x, float y, unsigned size, sf::Color color) {
    sf::Text t = ppMakeText(text, font, size);
    t.setPosition(sf::Vector2f(x, y));
    t.setFillColor(color);
    window.draw(t);
}

static void drawCentered(sf::RenderWindow& window, const sf::Font& font, const string& text,
                         float cx, float cy, unsigned size, sf::Color color) {
    sf::Text t = ppMakeText(text, font, size);
    sf::FloatRect b = t.getLocalBounds();
    t.setOrigin(sf::Vector2f(ppRectLeft(b) + ppRectWidth(b) / 2.f,
                             ppRectTop(b) + ppRectHeight(b) / 2.f));
    t.setPosition(sf::Vector2f(cx, cy));
    t.setFillColor(color);
    window.draw(t);
}

static void drawLine(sf::RenderWindow& window, sf::Vector2f a, sf::Vector2f b, float thickness, sf::Color color) {
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float length = sqrt(dx * dx + dy * dy);
    sf::RectangleShape line(sf::Vector2f(length, thickness));
    line.setOrigin(sf::Vector2f(0.f, thickness / 2.f));
    line.setPosition(a);
    line.setRotation(ppDegrees(static_cast<float>(atan2(dy, dx) * 180.0 / 3.14159265358979)));
    line.setFillColor(color);
    window.draw(line);
}

static const sf::Color UI_BACKGROUND(10, 17, 28);
static const sf::Color UI_SURFACE(20, 30, 43);
static const sf::Color UI_SURFACE_ALT(26, 39, 55);
static const sf::Color UI_BORDER(48, 65, 85);
static const sf::Color UI_TEXT(232, 239, 248);
static const sf::Color UI_MUTED(153, 170, 192);
static const sf::Color UI_BLUE(95, 164, 232);

static void drawPanel(sf::RenderWindow& window, const sf::Font& font, const string& title,
                      float x, float y, float w, float h) {
    drawUiRoundedRect(window, x, y + 2.f, w, h, 12.f, sf::Color(0, 0, 0, 45));
    drawUiRoundedRect(window, x, y, w, h, 12.f, UI_SURFACE, UI_BORDER, 1.f);
    drawUiRoundedRect(window, x + 1.f, y + 1.f, w - 2.f, 31.f, 10.f, UI_SURFACE_ALT);
    sf::RectangleShape headerLower(sf::Vector2f(w - 2.f, 15.f));
    headerLower.setPosition(sf::Vector2f(x + 1.f, y + 17.f));
    headerLower.setFillColor(UI_SURFACE_ALT);
    window.draw(headerLower);

    sf::RectangleShape headerAccent(sf::Vector2f(3.f, 18.f));
    headerAccent.setPosition(sf::Vector2f(x + 10.f, y + 7.f));
    headerAccent.setFillColor(UI_BLUE);
    window.draw(headerAccent);

    sf::RectangleShape headerLine(sf::Vector2f(w - 2.f, 1.f));
    headerLine.setPosition(sf::Vector2f(x + 1.f, y + 31.f));
    headerLine.setFillColor(sf::Color(39, 54, 72));
    window.draw(headerLine);

    drawText(window, font, ppFitTextToWidth(title, font, 13, w - 76.f),
             x + 21.f, y + 7.f, 13, sf::Color(218, 231, 248));
}

static sf::Color severityColor(int severity) {
    if (severity >= 4) return sf::Color(235, 82, 82);
    if (severity == 3) return sf::Color(240, 150, 55);
    return sf::Color(238, 198, 52);
}

static sf::Color routePatientColor(bool recommended) {
    return recommended ? sf::Color(55, 135, 255) : sf::Color(255, 165, 0);
}

static sf::Color routeHospitalColor(bool recommended) {
    return recommended ? sf::Color(50, 205, 90) : sf::Color(235, 82, 82);
}

static void drawPill(sf::RenderWindow& window, const sf::Font& font, const string& text,
                     float x, float y, float w, float h, sf::Color fill, sf::Color textColor) {
    drawUiRoundedRect(window, x, y, w, h, h * 0.5f, fill);
    drawCentered(window, font, text, x + w / 2.f, y + h / 2.f - 1.f, 12, textColor);
}

static void drawInteractiveRow(sf::RenderWindow& window, float x, float y, float w, float h,
                               bool selected, bool hovered, sf::Color accent) {
    sf::Color fill = selected ? sf::Color(35, 57, 82)
                              : (hovered ? sf::Color(31, 48, 67) : sf::Color(23, 35, 49));
    sf::Color outline = selected ? sf::Color(76, 130, 187) : sf::Color(40, 55, 72);
    drawUiRoundedRect(window, x, y, w, h, 6.f, fill, outline, 1.f);
    drawUiRoundedRect(window, x + 1.f, y + 4.f, 3.f, h - 8.f, 2.f, accent);
}

static void drawInlineAction(sf::RenderWindow& window, const sf::Font& font, const string& label,
                             float x, float y, float w, float h, bool hovered) {
    bool pressed = hovered && sf::Mouse::isButtonPressed(PP_MOUSE_LEFT);
    sf::Color fill = pressed ? sf::Color(27, 80, 68)
                             : (hovered ? sf::Color(42, 119, 97) : sf::Color(34, 101, 83));
    drawUiRoundedRect(window, x, y + 1.f, w, h, 6.f, sf::Color(0, 0, 0, 42));
    drawUiRoundedRect(window, x, y + (pressed ? 1.f : 0.f), w, h, 6.f,
                      fill, sf::Color(60, 137, 113), 1.f);
    drawCentered(window, font, label, x + w / 2.f, y + h / 2.f - 1.f, 10, UI_TEXT);
}

static void drawRoute(sf::RenderWindow& window, const Graph& graph, const MapTransform& t,
                      const LinkedList<int>& route, sf::Color color) {
    for (ListNode<int>* current = route.getHead(); current != nullptr && current->next != nullptr;
         current = current->next) {
        if (graph.isValidNode(current->data) && graph.isValidNode(current->next->data)) {
            drawLine(window, nodeScreenPos(graph, t, current->data),
                     nodeScreenPos(graph, t, current->next->data), 6.f, color);
        }
    }
}

// Static Hospital icon: building card with roof tab, medical cross, and label
static void drawHospitalIcon(sf::RenderWindow& window, const sf::Font& font,
                             float x, float y, const string& label, bool hasFreeBed) {
    sf::Color bodyColor = hasFreeBed ? sf::Color(192, 46, 58) : sf::Color(102, 42, 48);
    sf::Text measure = ppMakeText(label, font, 10);
    float boxW = ppRectWidth(measure.getLocalBounds()) + 24.f;
    if (boxW < 52.f) boxW = 52.f;

    drawUiRoundedRect(window, x + (boxW - 16.f) * 0.5f, y - 4.f, 16.f, 4.f, 2.f,
                      sf::Color(202, 216, 233));
    drawUiRoundedRect(window, x, y, boxW, 18.f, 5.f, bodyColor, sf::Color(224, 187, 190), 1.f);

    // White medical cross on the left
    sf::RectangleShape crossH(sf::Vector2f(9.f, 2.8f));
    crossH.setPosition(sf::Vector2f(x + 4.f, y + 7.6f));
    crossH.setFillColor(sf::Color::White);
    window.draw(crossH);
    sf::RectangleShape crossV(sf::Vector2f(2.8f, 9.f));
    crossV.setPosition(sf::Vector2f(x + 7.1f, y + 4.5f));
    crossV.setFillColor(sf::Color::White);
    window.draw(crossV);

    drawCentered(window, font, label, x + 16.f + (boxW - 18.f) * 0.5f, y + 8.f, 10, sf::Color::White);
}

// Static Patient icon: person silhouette inside a colored badge beside the patient's node
static void drawPatientIcon(sf::RenderWindow& window, const sf::Font& font,
                            float cx, float cy, int caseId, int severity, bool isDispatched) {
    sf::Color badgeFill = severityColor(severity);
    sf::Color borderCol = isDispatched ? sf::Color(255, 145, 45) : sf::Color::White;

    sf::CircleShape badge(11.f);
    badge.setOrigin(sf::Vector2f(11.f, 11.f));
    badge.setPosition(sf::Vector2f(cx, cy));
    badge.setFillColor(badgeFill);
    badge.setOutlineThickness(2.f);
    badge.setOutlineColor(borderCol);
    window.draw(badge);

    // Person head + shoulders silhouette
    sf::CircleShape head(3.2f);
    head.setOrigin(sf::Vector2f(3.2f, 3.2f));
    head.setPosition(sf::Vector2f(cx, cy - 4.f));
    head.setFillColor(sf::Color(22, 26, 36));
    window.draw(head);

    sf::RectangleShape torso(sf::Vector2f(10.f, 6.f));
    torso.setOrigin(sf::Vector2f(5.f, 0.f));
    torso.setPosition(sf::Vector2f(cx, cy + 0.5f));
    torso.setFillColor(sf::Color(22, 26, 36));
    window.draw(torso);

    // Small case tag underneath
    sf::RectangleShape tag(sf::Vector2f(32.f, 12.f));
    tag.setOrigin(sf::Vector2f(16.f, 0.f));
    tag.setPosition(sf::Vector2f(cx, cy + 12.f));
    drawUiRoundedRect(window, cx - 16.f, cy + 12.f, 32.f, 12.f, 4.f,
                      sf::Color(14, 23, 34, 240), badgeFill, 1.f);
    drawCentered(window, font, "P#" + intToText(caseId), cx, cy + 17.5f, 9, sf::Color(255, 240, 180));
}

// Ambulance icon: vehicle body, cab, wheels, medical cross, siren light, and ID tag
static void drawAmbulanceIcon(sf::RenderWindow& window, const sf::Font& font,
                              float cx, float cy, const string& label,
                              bool isFree, bool isMoving, bool facingLeft, bool sirenRed) {
    if (isMoving) {
        sf::CircleShape glow(22.f);
        glow.setOrigin(sf::Vector2f(22.f, 22.f));
        glow.setPosition(sf::Vector2f(cx, cy));
        glow.setFillColor(sf::Color(55, 210, 230, 55));
        glow.setOutlineThickness(1.5f);
        glow.setOutlineColor(sf::Color(110, 235, 255, 180));
        window.draw(glow);
    }

    float dir = facingLeft ? -1.f : 1.f;
    sf::Color bodyFill(242, 246, 252);
    sf::Color accentFill = isMoving ? sf::Color(230, 62, 68)
                                    : (isFree ? sf::Color(40, 165, 92) : sf::Color(220, 130, 38));

    // Main rear box
    sf::RectangleShape body(sf::Vector2f(22.f, 13.f));
    body.setOrigin(sf::Vector2f(11.f, 6.5f));
    body.setPosition(sf::Vector2f(cx - dir * 4.f, cy - 1.f));
    body.setFillColor(bodyFill);
    body.setOutlineThickness(1.f);
    body.setOutlineColor(accentFill);
    window.draw(body);

    // Front cab
    sf::RectangleShape cab(sf::Vector2f(9.f, 9.f));
    cab.setOrigin(sf::Vector2f(4.5f, 4.5f));
    cab.setPosition(sf::Vector2f(cx + dir * 11.5f, cy + 1.f));
    cab.setFillColor(bodyFill);
    cab.setOutlineThickness(1.f);
    cab.setOutlineColor(accentFill);
    window.draw(cab);

    // Windshield
    sf::RectangleShape glass(sf::Vector2f(5.f, 4.5f));
    glass.setOrigin(sf::Vector2f(2.5f, 2.25f));
    glass.setPosition(sf::Vector2f(cx + dir * 12.5f, cy - 0.5f));
    glass.setFillColor(sf::Color(65, 125, 195));
    window.draw(glass);

    // Roof siren light
    sf::RectangleShape siren(sf::Vector2f(6.f, 3.f));
    siren.setOrigin(sf::Vector2f(3.f, 1.5f));
    siren.setPosition(sf::Vector2f(cx + dir * 2.f, cy - 9.f));
    siren.setFillColor(isMoving ? (sirenRed ? sf::Color(255, 65, 65) : sf::Color(70, 165, 255))
                                : accentFill);
    window.draw(siren);

    // Medical cross on cargo side
    sf::RectangleShape ch(sf::Vector2f(7.f, 2.2f));
    ch.setOrigin(sf::Vector2f(3.5f, 1.1f));
    ch.setPosition(sf::Vector2f(cx - dir * 4.f, cy - 1.f));
    ch.setFillColor(accentFill);
    window.draw(ch);
    sf::RectangleShape cv(sf::Vector2f(2.2f, 7.f));
    cv.setOrigin(sf::Vector2f(1.1f, 3.5f));
    cv.setPosition(sf::Vector2f(cx - dir * 4.f, cy - 1.f));
    cv.setFillColor(accentFill);
    window.draw(cv);

    // Wheels
    sf::CircleShape w1(3.f);
    w1.setOrigin(sf::Vector2f(3.f, 3.f));
    w1.setPosition(sf::Vector2f(cx - 8.f, cy + 6.5f));
    w1.setFillColor(sf::Color(28, 32, 42));
    w1.setOutlineThickness(1.f);
    w1.setOutlineColor(sf::Color(190, 200, 215));
    window.draw(w1);

    sf::CircleShape w2(3.f);
    w2.setOrigin(sf::Vector2f(3.f, 3.f));
    w2.setPosition(sf::Vector2f(cx + 8.f, cy + 6.5f));
    w2.setFillColor(sf::Color(28, 32, 42));
    w2.setOutlineThickness(1.f);
    w2.setOutlineColor(sf::Color(190, 200, 215));
    window.draw(w2);

    // ID pill above vehicle
    sf::RectangleShape tag(sf::Vector2f(24.f, 12.f));
    tag.setOrigin(sf::Vector2f(12.f, 6.f));
    tag.setPosition(sf::Vector2f(cx, cy - 17.f));
    tag.setFillColor(accentFill);
    tag.setOutlineThickness(1.f);
    tag.setOutlineColor(sf::Color::White);
    window.draw(tag);
    drawCentered(window, font, label, cx, cy - 17.5f, 10, sf::Color::White);
}

// ---------- UI State & Hit Tracking ----------

enum ScreenMode {
    SCREEN_FRONT,
    SCREEN_DISPATCH
};

struct RowHit {
    int id;
    float x;
    float y;
    float w;
    float h;
};

struct AppState {
    ScreenMode screen;
    System* sys;
    string folder;
    DispatchInfo route;
    bool hasRoute;
    bool routePreDispatch;
    HashTable<DispatchInfo> savedRoutes;
    DispatchInfo departRoute;
    bool isDeparting;
    bool dirty;
    bool shouldClose;

    int selectedCaseId;
    int selectedNode;
    int hoveredNode;

    int waitingScroll;
    int progressScroll;
    int ambulanceScroll;
    int hospitalScroll;
    int historyPage;
    int recordsPage;

    string status;
    StatusKind statusKind;

    sf::Clock clickClock;
    sf::Clock animClock;
    int lastClickedCaseId;

    // Interactive sidebar hit targets rebuilt each frame
    RowHit waitingHits[MAX_ROW_HITS];
    int waitingHitCount;
    RowHit progressHits[MAX_ROW_HITS];
    int progressHitCount;
    RowHit deliverHits[MAX_ROW_HITS];
    int deliverHitCount;
    RowHit ambulanceHits[MAX_ROW_HITS];
    int ambulanceHitCount;
    RowHit hospitalHits[MAX_ROW_HITS];
    int hospitalHitCount;

    // Interactive history dialog row hit targets
    RowHit historyHits[HISTORY_PAGE_SIZE];
    int historyHitCount;
    RowHit recordsHits[RECORDS_PAGE_SIZE];
    int recordsHitCount;
    RowHit recordsDischargeHits[RECORDS_PAGE_SIZE];
    int recordsDischargeHitCount;

        AppState()
        : screen(SCREEN_FRONT), sys(nullptr), folder("data"), hasRoute(false), routePreDispatch(false),
          isDeparting(false),
          dirty(false), shouldClose(false),
          selectedCaseId(NO_ID), selectedNode(-1), hoveredNode(-1),
          waitingScroll(0), progressScroll(0), ambulanceScroll(0), hospitalScroll(0), historyPage(0), recordsPage(0),
          statusKind(STATUS_INFO), lastClickedCaseId(NO_ID),
          waitingHitCount(0), progressHitCount(0), deliverHitCount(0),
          ambulanceHitCount(0), hospitalHitCount(0),
          historyHitCount(0), recordsHitCount(0), recordsDischargeHitCount(0) {}
};

static void setStatus(AppState& app, StatusKind kind, const string& msg) {
    app.statusKind = kind;
    app.status = msg;
}

static bool resolveRouteForCase(AppState& app, int caseId, DispatchInfo& out) {
    const Emergency* e = app.sys->findEmergency(caseId);
    if (e == nullptr || e->status != DISPATCHED) {
        return false;
    }
    const DispatchInfo* stored = app.savedRoutes.find(caseId);
    if (stored != nullptr) {
        out = *stored;
        return true;
    }
    const Ambulance* a = app.sys->findAmbulance(e->ambulanceId);
    const Hospital* h = app.sys->findHospital(e->hospitalId);
    if (a == nullptr || h == nullptr) {
        return false;
    }
    const Graph& graph = app.sys->getGraph();
    ShortestPaths paths;
    graph.findShortestPaths(e->location, paths);
    if (!paths.isReachable(a->location) || !paths.isReachable(h->location)) {
        return false;
    }
    out = DispatchInfo();
    out.caseId = e->id;
    out.ambulanceId = a->id;
    out.hospitalId = h->id;
    out.ambulanceDistance = paths.getDistance(a->location);
    out.hospitalDistance = paths.getDistance(h->location);
    LinkedList<int> fromPatient;
    paths.getPath(a->location, fromPatient);
    for (ListNode<int>* cur = fromPatient.getHead(); cur != nullptr; cur = cur->next) {
        out.routeToPatient.insertAtHead(cur->data);
    }
    paths.getPath(h->location, out.routeToHospital);
    app.savedRoutes.insert(caseId, out);
    return true;
}

static void syncRouteForSelectedCase(AppState& app) {
    const Emergency* selected = (app.selectedCaseId == NO_ID)
                                ? nullptr : app.sys->findEmergency(app.selectedCaseId);
    if (selected != nullptr && selected->status == DISPATCHED) {
        DispatchInfo resolved;
        if (resolveRouteForCase(app, app.selectedCaseId, resolved)) {
            app.route = resolved;
            app.hasRoute = true;
            app.routePreDispatch = false;
            return;
        }
    }

    DispatchInfo recommended;
    string message;
    if (app.sys->getRecommendedDispatch(recommended, message)) {
        app.route = recommended;
        app.hasRoute = true;
        app.routePreDispatch = true;
    } else {
        // Generic info / confirmation dialog lines & fields
        app.hasRoute = false;
        app.routePreDispatch = false;
    }
}

static void selectCase(AppState& app, InputBox& caseIdBox, int caseId) {
    app.selectedCaseId = caseId;
    if (caseId == NO_ID) {
        caseIdBox.clear();
    } else {
        // Generic info / confirmation dialog lines & fields
        caseIdBox.setText(intToText(caseId));
    }
    syncRouteForSelectedCase(app);
}

static bool markEmergencyDelivered(AppState& app, int caseId, string& message) {
    DispatchInfo departInfo;
    bool hadRoute = resolveRouteForCase(app, caseId, departInfo);
    if (!app.sys->markDelivered(caseId, message)) {
        return false;
    }

    app.dirty = true;
    app.savedRoutes.remove(caseId);
    if (hadRoute) {
        app.departRoute = departInfo;
        app.isDeparting = true;
        app.animClock.restart();
    }
    syncRouteForSelectedCase(app);
    return true;
}

static void collectInProgressIds(const System& sys, LinkedList<int>& outIds) {
    outIds.clear();
    LinkedList<int> activeIds;
    sys.getActiveCaseIds(activeIds);
    for (ListNode<int>* cur = activeIds.getHead(); cur != nullptr; cur = cur->next) {
        const Emergency* e = sys.findEmergency(cur->data);
        if (e != nullptr && (e->status == DISPATCHED || e->status == DELIVERED)) {
            outIds.insertAtTail(e->id);
        }
    }
}

// ---------- Map drawing & hover: renders city graph, routes, icons, banner, and legend ----------

static void updateMapHover(AppState& app, const MapTransform& t, float mx, float my) {
    app.hoveredNode = -1;

    if (!pointInRect(mx, my, MAP_X, MAP_Y, MAP_W, MAP_DRAW_H)) {
        return;
    }

    const Graph& graph = app.sys->getGraph();
    int nodeTotal = graph.getNodeCount();

    float bestNodeDistSq = 18.f * 18.f;
    for (int i = 0; i < nodeTotal; i++) {
        sf::Vector2f p = nodeScreenPos(graph, t, i);
        float dx = mx - p.x;
        float dy = my - p.y;
        float dSq = dx * dx + dy * dy;
        if (dSq <= bestNodeDistSq) {
            bestNodeDistSq = dSq;
            app.hoveredNode = i;
        }
    }
}

struct AnimState {
    sf::Vector2f pos;
    bool facingLeft;
    bool sirenRed;
    bool finished;
    string phaseLabel;
};

static AnimState computeAnimatedAmbulance(const Graph& graph, const MapTransform& t,
                                          const DispatchInfo& route, float elapsedSec) {
    AnimState out;
    out.pos = sf::Vector2f(427.f, 355.f);
    out.facingLeft = false;
    out.sirenRed = (static_cast<int>(elapsedSec * 6.f) % 2) == 0;
    out.finished = false;
    out.phaseLabel = "En route to Patient";

    sf::Vector2f pts[256];
    int count = 0;
    for (ListNode<int>* c = route.routeToPatient.getHead(); c != nullptr && count < 256; c = c->next) {
        if (graph.isValidNode(c->data)) {
            pts[count++] = nodeScreenPos(graph, t, c->data);
        }
    }
    int patientIdx = (count > 0) ? (count - 1) : 0;
    for (ListNode<int>* c = route.routeToHospital.getHead(); c != nullptr && count < 256; c = c->next) {
        if (graph.isValidNode(c->data)) {
            sf::Vector2f p = nodeScreenPos(graph, t, c->data);
            if (count > 0 && c == route.routeToHospital.getHead()
                && fabs(p.x - pts[count - 1].x) < 0.5f && fabs(p.y - pts[count - 1].y) < 0.5f) {
                continue;
            }
            pts[count++] = p;
        }
    }
    if (count <= 0) {
        out.finished = true;
        return out;
    }
    out.pos = pts[0];
    if (count == 1) {
        out.finished = true;
        out.phaseLabel = "At Patient / Hospital";
        return out;
    }

    float cumDist[256];
    cumDist[0] = 0.f;
    for (int i = 1; i < count; i++) {
        float dx = pts[i].x - pts[i - 1].x;
        float dy = pts[i].y - pts[i - 1].y;
        cumDist[i] = cumDist[i - 1] + sqrt(dx * dx + dy * dy);
    }

    float patientDist = cumDist[patientIdx];
    float totalDist = cumDist[count - 1];
    if (totalDist < 1.f) {
        out.finished = true;
        out.phaseLabel = "At Hospital";
        return out;
    }

    const float speed = 220.f;
    const float pickupPause = 0.35f;
    float leg1Time = patientDist / speed;
    float leg2Time = (totalDist - patientDist) / speed;
    float tripTime = leg1Time + pickupPause + leg2Time;
    if (tripTime <= 0.01f || elapsedSec >= tripTime) {
        out.pos = pts[count - 1];
        out.finished = true;
        out.phaseLabel = "Arrived at H" + intToText(route.hospitalId);
        return out;
    }

    float targetDist = 0.f;
    if (elapsedSec < leg1Time) {
        targetDist = elapsedSec * speed;
        out.phaseLabel = "Moving to Patient";
    } else if (elapsedSec < leg1Time + pickupPause) {
        targetDist = patientDist;
        out.phaseLabel = "Picking up Patient";
    } else {
        // Generic info / confirmation dialog lines & fields
        targetDist = patientDist + (elapsedSec - leg1Time - pickupPause) * speed;
        out.phaseLabel = "Transporting to H" + intToText(route.hospitalId);
    }

    for (int i = 1; i < count; i++) {
        if (targetDist <= cumDist[i] || i == count - 1) {
            float segLen = cumDist[i] - cumDist[i - 1];
            float frac = (segLen > 0.001f) ? ((targetDist - cumDist[i - 1]) / segLen) : 0.f;
            if (frac < 0.f) frac = 0.f;
            if (frac > 1.f) frac = 1.f;
            out.pos.x = pts[i - 1].x + (pts[i].x - pts[i - 1].x) * frac;
            out.pos.y = pts[i - 1].y + (pts[i].y - pts[i - 1].y) * frac;
            out.facingLeft = (pts[i].x < pts[i - 1].x - 1.f);
            break;
        }
    }
    return out;
}

static void drawMap(sf::RenderWindow& window, const sf::Font& font, const AppState& app,
                    const MapTransform& t, Button& hideRouteBtn) {
    const System& sys = *app.sys;
    const Graph& graph = sys.getGraph();
    int nodeTotal = graph.getNodeCount();

    drawUiRoundedRect(window, MAP_X, MAP_Y, MAP_W, MAP_H, 12.f,
                      sf::Color(12, 21, 33), UI_BORDER, 1.f);

    // Subtle grid lines for spatial orientation
    for (float gx = 70.f; gx < MAP_W; gx += 70.f) {
        sf::RectangleShape vline(sf::Vector2f(1.f, MAP_DRAW_H));
        vline.setPosition(sf::Vector2f(MAP_X + gx, MAP_Y));
        vline.setFillColor(sf::Color(20, 32, 46));
        window.draw(vline);
    }
    for (float gy = 70.f; gy < MAP_DRAW_H; gy += 70.f) {
        sf::RectangleShape hline(sf::Vector2f(MAP_W - 2.f, 1.f));
        hline.setPosition(sf::Vector2f(MAP_X + 1.f, MAP_Y + gy));
        hline.setFillColor(sf::Color(20, 32, 46));
        window.draw(hline);
    }

    // Road lines (all roads are open)
    for (int i = 0; i < nodeTotal; i++) {
        for (ListNode<Road>* cur = graph.getRoadsFrom(i).getHead(); cur != nullptr; cur = cur->next) {
            const Road& road = cur->data;
            if (road.to < i) {
                continue;
            }
            drawLine(window, nodeScreenPos(graph, t, i), nodeScreenPos(graph, t, road.to),
                     2.f, sf::Color(57, 75, 96));
        }
    }

    // Recommended routes are shown before dispatch; departing routes retain their dispatched colors.
    if (app.hasRoute) {
        drawRoute(window, graph, t, app.route.routeToPatient, routePatientColor(app.routePreDispatch));
        drawRoute(window, graph, t, app.route.routeToHospital, routeHospitalColor(app.routePreDispatch));
    }
    if (app.isDeparting) {
        drawRoute(window, graph, t, app.departRoute.routeToPatient, routePatientColor(false));
        drawRoute(window, graph, t, app.departRoute.routeToHospital, routeHospitalColor(false));
    }

    // Road length labels
    for (int i = 0; i < nodeTotal; i++) {
        for (ListNode<Road>* cur = graph.getRoadsFrom(i).getHead(); cur != nullptr; cur = cur->next) {
            const Road& road = cur->data;
            if (road.to < i) {
                continue;
            }
            sf::Vector2f a = nodeScreenPos(graph, t, i);
            sf::Vector2f b = nodeScreenPos(graph, t, road.to);
            float mx = (a.x + b.x) / 2.f;
            float my = (a.y + b.y) / 2.f;
            drawUiRoundedRect(window, mx - 10.f, my - 7.5f, 20.f, 15.f, 5.f,
                              sf::Color(12, 21, 33, 232));
            drawCentered(window, font, intToText(road.length), mx, my - 1.f, 11, sf::Color(195, 205, 220));
        }
    }

    // Highlight selected case's node if active
    int selectedCaseNode = -1;
    if (app.selectedCaseId != NO_ID) {
        const Emergency* sel = sys.findEmergency(app.selectedCaseId);
        if (sel != nullptr && sel->status != DISCHARGED && graph.isValidNode(sel->location)) {
            selectedCaseNode = sel->location;
        }
    }

    // Rings around nodes with Waiting or Dispatched patients
    LinkedList<int> caseIds;
    sys.getActiveCaseIds(caseIds);
    for (ListNode<int>* cur = caseIds.getHead(); cur != nullptr; cur = cur->next) {
        const Emergency* e = sys.findEmergency(cur->data);
        if (e == nullptr || !graph.isValidNode(e->location) || e->status == DELIVERED) {
            continue;
        }
        sf::CircleShape ring(e->status == WAITING ? 15.f : 18.f);
        ring.setOrigin(sf::Vector2f(ring.getRadius(), ring.getRadius()));
        ring.setPosition(nodeScreenPos(graph, t, e->location));
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(2.5f);
        ring.setOutlineColor(e->status == WAITING ? sf::Color(240, 215, 60) : sf::Color(255, 145, 45));
        window.draw(ring);
    }

    // Nodes (clean dots without node numbers)
    for (int i = 0; i < nodeTotal; i++) {
        sf::Vector2f p = nodeScreenPos(graph, t, i);
        bool isSelected = (i == app.selectedNode || i == selectedCaseNode);
        bool isHovered = (i == app.hoveredNode);

        if (isSelected) {
            sf::CircleShape selRing(18.f);
            selRing.setOrigin(sf::Vector2f(18.f, 18.f));
            selRing.setPosition(p);
            selRing.setFillColor(sf::Color(70, 170, 255, 35));
            selRing.setOutlineThickness(2.f);
            selRing.setOutlineColor(sf::Color(100, 200, 255));
            window.draw(selRing);
        }

        sf::CircleShape circle(8.f);
        circle.setOrigin(sf::Vector2f(8.f, 8.f));
        circle.setPosition(p);
        circle.setFillColor(isHovered ? sf::Color(100, 160, 250) : sf::Color(235, 240, 248));
        circle.setOutlineThickness(isHovered ? 3.f : 2.f);
        circle.setOutlineColor(isHovered ? sf::Color::White : sf::Color(75, 125, 205));
        window.draw(circle);

        string dispName = prettyName(graph.getNodeInfo(i).name);
        sf::Text nameMeasure = ppMakeText(dispName, font, 10);
        float lblW = ppRectWidth(nameMeasure.getLocalBounds()) + 8.f;
        drawUiRoundedRect(window, p.x - lblW * 0.5f, p.y + 9.f, lblW, 14.f, 5.f,
                          sf::Color(12, 21, 33, 220));

        drawCentered(window, font, dispName, p.x, p.y + 15.f, 10,
                     isSelected || isHovered ? sf::Color(240, 246, 255) : sf::Color(188, 200, 222));
    }

    // Static Hospital icons, static Patient icons, and static/moving Ambulance icons
    int* hospitalStack = new int[nodeTotal]();
    int* ambulanceStack = new int[nodeTotal]();
    int* patientStack = new int[nodeTotal]();

    LinkedList<int> hospitalIds;
    sys.getHospitalIds(hospitalIds);
    for (ListNode<int>* cur = hospitalIds.getHead(); cur != nullptr; cur = cur->next) {
        const Hospital* h = sys.findHospital(cur->data);
        if (h == nullptr || !graph.isValidNode(h->location)) {
            continue;
        }
        sf::Vector2f p = nodeScreenPos(graph, t, h->location);
        int level = hospitalStack[h->location]++;
        drawHospitalIcon(window, font, p.x + 8.f, p.y - 34.f - 24.f * level,
                         hospitalShortName(h->id), h->hasFreeBed());
    }

    for (ListNode<int>* cur = caseIds.getHead(); cur != nullptr; cur = cur->next) {
        const Emergency* e = sys.findEmergency(cur->data);
        if (e == nullptr || !graph.isValidNode(e->location) || e->status == DELIVERED) {
            continue;
        }
        sf::Vector2f p = nodeScreenPos(graph, t, e->location);
        int level = patientStack[e->location]++;
        drawPatientIcon(window, font, p.x + 28.f, p.y - 6.f + 34.f * level,
                        e->id, e->severity, e->status == DISPATCHED);
    }

    LinkedList<int> ambulanceIds;
    sys.getAmbulanceIds(ambulanceIds);
    for (ListNode<int>* cur = ambulanceIds.getHead(); cur != nullptr; cur = cur->next) {
        const Ambulance* a = sys.findAmbulance(cur->data);
        if (a == nullptr || !graph.isValidNode(a->location)) {
            continue;
        }
        if (app.isDeparting && a->id == app.departRoute.ambulanceId) {
            continue; // drawn moving once along the route until arrival
        }
        sf::Vector2f p = nodeScreenPos(graph, t, a->location);
        int level = ambulanceStack[a->location]++;
        drawAmbulanceIcon(window, font, p.x - 24.f, p.y - 34.f - 32.f * level,
                          "A" + intToText(a->id), a->isFree, false, false, false);
    }

    delete[] hospitalStack;
    delete[] ambulanceStack;
    delete[] patientStack;

    // One-shot moving ambulance when 'Mark Delivered' is pressed
    AnimState anim;
    if (app.isDeparting) {
        anim = computeAnimatedAmbulance(graph, t, app.departRoute, app.animClock.getElapsedTime().asSeconds());
        drawAmbulanceIcon(window, font, anim.pos.x, anim.pos.y,
                          "A" + intToText(app.departRoute.ambulanceId), false, true, anim.facingLeft, anim.sirenRed);
    }

    // Top-left map banner (route info or quick tip)
    drawUiRoundedRect(window, 18.f, 64.f, MAP_W - 16.f, 28.f, 8.f,
                      sf::Color(13, 23, 36, 238),
                      (app.hasRoute || app.isDeparting) ? sf::Color(68, 127, 165) : sf::Color(44, 61, 80), 1.f);

    if (app.hasRoute) {
        string info = "Case #" + intToText(app.route.caseId)
                           + (app.routePreDispatch ? " | Recommended: " : " | Dispatched: ")
                           + "A" + intToText(app.route.ambulanceId)
                           + " -> Patient -> H" + intToText(app.route.hospitalId)
                           + " (d=" + intToText(app.route.ambulanceDistance)
                           + " + " + intToText(app.route.hospitalDistance) + ")";
        if (app.isDeparting) {
            info += " | A" + intToText(app.departRoute.ambulanceId) + ": " + anim.phaseLabel;
        }
        drawText(window, font, fitText(info, 140), 26.f, 69.f, 13, sf::Color(135, 225, 245));
        hideRouteBtn.draw(window);
    } else if (app.isDeparting) {
        string info = "Case #" + intToText(app.departRoute.caseId)
                           + " | A" + intToText(app.departRoute.ambulanceId) + ": " + anim.phaseLabel;
        drawText(window, font, info, 26.f, 69.f, 13, sf::Color(135, 225, 245));
    } else if (app.selectedNode >= 0 && graph.isValidNode(app.selectedNode)) {
        string tip = "Location " + nodeLabel(sys, app.selectedNode)
                     + " selected - click '+ Add Case' to prefill this location.";
        drawText(window, font, tip, 26.f, 69.f, 13, sf::Color(160, 215, 255));
    } else {
        // Generic info / confirmation dialog lines & fields
        drawText(window, font,
                 "Tip: Click a case on the right to act on it, or click a map node to prefill location.",
                 26.f, 69.f, 13, sf::Color(145, 158, 182));
    }

    // Legend bar along bottom of map frame with actual symbol previews
    drawUiRoundedRect(window, MAP_X + 1.f, LEGEND_Y, MAP_W - 2.f, LEGEND_H, 8.f,
                      sf::Color(19, 30, 43), sf::Color(39, 55, 74), 1.f);

    float lx = 22.f;
    const float ly = LEGEND_Y + 8.f;
    const float midY = LEGEND_Y + 17.f;

    // 1. Road line symbol
    drawLine(window, sf::Vector2f(lx, midY), sf::Vector2f(lx + 18.f, midY), 2.5f, sf::Color(95, 108, 132));
    drawText(window, font, "Road", lx + 24.f, ly, 12, sf::Color(205, 214, 230));
    lx += 68.f;

    bool recommendedLegend = app.hasRoute ? app.routePreDispatch : !app.isDeparting;

    // 2. Route to Patient line symbol
    drawLine(window, sf::Vector2f(lx, midY), sf::Vector2f(lx + 18.f, midY), 5.f,
             routePatientColor(recommendedLegend));
    drawText(window, font, "To Patient", lx + 24.f, ly, 12, sf::Color(205, 214, 230));
    lx += 98.f;

    // 3. Route to Hospital line symbol
    drawLine(window, sf::Vector2f(lx, midY), sf::Vector2f(lx + 18.f, midY), 5.f,
             routeHospitalColor(recommendedLegend));
    drawText(window, font, "To Hosp", lx + 24.f, ly, 12, sf::Color(205, 214, 230));
    lx += 86.f;

    // 4. Node circle symbol
    sf::CircleShape nodeSym(6.f);
    nodeSym.setOrigin(sf::Vector2f(6.f, 6.f));
    nodeSym.setPosition(sf::Vector2f(lx + 7.f, midY));
    nodeSym.setFillColor(sf::Color(46, 86, 155));
    nodeSym.setOutlineThickness(1.5f);
    nodeSym.setOutlineColor(sf::Color(195, 210, 235));
    window.draw(nodeSym);
    drawText(window, font, "Node", lx + 19.f, ly, 12, sf::Color(205, 214, 230));
    lx += 64.f;

    // 5. Patient static icon symbol
    const sf::Color patientSeverities[3] = {
        sf::Color(238, 198, 52), sf::Color(240, 150, 55), sf::Color(235, 82, 82)
    };
    for (int i = 0; i < 3; i++) {
        sf::CircleShape patientSym(6.f);
        patientSym.setOrigin(sf::Vector2f(6.f, 6.f));
        patientSym.setPosition(sf::Vector2f(lx + 7.f + 15.f * i, midY));
        patientSym.setFillColor(patientSeverities[i]);
        patientSym.setOutlineThickness(1.f);
        patientSym.setOutlineColor(sf::Color::White);
        window.draw(patientSym);
    }
    drawText(window, font, "Patient Sev.", lx + 54.f, ly, 12, sf::Color(205, 214, 230));
    lx += 130.f;

    // 6. Hospital static icon symbol
    sf::RectangleShape hospSym(sf::Vector2f(16.f, 13.f));
    hospSym.setPosition(sf::Vector2f(lx, midY - 6.5f));
    hospSym.setFillColor(sf::Color(192, 46, 58));
    hospSym.setOutlineThickness(1.f);
    hospSym.setOutlineColor(sf::Color::White);
    window.draw(hospSym);
    sf::RectangleShape hCrossH(sf::Vector2f(8.f, 2.4f));
    hCrossH.setPosition(sf::Vector2f(lx + 4.f, midY - 1.2f));
    hCrossH.setFillColor(sf::Color::White);
    window.draw(hCrossH);
    sf::RectangleShape hCrossV(sf::Vector2f(2.4f, 8.f));
    hCrossV.setPosition(sf::Vector2f(lx + 6.8f, midY - 4.f));
    hCrossV.setFillColor(sf::Color::White);
    window.draw(hCrossV);
    drawText(window, font, "Hospital (Static)", lx + 22.f, ly, 12, sf::Color(205, 214, 230));
    lx += 126.f;

    // 7. Free Ambulance icon symbol
    sf::RectangleShape ambFreeBox(sf::Vector2f(16.f, 11.f));
    ambFreeBox.setPosition(sf::Vector2f(lx, midY - 6.f));
    ambFreeBox.setFillColor(sf::Color(242, 246, 252));
    ambFreeBox.setOutlineThickness(1.f);
    ambFreeBox.setOutlineColor(sf::Color(40, 165, 92));
    window.draw(ambFreeBox);
    sf::RectangleShape aCrossH(sf::Vector2f(6.f, 2.f));
    aCrossH.setPosition(sf::Vector2f(lx + 5.f, midY - 1.5f));
    aCrossH.setFillColor(sf::Color(40, 165, 92));
    window.draw(aCrossH);
    sf::RectangleShape aCrossV(sf::Vector2f(2.f, 6.f));
    aCrossV.setPosition(sf::Vector2f(lx + 7.f, midY - 3.5f));
    aCrossV.setFillColor(sf::Color(40, 165, 92));
    window.draw(aCrossV);
    drawText(window, font, "Amb (Free)", lx + 22.f, ly, 12, sf::Color(205, 214, 230));
    lx += 100.f;

    // 8. Moving Ambulance icon symbol
    sf::CircleShape ambGlow(9.f);
    ambGlow.setOrigin(sf::Vector2f(9.f, 9.f));
    ambGlow.setPosition(sf::Vector2f(lx + 8.f, midY));
    ambGlow.setFillColor(sf::Color(55, 210, 230, 55));
    ambGlow.setOutlineThickness(1.f);
    ambGlow.setOutlineColor(sf::Color(110, 235, 255, 190));
    window.draw(ambGlow);
    sf::RectangleShape ambMovBox(sf::Vector2f(14.f, 10.f));
    ambMovBox.setPosition(sf::Vector2f(lx + 1.f, midY - 5.f));
    ambMovBox.setFillColor(sf::Color(242, 246, 252));
    ambMovBox.setOutlineThickness(1.f);
    ambMovBox.setOutlineColor(sf::Color(230, 62, 68));
    window.draw(ambMovBox);
    sf::RectangleShape mCrossH(sf::Vector2f(6.f, 2.f));
    mCrossH.setPosition(sf::Vector2f(lx + 5.f, midY - 1.f));
    mCrossH.setFillColor(sf::Color(230, 62, 68));
    window.draw(mCrossH);
    sf::RectangleShape mCrossV(sf::Vector2f(2.f, 6.f));
    mCrossV.setPosition(sf::Vector2f(lx + 7.f, midY - 3.f));
    mCrossV.setFillColor(sf::Color(230, 62, 68));
    window.draw(mCrossV);
    drawText(window, font, "Amb (Moving)", lx + 22.f, ly, 12, sf::Color(205, 214, 230));
}

static void drawMapTooltip(sf::RenderWindow& window, const sf::Font& font, const AppState& app,
                           float mx, float my) {
    if (app.hoveredNode == -1) {
        return;
    }
    const System& sys = *app.sys;
    const Graph& graph = sys.getGraph();
    string lines[6];
    int count = 0;

    if (graph.isValidNode(app.hoveredNode)) {
        lines[count++] = nodeLabel(sys, app.hoveredNode) + " (click to select)";

        LinkedList<int> hIds;
        sys.getHospitalIds(hIds);
        for (ListNode<int>* cur = hIds.getHead(); cur != nullptr && count < 5; cur = cur->next) {
            const Hospital* h = sys.findHospital(cur->data);
            if (h != nullptr && h->location == app.hoveredNode) {
                lines[count++] = "H" + intToText(h->id) + " " + hospitalFullName(h->id) + " ("
                                 + intToText(h->availableBeds) + "/" + intToText(h->totalBeds) + " beds free)";
            }
        }

        LinkedList<int> aIds;
        sys.getAmbulanceIds(aIds);
        for (ListNode<int>* cur = aIds.getHead(); cur != nullptr && count < 5; cur = cur->next) {
            const Ambulance* a = sys.findAmbulance(cur->data);
            if (a != nullptr && a->location == app.hoveredNode) {
                lines[count++] = "Ambulance A" + intToText(a->id) + ": " + (a->isFree ? "Free" : "Busy");
            }
        }

        LinkedList<int> cIds;
        sys.getActiveCaseIds(cIds);
        for (ListNode<int>* cur = cIds.getHead(); cur != nullptr && count < 6; cur = cur->next) {
            const Emergency* e = sys.findEmergency(cur->data);
            if (e != nullptr && e->location == app.hoveredNode) {
                lines[count++] = "Patient #" + intToText(e->id) + " " + e->patientName
                                 + " (S" + intToText(e->severity) + ", " + statusToString(e->status) + ")";
            }
        }
    }

    if (count == 0) {
        return;
    }

    float maxW = 0.f;
    for (int i = 0; i < count; i++) {
        sf::Text measure = ppMakeText(lines[i], font, 12);
        float w = ppRectWidth(measure.getLocalBounds());
        if (w > maxW) maxW = w;
    }
    float boxW = maxW + 18.f;
    float boxH = 12.f + count * 17.f;
    float tx = mx + 14.f;
    float ty = my + 14.f;
    if (tx + boxW > MAP_X + MAP_W - 3.f) tx = mx - boxW - 10.f;
    if (ty + boxH > LEGEND_Y - 5.f) ty = my - boxH - 10.f;
    if (tx < 12.f) tx = 12.f;
    if (ty < 60.f) ty = 60.f;

    drawUiRoundedRect(window, tx, ty, boxW, boxH, 9.f,
                      sf::Color(15, 25, 38, 246), sf::Color(67, 103, 145), 1.f);

    for (int i = 0; i < count; i++) {
        drawText(window, font, lines[i], tx + 9.f, ty + 6.f + i * 17.f, 12,
                 i == 0 ? sf::Color(175, 215, 255) : sf::Color(225, 230, 240));
    }
}

// ---------- Right sidebar panels ----------

struct SidebarWidgets {
    Button waitUp, waitDown;
    Button progUp, progDown;
    Button ambUp, ambDown;
    Button hospUp, hospDown;

    Button selDetails, selEdit, selCancel, selDeliver, selDischarge;
};

static void clampScroll(int& scroll, int total, int visible) {
    int maxScroll = total - visible;
    if (maxScroll < 0) maxScroll = 0;
    if (scroll > maxScroll) scroll = maxScroll;
    if (scroll < 0) scroll = 0;
}

static void drawWaitingPanel(sf::RenderWindow& window, const sf::Font& font, AppState& app,
                             SidebarWidgets& sb, float mx, float my) {
    const float x = SIDEBAR_X;
    const float y = WAIT_Y;
    const float w = SIDEBAR_W;
    const float h = WAIT_H;

    LinkedList<int> ids;
    app.sys->getWaitingOrder(ids);
    clampScroll(app.waitingScroll, ids.size(), WAITING_VISIBLE);

    drawPanel(window, font, "Waiting Queue (" + intToText(ids.size()) + ")", x, y, w, h);

    bool showScroll = ids.size() > WAITING_VISIBLE;
    sb.waitUp.setEnabled(app.waitingScroll > 0);
    sb.waitDown.setEnabled(app.waitingScroll + WAITING_VISIBLE < ids.size());
    if (showScroll) {
        sb.waitUp.draw(window);
        sb.waitDown.draw(window);
    }

    app.waitingHitCount = 0;
    if (ids.isEmpty()) {
        drawText(window, font, "No waiting emergencies.", x + 12.f, y + 40.f, 14, sf::Color(150, 162, 185));
        return;
    }

    int idx = 0;
    int shown = 0;
    for (ListNode<int>* cur = ids.getHead(); cur != nullptr; cur = cur->next) {
        if (idx < app.waitingScroll) {
            idx++;
            continue;
        }
        if (shown >= WAITING_VISIBLE) {
            break;
        }
        const Emergency* e = app.sys->findEmergency(cur->data);
        if (e != nullptr) {
            float rx = x + 6.f;
            float ry = y + 34.f + shown * 27.f;
            float rw = w - 12.f;
            float rh = 24.f;

            bool isSelected = (e->id == app.selectedCaseId);
            bool isHovered = pointInRect(mx, my, rx, ry, rw, rh);

            drawInteractiveRow(window, rx, ry, rw, rh, isSelected, isHovered, severityColor(e->severity));

            drawText(window, font, intToText(idx + 1) + ".", rx + 8.f, ry + 4.f, 12, UI_MUTED);
            drawText(window, font, "#" + intToText(e->id), rx + 30.f, ry + 4.f, 13, UI_TEXT);
            drawPill(window, font, "S" + intToText(e->severity), rx + 82.f, ry + 3.f, 28.f, 18.f,
                     severityColor(e->severity), sf::Color(18, 25, 34));
            drawText(window, font, fitText(e->patientName, 12), rx + 117.f, ry + 4.f, 13, UI_TEXT);
            drawText(window, font, "@ " + fitText(nodeLabel(*app.sys, e->location), 18),
                     rx + 230.f, ry + 4.f, 12, UI_MUTED);

            RowHit& hit = app.waitingHits[app.waitingHitCount++];
            hit.id = e->id;
            hit.x = rx;
            hit.y = ry;
            hit.w = rw;
            hit.h = rh;
        }
        idx++;
        shown++;
    }
}

static void drawInProgressPanel(sf::RenderWindow& window, const sf::Font& font, AppState& app,
                                SidebarWidgets& sb, float mx, float my) {
    const float x = SIDEBAR_X;
    const float y = PROG_Y;
    const float w = SIDEBAR_W;
    const float h = PROG_H;

    LinkedList<int> ids;
    collectInProgressIds(*app.sys, ids);
    clampScroll(app.progressScroll, ids.size(), PROGRESS_VISIBLE);

    drawPanel(window, font, "In Progress: Dispatched / Delivered (" + intToText(ids.size()) + ")", x, y, w, h);

    bool showScroll = ids.size() > PROGRESS_VISIBLE;
    sb.progUp.setEnabled(app.progressScroll > 0);
    sb.progDown.setEnabled(app.progressScroll + PROGRESS_VISIBLE < ids.size());
    if (showScroll) {
        sb.progUp.draw(window);
        sb.progDown.draw(window);
    }

    app.progressHitCount = 0;
    app.deliverHitCount = 0;
    if (ids.isEmpty()) {
        drawText(window, font, "No cases currently dispatched or delivered.", x + 12.f, y + 40.f, 14,
                 sf::Color(150, 162, 185));
        return;
    }

    int idx = 0;
    int shown = 0;
    for (ListNode<int>* cur = ids.getHead(); cur != nullptr; cur = cur->next) {
        if (idx < app.progressScroll) {
            idx++;
            continue;
        }
        if (shown >= PROGRESS_VISIBLE) {
            break;
        }
        const Emergency* e = app.sys->findEmergency(cur->data);
        if (e != nullptr) {
            float rx = x + 6.f;
            float ry = y + 34.f + shown * 27.f;
            float rw = w - 12.f;
            float rh = 24.f;

            bool isSelected = (e->id == app.selectedCaseId);
            bool isHovered = pointInRect(mx, my, rx, ry, rw, rh);

            bool disp = (e->status == DISPATCHED);
            drawInteractiveRow(window, rx, ry, rw, rh, isSelected, isHovered,
                               disp ? sf::Color(218, 145, 66) : sf::Color(72, 177, 159));
            drawText(window, font, "#" + intToText(e->id), rx + 8.f, ry + 4.f, 13, UI_TEXT);
            drawText(window, font, fitText(e->patientName, 12), rx + 48.f, ry + 4.f, 13, UI_TEXT);
            drawPill(window, font, disp ? "Dispatched" : "Delivered", rx + 120.f, ry + 3.f, 82.f, 18.f,
                     disp ? sf::Color(137, 91, 42) : sf::Color(42, 112, 105), sf::Color(245, 248, 252));
            drawText(window, font, "A" + intToText(e->ambulanceId) + " -> H" + intToText(e->hospitalId),
                     rx + 208.f, ry + 4.f, 12, UI_MUTED);

            if (disp) {
                const float buttonW = 104.f;
                const float buttonH = 20.f;
                const float buttonX = rx + rw - buttonW - 2.f;
                const float buttonY = ry + 2.f;
                bool buttonHovered = pointInRect(mx, my, buttonX, buttonY, buttonW, buttonH);
                drawInlineAction(window, font, "Mark Delivered", buttonX, buttonY, buttonW, buttonH, buttonHovered);

                RowHit& deliverHit = app.deliverHits[app.deliverHitCount++];
                deliverHit.id = e->id;
                deliverHit.x = buttonX;
                deliverHit.y = buttonY;
                deliverHit.w = buttonW;
                deliverHit.h = buttonH;
            }

            RowHit& hit = app.progressHits[app.progressHitCount++];
            hit.id = e->id;
            hit.x = rx;
            hit.y = ry;
            hit.w = rw;
            hit.h = rh;
        }
        idx++;
        shown++;
    }
}

static void drawSelectedPanel(sf::RenderWindow& window, const sf::Font& font, const AppState& app,
                              SidebarWidgets& sb) {
    const float x = SIDEBAR_X;
    const float y = SEL_Y;
    const float w = SIDEBAR_W;
    const float h = SEL_H;

    const Emergency* sel = (app.selectedCaseId != NO_ID) ? app.sys->findEmergency(app.selectedCaseId) : nullptr;
    string title = sel != nullptr ? ("Selected Case: #" + intToText(sel->id)) : "Selected Case";
    drawPanel(window, font, title, x, y, w, h);

    if (sel == nullptr) {
        drawText(window, font, "Click any case row above (or enter an ID & Search) to act on it.",
                 x + 12.f, y + 40.f, 13, sf::Color(150, 162, 185));
        return;
    }

    string summary = fitText(sel->patientName, 13) + "  |  " + fitText(sel->emergencyType, 14)
                          + "  |  Sev " + intToText(sel->severity)
                          + "  |  " + statusToString(sel->status);
    drawText(window, font, summary, x + 12.f, y + 32.f, 13, sf::Color(235, 240, 250));

    sb.selDetails.draw(window);
    if (sel->status == WAITING) {
        sb.selEdit.draw(window);
        sb.selCancel.draw(window);
    } else if (sel->status == DISPATCHED) {
        sb.selDeliver.draw(window);
    } else if (sel->status == DELIVERED) {
        sb.selDischarge.draw(window);
    } else {
        // Generic info / confirmation dialog lines & fields
        drawText(window, font, "Archived in AVL History", x + 115.f, y + 56.f, 13, sf::Color(155, 195, 165));
    }
}

static void drawResourcePanels(sf::RenderWindow& window, const sf::Font& font, AppState& app,
                               SidebarWidgets& sb, float mx, float my) {
    // Ambulances (left)
    const float ax = SIDEBAR_X;
    const float ay = RES_Y;
    const float aw = SIDEBAR_W * 0.44f;
    const float ah = RES_H;

    LinkedList<int> aIds;
    app.sys->getAmbulanceIds(aIds);
    clampScroll(app.ambulanceScroll, aIds.size(), RESOURCE_VISIBLE);
    drawPanel(window, font, "Ambulances (" + intToText(aIds.size()) + ")", ax, ay, aw, ah);

    sb.ambUp.setEnabled(app.ambulanceScroll > 0);
    sb.ambDown.setEnabled(app.ambulanceScroll + RESOURCE_VISIBLE < aIds.size());
    if (aIds.size() > RESOURCE_VISIBLE) {
        sb.ambUp.draw(window);
        sb.ambDown.draw(window);
    }

    app.ambulanceHitCount = 0;
    int idx = 0;
    int shown = 0;
    for (ListNode<int>* cur = aIds.getHead(); cur != nullptr; cur = cur->next) {
        if (idx < app.ambulanceScroll) {
            idx++;
            continue;
        }
        if (shown >= RESOURCE_VISIBLE) break;
        const Ambulance* a = app.sys->findAmbulance(cur->data);
        if (a != nullptr) {
            float rx = ax + 6.f;
            float ry = ay + 34.f + shown * 23.f;
            float rw = aw - 12.f;
            float rh = 20.f;
            bool isHovered = pointInRect(mx, my, rx, ry, rw, rh);
            drawInteractiveRow(window, rx, ry, rw, rh, false, isHovered,
                               a->isFree ? sf::Color(72, 179, 132) : sf::Color(211, 145, 66));
            drawPill(window, font, "A" + intToText(a->id), rx + 2.f, ry + 2.f, 28.f, 16.f,
                     a->isFree ? sf::Color(37, 104, 79) : sf::Color(124, 84, 40), UI_TEXT);
            drawText(window, font,
                     ppFitTextToWidth(nodeLabel(*app.sys, a->location), font, 11, rw - 78.f),
                     rx + 34.f, ry + 2.f, 11, UI_TEXT);
            drawText(window, font, a->isFree ? "Free" : "Busy",
                     rx + rw - 34.f, ry + 2.f, 11, a->isFree ? sf::Color(122, 207, 165) : sf::Color(220, 172, 103));

            RowHit& hit = app.ambulanceHits[app.ambulanceHitCount++];
            hit.id = a->location;
            hit.x = rx;
            hit.y = ry;
            hit.w = rw;
            hit.h = rh;
        }
        idx++;
        shown++;
    }

    // Hospitals (right)
    const float hx = SIDEBAR_X + aw + 8.f;
    const float hy = RES_Y;
    const float hw = SIDEBAR_W - aw - 8.f;
    const float hh = RES_H;

    LinkedList<int> hIds;
    app.sys->getHospitalIds(hIds);
    clampScroll(app.hospitalScroll, hIds.size(), RESOURCE_VISIBLE);
    drawPanel(window, font, "Hospitals (" + intToText(hIds.size()) + ")", hx, hy, hw, hh);

    sb.hospUp.setEnabled(app.hospitalScroll > 0);
    sb.hospDown.setEnabled(app.hospitalScroll + RESOURCE_VISIBLE < hIds.size());
    if (hIds.size() > RESOURCE_VISIBLE) {
        sb.hospUp.draw(window);
        sb.hospDown.draw(window);
    }

    app.hospitalHitCount = 0;
    idx = 0;
    shown = 0;
    for (ListNode<int>* cur = hIds.getHead(); cur != nullptr; cur = cur->next) {
        if (idx < app.hospitalScroll) {
            idx++;
            continue;
        }
        if (shown >= RESOURCE_VISIBLE) break;
        const Hospital* h = app.sys->findHospital(cur->data);
        if (h != nullptr) {
            float rx = hx + 6.f;
            float ry = hy + 34.f + shown * 23.f;
            float rw = hw - 12.f;
            float rh = 20.f;
            bool isHovered = pointInRect(mx, my, rx, ry, rw, rh);
            drawInteractiveRow(window, rx, ry, rw, rh, false, isHovered,
                               h->hasFreeBed() ? sf::Color(191, 83, 91) : sf::Color(116, 68, 74));
            drawPill(window, font, "H" + intToText(h->id), rx + 2.f, ry + 2.f, 26.f, 16.f,
                     h->hasFreeBed() ? sf::Color(133, 58, 65) : sf::Color(82, 45, 50), UI_TEXT);
            drawText(window, font,
                     ppFitTextToWidth(hospitalFullName(h->id), font, 11, rw - 78.f),
                     rx + 32.f, ry + 2.f, 11, UI_TEXT);
            drawText(window, font, intToText(h->availableBeds) + "/" + intToText(h->totalBeds),
                     rx + rw - 34.f, ry + 2.f, 11,
                     h->hasFreeBed() ? UI_MUTED : sf::Color(220, 137, 141));

            RowHit& hit = app.hospitalHits[app.hospitalHitCount++];
            hit.id = h->location;
            hit.x = rx;
            hit.y = ry;
            hit.w = rw;
            hit.h = rh;
        }
        idx++;
        shown++;
    }
}

// ---------- Dialogs (forms, info, history, confirmations) ----------

enum DialogKind {
    DIALOG_NONE,
    DIALOG_ADD,
    DIALOG_EDIT,
    DIALOG_INFO,
    DIALOG_HISTORY,
    DIALOG_RECORDS,
    DIALOG_EXIT_CONFIRM
};

struct Dialog {
    DialogKind kind;
    string title;
    int fieldCount;
    string fieldLabels[MAX_FIELDS];
    string fieldHints[MAX_FIELDS];
    InputBox fields[MAX_FIELDS];
    Dropdown locationDropdown;
    Button sevLowBtn;
    Button sevMedBtn;
    Button sevHighBtn;
    int selectedSeverity;
    string autoCaseIdText;
    int lineCount;
    string lines[MAX_LINES];
    string error;
    Button actionA;
    Button actionB;
    Button cancelButton;
    Button clearSearchButton;
    bool hasA;
    bool hasB;
    int editCaseId;
    float x;
    float y;
    float w;
    float h;
    float errorY;

    Dialog()
        : kind(DIALOG_NONE), fieldCount(0), selectedSeverity(0), lineCount(0),
          hasA(false), hasB(false), editCaseId(NO_ID),
          x(350.f), y(105.f), w(580.f), h(220.f), errorY(0.f) {}

    bool isCaseForm() const {
        return kind == DIALOG_ADD || kind == DIALOG_EDIT;
    }
};

static void refreshSeverityButtons(Dialog& d) {
    bool lowSel = (d.selectedSeverity >= 1 && d.selectedSeverity <= 2);
    bool medSel = (d.selectedSeverity == 3);
    bool highSel = (d.selectedSeverity >= 4);

    d.sevLowBtn.setStyle(lowSel ? BTN_SUCCESS : BTN_NEUTRAL);
    d.sevLowBtn.setSelected(lowSel);
    d.sevMedBtn.setStyle(medSel ? BTN_WARNING : BTN_NEUTRAL);
    d.sevMedBtn.setSelected(medSel);
    d.sevHighBtn.setStyle(highSel ? BTN_DANGER : BTN_NEUTRAL);
    d.sevHighBtn.setSelected(highSel);
}

static void startDialog(Dialog& d, DialogKind kind, const string& title) {
    d.kind = kind;
    d.title = title;
    d.fieldCount = 0;
    d.selectedSeverity = 0;
    d.autoCaseIdText = "";
    d.locationDropdown.close();
    d.lineCount = 0;
    d.error = "";
    d.editCaseId = NO_ID;
    d.w = (kind == DIALOG_HISTORY) ? 660.f : (kind == DIALOG_RECORDS ? 1040.f : 560.f);
    if (kind == DIALOG_RECORDS && d.w > WINDOW_W - 40.f) {
        d.w = WINDOW_W - 40.f;
    }
    d.x = (WINDOW_W - d.w) / 2.f;
    d.h = (kind == DIALOG_RECORDS && WINDOW_H > 740.f) ? 700.f
          : (kind == DIALOG_RECORDS ? WINDOW_H - 40.f : 220.f);
    d.y = (kind == DIALOG_HISTORY) ? 115.f
          : (kind == DIALOG_RECORDS ? (WINDOW_H - d.h) / 2.f : 155.f);
    for (int i = 0; i < MAX_FIELDS; i++) {
        d.fields[i].clear();
        d.fieldHints[i] = "";
        d.fields[i].setPlaceholder("");
        d.fields[i].setFocused(false);
    }
}

static void addField(Dialog& d, const string& label, const string& initialValue,
                     const string& hint = "") {
    if (d.fieldCount < MAX_FIELDS) {
        d.fieldLabels[d.fieldCount] = label;
        d.fieldHints[d.fieldCount] = hint;
        d.fields[d.fieldCount].setText(initialValue);
        d.fields[d.fieldCount].setPlaceholder(hint);
        d.fieldCount++;
    }
}

static void addLine(Dialog& d, const string& text) {
    if (d.lineCount < MAX_LINES) {
        d.lines[d.lineCount] = text;
        d.lineCount++;
    }
}

static void finishDialog(Dialog& d, const sf::Font& font, const string& labelA, ButtonStyle styleA,
                         const string& labelB, ButtonStyle styleB, const string& cancelLabel) {
    if (d.kind == DIALOG_RECORDS) {
        d.fields[0].setup(font, d.x + 112.f, d.y + 52.f, d.w - 238.f, 34.f, 48,
                          "Search by case ID or patient name");
        d.fields[0].setFocused(false);
        d.clearSearchButton.setup("Clear", font, d.x + d.w - 108.f, d.y + 52.f,
                                  88.f, 34.f, BTN_NEUTRAL, 13);
        d.hasA = true;
        d.hasB = true;
        float buttonY = d.y + d.h - 48.f;
        d.actionA.setup(labelA, font, d.x + 20.f, buttonY, 96.f, 34.f, styleA, 13);
        d.actionB.setup(labelB, font, d.x + 126.f, buttonY, 96.f, 34.f, styleB, 13);
        d.cancelButton.setup(cancelLabel, font, d.x + d.w - 124.f, buttonY,
                             104.f, 34.f, BTN_NEUTRAL, 13);
        return;
    }

    float cursor;
    if (d.isCaseForm()) {
        int rowOffset = (d.kind == DIALOG_ADD) ? 1 : 0; // Add shows read-only Auto Case ID on row 0
        for (int i = 0; i < d.fieldCount; i++) {
            float ry = d.y + 54.f + (i + rowOffset) * 44.f;
            d.fields[i].setup(font, d.x + 205.f, ry, d.w - 225.f, 32.f, 30, d.fieldHints[i]);
            d.fields[i].setFocused(i == 0);
        }
        int totalRows = d.fieldCount + rowOffset + 2; // + Location dropdown + Severity buttons
        cursor = d.y + 54.f + totalRows * 44.f;
    } else if (d.fieldCount > 0) {
        for (int i = 0; i < d.fieldCount; i++) {
            d.fields[i].setup(font, d.x + 205.f, d.y + 54.f + i * 44.f, d.w - 225.f, 32.f, 30,
                              d.fieldHints[i]);
            d.fields[i].setFocused(i == 0);
        }
        cursor = d.y + 54.f + d.fieldCount * 44.f;
    } else if (d.kind == DIALOG_HISTORY) {
        cursor = d.y + 54.f + HISTORY_PAGE_SIZE * 27.f + 8.f;
    } else {
        // Generic info / confirmation dialog lines & fields
        cursor = d.y + 50.f + d.lineCount * 22.f;
    }
    d.errorY = cursor;
    float buttonY = cursor + 26.f;
    float right = d.x + d.w - 20.f;

    d.hasA = !labelA.empty();
    d.hasB = !labelB.empty();
    d.cancelButton.setup(cancelLabel, font, right - 104.f, buttonY, 104.f, 34.f, BTN_NEUTRAL, 14);
    float next = right - 104.f - 10.f;
    if (d.hasB) {
        float bw = (labelB.size() > 11) ? 136.f : 112.f;
        d.actionB.setup(labelB, font, next - bw, buttonY, bw, 34.f, styleB, 14);
        next -= (bw + 10.f);
    }
    if (d.hasA) {
        float aw = (labelA.size() > 11) ? 136.f : 112.f;
        d.actionA.setup(labelA, font, next - aw, buttonY, aw, 34.f, styleA, 14);
    }
    d.h = buttonY + 34.f + 16.f - d.y;
}

static void fillDetails(Dialog& d, const System& sys, const Emergency& e) {
    addLine(d, "Patient:        " + e.patientName);
    addLine(d, "Type:           " + e.emergencyType);
    addLine(d, "Location:       " + nodeLabel(sys, e.location));
    addLine(d, "Severity:       " + intToText(e.severity) + " / 5");
    addLine(d, "Status:         " + statusToString(e.status));
    addLine(d, "Arrival No.:    " + intToText(e.sequence));
    addLine(d, "Ambulance:      " + (e.ambulanceId == NO_ID ? string("none") : "A" + intToText(e.ambulanceId)));
    addLine(d, "Hospital:       " + (e.hospitalId == NO_ID ? string("none")
                                       : "H" + intToText(e.hospitalId) + " - " + hospitalFullName(e.hospitalId)));
    if (e.deliveredAt > 0) {
        addLine(d, "Hospital arrival: " + timestampToText(e.deliveredAt));
    }
    addLine(d, "Status history:");
    for (ListNode<StatusEntry>* entry = e.history.getHead(); entry != nullptr; entry = entry->next) {
        addLine(d, "   - " + statusToString(entry->data.status) + "  (event #" + intToText(entry->data.eventNumber) + ")");
    }
}

static void openDetailsDialog(Dialog& d, const sf::Font& font, const System& sys, const Emergency& e) {
    startDialog(d, DIALOG_INFO, "Case #" + intToText(e.id) + " Details");
    fillDetails(d, sys, e);
    finishDialog(d, font, "", BTN_NEUTRAL, "", BTN_NEUTRAL, "Close");
}

static void openHistoryDialog(Dialog& d, AppState& app, const sf::Font& font) {
    LinkedList<int> ids;
    app.sys->getDischargedIds(ids);
    int totalPages = (ids.size() + HISTORY_PAGE_SIZE - 1) / HISTORY_PAGE_SIZE;
    if (totalPages < 1) totalPages = 1;
    if (app.historyPage >= totalPages) app.historyPage = totalPages - 1;
    if (app.historyPage < 0) app.historyPage = 0;

    string title = "Discharged History (" + intToText(ids.size()) + " cases, page "
                        + intToText(app.historyPage + 1) + "/" + intToText(totalPages) + ")";
    startDialog(d, DIALOG_HISTORY, title);
    finishDialog(d, font, "Prev", BTN_NEUTRAL, "Next", BTN_NEUTRAL, "Close");
    d.actionA.setEnabled(app.historyPage > 0);
    d.actionB.setEnabled(app.historyPage + 1 < totalPages);
}

static char normalizeRecordSearchChar(char value) {
    if (value == '_') {
        return ' ';
    }
    if (value >= 'A' && value <= 'Z') {
        return static_cast<char>(value - 'A' + 'a');
    }
    return value;
}

static bool recordTextContains(const string& text, const string& query) {
    if (query.empty()) {
        return true;
    }
    if (query.size() > text.size()) {
        return false;
    }
    for (size_t start = 0; start + query.size() <= text.size(); start++) {
        bool matches = true;
        for (size_t i = 0; i < query.size(); i++) {
            if (normalizeRecordSearchChar(text[start + i]) != normalizeRecordSearchChar(query[i])) {
                matches = false;
                break;
            }
        }
        if (matches) {
            return true;
        }
    }
    return false;
}

static bool recordMatchesSearch(const Emergency& emergency, const string& rawQuery) {
    string query = trimText(rawQuery);
    if (!query.empty() && query[0] == '#') {
        query.erase(0, 1);
    }
    if (query.empty()) {
        return true;
    }
    int queryId = 0;
    if (parseWholeNumber(query, queryId)) {
        return emergency.id == queryId;
    }
    return recordTextContains(emergency.patientName, query);
}

static void appendRecordsForHospital(const System& sys, const LinkedList<int>& activeIds,
                                     const LinkedList<int>& dischargedIds, int hospitalId,
                                     const string& query, LinkedList<int>& recordIds) {
    for (ListNode<int>* cur = activeIds.getHead(); cur != nullptr; cur = cur->next) {
        const Emergency* emergency = sys.findEmergency(cur->data);
        if (emergency != nullptr && emergency->hospitalId == hospitalId
            && recordMatchesSearch(*emergency, query)) {
            recordIds.insertAtTail(emergency->id);
        }
    }

    for (ListNode<int>* cur = dischargedIds.getHead(); cur != nullptr; cur = cur->next) {
        const Emergency* emergency = sys.findEmergency(cur->data);
        if (emergency != nullptr && emergency->hospitalId == hospitalId
            && recordMatchesSearch(*emergency, query)) {
            recordIds.insertAtTail(emergency->id);
        }
    }
}

static void collectPatientRecordIds(const System& sys, const string& query, LinkedList<int>& recordIds) {
    recordIds.clear();
    LinkedList<int> hospitalIds;
    LinkedList<int> activeIds;
    LinkedList<int> dischargedIds;
    sys.getHospitalIds(hospitalIds);
    sys.getActiveCaseIds(activeIds);
    sys.getDischargedIds(dischargedIds);
    for (ListNode<int>* cur = hospitalIds.getHead(); cur != nullptr; cur = cur->next) {
        appendRecordsForHospital(sys, activeIds, dischargedIds, cur->data, query, recordIds);
    }
    appendRecordsForHospital(sys, activeIds, dischargedIds, NO_ID, query, recordIds);
}

static void openRecordsDialog(Dialog& d, AppState& app, const sf::Font& font) {
    startDialog(d, DIALOG_RECORDS, "Patient Records");
    app.recordsPage = 0;
    addField(d, "Search", "", "Case ID or patient name");
    finishDialog(d, font, "Previous", BTN_NEUTRAL, "Next", BTN_NEUTRAL, "Close");

    LinkedList<int> recordIds;
    collectPatientRecordIds(*app.sys, "", recordIds);
    int totalPages = (recordIds.size() + RECORDS_PAGE_SIZE - 1) / RECORDS_PAGE_SIZE;
    if (totalPages < 1) totalPages = 1;
    d.actionA.setEnabled(false);
    d.actionB.setEnabled(totalPages > 1);
}

static void drawDialog(sf::RenderWindow& window, const sf::Font& font, Dialog& d, AppState& app,
                       float mx, float my) {
    LinkedList<int> recordIds;
    if (d.kind == DIALOG_RECORDS) {
        collectPatientRecordIds(*app.sys, d.fields[0].getText(), recordIds);
        int totalPages = (recordIds.size() + RECORDS_PAGE_SIZE - 1) / RECORDS_PAGE_SIZE;
        if (totalPages < 1) totalPages = 1;
        if (app.recordsPage >= totalPages) app.recordsPage = totalPages - 1;
        if (app.recordsPage < 0) app.recordsPage = 0;
        d.title = "Patient Records - " + intToText(recordIds.size()) + " cases - Page "
                  + intToText(app.recordsPage + 1) + "/" + intToText(totalPages);
        d.actionA.setEnabled(app.recordsPage > 0);
        d.actionB.setEnabled(app.recordsPage + 1 < totalPages);
    }

    // --- Dialog backdrop, card frame, and title bar ---
    sf::RectangleShape shade(sf::Vector2f(WINDOW_W, WINDOW_H));
    shade.setFillColor(sf::Color(0, 0, 0, 165));
    window.draw(shade);

    drawUiRoundedRect(window, d.x, d.y + 3.f, d.w, d.h, 12.f, sf::Color(0, 0, 0, 100));
    drawUiRoundedRect(window, d.x, d.y, d.w, d.h, 12.f,
                      sf::Color(20, 31, 45), sf::Color(78, 112, 151), 1.5f);
    drawUiRoundedRect(window, d.x + 1.f, d.y + 1.f, d.w - 2.f, 39.f, 10.f, sf::Color(29, 44, 62));
    sf::RectangleShape titleLower(sf::Vector2f(d.w - 2.f, 17.f));
    titleLower.setPosition(sf::Vector2f(d.x + 1.f, d.y + 22.f));
    titleLower.setFillColor(sf::Color(29, 44, 62));
    window.draw(titleLower);
    sf::RectangleShape titleRule(sf::Vector2f(d.w - 2.f, 1.f));
    titleRule.setPosition(sf::Vector2f(d.x + 1.f, d.y + 40.f));
    titleRule.setFillColor(sf::Color(46, 65, 87));
    window.draw(titleRule);

    drawText(window, font, d.title, d.x + 20.f, d.y + 9.f, 17, sf::Color(221, 234, 250));

    // --- Dialog body: render by dialog kind ---
    if (d.kind == DIALOG_HISTORY) {
        LinkedList<int> ids;
        app.sys->getDischargedIds(ids);
        app.historyHitCount = 0;
        if (ids.isEmpty()) {
            drawText(window, font, "No discharged cases in history yet.", d.x + 20.f, d.y + 62.f, 15,
                     sf::Color(165, 175, 195));
        } else {
        // Generic info / confirmation dialog lines & fields
            drawText(window, font, "Click any row to view its full details and status timeline.",
                     d.x + 20.f, d.y + 44.f, 12, sf::Color(150, 165, 190));
            int startIdx = app.historyPage * HISTORY_PAGE_SIZE;
            int idx = 0;
            int shown = 0;
            for (ListNode<int>* cur = ids.getHead(); cur != nullptr; cur = cur->next) {
                if (idx < startIdx) {
                    idx++;
                    continue;
                }
                if (shown >= HISTORY_PAGE_SIZE) break;
                const Emergency* e = app.sys->findEmergency(cur->data);
                if (e != nullptr) {
                    float rx = d.x + 16.f;
                    float ry = d.y + 64.f + shown * 26.f;
                    float rw = d.w - 32.f;
                    float rh = 23.f;
                    bool hovered = pointInRect(mx, my, rx, ry, rw, rh);

                    drawInteractiveRow(window, rx, ry, rw, rh, false, hovered, severityColor(e->severity));

                    drawText(window, font, "#" + intToText(e->id), rx + 8.f, ry + 3.f, 13, sf::Color::White);
                    drawText(window, font, fitText(e->patientName, 14), rx + 70.f, ry + 3.f, 13,
                             sf::Color(230, 235, 245));
                    drawText(window, font, fitText(e->emergencyType, 16), rx + 195.f, ry + 3.f, 13,
                             sf::Color(190, 200, 220));
                    drawPill(window, font, "S" + intToText(e->severity), rx + 350.f, ry + 2.f, 28.f, 18.f,
                             severityColor(e->severity), sf::Color(18, 22, 30));
                    drawText(window, font, "A" + intToText(e->ambulanceId) + " -> H" + intToText(e->hospitalId),
                             rx + 394.f, ry + 3.f, 13, sf::Color(170, 210, 235));
                    drawText(window, font, "View >", rx + rw - 54.f, ry + 3.f, 12,
                             hovered ? sf::Color(135, 200, 255) : sf::Color(130, 145, 170));

                    RowHit& hit = app.historyHits[app.historyHitCount++];
                    hit.id = e->id;
                    hit.x = rx;
                    hit.y = ry;
                    hit.w = rw;
                    hit.h = rh;
                }
                idx++;
                shown++;
            }
        }
    } else if (d.kind == DIALOG_RECORDS) {
        // Patient Records table: search bar, hospital-grouped rows, inline Discharge button
        app.recordsHitCount = 0;
        app.recordsDischargeHitCount = 0;
        drawText(window, font, "Search by case ID or patient name", d.x + 20.f, d.y + 61.f, 12, UI_MUTED);
        d.fields[0].draw(window);
        d.clearSearchButton.draw(window);
        drawText(window, font, "Grouped by hospital. Click a row for full details; delivered patients can be discharged here.",
                 d.x + 20.f, d.y + 94.f, 12, UI_MUTED);

        const float rowX = d.x + 18.f;
        const float rowW = d.w - 36.f;
        const float headerY = d.y + 115.f;
        const float rowStartY = headerY + 27.f;
        const float rowStep = 29.f;
        drawUiRoundedRect(window, rowX, headerY, rowW, 23.f, 6.f,
                          sf::Color(27, 42, 59), sf::Color(42, 60, 80), 1.f);
        drawText(window, font, "CASE", rowX + 10.f, headerY + 5.f, 10, UI_MUTED);
        drawText(window, font, "PATIENT", rowX + 78.f, headerY + 5.f, 10, UI_MUTED);
        drawText(window, font, "EMERGENCY", rowX + 265.f, headerY + 5.f, 10, UI_MUTED);
        drawText(window, font, "HOSPITAL", rowX + 445.f, headerY + 5.f, 10, UI_MUTED);
        drawText(window, font, "STATUS", rowX + 690.f, headerY + 5.f, 10, UI_MUTED);
        drawText(window, font, "SEV", rowX + 805.f, headerY + 5.f, 10, UI_MUTED);

        int startIndex = app.recordsPage * RECORDS_PAGE_SIZE;
        int rowIndex = 0;
        int shown = 0;
        for (ListNode<int>* cur = recordIds.getHead(); cur != nullptr; cur = cur->next, rowIndex++) {
            if (rowIndex < startIndex) {
                continue;
            }
            if (shown >= RECORDS_PAGE_SIZE) {
                break;
            }
            const Emergency* emergency = app.sys->findEmergency(cur->data);
            if (emergency == nullptr) {
                continue;
            }

            float rowY = rowStartY + shown * rowStep;
            float rowH = 26.f;
            bool hovered = pointInRect(mx, my, rowX, rowY, rowW, rowH);
            drawInteractiveRow(window, rowX, rowY, rowW, rowH, false, hovered,
                               severityColor(emergency->severity));
            drawText(window, font, "#" + intToText(emergency->id), rowX + 10.f, rowY + 5.f, 12, UI_TEXT);
            drawText(window, font, fitText(prettyName(emergency->patientName), 22),
                     rowX + 78.f, rowY + 5.f, 12, UI_TEXT);
            drawText(window, font, fitText(prettyName(emergency->emergencyType), 20),
                     rowX + 265.f, rowY + 5.f, 12, UI_MUTED);
            string hospitalName = emergency->hospitalId == NO_ID
                                  ? "Awaiting assignment"
                                  : ("H" + intToText(emergency->hospitalId) + " "
                                     + hospitalFullName(emergency->hospitalId));
            drawText(window, font, fitText(hospitalName, 28), rowX + 445.f, rowY + 5.f, 11, UI_TEXT);

            sf::Color statusFill = emergency->status == WAITING ? sf::Color(78, 82, 55)
                                   : (emergency->status == DISPATCHED ? sf::Color(105, 75, 43)
                                      : (emergency->status == DELIVERED ? sf::Color(41, 96, 87)
                                         : sf::Color(48, 80, 68)));
            sf::Color statusText = emergency->status == WAITING ? sf::Color(211, 207, 142)
                                   : (emergency->status == DISPATCHED ? sf::Color(232, 183, 113)
                                      : (emergency->status == DELIVERED ? sf::Color(138, 206, 186)
                                         : sf::Color(151, 204, 169)));
            drawPill(window, font, statusToString(emergency->status), rowX + 690.f,
                     rowY + 4.f, 91.f, 18.f, statusFill, statusText);
            drawPill(window, font, "S" + intToText(emergency->severity), rowX + 805.f,
                     rowY + 4.f, 30.f, 18.f, severityColor(emergency->severity), sf::Color(19, 28, 38));

            RowHit& rowHit = app.recordsHits[app.recordsHitCount++];
            rowHit.id = emergency->id;
            rowHit.x = rowX;
            rowHit.y = rowY;
            rowHit.w = rowW;
            rowHit.h = rowH;

            if (emergency->status == DELIVERED) {
                const float actionW = 82.f;
                float actionX = rowX + rowW - actionW - 8.f;
                float actionY = rowY + 3.f;
                bool actionHovered = pointInRect(mx, my, actionX, actionY, actionW, 20.f);
                drawInlineAction(window, font, "Discharge", actionX, actionY,
                                 actionW, 20.f, actionHovered);
                RowHit& actionHit = app.recordsDischargeHits[app.recordsDischargeHitCount++];
                actionHit.id = emergency->id;
                actionHit.x = actionX;
                actionHit.y = actionY;
                actionHit.w = actionW;
                actionHit.h = 20.f;
            }
            shown++;
        }

        if (recordIds.isEmpty()) {
            drawText(window, font, "No patient records match this search.",
                     rowX + 12.f, rowStartY + 9.f, 14, UI_MUTED);
        }
        drawText(window, font, "Records remain listed after discharge; arrival time and status history are available in details.",
                 d.x + 20.f, d.y + d.h - 78.f, 11, UI_MUTED);
    } else if (d.isCaseForm()) {
        // Add / Edit Case form: ID preview, text fields, location dropdown, severity pills
        int row = 0;
        float inputX = d.x + 205.f;
        float inputW = d.w - 225.f;

        if (d.kind == DIALOG_ADD) {
            float ry = d.y + 54.f + row * 44.f;
            drawText(window, font, "Case ID", d.x + 20.f, ry + 6.f, 14, sf::Color(215, 222, 235));
            drawUiRoundedRect(window, inputX, ry, inputW, 32.f, 8.f,
                              sf::Color(15, 25, 38), sf::Color(58, 76, 98), 1.f);
            drawText(window, font, d.autoCaseIdText, inputX + 10.f, ry + 6.f, 14,
                     sf::Color(148, 193, 231));
            row++;
        }

        for (int i = 0; i < d.fieldCount; i++) {
            float ry = d.y + 54.f + row * 44.f;
            drawText(window, font, d.fieldLabels[i], d.x + 20.f, ry + 6.f, 14, sf::Color(215, 222, 235));
            d.fields[i].draw(window);
            row++;
        }

        float locY = d.y + 54.f + row * 44.f;
        drawText(window, font, "Location", d.x + 20.f, locY + 6.f, 14, sf::Color(215, 222, 235));
        d.locationDropdown.drawBase(window);
        row++;

        float sevY = d.y + 54.f + row * 44.f;
        drawText(window, font, "Severity", d.x + 20.f, sevY + 6.f, 14, sf::Color(215, 222, 235));
        d.sevLowBtn.draw(window);
        d.sevMedBtn.draw(window);
        d.sevHighBtn.draw(window);
    } else {
        // Generic info / confirmation dialog lines & fields
        for (int i = 0; i < d.fieldCount; i++) {
            drawText(window, font, d.fieldLabels[i], d.x + 20.f, d.y + 60.f + i * 44.f, 14,
                     sf::Color(215, 222, 235));
            d.fields[i].draw(window);
        }
        for (int i = 0; i < d.lineCount; i++) {
            drawText(window, font, d.lines[i], d.x + 20.f, d.y + 52.f + i * 22.f, 14,
                     sf::Color(228, 232, 242));
        }
    }

    // --- Dialog footer: validation error, action buttons, and open dropdown overlay ---
    if (!d.error.empty()) {
        drawText(window, font, d.error, d.x + 20.f, d.errorY + 2.f, 13, sf::Color(255, 118, 118));
    }
    if (d.hasA) {
        d.actionA.draw(window);
    }
    if (d.hasB) {
        d.actionB.draw(window);
    }
    d.cancelButton.draw(window);

    if (d.isCaseForm()) {
        d.locationDropdown.drawList(window);
    }
}

static bool submitDialog(Dialog& d, int which, AppState& app, const sf::Font& font, InputBox& caseIdBox) {
    string message;

    if (d.kind == DIALOG_ADD) {
        int node = d.locationDropdown.getSelectedIndex();
        if (node < 0) {
            d.error = "Please choose a location from the dropdown.";
            return false;
        }
        if (d.selectedSeverity < 1 || d.selectedSeverity > 5) {
            d.error = "Please select a severity (Low, Medium, or High).";
            return false;
        }
        int assignedId = 0;
        bool ok = app.sys->addAutoEmergency(trimText(d.fields[0].getText()), trimText(d.fields[1].getText()),
                                            node, d.selectedSeverity, assignedId, message);
        if (!ok) {
            d.error = message;
            return false;
        }
        app.dirty = true;
        selectCase(app, caseIdBox, assignedId);
        if (app.hasRoute) {
            setStatus(app, STATUS_OK, message + " Showing recommended route for priority case #"
                      + intToText(app.route.caseId) + ".");
        } else {
        // Generic info / confirmation dialog lines & fields
            string routeMessage;
            DispatchInfo unavailable;
            app.sys->getRecommendedDispatch(unavailable, routeMessage);
            setStatus(app, STATUS_WARN, message + " Route unavailable: " + routeMessage);
        }
        return true;
    }

    if (d.kind == DIALOG_EDIT) {
        int node = d.locationDropdown.getSelectedIndex();
        if (node < 0) {
            d.error = "Please choose a location from the dropdown.";
            return false;
        }
        if (d.selectedSeverity < 1 || d.selectedSeverity > 5) {
            d.error = "Please select a severity (Low, Medium, or High).";
            return false;
        }
        bool ok = app.sys->editWaitingCase(d.editCaseId, trimText(d.fields[0].getText()),
                                           trimText(d.fields[1].getText()), node, d.selectedSeverity, message);
        if (!ok) {
            d.error = message;
            return false;
        }
        app.dirty = true;
        syncRouteForSelectedCase(app);
        setStatus(app, STATUS_OK, message);
        return true;
    }

    if (d.kind == DIALOG_RECORDS) {
        LinkedList<int> recordIds;
        collectPatientRecordIds(*app.sys, d.fields[0].getText(), recordIds);
        int totalPages = (recordIds.size() + RECORDS_PAGE_SIZE - 1) / RECORDS_PAGE_SIZE;
        if (totalPages < 1) totalPages = 1;
        if (which == 0 && app.recordsPage > 0) {
            app.recordsPage--;
        } else if (which == 1 && app.recordsPage + 1 < totalPages) {
            app.recordsPage++;
        }
        return false;
    }

    // --- Dialog body: render by dialog kind ---
    if (d.kind == DIALOG_HISTORY) {
        if (which == 0 && app.historyPage > 0) {
            app.historyPage--;
        } else if (which == 1) {
            app.historyPage++;
        }
        openHistoryDialog(d, app, font);
        return false; // keep history dialog open on page change
    }

    if (d.kind == DIALOG_EXIT_CONFIRM) {
        if (which == 0) {
            _mkdir(app.folder.c_str());
            if (!saveSystem(*app.sys, app.folder, message)) {
                d.error = message;
                return false;
            }
            app.dirty = false;
        }
        app.shouldClose = true;
        return true;
    }

    return true;
}

static void handleDialogEvent(const sf::Event& event, Dialog& d, AppState& app, const sf::Font& font,
                              InputBox& caseIdBox) {
    // --- Keyboard shortcuts: Esc closes, Enter submits, Tab cycles fields ---
#if SFML_VERSION_MAJOR >= 3
    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->code == PP_KEYBOARD_ESCAPE) {
            if (d.isCaseForm() && d.locationDropdown.isOpen()) d.locationDropdown.close();
            else d.kind = DIALOG_NONE;
        } else if (key->code == PP_KEYBOARD_RETURN) {
            if (d.isCaseForm() && d.locationDropdown.isOpen()) d.locationDropdown.close();
            else if (!d.hasA) d.kind = DIALOG_NONE;
            else if (!d.hasB) {
                if (submitDialog(d, 0, app, font, caseIdBox)) d.kind = DIALOG_NONE;
            }
        } else if (key->code == PP_KEYBOARD_TAB && d.fieldCount > 0) {
            int current = 0;
            for (int i = 0; i < d.fieldCount; i++) if (d.fields[i].isFocused()) current = i;
            int step = key->shift ? (d.fieldCount - 1) : 1;
            int next = (current + step) % d.fieldCount;
            for (int i = 0; i < d.fieldCount; i++) d.fields[i].setFocused(i == next);
        }
        return;
    }
#else
    if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == PP_KEYBOARD_ESCAPE) {
            if (d.isCaseForm() && d.locationDropdown.isOpen()) {
                d.locationDropdown.close();
            } else {
        // Generic info / confirmation dialog lines & fields
                d.kind = DIALOG_NONE;
            }
        } else if (event.key.code == PP_KEYBOARD_RETURN) {
            if (d.isCaseForm() && d.locationDropdown.isOpen()) {
                d.locationDropdown.close();
            } else if (!d.hasA) {
                d.kind = DIALOG_NONE;
            } else if (!d.hasB) {
                if (submitDialog(d, 0, app, font, caseIdBox)) {
                    d.kind = DIALOG_NONE;
                }
            }
        } else if (event.key.code == PP_KEYBOARD_TAB && d.fieldCount > 0) {
            int current = 0;
            for (int i = 0; i < d.fieldCount; i++) {
                if (d.fields[i].isFocused()) {
                    current = i;
                }
            }
            int step = event.key.shift ? (d.fieldCount - 1) : 1;
            int next = (current + step) % d.fieldCount;
            for (int i = 0; i < d.fieldCount; i++) {
                d.fields[i].setFocused(i == next);
            }
        }
        return;
    }
#endif

    // --- Location dropdown interaction (consumes clicks/wheel while open) ---
    if (d.isCaseForm() && d.locationDropdown.handleEvent(event)) {
        for (int i = 0; i < d.fieldCount; i++) {
            d.fields[i].setFocused(false);
        }
        return;
    }

    // --- Mouse wheel pagination (Records & History dialogs) ---
#if SFML_VERSION_MAJOR >= 3
    if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>()) {
        if (d.kind == DIALOG_RECORDS) {
            LinkedList<int> recordIds;
            collectPatientRecordIds(*app.sys, d.fields[0].getText(), recordIds);
            int totalPages = (recordIds.size() + RECORDS_PAGE_SIZE - 1) / RECORDS_PAGE_SIZE;
            if (totalPages < 1) totalPages = 1;
            if (wheel->delta < 0 && app.recordsPage + 1 < totalPages) app.recordsPage++;
            else if (wheel->delta > 0 && app.recordsPage > 0) app.recordsPage--;
            return;
        }
        // --- Dialog body: render by dialog kind ---
    if (d.kind == DIALOG_HISTORY) {
            if (wheel->delta < 0) {
                if (d.actionB.isEnabled()) submitDialog(d, 1, app, font, caseIdBox);
            } else if (wheel->delta > 0) {
                if (d.actionA.isEnabled()) submitDialog(d, 0, app, font, caseIdBox);
            }
            return;
        }
    }
#else
    if (event.type == sf::Event::MouseWheelScrolled && d.kind == DIALOG_RECORDS) {
        LinkedList<int> recordIds;
        collectPatientRecordIds(*app.sys, d.fields[0].getText(), recordIds);
        int totalPages = (recordIds.size() + RECORDS_PAGE_SIZE - 1) / RECORDS_PAGE_SIZE;
        if (totalPages < 1) totalPages = 1;
        if (event.mouseWheelScroll.delta < 0 && app.recordsPage + 1 < totalPages) {
            app.recordsPage++;
        } else if (event.mouseWheelScroll.delta > 0 && app.recordsPage > 0) {
            app.recordsPage--;
        }
        return;
    }
#endif

#if SFML_VERSION_MAJOR < 3
    if (event.type == sf::Event::MouseWheelScrolled && d.kind == DIALOG_HISTORY) {
        if (event.mouseWheelScroll.delta < 0) {
            if (d.actionB.isEnabled()) {
                submitDialog(d, 1, app, font, caseIdBox);
            }
        } else if (event.mouseWheelScroll.delta > 0) {
            if (d.actionA.isEnabled()) {
                submitDialog(d, 0, app, font, caseIdBox);
            }
        }
        return;
    }
#endif

    // --- Text field typing & live search reset ---
    string previousRecordsSearch = d.kind == DIALOG_RECORDS ? d.fields[0].getText() : "";
    for (int i = 0; i < d.fieldCount; i++) {
        d.fields[i].handleEvent(event);
    }
    if (d.kind == DIALOG_RECORDS && previousRecordsSearch != d.fields[0].getText()) {
        app.recordsPage = 0;
    }

    // --- Mouse clicks: severity pills, footer buttons, and clickable table rows ---
#if SFML_VERSION_MAJOR >= 3
    if (const auto* mouse = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (mouse->button != PP_MOUSE_LEFT) return;
        float mx = static_cast<float>(mouse->position.x);
        float my = static_cast<float>(mouse->position.y);
#else
    if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == PP_MOUSE_LEFT) {
        float mx = static_cast<float>(event.mouseButton.x);
        float my = static_cast<float>(event.mouseButton.y);
#endif
        if (d.isCaseForm()) {
            if (d.sevLowBtn.contains(mx, my)) {
                d.selectedSeverity = 1;
                refreshSeverityButtons(d);
                return;
            }
            if (d.sevMedBtn.contains(mx, my)) {
                d.selectedSeverity = 3;
                refreshSeverityButtons(d);
                return;
            }
            if (d.sevHighBtn.contains(mx, my)) {
                d.selectedSeverity = 5;
                refreshSeverityButtons(d);
                return;
            }
        }
        if (d.kind == DIALOG_RECORDS && d.clearSearchButton.contains(mx, my)) {
            d.fields[0].clear();
            app.recordsPage = 0;
            return;
        }
        if (d.cancelButton.contains(mx, my)) {
            d.kind = DIALOG_NONE;
            return;
        }
        if (d.hasA && d.actionA.contains(mx, my)) {
            if (submitDialog(d, 0, app, font, caseIdBox)) {
                d.kind = DIALOG_NONE;
            }
            return;
        }
        if (d.hasB && d.actionB.contains(mx, my)) {
            if (submitDialog(d, 1, app, font, caseIdBox)) {
                d.kind = DIALOG_NONE;
            }
            return;
        }
        if (d.kind == DIALOG_RECORDS) {
            for (int i = 0; i < app.recordsDischargeHitCount; i++) {
                const RowHit& hit = app.recordsDischargeHits[i];
                if (pointInRect(mx, my, hit.x, hit.y, hit.w, hit.h)) {
                    string message;
                    if (app.sys->dischargePatient(hit.id, message)) {
                        app.dirty = true;
                        if (app.selectedCaseId == hit.id) {
                            syncRouteForSelectedCase(app);
                        }
                        setStatus(app, STATUS_OK, message + " Record retained in Patient Records.");
                    } else {
        // Generic info / confirmation dialog lines & fields
                        setStatus(app, STATUS_ERR, message);
                    }
                    return;
                }
            }
            for (int i = 0; i < app.recordsHitCount; i++) {
                const RowHit& hit = app.recordsHits[i];
                if (pointInRect(mx, my, hit.x, hit.y, hit.w, hit.h)) {
                    const Emergency* emergency = app.sys->findEmergency(hit.id);
                    if (emergency != nullptr) {
                        selectCase(app, caseIdBox, emergency->id);
                        openDetailsDialog(d, font, *app.sys, *emergency);
                    }
                    return;
                }
            }
        } else if (d.kind == DIALOG_HISTORY) {
            for (int i = 0; i < app.historyHitCount; i++) {
                const RowHit& hit = app.historyHits[i];
                if (pointInRect(mx, my, hit.x, hit.y, hit.w, hit.h)) {
                    const Emergency* e = app.sys->findEmergency(hit.id);
                    if (e != nullptr) {
                        selectCase(app, caseIdBox, e->id);
                        openDetailsDialog(d, font, *app.sys, *e);
                    }
                    return;
                }
            }
        }
    }
}

// ---------- Action triggers ----------

static void setupCaseFormControls(Dialog& dialog, const System& sys, const sf::Font& font,
                                  int locRow, int sevRow, int defaultNode, int initialSeverity) {
    const Graph& graph = sys.getGraph();
    int nodeTotal = graph.getNodeCount();
    string names[128];
    int count = (nodeTotal > 128) ? 128 : nodeTotal;
    for (int i = 0; i < count; i++) {
        names[i] = prettyName(graph.getNodeInfo(i).name);
    }
    int defaultIdx = (defaultNode >= 0 && defaultNode < count) ? defaultNode : 0;

    float inputX = dialog.x + 205.f;
    float inputW = dialog.w - 225.f;
    dialog.locationDropdown.setup(font, inputX, dialog.y + 54.f + locRow * 44.f, inputW, 32.f, 6);
    dialog.locationDropdown.setItems(names, count, defaultIdx);

    float sevY = dialog.y + 54.f + sevRow * 44.f;
    float gap = 8.f;
    float btnW = (inputW - 2.f * gap) / 3.f;
    dialog.sevLowBtn.setup("Low", font, inputX, sevY, btnW, 32.f, BTN_NEUTRAL, 14);
    dialog.sevMedBtn.setup("Medium", font, inputX + btnW + gap, sevY, btnW, 32.f, BTN_NEUTRAL, 14);
    dialog.sevHighBtn.setup("High", font, inputX + 2.f * (btnW + gap), sevY, btnW, 32.f, BTN_NEUTRAL, 14);
    dialog.selectedSeverity = initialSeverity;
    refreshSeverityButtons(dialog);
}

static void openAddDialog(Dialog& dialog, const AppState& app, const sf::Font& font) {
    startDialog(dialog, DIALOG_ADD, "Add Emergency Case");
    dialog.autoCaseIdText = "#" + intToText(app.sys->getNextAutoCaseId());
    addField(dialog, "Patient name", "", "One word (use _ for spaces)");
    addField(dialog, "Emergency type", "", "One word (e.g. Heart_attack)");
    finishDialog(dialog, font, "Add Case", BTN_SUCCESS, "", BTN_NEUTRAL, "Cancel");
    setupCaseFormControls(dialog, *app.sys, font, 3, 4, app.selectedNode, 0);
}

static void openEditDialogForSelected(Dialog& dialog, AppState& app, const sf::Font& font) {
    const Emergency* e = (app.selectedCaseId != NO_ID) ? app.sys->findEmergency(app.selectedCaseId) : nullptr;
    if (e == nullptr) {
        setStatus(app, STATUS_ERR, "Select a waiting case first.");
        return;
    }
    if (e->status != WAITING) {
        setStatus(app, STATUS_ERR, "Case #" + intToText(e->id) + " is " + statusToString(e->status)
                  + ", so it can no longer be edited.");
        return;
    }
    startDialog(dialog, DIALOG_EDIT, "Edit Waiting Case #" + intToText(e->id));
    dialog.editCaseId = e->id;
    addField(dialog, "Patient name", e->patientName, "One word");
    addField(dialog, "Emergency type", e->emergencyType, "One word");
    finishDialog(dialog, font, "Save Changes", BTN_PRIMARY, "", BTN_NEUTRAL, "Cancel");
    setupCaseFormControls(dialog, *app.sys, font, 2, 3, e->location, e->severity);
}

static void searchFromBox(AppState& app, Dialog& dialog, const sf::Font& font, const InputBox& caseIdBox) {
    int id = 0;
    if (!parseWholeNumber(trimText(caseIdBox.getText()), id)) {
        setStatus(app, STATUS_ERR, "Type a whole-number Case ID in the search box first.");
        return;
    }
    const Emergency* e = app.sys->findEmergency(id);
    if (e == nullptr) {
        setStatus(app, STATUS_ERR, "No case with ID " + intToText(id) + " exists.");
        return;
    }
    app.selectedCaseId = id;
    syncRouteForSelectedCase(app);
    openDetailsDialog(dialog, font, *app.sys, *e);
}

// ---------- Front Page: welcome screen, hero metrics, and session loading ----------

struct FrontButton {
    float x, y, w, h;
    string text;
    bool primary;
    bool hovered;
    bool pressed;
    bool enabled;

    FrontButton() : x(0.f), y(0.f), w(0.f), h(0.f), primary(false), hovered(false),
                    pressed(false), enabled(true) {}

    void setup(const string& label, float bx, float by, float bw, float bh, bool isPrimary, bool isEnabled = true) {
        text = label;
        x = bx;
        y = by;
        w = bw;
        h = bh;
        primary = isPrimary;
        hovered = false;
        pressed = false;
        enabled = isEnabled;
    }

    void setEnabled(bool isEnabled) {
        enabled = isEnabled;
        if (!enabled) {
            hovered = false;
            pressed = false;
        }
    }

    void setPrimary(bool isPrimary) {
        primary = isPrimary;
    }

    bool isEnabled() const { return enabled; }

    bool contains(float mx, float my) const {
        return enabled && pointInRect(mx, my, x, y, w, h);
    }

    void updateHover(float mx, float my) {
        hovered = enabled && contains(mx, my);
        pressed = hovered && sf::Mouse::isButtonPressed(PP_MOUSE_LEFT);
    }

    void draw(sf::RenderWindow& window, const sf::Font& font) const {
        sf::Color fill = !enabled ? sf::Color(30, 39, 51)
                         : (primary ? (pressed ? sf::Color(35, 78, 131)
                                               : (hovered ? sf::Color(62, 125, 194) : sf::Color(49, 101, 165)))
                                    : (pressed ? sf::Color(29, 42, 59)
                                               : (hovered ? sf::Color(50, 67, 87) : sf::Color(38, 52, 69))));
        sf::Color outline = !enabled ? sf::Color(52, 65, 81)
                             : (primary ? sf::Color(81, 137, 199)
                                        : sf::Color(65, 83, 104));
        if (enabled) {
            drawUiRoundedRect(window, x, y + 3.f, w, h, 10.f, sf::Color(0, 0, 0, 55));
        }
        drawUiRoundedRect(window, x, y + (pressed ? 1.f : 0.f), w, h, 10.f, fill, outline, 1.f);

        unsigned fontSize = primary ? 15 : 14;
        sf::Color textCol = !enabled
                            ? sf::Color(125, 138, 154)
                            : (primary ? UI_TEXT : sf::Color(209, 221, 237));
        drawCentered(window, font, text, x + w * 0.5f, y + h * 0.5f - 1.f, fontSize, textCol);
    }
};

static bool hasSavedSession(const string& saveFolder) {
    ifstream f((saveFolder + "/cases.txt").c_str());
    return f.good();
}

static void drawFrontPage(sf::RenderWindow& window, const sf::Font& font, const AppState& app,
                          bool hasSaved, bool hasFrontImage, const sf::Sprite& frontSprite,
                          const FrontButton& continueBtn, const FrontButton& newBtn, const FrontButton& exitBtn) {
    window.clear(UI_BACKGROUND);
    if (hasFrontImage) {
        window.draw(frontSprite);
    }

    sf::RectangleShape leftShade(sf::Vector2f(WINDOW_W * 0.56f, WINDOW_H));
    leftShade.setPosition(sf::Vector2f(0.f, 0.f));
    leftShade.setFillColor(sf::Color(8, 18, 31, hasFrontImage ? 205 : 255));
    window.draw(leftShade);

    // --- Brand logo & status pill ---
    const float contentX = WINDOW_W * 0.065f;
    const float contentW = WINDOW_W * 0.405f;
    const float topY = WINDOW_H * 0.105f;
    const float markSize = 50.f;
    drawUiRoundedRect(window, contentX, topY, markSize, markSize, 11.f,
                      sf::Color(41, 86, 137), sf::Color(87, 144, 204), 1.f);
    drawUiRoundedRect(window, contentX + 22.f, topY + 10.f, 6.f, 30.f, 2.f, UI_TEXT);
    drawUiRoundedRect(window, contentX + 10.f, topY + 22.f, 30.f, 6.f, 2.f, UI_TEXT);
    drawText(window, font, "PulsePath", contentX + 66.f, topY - 1.f, 32, UI_TEXT);
    drawText(window, font, "AMBULANCE DISPATCH SYSTEM", contentX + 68.f, topY + 34.f, 12,
             sf::Color(144, 171, 201));

    float statusY = topY + 72.f;
    drawPill(window, font, hasSaved ? "SAVED SESSION AVAILABLE" : "SYSTEM READY",
             contentX, statusY, hasSaved ? 194.f : 132.f, 25.f,
             sf::Color(25, 50, 70), sf::Color(142, 194, 227));
    sf::CircleShape liveDot(3.5f);
    liveDot.setPosition(sf::Vector2f(contentX + (hasSaved ? 178.f : 116.f), statusY + 9.f));
    liveDot.setFillColor(sf::Color(94, 194, 151));
    window.draw(liveDot);

    // --- Hero headline & live network metric cards ---
    drawText(window, font, "Every call deserves", contentX, WINDOW_H * 0.265f, 38, UI_TEXT);
    drawText(window, font, "a faster response.", contentX, WINDOW_H * 0.325f, 38,
             sf::Color(119, 177, 231));
    drawText(window, font, "Coordinate ambulances, prioritize emergencies, and route",
             contentX + 1.f, WINDOW_H * 0.405f, 15, sf::Color(177, 192, 210));
    drawText(window, font, "patients to the nearest suitable hospital.",
             contentX + 1.f, WINDOW_H * 0.435f, 15, sf::Color(177, 192, 210));

    const float metricY = WINDOW_H * 0.505f;
    const float metricGap = 10.f;
    const float metricW = (contentW - metricGap * 2.f) / 3.f;
    const float metricH = 66.f;
    const int metricValues[3] = {
        app.sys->getGraph().getNodeCount(),
        app.sys->getAmbulanceCount(),
        app.sys->getHospitalCount()
    };
    const string metricLabels[3] = {"LOCATIONS", "AMBULANCES", "HOSPITALS"};
    for (int i = 0; i < 3; i++) {
        float mx = contentX + i * (metricW + metricGap);
        drawUiRoundedRect(window, mx, metricY, metricW, metricH, 9.f,
                          sf::Color(18, 30, 44), sf::Color(39, 57, 77), 1.f);
        drawText(window, font, intToText(metricValues[i]), mx + 13.f, metricY + 8.f, 21, UI_TEXT);
        drawText(window, font, metricLabels[i], mx + 13.f, metricY + 39.f, 10, UI_MUTED);
    }

    // --- Front page action buttons & keyboard hints ---
    float buttonY = WINDOW_H * 0.625f;
    continueBtn.draw(window, font);
    newBtn.draw(window, font);
    exitBtn.draw(window, font);
    drawText(window, font, hasSaved
                 ? "Continue resumes your saved dispatch. Start New resets active cases."
                 : "Start a new dispatch session with the city response network.",
             contentX, buttonY + 115.f, 12, UI_MUTED);
    drawText(window, font, string("Enter: ") + (hasSaved ? "continue dispatch" : "enter dashboard")
                 + "     Esc: exit",
             contentX, WINDOW_H * 0.86f, 12, sf::Color(119, 139, 162));

    // --- Fallback medical emblem when background image is absent ---
    if (!hasFrontImage) {
        sf::CircleShape emblem(72.f);
        emblem.setOrigin(sf::Vector2f(72.f, 72.f));
        emblem.setPosition(sf::Vector2f(WINDOW_W * 0.78f, WINDOW_H * 0.42f));
        emblem.setFillColor(sf::Color(31, 57, 82));
        emblem.setOutlineThickness(1.5f);
        emblem.setOutlineColor(sf::Color(78, 121, 164));
        window.draw(emblem);
        drawUiRoundedRect(window, WINDOW_W * 0.78f - 9.f, WINDOW_H * 0.42f - 39.f,
                          18.f, 78.f, 6.f, sf::Color(213, 227, 243));
        drawUiRoundedRect(window, WINDOW_W * 0.78f - 39.f, WINDOW_H * 0.42f - 9.f,
                          78.f, 18.f, 6.f, sf::Color(213, 227, 243));
    }

    sf::RectangleShape footerLine(sf::Vector2f(WINDOW_W * 0.87f, 1.f));
    footerLine.setPosition(sf::Vector2f(contentX, WINDOW_H * 0.92f));
    footerLine.setFillColor(sf::Color(34, 49, 66));
    window.draw(footerLine);
}

static System* loadFreshWorld(const string& folder, string& outMsg) {
    System* fresh = new System();
    if (!loadCityMap(*fresh, folder + "/city_map.txt", outMsg)
        || !loadAmbulances(*fresh, folder + "/ambulances.txt", outMsg)
        || !loadHospitals(*fresh, folder + "/hospitals.txt", outMsg)) {
        delete fresh;
        return nullptr;
    }
    outMsg = "Started fresh: " + intToText(fresh->getGraph().getNodeCount()) + " locations, "
             + intToText(fresh->getAmbulanceCount()) + " ambulances, "
             + intToText(fresh->getHospitalCount()) + " hospitals, 0 cases.";
    return fresh;
}

static bool loadSessionFolder(AppState& app, InputBox& caseIdBox, const string& loadFrom,
                              const string& saveTo, bool freshWorldOnly, string& outMsg) {
    System* fresh = freshWorldOnly ? loadFreshWorld(loadFrom, outMsg) : loadSystem(loadFrom, outMsg);
    if (fresh == nullptr) {
        return false;
    }
    delete app.sys;
    app.sys = fresh;
    app.folder = saveTo;
    app.hasRoute = false;
    app.savedRoutes.clear();
    app.isDeparting = false;
    app.dirty = false;
    app.selectedNode = -1;
    app.waitingScroll = 0;
    app.progressScroll = 0;
    app.ambulanceScroll = 0;
    app.hospitalScroll = 0;
    selectCase(app, caseIdBox, NO_ID);
    return true;
}

// ---------- Main: asset loading, widget setup, event loop, and rendering ----------

int main(int argc, char* argv[]) {
    sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
#if SFML_VERSION_MAJOR >= 3
    updateLayoutMetrics(static_cast<float>(desktop.size.x), static_cast<float>(desktop.size.y));
#else
    updateLayoutMetrics(static_cast<float>(desktop.width), static_cast<float>(desktop.height));
#endif

    const string baseFolder = (argc > 1) ? string(argv[1]) : string("data_islamabad");
    const string saveFolder = (argc > 1) ? string(argv[1]) : string("data_saved");

    AppState app;
    app.folder = saveFolder;
    string initMessage;
    app.sys = loadFreshWorld(baseFolder, initMessage);
    if (app.sys == nullptr) {
        cout << "PulsePath could not start: " << initMessage << endl;
        return 1;
    }
    setStatus(app, STATUS_OK, initMessage);

    // --- Load font, front-page hero image, and open fullscreen window ---
    sf::Font font;
    if (!ppFontOpen(font, "assets/arial.ttf")) {
        cout << "Could not load assets/arial.ttf. Run from the PulsePath folder." << endl;
        delete app.sys;
        return 1;
    }

    sf::Texture frontTexture;
    sf::Sprite frontSprite(frontTexture);
    bool hasFrontImage = ppTextureLoad(frontTexture, "assets/front_ambulance.jpg");
    if (hasFrontImage) {
        frontTexture.setSmooth(true);
#if SFML_VERSION_MAJOR < 3
        frontSprite.setTexture(frontTexture);
#endif
        sf::Vector2u texSize = frontTexture.getSize();
        float targetAspect = WINDOW_W / WINDOW_H;
        float imageAspect = static_cast<float>(texSize.x) / static_cast<float>(texSize.y);
#if SFML_VERSION_MAJOR >= 3
        sf::IntRect crop(sf::Vector2i(0, 0),
                         sf::Vector2i(static_cast<int>(texSize.x), static_cast<int>(texSize.y)));
#else
        sf::IntRect crop(0, 0, static_cast<int>(texSize.x), static_cast<int>(texSize.y));
#endif
        if (imageAspect > targetAspect) {
#if SFML_VERSION_MAJOR >= 3
            crop.size.x = static_cast<int>(static_cast<float>(texSize.y) * targetAspect);
            crop.position.x = (static_cast<int>(texSize.x) - crop.size.x) / 2;
#else
            crop.width = static_cast<int>(static_cast<float>(texSize.y) * targetAspect);
            crop.left = (static_cast<int>(texSize.x) - crop.width) / 2;
#endif
        } else {
        // Generic info / confirmation dialog lines & fields
#if SFML_VERSION_MAJOR >= 3
            crop.size.y = static_cast<int>(static_cast<float>(texSize.x) / targetAspect);
            crop.position.y = (static_cast<int>(texSize.y) - crop.size.y) / 2;
#else
            crop.height = static_cast<int>(static_cast<float>(texSize.x) / targetAspect);
            crop.top = (static_cast<int>(texSize.y) - crop.height) / 2;
#endif
        }
        frontSprite.setTextureRect(crop);
#if SFML_VERSION_MAJOR >= 3
        frontSprite.setScale(sf::Vector2f(WINDOW_W / static_cast<float>(crop.size.x),
                                          WINDOW_H / static_cast<float>(crop.size.y)));
#else
        frontSprite.setScale(WINDOW_W / static_cast<float>(crop.width),
                             WINDOW_H / static_cast<float>(crop.height));
#endif
        frontSprite.setPosition(sf::Vector2f(0.f, 0.f));
        frontSprite.setColor(sf::Color(232, 238, 244));
    }

#if SFML_VERSION_MAJOR >= 3
    sf::RenderWindow window(desktop,
                            "PulsePath - Emergency Dispatch",
                            sf::State::Fullscreen);
#else
    sf::RenderWindow window(desktop,
                            "PulsePath - Emergency Dispatch",
                            sf::Style::Fullscreen);
#endif
    window.setFramerateLimit(60);

    // Welcome page actions retain their original navigation behavior.
    bool hasSaved = hasSavedSession(saveFolder);
    float frontCardX = WINDOW_W * 0.065f;
    float frontContentW = WINDOW_W * 0.405f;
    float frontButtonY = WINDOW_H * 0.625f;
    float frontButtonW = frontContentW - 10.f;
    float frontSmallGap = 10.f;
    float frontSmallW = (frontButtonW - frontSmallGap) * 0.5f;
    FrontButton frontContinueBtn, frontNewBtn, frontExitBtn;
    frontContinueBtn.setup("Continue Dispatch", frontCardX, frontButtonY, frontButtonW, 52.f,
                           hasSaved, hasSaved);
    frontNewBtn.setup("Start New Dispatch", frontCardX, frontButtonY + 62.f, frontSmallW, 44.f,
                      !hasSaved, true);
    frontExitBtn.setup("Exit", frontCardX + frontSmallW + frontSmallGap, frontButtonY + 62.f,
                       frontSmallW, 44.f, false, true);

    // Top toolbar buttons
    Button addBtn, dispatchBtn, menuBtn, historyBtn, saveBtn, recordsBtn, searchBtn, clearBtn, exitTopBtn, hideRouteBtn;
    addBtn.setup("+ Add Case", font, 140.f, 9.f, 102.f, 36.f, BTN_SUCCESS, 14);
    dispatchBtn.setup("Dispatch Next", font, 248.f, 9.f, 118.f, 36.f, BTN_PRIMARY, 14);
    menuBtn.setup("Menu", font, 372.f, 9.f, 70.f, 36.f, BTN_NEUTRAL, 14);
    historyBtn.setup("History", font, 448.f, 9.f, 78.f, 36.f, BTN_NEUTRAL, 14);
    saveBtn.setup("Save", font, 532.f, 9.f, 68.f, 36.f, BTN_NEUTRAL, 14);
    recordsBtn.setup("Records", font, 606.f, 9.f, 78.f, 36.f, BTN_NEUTRAL, 13);

    InputBox caseIdBox;
    caseIdBox.setup(font, WINDOW_W - 318.f, 9.f, 106.f, 36.f, 9, "Case ID");
    searchBtn.setup("Search", font, WINDOW_W - 206.f, 9.f, 74.f, 36.f, BTN_PRIMARY, 14);
    clearBtn.setup("Clear", font, WINDOW_W - 126.f, 9.f, 54.f, 36.f, BTN_NEUTRAL, 13);
    exitTopBtn.setup("Exit", font, WINDOW_W - 66.f, 9.f, 54.f, 36.f, BTN_DANGER, 13);
    hideRouteBtn.setup("Hide Route", font, MAP_X + MAP_W - 94.f, MAP_Y + 8.f, 86.f, 24.f, BTN_NEUTRAL, 12);

    // Sidebar scroll & selected-case action buttons
    SidebarWidgets sb;
    float ambW = SIDEBAR_W * 0.44f;
    sb.waitUp.setup("^", font, SIDEBAR_X + SIDEBAR_W - 56.f, WAIT_Y + 5.f, 22.f, 20.f, BTN_NEUTRAL, 12);
    sb.waitDown.setup("v", font, SIDEBAR_X + SIDEBAR_W - 30.f, WAIT_Y + 5.f, 22.f, 20.f, BTN_NEUTRAL, 12);
    sb.progUp.setup("^", font, SIDEBAR_X + SIDEBAR_W - 56.f, PROG_Y + 5.f, 22.f, 20.f, BTN_NEUTRAL, 12);
    sb.progDown.setup("v", font, SIDEBAR_X + SIDEBAR_W - 30.f, PROG_Y + 5.f, 22.f, 20.f, BTN_NEUTRAL, 12);
    sb.ambUp.setup("^", font, SIDEBAR_X + ambW - 56.f, RES_Y + 5.f, 22.f, 20.f, BTN_NEUTRAL, 12);
    sb.ambDown.setup("v", font, SIDEBAR_X + ambW - 30.f, RES_Y + 5.f, 22.f, 20.f, BTN_NEUTRAL, 12);
    sb.hospUp.setup("^", font, SIDEBAR_X + SIDEBAR_W - 56.f, RES_Y + 5.f, 22.f, 20.f, BTN_NEUTRAL, 12);
    sb.hospDown.setup("v", font, SIDEBAR_X + SIDEBAR_W - 30.f, RES_Y + 5.f, 22.f, 20.f, BTN_NEUTRAL, 12);

    sb.selDetails.setup("Details", font, SIDEBAR_X + 12.f, SEL_Y + 54.f, 86.f, 28.f, BTN_NEUTRAL, 13);
    sb.selEdit.setup("Edit", font, SIDEBAR_X + 106.f, SEL_Y + 54.f, 82.f, 28.f, BTN_PRIMARY, 13);
    sb.selCancel.setup("Cancel Case", font, SIDEBAR_X + 196.f, SEL_Y + 54.f, 104.f, 28.f, BTN_DANGER, 13);
    sb.selDeliver.setup("Mark Delivered", font, SIDEBAR_X + 106.f, SEL_Y + 54.f, 136.f, 28.f, BTN_SUCCESS, 13);
    sb.selDischarge.setup("Discharge Patient", font, SIDEBAR_X + 106.f, SEL_Y + 54.f, 152.f, 28.f, BTN_PRIMARY, 13);

    Dialog dialog;

    // --- Main event & render loop ---
    while (window.isOpen() && !app.shouldClose) {
        MapTransform mapT = computeMapTransform(app.sys->getGraph());

#if SFML_VERSION_MAJOR >= 3
        while (const std::optional<sf::Event> nextEvent = window.pollEvent()) {
            const sf::Event& event = *nextEvent;
#else
        sf::Event event;
        while (window.pollEvent(event)) {
#endif
            if (PP_EVENT_CLOSED(event)) {
                if (app.screen == SCREEN_DISPATCH && app.dirty && dialog.kind != DIALOG_EXIT_CONFIRM) {
                    startDialog(dialog, DIALOG_EXIT_CONFIRM, "Unsaved Changes");
                    addLine(dialog, "You have unsaved changes in the current dispatch session.");
                    addLine(dialog, "Would you like to save before exiting?");
                    finishDialog(dialog, font, "Save & Exit", BTN_SUCCESS, "Discard & Exit", BTN_DANGER, "Cancel");
                } else {
        // Generic info / confirmation dialog lines & fields
                    window.close();
                }
                continue;
            }

            // --- Front page keyboard & mouse navigation ---
            if (app.screen == SCREEN_FRONT) {
                hasSaved = hasSavedSession(saveFolder);
                frontContinueBtn.setEnabled(hasSaved);
                frontContinueBtn.setPrimary(hasSaved);
                frontNewBtn.setPrimary(!hasSaved);

#if SFML_VERSION_MAJOR >= 3
                if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
                    if (key->code == PP_KEYBOARD_RETURN || key->code == PP_KEYBOARD_SPACE) {
#else
                if (event.type == sf::Event::KeyPressed) {
                    if (event.key.code == PP_KEYBOARD_RETURN || event.key.code == PP_KEYBOARD_SPACE) {
#endif
                        string loadMsg;
                        if (hasSaved && loadSessionFolder(app, caseIdBox, saveFolder, saveFolder, false, loadMsg)) {
                            setStatus(app, STATUS_OK, "Resumed last saved session.");
                            app.screen = SCREEN_DISPATCH;
                        } else if (loadSessionFolder(app, caseIdBox, baseFolder, saveFolder, true, loadMsg)) {
                            setStatus(app, STATUS_OK, loadMsg);
                            app.screen = SCREEN_DISPATCH;
                        }
#if SFML_VERSION_MAJOR >= 3
                    } else if (key->code == PP_KEYBOARD_ESCAPE) {
#else
                    } else if (event.key.code == PP_KEYBOARD_ESCAPE) {
#endif
                        window.close();
                    }
                } else if (PP_EVENT_MOUSE_PRESSED(event)) {
#if SFML_VERSION_MAJOR >= 3
                    const auto* mouse = event.getIf<sf::Event::MouseButtonPressed>();
                    if (!mouse || mouse->button != PP_MOUSE_LEFT) continue;
                    float mx = static_cast<float>(mouse->position.x);
                    float my = static_cast<float>(mouse->position.y);
#else
                    if (event.mouseButton.button != PP_MOUSE_LEFT) continue;
                    float mx = static_cast<float>(event.mouseButton.x);
                    float my = static_cast<float>(event.mouseButton.y);
#endif
                    string loadMsg;
                    if (frontContinueBtn.contains(mx, my)) {
                        if (loadSessionFolder(app, caseIdBox, saveFolder, saveFolder, false, loadMsg)) {
                            setStatus(app, STATUS_OK, "Resumed last saved session.");
                            app.screen = SCREEN_DISPATCH;
                        } else {
        // Generic info / confirmation dialog lines & fields
                            setStatus(app, STATUS_ERR, "Continue failed: " + loadMsg);
                        }
                    } else if (frontNewBtn.contains(mx, my)) {
                        if (loadSessionFolder(app, caseIdBox, baseFolder, saveFolder, true, loadMsg)) {
                            setStatus(app, STATUS_OK, loadMsg);
                            app.screen = SCREEN_DISPATCH;
                        } else {
        // Generic info / confirmation dialog lines & fields
                            setStatus(app, STATUS_ERR, "Start New failed: " + loadMsg);
                        }
                    } else if (frontExitBtn.contains(mx, my)) {
                        window.close();
                    }
                }
                continue;
            }

            // --- Modal dialog input routing (blocks dashboard input while open) ---
            if (dialog.kind != DIALOG_NONE) {
                handleDialogEvent(event, dialog, app, font, caseIdBox);
                continue;
            }

            // --- Case ID search box typing & Enter-to-search ---
            string prevBoxText = caseIdBox.getText();
            caseIdBox.handleEvent(event);
            if (caseIdBox.getText() != prevBoxText) {
                int typedId = 0;
                if (parseWholeNumber(trimText(caseIdBox.getText()), typedId)
                    && app.sys->findEmergency(typedId) != nullptr) {
                    app.selectedCaseId = typedId;
                    syncRouteForSelectedCase(app);
                } else if (trimText(caseIdBox.getText()).empty()) {
                    app.selectedCaseId = NO_ID;
                    syncRouteForSelectedCase(app);
                }
            }

#if SFML_VERSION_MAJOR >= 3
            if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
                if (key->code == PP_KEYBOARD_RETURN
                    && caseIdBox.isFocused()) {
                    searchFromBox(app, dialog, font, caseIdBox);
                    continue;
                }
            }
#else
            if (event.type == sf::Event::KeyPressed && event.key.code == PP_KEYBOARD_RETURN
                && caseIdBox.isFocused()) {
                searchFromBox(app, dialog, font, caseIdBox);
                continue;
            }
#endif

#if SFML_VERSION_MAJOR >= 3
            if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>()) {
                float mx = static_cast<float>(wheel->position.x);
                float my = static_cast<float>(wheel->position.y);
                int step = (wheel->delta > 0) ? -1 : 1;
#else
            if (event.type == sf::Event::MouseWheelScrolled) {
                float mx = static_cast<float>(event.mouseWheelScroll.x);
                float my = static_cast<float>(event.mouseWheelScroll.y);
                int step = (event.mouseWheelScroll.delta > 0) ? -1 : 1;
#endif
                if (pointInRect(mx, my, SIDEBAR_X, WAIT_Y, SIDEBAR_W, WAIT_H)) {
                    app.waitingScroll += step;
                } else if (pointInRect(mx, my, SIDEBAR_X, PROG_Y, SIDEBAR_W, PROG_H)) {
                    app.progressScroll += step;
                } else if (pointInRect(mx, my, SIDEBAR_X, RES_Y, ambW, RES_H)) {
                    app.ambulanceScroll += step;
                } else if (pointInRect(mx, my, SIDEBAR_X + ambW + 8.f, RES_Y, SIDEBAR_W - ambW - 8.f, RES_H)) {
                    app.hospitalScroll += step;
                }
                continue;
            }

#if SFML_VERSION_MAJOR >= 3
            if (const auto* mouse = event.getIf<sf::Event::MouseButtonPressed>()) {
                if (mouse->button != PP_MOUSE_LEFT) continue;
                float mx = static_cast<float>(mouse->position.x);
                float my = static_cast<float>(mouse->position.y);
#else
            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == PP_MOUSE_LEFT) {
                float mx = static_cast<float>(event.mouseButton.x);
                float my = static_cast<float>(event.mouseButton.y);
#endif
                string message;

                // Toolbar buttons
                if (addBtn.contains(mx, my)) {
                    openAddDialog(dialog, app, font);
                } else if (dispatchBtn.contains(mx, my)) {
                    DispatchInfo info;
                    if (app.sys->dispatchNext(info, message)) {
                        if (!app.savedRoutes.insert(info.caseId, info)) {
                            app.savedRoutes.update(info.caseId, info);
                        }
                        app.isDeparting = false;
                        app.dirty = true;
                        selectCase(app, caseIdBox, info.caseId);
                        setStatus(app, STATUS_OK, message);
                    } else {
        // Generic info / confirmation dialog lines & fields
                        setStatus(app, STATUS_WARN, "Not dispatched: " + message);
                    }
                } else if (menuBtn.contains(mx, my)) {
                    app.screen = SCREEN_FRONT;
                } else if (historyBtn.contains(mx, my)) {
                    app.historyPage = 0;
                    openHistoryDialog(dialog, app, font);
                } else if (saveBtn.contains(mx, my)) {
                    _mkdir(app.folder.c_str());
                    if (saveSystem(*app.sys, app.folder, message)) {
                        app.dirty = false;
                        hasSaved = true;
                        setStatus(app, STATUS_OK, message);
                    } else {
        // Generic info / confirmation dialog lines & fields
                        setStatus(app, STATUS_ERR, message);
                    }
                } else if (recordsBtn.contains(mx, my)) {
                    openRecordsDialog(dialog, app, font);
                } else if (searchBtn.contains(mx, my)) {
                    searchFromBox(app, dialog, font, caseIdBox);
                } else if (clearBtn.contains(mx, my)) {
                    selectCase(app, caseIdBox, NO_ID);
                    app.selectedNode = -1;
                    app.hasRoute = false;
                    app.routePreDispatch = false;
                    app.isDeparting = false;
                    setStatus(app, STATUS_INFO, "Selection cleared.");
                } else if (exitTopBtn.contains(mx, my)) {
                    if (app.dirty && dialog.kind != DIALOG_EXIT_CONFIRM) {
                        startDialog(dialog, DIALOG_EXIT_CONFIRM, "Unsaved Changes");
                        addLine(dialog, "You have unsaved changes in the current dispatch session.");
                        addLine(dialog, "Would you like to save before exiting?");
                        finishDialog(dialog, font, "Save & Exit", BTN_SUCCESS, "Discard & Exit", BTN_DANGER, "Cancel");
                    } else {
        // Generic info / confirmation dialog lines & fields
                        window.close();
                    }
                } else if (app.hasRoute && hideRouteBtn.contains(mx, my)) {
                    app.hasRoute = false;
                    app.routePreDispatch = false;
                }
                // Sidebar scroll buttons
                else if (sb.waitUp.contains(mx, my)) {
                    app.waitingScroll--;
                } else if (sb.waitDown.contains(mx, my)) {
                    app.waitingScroll++;
                } else if (sb.progUp.contains(mx, my)) {
                    app.progressScroll--;
                } else if (sb.progDown.contains(mx, my)) {
                    app.progressScroll++;
                } else if (sb.ambUp.contains(mx, my)) {
                    app.ambulanceScroll--;
                } else if (sb.ambDown.contains(mx, my)) {
                    app.ambulanceScroll++;
                } else if (sb.hospUp.contains(mx, my)) {
                    app.hospitalScroll--;
                } else if (sb.hospDown.contains(mx, my)) {
                    app.hospitalScroll++;
                }
                // Selected case contextual buttons
                else {
                    const Emergency* sel = (app.selectedCaseId != NO_ID)
                                           ? app.sys->findEmergency(app.selectedCaseId)
                                           : nullptr;
                    if (sel != nullptr && sb.selDetails.contains(mx, my)) {
                        openDetailsDialog(dialog, font, *app.sys, *sel);
                    } else if (sel != nullptr && sel->status == WAITING && sb.selEdit.contains(mx, my)) {
                        openEditDialogForSelected(dialog, app, font);
                    } else if (sel != nullptr && sel->status == WAITING && sb.selCancel.contains(mx, my)) {
                        if (app.sys->cancelWaitingCase(sel->id, message)) {
                            app.dirty = true;
                            selectCase(app, caseIdBox, NO_ID);
                            setStatus(app, STATUS_OK, message);
                        } else {
        // Generic info / confirmation dialog lines & fields
                            setStatus(app, STATUS_ERR, message);
                        }
                    } else if (sel != nullptr && sel->status == DISPATCHED && sb.selDeliver.contains(mx, my)) {
                        if (markEmergencyDelivered(app, sel->id, message)) {
                            setStatus(app, STATUS_OK, message);
                        } else {
        // Generic info / confirmation dialog lines & fields
                            setStatus(app, STATUS_ERR, message);
                        }
                    } else if (sel != nullptr && sel->status == DELIVERED && sb.selDischarge.contains(mx, my)) {
                        if (app.sys->dischargePatient(sel->id, message)) {
                            app.dirty = true;
                            setStatus(app, STATUS_OK, message);
                        } else {
        // Generic info / confirmation dialog lines & fields
                            setStatus(app, STATUS_ERR, message);
                        }
                    }
                    // Sidebar row clicks
                    else {
                        bool handled = false;
                        for (int i = 0; i < app.deliverHitCount; i++) {
                            const RowHit& hit = app.deliverHits[i];
                            if (pointInRect(mx, my, hit.x, hit.y, hit.w, hit.h)) {
                                if (markEmergencyDelivered(app, hit.id, message)) {
                                    setStatus(app, STATUS_OK, message);
                                } else {
        // Generic info / confirmation dialog lines & fields
                                    setStatus(app, STATUS_ERR, message);
                                }
                                handled = true;
                                break;
                            }
                        }
                        for (int i = 0; i < app.waitingHitCount; i++) {
                            if (handled) break;
                            const RowHit& hit = app.waitingHits[i];
                            if (pointInRect(mx, my, hit.x, hit.y, hit.w, hit.h)) {
                                bool dbl = (app.lastClickedCaseId == hit.id
                                            && app.clickClock.getElapsedTime().asMilliseconds() < 400);
                                app.lastClickedCaseId = hit.id;
                                app.clickClock.restart();
                                selectCase(app, caseIdBox, hit.id);
                                const Emergency* e = app.sys->findEmergency(hit.id);
                                if (e != nullptr) {
                                    app.selectedNode = e->location;
                                    if (dbl) {
                                        openDetailsDialog(dialog, font, *app.sys, *e);
                                    }
                                }
                                handled = true;
                                break;
                            }
                        }
                        if (!handled) {
                            for (int i = 0; i < app.progressHitCount; i++) {
                                const RowHit& hit = app.progressHits[i];
                                if (pointInRect(mx, my, hit.x, hit.y, hit.w, hit.h)) {
                                    bool dbl = (app.lastClickedCaseId == hit.id
                                                && app.clickClock.getElapsedTime().asMilliseconds() < 400);
                                    app.lastClickedCaseId = hit.id;
                                    app.clickClock.restart();
                                    selectCase(app, caseIdBox, hit.id);
                                    const Emergency* e = app.sys->findEmergency(hit.id);
                                    if (e != nullptr) {
                                        app.selectedNode = e->location;
                                        if (dbl) {
                                            openDetailsDialog(dialog, font, *app.sys, *e);
                                        }
                                    }
                                    handled = true;
                                    break;
                                }
                            }
                        }
                        if (!handled) {
                            for (int i = 0; i < app.ambulanceHitCount; i++) {
                                const RowHit& hit = app.ambulanceHits[i];
                                if (pointInRect(mx, my, hit.x, hit.y, hit.w, hit.h)) {
                                    app.selectedNode = hit.id;
                                    handled = true;
                                    break;
                                }
                            }
                        }
                        if (!handled) {
                            for (int i = 0; i < app.hospitalHitCount; i++) {
                                const RowHit& hit = app.hospitalHits[i];
                                if (pointInRect(mx, my, hit.x, hit.y, hit.w, hit.h)) {
                                    app.selectedNode = hit.id;
                                    handled = true;
                                    break;
                                }
                            }
                        }
                        // Map clicks (node selection, preferring Dispatched cases at the node)
                        if (!handled && pointInRect(mx, my, MAP_X, 94.f, MAP_W, LEGEND_Y - 94.f)) {
                            updateMapHover(app, mapT, mx, my);
                            if (app.hoveredNode != -1) {
                                app.selectedNode = app.hoveredNode;
                                LinkedList<int> activeIds;
                                app.sys->getActiveCaseIds(activeIds);
                                int chosenCase = NO_ID;
                                for (ListNode<int>* cur = activeIds.getHead(); cur != nullptr; cur = cur->next) {
                                    const Emergency* e = app.sys->findEmergency(cur->data);
                                    if (e != nullptr && e->location == app.selectedNode) {
                                        if (chosenCase == NO_ID || e->status == DISPATCHED) {
                                            chosenCase = e->id;
                                            if (e->status == DISPATCHED) break;
                                        }
                                    }
                                }
                                if (chosenCase != NO_ID) {
                                    selectCase(app, caseIdBox, chosenCase);
                                }
                                setStatus(app, STATUS_INFO, "Selected " + nodeLabel(*app.sys, app.selectedNode)
                                          + ". Click '+ Add Case' to prefill this location.");
                            } else {
        // Generic info / confirmation dialog lines & fields
                                app.selectedNode = -1;
                            }
                        }
                    }
                }
            }
        }

        // --- Per-frame animation & button hover updates ---
        sf::Vector2i mouse = sf::Mouse::getPosition(window);
        float mx = static_cast<float>(mouse.x);
        float my = static_cast<float>(mouse.y);

        if (app.screen == SCREEN_FRONT) {
            hasSaved = hasSavedSession(saveFolder);
            frontContinueBtn.setEnabled(hasSaved);
            frontContinueBtn.setPrimary(hasSaved);
            frontNewBtn.setPrimary(!hasSaved);
            frontContinueBtn.updateHover(mx, my);
            frontNewBtn.updateHover(mx, my);
            frontExitBtn.updateHover(mx, my);
            drawFrontPage(window, font, app, hasSaved, hasFrontImage, frontSprite,
                          frontContinueBtn, frontNewBtn, frontExitBtn);
            window.display();
            continue;
        }

        if (app.isDeparting) {
            AnimState checkAnim = computeAnimatedAmbulance(app.sys->getGraph(), mapT, app.departRoute,
                                                           app.animClock.getElapsedTime().asSeconds());
            if (checkAnim.finished) {
                app.isDeparting = false;
            }
        }

        // Dynamic button states & hover updates
        dispatchBtn.setEnabled(app.sys->getWaitingCount() > 0);
        saveBtn.setStyle(app.dirty ? BTN_WARNING : BTN_NEUTRAL);

        if (dialog.kind != DIALOG_NONE) {
            app.hoveredNode = -1;
            if (dialog.isCaseForm()) {
                dialog.locationDropdown.updateHover(mx, my);
            }
            if (!dialog.isCaseForm() || !dialog.locationDropdown.isOpen()) {
                if (dialog.isCaseForm()) {
                    dialog.sevLowBtn.updateHover(mx, my);
                    dialog.sevMedBtn.updateHover(mx, my);
                    dialog.sevHighBtn.updateHover(mx, my);
                }
                dialog.cancelButton.updateHover(mx, my);
                if (dialog.hasA) dialog.actionA.updateHover(mx, my);
                if (dialog.hasB) dialog.actionB.updateHover(mx, my);
            }
        } else {
        // Generic info / confirmation dialog lines & fields
            updateMapHover(app, mapT, mx, my);
            addBtn.updateHover(mx, my);
            dispatchBtn.updateHover(mx, my);
            menuBtn.updateHover(mx, my);
            historyBtn.updateHover(mx, my);
            saveBtn.updateHover(mx, my);
            recordsBtn.updateHover(mx, my);
            searchBtn.updateHover(mx, my);
            clearBtn.updateHover(mx, my);
            exitTopBtn.updateHover(mx, my);
            if (app.hasRoute) hideRouteBtn.updateHover(mx, my);

            sb.waitUp.updateHover(mx, my);
            sb.waitDown.updateHover(mx, my);
            sb.progUp.updateHover(mx, my);
            sb.progDown.updateHover(mx, my);
            sb.ambUp.updateHover(mx, my);
            sb.ambDown.updateHover(mx, my);
            sb.hospUp.updateHover(mx, my);
            sb.hospDown.updateHover(mx, my);

            sb.selDetails.updateHover(mx, my);
            sb.selEdit.updateHover(mx, my);
            sb.selCancel.updateHover(mx, my);
            sb.selDeliver.updateHover(mx, my);
            sb.selDischarge.updateHover(mx, my);
        }

        // ---------- Render ----------
        window.clear(UI_BACKGROUND);

        // Top toolbar background
        sf::RectangleShape topBar(sf::Vector2f(WINDOW_W, 54.f));
        topBar.setFillColor(sf::Color(17, 27, 40));
        window.draw(topBar);
        sf::RectangleShape topLine(sf::Vector2f(WINDOW_W, 1.f));
        topLine.setPosition(sf::Vector2f(0.f, 53.f));
        topLine.setFillColor(sf::Color(42, 59, 78));
        window.draw(topLine);

        drawUiRoundedRect(window, 14.f, 10.f, 32.f, 32.f, 9.f,
                          sf::Color(39, 78, 120), sf::Color(72, 119, 169), 1.f);
        drawUiRoundedRect(window, 27.f, 16.f, 6.f, 20.f, 2.f, sf::Color(210, 230, 250));
        drawUiRoundedRect(window, 20.f, 23.f, 20.f, 6.f, 2.f, sf::Color(210, 230, 250));
        drawText(window, font, "PulsePath", 54.f, 9.f, 17, UI_TEXT);
        drawText(window, font, "DISPATCH", 55.f, 30.f, 9, sf::Color(139, 165, 192));

        addBtn.draw(window);
        dispatchBtn.draw(window);
        menuBtn.draw(window);
        historyBtn.draw(window);
        saveBtn.draw(window);
        recordsBtn.draw(window);

        // Live summary stats pill in toolbar
        int freeAmb = 0;
        LinkedList<int> aIds;
        app.sys->getAmbulanceIds(aIds);
        for (ListNode<int>* cur = aIds.getHead(); cur != nullptr; cur = cur->next) {
            const Ambulance* a = app.sys->findAmbulance(cur->data);
            if (a != nullptr && a->isFree) freeAmb++;
        }
        string statsText = "Wait: " + intToText(app.sys->getWaitingCount())
                                + "   |   Active: " + intToText(app.sys->getActiveCount())
                                + "   |   Free Amb: " + intToText(freeAmb) + "/" + intToText(aIds.size());
        drawUiRoundedRect(window, 692.f, 12.f, 264.f, 30.f, 9.f,
                          sf::Color(23, 36, 51), sf::Color(45, 64, 85), 1.f);
        drawCentered(window, font, statsText, 824.f, 26.f, 13, sf::Color(190, 212, 242));
        if (app.dirty) {
            drawPill(window, font, "UNSAVED", 970.f, 14.f, 66.f, 25.f,
                     sf::Color(95, 70, 38), sf::Color(244, 202, 132));
        }

        drawText(window, font, "CASE ID", WINDOW_W - 354.f, 19.f, 10, UI_MUTED);
        caseIdBox.draw(window);
        searchBtn.draw(window);
        clearBtn.draw(window);
        exitTopBtn.draw(window);

        // --- Dashboard panels: map + right sidebar ---
        drawMap(window, font, app, mapT, hideRouteBtn);
        drawWaitingPanel(window, font, app, sb, mx, my);
        drawInProgressPanel(window, font, app, sb, mx, my);
        drawSelectedPanel(window, font, app, sb);
        drawResourcePanels(window, font, app, sb, mx, my);

        // --- Bottom status bar & top-most modal / map tooltip ---
        drawUiRoundedRect(window, 10.f, STATUS_Y, WINDOW_W - 20.f, 24.f, 7.f,
                          sf::Color(17, 28, 41), sf::Color(38, 54, 72), 1.f);

        sf::CircleShape dot(4.5f);
        dot.setPosition(sf::Vector2f(18.f, STATUS_Y + 7.5f));
        sf::Color statusColor(220, 226, 238);
        if (app.statusKind == STATUS_OK) {
            dot.setFillColor(sf::Color(70, 205, 120));
            statusColor = sf::Color(195, 240, 210);
        } else if (app.statusKind == STATUS_WARN) {
            dot.setFillColor(sf::Color(240, 175, 65));
            statusColor = sf::Color(250, 215, 145);
        } else if (app.statusKind == STATUS_ERR) {
            dot.setFillColor(sf::Color(235, 85, 85));
            statusColor = sf::Color(255, 150, 150);
        } else {
        // Generic info / confirmation dialog lines & fields
            dot.setFillColor(sf::Color(100, 175, 245));
        }
        window.draw(dot);
        drawText(window, font, fitText(app.status, 185), 32.f, STATUS_Y + 3.f, 12, statusColor);

        if (dialog.kind != DIALOG_NONE) {
            drawDialog(window, font, dialog, app, mx, my);
        } else {
        // Generic info / confirmation dialog lines & fields
            drawMapTooltip(window, font, app, mx, my);
        }

        window.display();
    }

    delete app.sys;
    return 0;
}
