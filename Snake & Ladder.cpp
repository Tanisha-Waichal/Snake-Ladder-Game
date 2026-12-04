/* =============================================================================
   SNAKES & LADDERS  -  C++ / OpenGL (GLUT)
   Course : Object Oriented Programming (CI2013)  -  VIT, CSE-AI
   -----------------------------------------------------------------------------
   BUILD  (needs C++11 or newer)
     Windows + freeglut : g++ snake_ladder.cpp -o snake_ladder -lfreeglut -lopengl32 -lglu32
     Windows + glut32   : g++ snake_ladder.cpp -o snake_ladder -lglut32 -lopengl32 -lglu32
     Linux              : g++ snake_ladder.cpp -o snake_ladder -lglut -lGL

   RUN    snake_ladder [--players 2..4] [--bots 0..players] [--seed N] [--no-aa]
          e.g.  snake_ladder --players 3 --bots 1

   KEYS   SPACE / ENTER / R or click the dice : roll        S : save    L : load
          N : new game                                      ESC : quit

   SYLLABUS MAP  - every concept below is tagged in the code as [U1] ... [U6]
   -----------------------------------------------------------------------------
   Unit 1  namespaces (SnL, Config, Util, Geometry), enum class, struct, arrays,
           strings, access specifiers, classes/objects, encapsulation,
           abstraction (Drawable, Loggable, BoardElement), message passing
   Unit 2  constructors (default, parameterised, copy, overloaded, default args),
           destructors, static members, inline functions, friend function,
           new/delete, this pointer, array of pointers, pointer to pointer,
           function pointers, pointer to derived class, passing pointers
   Unit 3  single / multilevel / hierarchical / multiple / hybrid inheritance,
           protected members, overriding, virtual base class, abstract classes,
           friend class, private inheritance, operator overloading (unary and
           binary), function overloading, virtual functions, pure virtual
           functions, virtual destructor, run-time polymorphism
   Unit 4  exceptions (custom hierarchy, multiple catch, rethrow, catch-all,
           noexcept, terminate handler, constructor exceptions), function
           templates, overloaded function templates, class template with a
           non-type parameter, template friend function, typename
   Unit 5  ifstream/ofstream, text + binary files, file pointers (seekg/tellg),
           stream errors, operator<< and >> overloading, stringstream (memory
           as a stream), command-line arguments
   Unit 6  see HistoryAnalyzer.java (reads history.log written by this program)
   ============================================================================= */

#define NOMINMAX
#include <GL/glut.h>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <exception>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace SnL {                                   // [U1] namespace

// =============================================================================
// 1. CONFIGURATION, ENUMERATIONS, SMALL STRUCTURES
// =============================================================================
namespace Config {                                // [U1] nested namespace
    const int   WORLD_W     = 1280;               // logical drawing area
    const int   WORLD_H     = 720;
    const int   GRID        = 10;
    const int   LAST_CELL   = 100;
    const int   MAX_PLAYERS = 4;
    const float CELL        = 64.0f;
    const float BOARD_X     = 50.0f;
    const float BOARD_Y     = 40.0f;
    const float PANEL_X     = 740.0f;
    const float PANEL_W     = 500.0f;
    const float PI          = 3.14159265f;
    const float BOT_DELAY   = 0.9f;               // seconds a bot "thinks"
    const float ROLL_TIME   = 0.8f;
    const float HOP_TIME    = 0.20f;
    const float PAUSE_TIME  = 0.55f;
    const char* const SAVE_FILE    = "savegame.txt";
    const char* const HISTORY_FILE = "history.log";
    const char* const STATS_FILE   = "stats.dat";
}

namespace Anim { float now = 0.0f; }              // running clock used by effects

enum class GameState {                            // [U1] enumeration
    WaitingRoll, DiceRolling, Moving, Sliding, TurnPause, GameOver
};
enum class PlayerKind { Human = 0, Bot = 1, LuckyBot = 2 };

struct Point {                                    // [U1] structure + [U3] operators
    float x, y;
    Point() : x(0.0f), y(0.0f) {}
    Point(float px, float py) : x(px), y(py) {}
    Point operator+(const Point& o) const { return Point(x + o.x, y + o.y); }   // binary
    Point operator-(const Point& o) const { return Point(x - o.x, y - o.y); }   // binary
    Point operator*(float k) const { return Point(x * k, y * k); }              // binary
    Point operator-() const { return Point(-x, -y); }                           // unary
    float length() const { return std::sqrt(x * x + y * y); }
};

struct Color {
    float r, g, b;
    Color() : r(0.0f), g(0.0f), b(0.0f) {}
    Color(float rr, float gg, float bb) : r(rr), g(gg), b(bb) {}
    Color mix(const Color& o, float t) const {
        return Color(r + (o.r - r) * t, g + (o.g - g) * t, b + (o.b - b) * t);
    }
    Color scaled(float k) const { return Color(r * k, g * k, b * k); }
};

struct GameStats {                                // plain data -> written as binary
    int gamesPlayed;
    int humanWins;
    int botWins;
    int totalTurns;
};

// =============================================================================
// 2. UTILITY FUNCTIONS AND FUNCTION TEMPLATES
// =============================================================================
namespace Util {
    // [U4] function template
    template <typename T>
    inline T clampValue(T v, T lo, T hi) { return v < lo ? lo : (v > hi ? hi : v); }

    // [U4] function template ...
    template <typename T>
    inline const T& maxOf(const T& a, const T& b) { return (a < b) ? b : a; }

    // [U4] ... and an overload of it (array version)
    template <typename T>
    inline T maxOf(const T* arr, int n) {
        T best = arr[0];
        for (int i = 1; i < n; ++i) if (best < arr[i]) best = arr[i];
        return best;
    }

    template <typename T>
    inline void swapValues(T& a, T& b) { T tmp = a; a = b; b = tmp; }

    inline float lerp(float a, float b, float t) { return a + (b - a) * t; }          // [U2] inline
    inline float easeInOut(float t) { return t * t * (3.0f - 2.0f * t); }
    inline float frand() { return static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX); }

    inline std::string str(int v) { std::ostringstream os; os << v; return os.str(); }   // [U5] memory stream

    inline std::string encodeName(std::string s) {
        for (std::string::size_type i = 0; i < s.size(); ++i) if (s[i] == ' ') s[i] = '_';
        return s;
    }
    inline std::string decodeName(std::string s) {
        for (std::string::size_type i = 0; i < s.size(); ++i) if (s[i] == '_') s[i] = ' ';
        return s;
    }
    // [U5] parse text with an istringstream
    inline bool parseInt(const char* text, int& out) {
        std::istringstream in(text);
        int v = 0;
        char extra = 0;
        if (!(in >> v) || (in >> extra)) return false;
        out = v;
        return true;
    }
}

// =============================================================================
// 3. GEOMETRY OF THE BOARD
// =============================================================================
namespace Geometry {
    // cell 1 is bottom-left, rows zig-zag (boustrophedon) up to cell 100 top-left
    inline void rowCol(int cell, int& row, int& col) {
        int idx = cell - 1;
        row = idx / Config::GRID;
        col = idx % Config::GRID;
        if (row % 2 == 1) col = Config::GRID - 1 - col;
    }
    inline Point cellCenter(int cell) {
        if (cell <= 0) return Point(Config::BOARD_X - 26.0f, Config::BOARD_Y + Config::CELL * 0.5f);   // start pad left of the board
        int row = 0, col = 0;
        rowCol(cell, row, col);
        return Point(Config::BOARD_X + col * Config::CELL + Config::CELL * 0.5f,
                     Config::BOARD_Y + row * Config::CELL + Config::CELL * 0.5f);
    }
}

// =============================================================================
// 4. EXCEPTIONS                                    [U4]
// =============================================================================
class GameException : public std::runtime_error {             // base of our hierarchy
public:
    explicit GameException(const std::string& msg) : std::runtime_error(msg) {}
};

class InvalidMoveException : public GameException {           // [U4] user defined exception
public:
    InvalidMoveException(int from, int steps)
        : GameException(makeMessage(from, steps)), from_(from), steps_(steps) {}
    int from() const noexcept { return from_; }               // [U4] exception specification
    int steps() const noexcept { return steps_; }
private:
    static std::string makeMessage(int from, int steps) {
        std::ostringstream os;
        os << "moving " << steps << " from cell " << from << " is not allowed";
        return os.str();
    }
    int from_;
    int steps_;
};

class InvalidBoardException : public GameException {
public:
    explicit InvalidBoardException(const std::string& msg) : GameException("Board error: " + msg) {}
};

class FileIOException : public GameException {
public:
    explicit FileIOException(const std::string& msg) : GameException("File error: " + msg) {}
};

// =============================================================================
// 5. CLASS TEMPLATE WITH NON-TYPE PARAMETER        [U4]
// =============================================================================
template <typename T, std::size_t N> class FixedLog;
template <typename U, std::size_t M> void dumpLog(const FixedLog<U, M>& log);

// Ring buffer that remembers the last N items of any type T.
template <typename T, std::size_t N>
class FixedLog {
public:
    typedef T value_type;
    FixedLog() : count_(0), head_(0) {}
    void push(const T& v) { data_[head_] = v; head_ = (head_ + 1) % N; if (count_ < N) ++count_; }
    std::size_t size() const { return count_; }
    const T& fromNewest(std::size_t i) const { return data_[(head_ + N - 1 - i) % N]; }
    void clear() { count_ = 0; head_ = 0; }
    // [U4] template friend function
    template <typename U, std::size_t M> friend void dumpLog(const FixedLog<U, M>& log);
private:
    T data_[N];
    std::size_t count_;
    std::size_t head_;
};

template <typename U, std::size_t M>
void dumpLog(const FixedLog<U, M>& log) {
    typedef typename FixedLog<U, M>::value_type Item;         // [U4] typename keyword
    for (std::size_t i = log.count_; i > 0; --i) {
        const Item& it = log.fromNewest(i - 1);
        std::cout << "   " << it << '\n';
    }
}

// [U3] PRIVATE inheritance: a MessageLog "is implemented in terms of" FixedLog,
// but outsiders may only use what we re-export with using-declarations.
class MessageLog : private FixedLog<std::string, 7> {
public:
    typedef FixedLog<std::string, 7> Base;
    using Base::size;
    using Base::fromNewest;
    using Base::clear;
    void add(const std::string& s) { push(s); }
    void dump() const { dumpLog(static_cast<const Base&>(*this)); }
};

// =============================================================================
// 6. RENDERER (all OpenGL calls live here)
// =============================================================================
inline void* fontTiny()  { return GLUT_BITMAP_HELVETICA_12; }
inline void* fontBody()  { return GLUT_BITMAP_HELVETICA_18; }
inline void* fontBig()   { return GLUT_BITMAP_TIMES_ROMAN_24; }

class Renderer {
public:
    // [U3] function overloading: several versions of color / fillCircle / text / line
    static void color(const Color& c, float a = 1.0f) { glColor4f(c.r, c.g, c.b, a); }
    static void color(float r, float g, float b, float a = 1.0f) { glColor4f(r, g, b, a); }

    static void fillRect(float x, float y, float w, float h) {
        glBegin(GL_QUADS);
        glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x + w, y + h); glVertex2f(x, y + h);
        glEnd();
    }
    static void strokeRect(float x, float y, float w, float h, float lw = 1.0f) {
        glLineWidth(lw);
        glBegin(GL_LINE_LOOP);
        glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x + w, y + h); glVertex2f(x, y + h);
        glEnd();
    }
    static void fillRoundRect(float x, float y, float w, float h, float r) {
        float rc = clampRadius(w, h, r);
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(x + w * 0.5f, y + h * 0.5f);
        roundRectVertices(x, y, w, h, rc);
        glVertex2f(x + w, y + h - rc);                      // close the fan
        glEnd();
    }
    static void strokeRoundRect(float x, float y, float w, float h, float r, float lw = 1.5f) {
        glLineWidth(lw);
        glBegin(GL_LINE_LOOP);
        roundRectVertices(x, y, w, h, clampRadius(w, h, r));
        glEnd();
    }
    static void fillEllipse(float cx, float cy, float rx, float ry, int seg = 36) {
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(cx, cy);
        for (int i = 0; i <= seg; ++i) {
            float a = 2.0f * Config::PI * i / seg;
            glVertex2f(cx + rx * std::cos(a), cy + ry * std::sin(a));
        }
        glEnd();
    }
    static void fillCircle(float cx, float cy, float r, int seg = 36) { fillEllipse(cx, cy, r, r, seg); }
    static void fillCircle(const Point& c, float r, int seg = 36) { fillEllipse(c.x, c.y, r, r, seg); }
    static void strokeCircle(float cx, float cy, float r, float lw = 1.5f, int seg = 48) {
        glLineWidth(lw);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < seg; ++i) {
            float a = 2.0f * Config::PI * i / seg;
            glVertex2f(cx + r * std::cos(a), cy + r * std::sin(a));
        }
        glEnd();
    }
    // thick line drawn as a quad (looks identical on every driver)
    static void line(float x1, float y1, float x2, float y2, float width) {
        float dxv = x2 - x1, dyv = y2 - y1;
        float len = std::sqrt(dxv * dxv + dyv * dyv);
        if (len < 0.0001f) return;
        float nx = -dyv / len * width * 0.5f, ny = dxv / len * width * 0.5f;
        glBegin(GL_QUADS);
        glVertex2f(x1 + nx, y1 + ny); glVertex2f(x2 + nx, y2 + ny);
        glVertex2f(x2 - nx, y2 - ny); glVertex2f(x1 - nx, y1 - ny);
        glEnd();
    }
    static void line(const Point& a, const Point& b, float width) { line(a.x, a.y, b.x, b.y, width); }

    static void text(float x, float y, const std::string& s, void* font = fontBody()) {
        glRasterPos2f(x, y);
        for (std::string::size_type i = 0; i < s.size(); ++i) glutBitmapCharacter(font, s[i]);
    }
    static void text(float x, float y, int value, void* font = fontBody()) {
        std::ostringstream os;                               // [U5] memory as a stream
        os << value;
        text(x, y, os.str(), font);
    }
    static int textWidth(const std::string& s, void* font) {
        int w = 0;
        for (std::string::size_type i = 0; i < s.size(); ++i) w += glutBitmapWidth(font, s[i]);
        return w;
    }
    static void textCentered(float cx, float y, const std::string& s, void* font = fontBody()) {
        text(cx - textWidth(s, font) * 0.5f, y, s, font);
    }
    static void textRight(float rx, float y, const std::string& s, void* font = fontBody()) {
        text(rx - static_cast<float>(textWidth(s, font)), y, s, font);
    }

private:
    static float clampRadius(float w, float h, float r) {
        if (r > w * 0.5f) r = w * 0.5f;
        if (r > h * 0.5f) r = h * 0.5f;
        return r;
    }
    static void roundRectVertices(float x, float y, float w, float h, float r) {
        const int S = 8;
        const float cx[4] = { x + w - r, x + r, x + r, x + w - r };
        const float cy[4] = { y + h - r, y + h - r, y + r, y + r };
        for (int c = 0; c < 4; ++c)
            for (int i = 0; i <= S; ++i) {
                float a = (c * 90.0f + i * 90.0f / S) * Config::PI / 180.0f;
                glVertex2f(cx[c] + r * std::cos(a), cy[c] + r * std::sin(a));
            }
    }
};

// =============================================================================
// 7. BASE CLASSES: GameObject (virtual base), Drawable, Loggable  [U1][U3]
// =============================================================================
// GameObject is the common root. Drawable and Loggable inherit from it VIRTUALLY,
// so a class that inherits both of them (Player, BoardElement) still contains only
// ONE GameObject - this solves the diamond / ambiguity problem of multiple
// inheritance.
class GameObject {
public:
    explicit GameObject(const std::string& name = "object")   // [U2] default argument
        : id_(++counter_), name_(name) { ++alive_; }
    GameObject(const GameObject& other)                       // [U2] copy constructor
        : id_(++counter_), name_(other.name_) { ++alive_; }   // a copy is a NEW object -> new id
    GameObject& operator=(const GameObject& other) {          // [U2] this pointer
        if (this != &other) name_ = other.name_;
        return *this;
    }
    virtual ~GameObject() { --alive_; }                       // [U3] virtual destructor

    int id() const { return id_; }
    const std::string& name() const { return name_; }
    void setName(const std::string& n) { name_ = n; }
    static int aliveCount() { return alive_; }                // [U2] static member function

private:                                                      // [U1] information hiding
    int id_;
    std::string name_;
    static int counter_;                                      // [U2] static data members
    static int alive_;
};
int GameObject::counter_ = 0;
int GameObject::alive_ = 0;

class Drawable : virtual public GameObject {                  // [U3] abstract class
public:
    virtual ~Drawable() {}
    virtual void draw() const = 0;                            // [U3] pure virtual function
};

class Loggable : virtual public GameObject {                  // [U3] abstract class
public:
    virtual ~Loggable() {}
    virtual std::string describe() const = 0;                 // [U3] pure virtual function
};

// =============================================================================
// 8. DICE
// =============================================================================
class Dice {
public:
    Dice() : last_(1) {}
    int roll() { last_ = 1 + std::rand() % 6; ++rolls_; return last_; }
    int last() const { return last_; }
    static int totalRolls() { return rolls_; }                // [U2] static member function

    // draws one die face; static: needs no Dice object
    static void drawFace(float cx, float cy, float size, int face, float tilt = 0.0f) {
        enum { TL = 1, TR = 2, ML = 4, MR = 8, C = 16, BL = 32, BR = 64 };
        static const int masks[7] = { 0, C, TR | BL, TR | C | BL, TL | TR | BL | BR,
                                      TL | TR | BL | BR | C, TL | TR | ML | MR | BL | BR };
        face = Util::clampValue(face, 1, 6);
        glPushMatrix();
        glTranslatef(cx, cy, 0.0f);
        glRotatef(tilt, 0.0f, 0.0f, 1.0f);
        Renderer::color(0.0f, 0.0f, 0.0f, 0.35f);
        Renderer::fillRoundRect(-size * 0.5f + 4.0f, -size * 0.5f - 5.0f, size, size, size * 0.2f);
        Renderer::color(0.97f, 0.97f, 0.95f);
        Renderer::fillRoundRect(-size * 0.5f, -size * 0.5f, size, size, size * 0.2f);
        Renderer::color(0.75f, 0.75f, 0.78f);
        Renderer::strokeRoundRect(-size * 0.5f, -size * 0.5f, size, size, size * 0.2f, 2.0f);
        const float o = size * 0.25f, pr = size * 0.085f;
        const int m = masks[face];
        Renderer::color(face == 1 ? Color(0.85f, 0.15f, 0.15f) : Color(0.10f, 0.12f, 0.25f));
        if (m & TL) Renderer::fillCircle(-o,  o, pr);
        if (m & TR) Renderer::fillCircle( o,  o, pr);
        if (m & ML) Renderer::fillCircle(-o,  0, pr);
        if (m & MR) Renderer::fillCircle( o,  0, pr);
        if (m & C)  Renderer::fillCircle(0.0f, 0.0f, face == 1 ? pr * 1.5f : pr);
        if (m & BL) Renderer::fillCircle(-o, -o, pr);
        if (m & BR) Renderer::fillCircle( o, -o, pr);
        glPopMatrix();
    }
private:
    int last_;
    static int rolls_;
};
int Dice::rolls_ = 0;

// =============================================================================
// 9. FIREWORKS (victory effect)  -  a Drawable
// =============================================================================
class Fireworks : public Drawable {                           // single inheritance
public:
    Fireworks() : GameObject("Fireworks"), tick_(0) {}
    void reset() { for (int i = 0; i < MAX; ++i) sparks_[i].active = false; tick_ = 0; }
    void update() {
        int alive = 0;
        for (int i = 0; i < MAX; ++i) {
            Spark& s = sparks_[i];
            if (!s.active) continue;
            ++alive;
            s.px = s.x; s.py = s.y;
            s.x += s.vx; s.y += s.vy;
            s.vy -= 0.14f; s.vx *= 0.97f; s.vy *= 0.97f;
            if (--s.life <= 0) s.active = false;
        }
        ++tick_;
        if (tick_ % 16 == 0 || alive < 50)
            burst(150.0f + Util::frand() * 900.0f, 300.0f + Util::frand() * 380.0f);
    }
    void draw() const override {
        glLineWidth(2.5f);
        glBegin(GL_LINES);
        for (int i = 0; i < MAX; ++i) {
            const Spark& s = sparks_[i];
            if (!s.active) continue;
            Renderer::color(s.col, static_cast<float>(s.life) / s.maxLife);
            glVertex2f(s.px, s.py); glVertex2f(s.x, s.y);
        }
        glEnd();
        glPointSize(5.0f);
        glBegin(GL_POINTS);
        for (int i = 0; i < MAX; ++i) {
            const Spark& s = sparks_[i];
            if (!s.active) continue;
            Renderer::color(s.col, static_cast<float>(s.life) / s.maxLife);
            glVertex2f(s.x, s.y);
        }
        glEnd();
    }
private:
    struct Spark {
        float x, y, px, py, vx, vy;
        Color col;
        int life, maxLife;
        bool active;
        Spark() : x(0), y(0), px(0), py(0), vx(0), vy(0), life(0), maxLife(1), active(false) {}
    };
    static const int MAX = 600;
    void burst(float cx, float cy) {
        static const Color palette[9] = {
            Color(1.0f, 0.85f, 0.0f), Color(0.0f, 1.0f, 1.0f), Color(1.0f, 0.1f, 0.6f),
            Color(0.2f, 1.0f, 0.2f),  Color(1.0f, 0.5f, 0.0f), Color(0.8f, 0.2f, 1.0f),
            Color(1.0f, 1.0f, 1.0f),  Color(0.2f, 0.8f, 1.0f), Color(1.0f, 0.2f, 0.2f)
        };
        int mainColor = std::rand() % 9, spawned = 0;
        for (int i = 0; i < MAX && spawned < 55; ++i) {
            if (sparks_[i].active) continue;
            Spark& s = sparks_[i];
            float ang = Util::frand() * 2.0f * Config::PI;
            float spd = 2.5f + Util::frand() * 8.5f;
            s.active = true; s.x = s.px = cx; s.y = s.py = cy;
            s.vx = std::cos(ang) * spd; s.vy = std::sin(ang) * spd;
            s.col = palette[(std::rand() % 2 == 0) ? mainColor : (std::rand() % 9)];
            s.maxLife = 35 + std::rand() % 35;
            s.life = s.maxLife;
            ++spawned;
        }
    }
    Spark sparks_[MAX];
    int tick_;
};

// =============================================================================
// 10. BOARD ELEMENTS: BoardElement -> Snake / Ladder -> MagicLadder
// =============================================================================
// [U3] MULTIPLE inheritance: a BoardElement is both Drawable and Loggable.
// Because both share the virtual base GameObject this is also HYBRID inheritance.
class BoardElement : public Drawable, public Loggable {
public:
    BoardElement(int from, int to) : GameObject("BoardElement"), from_(from), to_(to) {}
    virtual ~BoardElement() {}
    int from() const { return from_; }
    int to() const { return to_; }
    int destination() const { return to_; }
    virtual bool isSnake() const = 0;                         // pure virtual
    virtual bool grantsExtraTurn() const { return false; }    // may be overridden
    virtual Point pointAt(float t) const = 0;                 // path a token follows (0..1)
protected:                                                    // [U3] protected members
    int from_;                                                // cell that triggers the element
    int to_;                                                  // cell where the player ends up
};

class Snake : public BoardElement {                           // hierarchical: sibling of Ladder
public:
    // [U2] constructor overloading
    Snake(int head, int tail)
        : GameObject("Snake"), BoardElement(head, tail), body_(pickColor(head)) { check(); }
    Snake(int head, int tail, const Color& body)
        : GameObject("Snake"), BoardElement(head, tail), body_(body) { check(); }

    bool isSnake() const override { return true; }

    Point pointAt(float t) const override {
        Point a = Geometry::cellCenter(from_), b = Geometry::cellCenter(to_);
        Point d = b - a;
        float len = d.length();
        Point n(-d.y / len, d.x / len);
        float waves = 1.5f + len / 230.0f;
        float off = std::sin(t * waves * 2.0f * Config::PI) * 20.0f * std::sin(Config::PI * t);
        return a + d * t + n * off;
    }

    std::string describe() const override {
        std::ostringstream os;
        os << "Snake bite! " << from_ << " -> " << to_;
        return os.str();
    }

    void draw() const override {
        const int N = 64;
        Point p[N + 1], nr[N + 1];
        float hw[N + 1];
        for (int i = 0; i <= N; ++i) {
            float t = static_cast<float>(i) / N;
            p[i] = pointAt(t);
            hw[i] = 3.0f + 10.0f * std::pow(1.0f - t, 0.7f);
        }
        for (int i = 0; i <= N; ++i) {
            Point tan = p[i < N ? i + 1 : N] - p[i > 0 ? i - 1 : 0];
            float l = tan.length();
            if (l < 0.0001f) l = 1.0f;
            nr[i] = Point(-tan.y / l, tan.x / l);
        }
        for (int pass = 0; pass < 2; ++pass) {                // pass 0 = outline, 1 = body
            for (int i = 0; i < N; ++i) {
                float e = (pass == 0) ? 2.5f : 0.0f;
                Color c = (pass == 0) ? body_.scaled(0.35f)
                                      : (((i / 5) % 2 == 0) ? body_ : body_.mix(Color(1.0f, 1.0f, 0.6f), 0.35f));
                Renderer::color(c);
                Point a1 = p[i] - nr[i] * (hw[i] + e),         a2 = p[i] + nr[i] * (hw[i] + e);
                Point b1 = p[i + 1] - nr[i + 1] * (hw[i + 1] + e), b2 = p[i + 1] + nr[i + 1] * (hw[i + 1] + e);
                glBegin(GL_QUADS);
                glVertex2f(a1.x, a1.y); glVertex2f(a2.x, a2.y);
                glVertex2f(b2.x, b2.y); glVertex2f(b1.x, b1.y);
                glEnd();
            }
        }
        // head
        Point dir = p[0] - p[3];
        float dl = dir.length();
        if (dl < 0.0001f) dl = 1.0f;
        dir = dir * (1.0f / dl);
        Point side(-dir.y, dir.x);
        Point head = p[0] + dir * 4.0f;
        Renderer::color(body_.scaled(0.35f));
        Renderer::fillCircle(head, 15.0f);
        Renderer::color(body_);
        Renderer::fillCircle(head, 12.5f);
        Renderer::color(0.9f, 0.1f, 0.1f);                    // tongue
        Point tip = head + dir * 26.0f;
        Renderer::line(head + dir * 10.0f, tip, 2.0f);
        Renderer::line(tip, tip + dir * 6.0f + side * 4.0f, 1.6f);
        Renderer::line(tip, tip + dir * 6.0f - side * 4.0f, 1.6f);
        for (int s = -1; s <= 1; s += 2) {                    // eyes
            Point eye = head + dir * 3.0f + side * (6.0f * s);
            Renderer::color(1.0f, 1.0f, 1.0f);
            Renderer::fillCircle(eye, 3.8f, 16);
            Renderer::color(0.0f, 0.0f, 0.0f);
            Renderer::fillCircle(eye + dir * 1.0f, 1.9f, 12);
        }
    }

private:
    static Color pickColor(int seed) {
        static const Color palette[4] = { Color(0.20f, 0.65f, 0.25f), Color(0.88f, 0.45f, 0.15f),
                                          Color(0.55f, 0.30f, 0.75f), Color(0.15f, 0.60f, 0.72f) };
        return palette[seed % 4];
    }
    void check() const {                                      // [U4] exception from a constructor
        if (to_ >= from_) throw InvalidBoardException("a snake must slide DOWN (head above tail)");
    }
    Color body_;
};

class Ladder : public BoardElement {
public:
    Ladder(int bottom, int top)
        : GameObject("Ladder"), BoardElement(bottom, top),
          rail_(0.60f, 0.36f, 0.14f), rung_(0.78f, 0.55f, 0.25f) { check(); }

    bool isSnake() const override { return false; }

    Point pointAt(float t) const override {                   // straight climb
        Point a = Geometry::cellCenter(from_), b = Geometry::cellCenter(to_);
        return a + (b - a) * t;
    }

    std::string describe() const override {
        std::ostringstream os;
        os << "Ladder! " << from_ << " -> " << to_;
        return os.str();
    }

    void draw() const override {
        Point a = Geometry::cellCenter(from_), b = Geometry::cellCenter(to_);
        Point d = b - a;
        float len = d.length();
        Point u = d * (1.0f / len);
        Point n(-u.y, u.x);
        const float half = 11.0f;
        Renderer::color(rail_.scaled(0.45f));                 // outline
        Renderer::line(a + n * half, b + n * half, 8.0f);
        Renderer::line(a - n * half, b - n * half, 8.0f);
        Renderer::color(rail_);
        Renderer::line(a + n * half, b + n * half, 5.0f);
        Renderer::line(a - n * half, b - n * half, 5.0f);
        int rungs = static_cast<int>(len / 24.0f);
        for (int k = 1; k <= rungs; ++k) {
            Point c = a + u * (len * k / (rungs + 1));
            Renderer::color(rung_.scaled(0.5f));
            Renderer::line(c + n * half, c - n * half, 6.0f);
            Renderer::color(rung_);
            Renderer::line(c + n * half, c - n * half, 3.5f);
        }
    }

protected:                                                    // used by MagicLadder
    Ladder(int bottom, int top, const Color& rail, const Color& rung)
        : GameObject("Ladder"), BoardElement(bottom, top), rail_(rail), rung_(rung) { check(); }
private:
    void check() const {
        if (to_ <= from_) throw InvalidBoardException("a ladder must go UP");
    }
    Color rail_;
    Color rung_;
};

class MagicLadder : public Ladder {                           // [U3] multilevel inheritance
public:
    MagicLadder(int bottom, int top)
        : GameObject("MagicLadder"), Ladder(bottom, top, Color(1.0f, 0.78f, 0.15f), Color(1.0f, 0.92f, 0.45f)) {}
    bool grantsExtraTurn() const override { return true; }    // [U3] overriding
    std::string describe() const override {
        std::ostringstream os;
        os << "MAGIC ladder! " << from_ << " -> " << to_ << "  (extra turn)";
        return os.str();
    }
    void draw() const override {
        Ladder::draw();                                       // reuse the base class drawing
        Point a = Geometry::cellCenter(from_), b = Geometry::cellCenter(to_);
        for (int k = 0; k < 5; ++k) {
            float t = (k + 0.5f) / 5.0f;
            Point c = a + (b - a) * t;
            float tw = 0.5f + 0.5f * std::sin(Anim::now * 4.0f + k * 1.7f);
            Renderer::color(1.0f, 1.0f, 0.8f, 0.35f + 0.5f * tw);
            Renderer::fillCircle(c.x + 14.0f * std::sin(k * 2.3f), c.y, 2.0f + 2.5f * tw, 12);
        }
    }
};

// =============================================================================
// 11. BOARD
// =============================================================================
class Board {
public:
    explicit Board(int cells = Config::LAST_CELL) {            // [U2] dynamic initialisation
        if (cells != Config::LAST_CELL) throw InvalidBoardException("only the 10x10 board is supported");
        for (int i = 0; i <= Config::LAST_CELL; ++i) lookup_[i] = nullptr;
    }
    ~Board() {                                                // owns every element
        for (std::size_t i = 0; i < elements_.size(); ++i) delete elements_[i];   // [U2] delete, [U3] virtual dtor
    }
    Board(const Board&) = delete;
    Board& operator=(const Board&) = delete;

    void loadDefaultLayout();
    void addElement(BoardElement* e);

    const BoardElement* elementAt(int cell) const {
        return (cell >= 1 && cell <= Config::LAST_CELL) ? lookup_[cell] : nullptr;
    }
    void draw() const;

    friend class Game;                                        // [U3] friend class
private:
    std::vector<BoardElement*> elements_;
    BoardElement* lookup_[Config::LAST_CELL + 1];             // [U2] array of pointers
};

// [U2] function pointer type + table of factories
typedef BoardElement* (*ElementFactory)(int, int);
static BoardElement* makeSnake(int head, int tail)      { return new Snake(head, tail); }
static BoardElement* makeLadder(int bottom, int top)    { return new Ladder(bottom, top); }
static BoardElement* makeMagic(int bottom, int top)     { return new MagicLadder(bottom, top); }

struct LayoutRow { int from; int to; ElementFactory make; };

void Board::loadDefaultLayout() {
    static const LayoutRow layout[] = {
        { 35,  7, makeSnake  }, { 68, 29, makeSnake  }, { 87, 47, makeSnake }, { 99, 21, makeSnake },
        {  9, 28, makeLadder }, { 19, 44, makeLadder }, { 49, 67, makeMagic }, { 63, 85, makeLadder }
    };
    const int n = static_cast<int>(sizeof(layout) / sizeof(layout[0]));
    for (int i = 0; i < n; ++i) {
        BoardElement* e = layout[i].make(layout[i].from, layout[i].to);   // call through function pointer
        try {
            addElement(e);
        } catch (const InvalidBoardException&) {
            delete e;                                         // clean up, then pass the error upwards
            throw;                                            // [U4] re-throwing an exception
        }
    }
}

void Board::addElement(BoardElement* e) {
    if (!e) throw InvalidBoardException("null element");
    if (e->from() < 1 || e->from() > 99 || e->to() < 1 || e->to() > 99)
        throw InvalidBoardException("cells must lie between 1 and 99");
    for (std::size_t i = 0; i < elements_.size(); ++i) {
        const BoardElement* o = elements_[i];
        if (o->from() == e->from() || o->to() == e->to() || o->from() == e->to() || o->to() == e->from())
            throw InvalidBoardException("two elements share a cell");
    }
    elements_.push_back(e);
    lookup_[e->from()] = e;
}

void Board::draw() const {
    using namespace Config;
    const float W = GRID * CELL;
    Renderer::color(0.0f, 0.0f, 0.0f, 0.40f);                                   // soft shadow
    Renderer::fillRoundRect(BOARD_X - 6.0f, BOARD_Y - 22.0f, W + 28.0f, W + 28.0f, 18.0f);
    Renderer::color(0.46f, 0.27f, 0.12f);                                       // wooden frame
    Renderer::fillRoundRect(BOARD_X - 14.0f, BOARD_Y - 14.0f, W + 28.0f, W + 28.0f, 16.0f);
    Renderer::color(0.28f, 0.15f, 0.06f);
    Renderer::strokeRoundRect(BOARD_X - 14.0f, BOARD_Y - 14.0f, W + 28.0f, W + 28.0f, 16.0f, 2.0f);
    Renderer::color(0.35f, 0.20f, 0.08f);
    Renderer::fillRect(BOARD_X, BOARD_Y, W, W);

    for (int cell = 1; cell <= LAST_CELL; ++cell) {
        int row = 0, col = 0;
        Geometry::rowCol(cell, row, col);
        float x = BOARD_X + col * CELL, y = BOARD_Y + row * CELL;
        Color base = ((row + col) % 2 == 0) ? Color(0.98f, 0.93f, 0.80f) : Color(0.92f, 0.82f, 0.62f);
        const BoardElement* e = lookup_[cell];
        if (e) base = base.mix(e->isSnake() ? Color(0.95f, 0.35f, 0.30f) : Color(0.35f, 0.80f, 0.40f), 0.30f);
        if (cell == LAST_CELL) base = Color(1.0f, 0.85f, 0.30f);
        Renderer::color(base);
        Renderer::fillRect(x + 1.0f, y + 1.0f, CELL - 2.0f, CELL - 2.0f);
        Renderer::color(0.30f, 0.18f, 0.08f);
        Renderer::text(x + 6.0f, y + CELL - 16.0f, cell, fontTiny());
        if (cell == 1)         Renderer::text(x + 6.0f, y + 7.0f, "START", fontTiny());
        if (cell == LAST_CELL) Renderer::text(x + 6.0f, y + 7.0f, "FINISH", fontTiny());
    }
    // [U3] run-time polymorphism: every element draws itself through the base pointer
    for (int pass = 0; pass < 2; ++pass)                                        // ladders first, snakes on top
        for (std::size_t i = 0; i < elements_.size(); ++i)
            if (elements_[i]->isSnake() == (pass == 1)) elements_[i]->draw();
}

// =============================================================================
// 12. PLAYERS: Player -> Human / Bot -> LuckyBot
// =============================================================================
// [U3] Player is ABSTRACT (pure virtual functions) and inherits from two
// abstract bases -> multiple inheritance with a shared virtual base.
class Player : public Drawable, public Loggable {
public:
    // [U2] constructor overloading + default argument
    Player()
        : GameObject("Player"), position_(0), color_(1.0f, 0.2f, 0.2f), turns_(0), slot_(0), lift_(0.0f),
          screen_(Geometry::cellCenter(0)) { track(); }
    Player(const std::string& name, const Color& color, int startCell = 0)
        : GameObject(name), position_(startCell), color_(color), turns_(0), slot_(0), lift_(0.0f),
          screen_(Geometry::cellCenter(startCell)) { track(); }
    Player(const Player& o)                                   // [U2] copy constructor
        : GameObject(o), Drawable(), Loggable(), position_(o.position_), color_(o.color_),
          turns_(o.turns_), slot_(o.slot_), lift_(0.0f), screen_(o.screen_) { track(); }
    Player& operator=(const Player& o) {                      // [U2] this pointer, self-assignment check
        if (this != &o) {
            GameObject::operator=(o);
            position_ = o.position_; color_ = o.color_; turns_ = o.turns_;
            slot_ = o.slot_; screen_ = o.screen_;
        }
        return *this;
    }
    virtual ~Player() {                                       // [U2] destructor, [U3] virtual
        --alive_;
        std::cout << "[~Player] " << name() << " released\n";
    }

    // [U2] static members
    static int createdCount() { return created_; }
    static int aliveCount()   { return alive_; }

    // --- inline accessors (encapsulation: data stays private) ---
    int position() const { return position_; }
    int turns() const { return turns_; }
    const Color& color() const { return color_; }
    Point screenPos() const { return screen_; }
    void setScreenPos(const Point& p) { screen_ = p; }
    void setLift(float l) { lift_ = l; }
    void setSlot(int s) { slot_ = s; }

    Player& reset() {                                         // [U2] returns *this -> chaining
        position_ = 0; turns_ = 0; lift_ = 0.0f;
        screen_ = Geometry::cellCenter(0);
        return *this;
    }

    void moveTo(int cell) {
        if (cell < 0 || cell > Config::LAST_CELL) throw InvalidMoveException(position_, cell - position_);
        position_ = cell;
    }

    // [U3] operator overloading
    Player& operator+=(int steps) {                           // binary: advance the token
        if (steps < 0 || position_ + steps > Config::LAST_CELL) throw InvalidMoveException(position_, steps);
        position_ += steps;
        return *this;
    }
    Player& operator++() { ++turns_; return *this; }          // unary (prefix): count a turn
    bool operator<(const Player& o) const { return position_ < o.position_; }   // binary: ranking

    // --- polymorphic interface (the Game only talks to Player*) ---
    virtual int rollDice(Dice& d) { return d.roll(); }        // [U3] virtual, overridden by LuckyBot
    virtual bool isAutomatic() const = 0;
    virtual PlayerKind kind() const = 0;
    virtual std::string label() const = 0;
    virtual Player* clone() const = 0;                        // "virtual copy constructor"

    void draw() const override {
        Point o = slotOffset();
        const float s = 0.85f;
        float bx = screen_.x + o.x, by = screen_.y + o.y - 6.0f;
        Renderer::color(0.0f, 0.0f, 0.0f, 0.30f);             // shadow stays on the ground
        Renderer::fillEllipse(bx, by - 2.0f, 11.0f * s, 4.5f * s);
        float ly = by + lift_;
        Renderer::color(color_.scaled(0.6f));
        Renderer::fillEllipse(bx, ly, 11.0f * s, 5.0f * s);
        Renderer::color(color_);
        glBegin(GL_TRIANGLES);
        glVertex2f(bx - 9.0f * s, ly); glVertex2f(bx + 9.0f * s, ly); glVertex2f(bx, ly + 20.0f * s);
        glEnd();
        Renderer::fillCircle(bx, ly + 24.0f * s, 7.5f * s);
        Renderer::color(color_.scaled(0.45f));
        Renderer::strokeCircle(bx, ly + 24.0f * s, 7.5f * s, 1.5f, 24);
        Renderer::color(1.0f, 1.0f, 1.0f, 0.6f);
        Renderer::fillCircle(bx - 2.5f * s, ly + 26.0f * s, 2.4f * s, 12);
    }

    std::string describe() const override {
        std::ostringstream os;                                // [U5] memory as a stream
        os << name() << " [" << label() << "] at cell " << position_ << " after " << turns_ << " turns";
        return os.str();
    }

    // [U3] friend functions: allowed to read private data
    friend std::ostream& operator<<(std::ostream& out, const Player& p);
    friend std::istream& operator>>(std::istream& in, Player& p);
    friend void printPlayerSummary(const Player& p);

protected:                                                    // [U3] visible to derived classes
    Point slotOffset() const {
        static const float ox[4] = { -12.0f, 12.0f, -12.0f, 12.0f };
        static const float oy[4] = {  -9.0f, -9.0f,   5.0f,  5.0f };
        int s = Util::clampValue(slot_, 0, 3);
        return Point(ox[s], oy[s]);
    }
    Point headPos() const {
        Point o = slotOffset();
        return Point(screen_.x + o.x, screen_.y + o.y - 6.0f + lift_ + 24.0f * 0.85f);
    }

private:
    void track() { ++created_; ++alive_; }
    int   position_;
    Color color_;
    int   turns_;
    int   slot_;
    float lift_;
    Point screen_;
    static int created_;
    static int alive_;
};
int Player::created_ = 0;
int Player::alive_ = 0;

class HumanPlayer : public Player {                           // [U3] single inheritance
public:
    HumanPlayer(const std::string& name, const Color& color, int start = 0)
        : GameObject(name), Player(name, color, start) {}
    bool isAutomatic() const override { return false; }
    PlayerKind kind() const override { return PlayerKind::Human; }
    std::string label() const override { return "HUMAN"; }
    Player* clone() const override { return new HumanPlayer(*this); }
};

class BotPlayer : public Player {                             // [U3] hierarchical: sibling of HumanPlayer
public:
    BotPlayer(const std::string& name, const Color& color, int start = 0)
        : GameObject(name), Player(name, color, start) {}
    bool isAutomatic() const override { return true; }
    PlayerKind kind() const override { return PlayerKind::Bot; }
    std::string label() const override { return "BOT"; }
    Player* clone() const override { return new BotPlayer(*this); }
    void draw() const override {                              // [U3] overriding + calling the base version
        Player::draw();
        Point h = headPos();
        Renderer::color(0.85f, 0.95f, 1.0f);
        Renderer::line(h.x, h.y + 6.0f, h.x, h.y + 13.0f, 1.8f);
        Renderer::fillCircle(h.x, h.y + 14.0f, 2.6f, 12);
    }
};

class LuckyBotPlayer : public BotPlayer {                     // [U3] multilevel: Player -> Bot -> LuckyBot
public:
    LuckyBotPlayer(const std::string& name, const Color& color, int start = 0)
        : GameObject(name), BotPlayer(name, color, start) {}
    int rollDice(Dice& d) override {                          // rolls twice, keeps the better roll
        int a = d.roll(), b = d.roll();
        return Util::maxOf(a, b);                             // [U4] function template
    }
    PlayerKind kind() const override { return PlayerKind::LuckyBot; }
    std::string label() const override { return "LUCKY BOT"; }
    Player* clone() const override { return new LuckyBotPlayer(*this); }
    void draw() const override {
        BotPlayer::draw();
        Point h = headPos();
        Renderer::color(1.0f, 0.85f, 0.15f);
        glBegin(GL_QUADS);                                    // golden star-ish diamond on the antenna
        glVertex2f(h.x, h.y + 22.0f); glVertex2f(h.x + 5.0f, h.y + 16.0f);
        glVertex2f(h.x, h.y + 10.0f); glVertex2f(h.x - 5.0f, h.y + 16.0f);
        glEnd();
    }
};

// --- friend function definitions -------------------------------------------
std::ostream& operator<<(std::ostream& out, const Player& p) {     // [U5] insertion operator
    out << static_cast<int>(p.kind()) << ' ' << Util::encodeName(p.name()) << ' '
        << p.position_ << ' ' << p.turns_ << ' ' << p.color_.r << ' ' << p.color_.g << ' ' << p.color_.b;
    return out;
}

std::istream& operator>>(std::istream& in, Player& p) {            // [U5] extraction operator
    int k = 0, pos = 0, turns = 0;
    std::string nm;
    float r = 0, g = 0, b = 0;
    if (!(in >> k >> nm >> pos >> turns >> r >> g >> b)) return in;
    if (k != static_cast<int>(p.kind()) || pos < 0 || pos > Config::LAST_CELL || turns < 0) {
        in.setstate(std::ios::failbit);                            // [U5] stream error state
        return in;
    }
    p.setName(Util::decodeName(nm));
    p.position_ = pos; p.turns_ = turns; p.color_ = Color(r, g, b);
    p.screen_ = Geometry::cellCenter(pos);
    return in;
}

void printPlayerSummary(const Player& p) {
    std::cout << "---- final summary --------------------\n"
              << " name     : " << p.name() << " (" << p.label() << ")\n"
              << " cell     : " << p.position_ << "\n"
              << " turns    : " << p.turns_ << "\n"
              << " objects alive/created: " << Player::aliveCount() << "/" << Player::createdCount() << "\n"
              << "---------------------------------------\n";
}

// factory: returns a base-class pointer to the right derived object
Player* makePlayer(PlayerKind k, const std::string& name, const Color& c) {
    switch (k) {
        case PlayerKind::Human:    return new HumanPlayer(name, c);
        case PlayerKind::Bot:      return new BotPlayer(name, c);
        case PlayerKind::LuckyBot: return new LuckyBotPlayer(name, c);
    }
    throw GameException("unknown player kind");
}

inline Color playerColor(int i) {
    static const Color palette[4] = { Color(0.92f, 0.25f, 0.25f), Color(0.22f, 0.52f, 0.96f),
                                      Color(0.25f, 0.80f, 0.38f), Color(0.98f, 0.76f, 0.15f) };
    return palette[Util::clampValue(i, 0, 3)];
}

// [U2] pointer-to-pointer parameter: sorts an array of Player* (leader first)
void rankPlayers(Player** arr, int n) {
    for (int i = 0; i < n; ++i)
        for (int j = i + 1; j < n; ++j)
            if (*arr[i] < *arr[j]) Util::swapValues(arr[i], arr[j]);
}

// =============================================================================
// 13. FILE HELPERS                                  [U5]
// =============================================================================
GameStats loadStats(const char* path) {
    GameStats s = { 0, 0, 0, 0 };
    std::ifstream in(path, std::ios::in | std::ios::binary);
    if (!in.is_open()) return s;                                   // first run: no file yet
    in.seekg(0, std::ios::end);                                    // file pointer: jump to end ...
    std::streamoff size = in.tellg();                              // ... read its position = file size
    in.seekg(0, std::ios::beg);
    if (size != static_cast<std::streamoff>(sizeof(GameStats)))
        throw FileIOException(std::string(path) + " has the wrong size");
    in.read(reinterpret_cast<char*>(&s), sizeof(s));               // primitive (binary) data
    if (!in) throw FileIOException(std::string("could not read ") + path);
    return s;
}

void saveStats(const char* path, const GameStats& s) {
    std::ofstream out(path, std::ios::out | std::ios::binary | std::ios::trunc);
    if (!out.is_open()) throw FileIOException(std::string("cannot open ") + path);
    out.write(reinterpret_cast<const char*>(&s), sizeof(s));
    if (!out) throw FileIOException(std::string("could not write ") + path);
}

void appendHistory(const char* path, const Player& winner, int players) {
    std::ofstream out(path, std::ios::out | std::ios::app);        // append mode
    if (!out.is_open()) throw FileIOException(std::string("cannot open ") + path);
    out << winner.name() << ',' << winner.label() << ',' << winner.turns() << ',' << players << '\n';
    if (!out) throw FileIOException(std::string("could not write ") + path);
}

// =============================================================================
// 14. GAME  (controller: owns the board, the players and the state machine)
// =============================================================================
typedef void (*EventHandler)(const std::string&);                  // [U2] function pointer type

class Game {
public:
    Game(int numPlayers, int numBots);
    ~Game();
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    void setEventHandler(EventHandler h) { handler_ = h; }
    void update(float dt);
    void render() const;
    void onClick(float wx, float wy);
    void onKey(unsigned char key);

private:
    // ---- setup / helpers
    void buildPlayers(int numPlayers, int numBots);
    void destroyPlayers();
    void say(const std::string& msg);
    Player* cur() const { return players_[current_]; }
    bool canHumanRoll() const { return state_ == GameState::WaitingRoll && !cur()->isAutomatic(); }
    int  countBots() const;
    int  rankOf(int i) const;
    std::string promptText() const;
    // ---- game flow
    void beginRoll();
    void startMove();
    void updateMove(float dt);
    void arrived();
    void startSlide(const BoardElement* e);
    void updateSlide(float dt);
    void endTurn(bool extra);
    void nextTurn();
    void declareWinner(Player* w);
    void restart();
    void recordResult(const Player& w);
    void saveGame(const std::string& path) const;
    void loadGame(const std::string& path);
    // ---- drawing
    void drawBackground() const;
    void drawTokens() const;
    void drawPanel() const;
    void drawCards() const;
    void drawDiceZone() const;
    void drawLog() const;
    void drawVictory() const;

    Board        board_;
    Player*      players_[Config::MAX_PLAYERS];                    // [U2] array of pointers
    int          count_;
    int          current_;
    Dice         dice_;
    GameState    state_;
    float        timer_;
    float        lastFlip_;
    int          roll_;
    int          shownFace_;
    std::vector<int> route_;
    std::size_t  routeIdx_;
    float        hopT_;
    Point        hopFrom_;
    const BoardElement* slide_;
    float        slideT_;
    float        slideDur_;
    bool         extraTurn_;
    MessageLog   log_;
    FixedLog<int, 8> rolls_;                                       // [U4] same template, other type
    EventHandler handler_;
    Fireworks    fireworks_;
    Player*      champion_;
    GameStats    stats_;
};

Game::Game(int numPlayers, int numBots)
    : board_(), count_(0), current_(0), dice_(), state_(GameState::WaitingRoll), timer_(0.0f), lastFlip_(0.0f),
      roll_(1), shownFace_(1), routeIdx_(0), hopT_(0.0f), slide_(nullptr), slideT_(0.0f), slideDur_(1.0f),
      extraTurn_(false), handler_(nullptr), champion_(nullptr) {
    for (int i = 0; i < Config::MAX_PLAYERS; ++i) players_[i] = nullptr;
    stats_.gamesPlayed = stats_.humanWins = stats_.botWins = stats_.totalTurns = 0;
    board_.loadDefaultLayout();                                    // may throw InvalidBoardException
    buildPlayers(numPlayers, numBots);
    try { stats_ = loadStats(Config::STATS_FILE); }
    catch (const FileIOException& e) { std::cerr << e.what() << " - starting fresh statistics\n"; }
    say("Welcome! First player to reach 100 wins.");
}

Game::~Game() {
    std::cout << "\n[Game] closing - dice rolled " << Dice::totalRolls() << " times. Last events:\n";
    log_.dump();
    destroyPlayers();
    delete champion_;
}

void Game::buildPlayers(int numPlayers, int numBots) {
    const int firstBot = numPlayers - numBots;
    for (int i = 0; i < numPlayers; ++i) {
        PlayerKind k = PlayerKind::Human;
        std::string prefix = "Player ";
        if (i >= firstBot) {
            bool lucky = ((i - firstBot) % 2 == 1);
            k = lucky ? PlayerKind::LuckyBot : PlayerKind::Bot;
            prefix = lucky ? "Lucky " : "Bot ";
        }
        players_[i] = makePlayer(k, prefix + Util::str(i + 1), playerColor(i));   // base pointer <- derived object
        players_[i]->setSlot(i);
    }
    count_ = numPlayers;
}

void Game::destroyPlayers() {
    for (int i = 0; i < Config::MAX_PLAYERS; ++i) {
        delete players_[i];                                        // [U3] virtual destructor runs the right one
        players_[i] = nullptr;
    }
}

void Game::say(const std::string& msg) {
    log_.add(msg);
    if (handler_) handler_(msg);                                   // call through a function pointer
}

int Game::countBots() const {
    int n = 0;
    for (int i = 0; i < count_; ++i)
        if (dynamic_cast<const BotPlayer*>(players_[i])) ++n;      // [U2] pointer to derived class (LuckyBot counts too)
    return n;
}

int Game::rankOf(int i) const {
    int r = 1;
    for (int j = 0; j < count_; ++j) if (*players_[i] < *players_[j]) ++r;   // uses operator<
    return r;
}

// ---------------------------------------------------------------- game flow
void Game::beginRoll() {
    Player& p = *players_[current_];
    ++p;
    roll_ = p.rollDice(dice_);

    // A six grants an extra turn
    extraTurn_ = (roll_ == 6);

    state_ = GameState::DiceRolling;
    timer_ = 0.0f;
    lastFlip_ = 0.0f;
    say(p.name() + " rolls the dice...");
}

void Game::startMove() {
    Player& p = *players_[current_];
    shownFace_ = roll_;
    rolls_.push(roll_);
    say(p.name() + " rolled a " + Util::str(roll_));
    try {
        int from = p.position();
        p += roll_;                                                // throws if the roll overshoots 100
        route_.clear();
        for (int c = from + 1; c <= p.position(); ++c) route_.push_back(c);
        routeIdx_ = 0; hopT_ = 0.0f;
        hopFrom_ = Geometry::cellCenter(from);
        state_ = GameState::Moving;
    } catch (const InvalidMoveException& e) {                      // [U4] most specific handler first
        say(p.name() + " needs an exact roll to finish!");
        endTurn(false);
    } catch (const GameException& e) {                             // [U4] then the base class
        say(std::string("Game error: ") + e.what());
        endTurn(false);
    }
}

void Game::updateMove(float dt) {
    Player& p = *players_[current_];
    hopT_ += dt / Config::HOP_TIME;
    Point target = Geometry::cellCenter(route_[routeIdx_]);
    if (hopT_ >= 1.0f) {
        p.setScreenPos(target);
        p.setLift(0.0f);
        hopFrom_ = target;
        hopT_ = 0.0f;
        if (++routeIdx_ >= route_.size()) arrived();
    } else {
        float t = Util::easeInOut(hopT_);
        p.setScreenPos(Point(Util::lerp(hopFrom_.x, target.x, t), Util::lerp(hopFrom_.y, target.y, t)));
        p.setLift(std::sin(Config::PI * hopT_) * 16.0f);
    }
}

void Game::arrived() {
    Player& p = *players_[current_];
    if (p.position() == Config::LAST_CELL) { declareWinner(&p); return; }
    const BoardElement* e = board_.elementAt(p.position());
    if (e) startSlide(e);
else endTurn(extraTurn_);
}

void Game::startSlide(const BoardElement* e) {
    slide_ = e;
    slideT_ = 0.0f;
    slideDur_ = e->isSnake() ? 1.5f : 1.1f;
    state_ = GameState::Sliding;
    say(players_[current_]->name() + ": " + e->describe());        // virtual call: Snake / Ladder / MagicLadder
}

void Game::updateSlide(float dt) {
    Player& p = *players_[current_];
    slideT_ += dt / slideDur_;
    float t = Util::clampValue(slideT_, 0.0f, 1.0f);
    p.setScreenPos(slide_->pointAt(Util::easeInOut(t)));
    p.setLift(0.0f);

    if (slideT_ >= 1.0f) {
        p.moveTo(slide_->destination());
        p.setScreenPos(Geometry::cellCenter(p.position()));

        bool extra = slide_->grantsExtraTurn() || extraTurn_;

        slide_ = nullptr;
        endTurn(extra);
    }
}

void Game::endTurn(bool extra) {
    state_ = GameState::TurnPause;
    timer_ = 0.0f;
    extraTurn_ = extra;
}

void Game::nextTurn() {
    if (extraTurn_) say(players_[current_]->name() + " gets an extra turn!");
    else current_ = (current_ + 1) % count_;
    extraTurn_ = false;
    state_ = GameState::WaitingRoll;
    timer_ = 0.0f;
}

void Game::declareWinner(Player* w) {
    state_ = GameState::GameOver;
    delete champion_;
    champion_ = w->clone();                                        // virtual copy: survives a restart
    say(w->name() + " reaches 100 and WINS!");
    recordResult(*w);
    printPlayerSummary(*champion_);                                // friend function
    fireworks_.reset();
}

void Game::recordResult(const Player& w) {
    try {
        stats_ = loadStats(Config::STATS_FILE);
        ++stats_.gamesPlayed;
        if (w.isAutomatic()) ++stats_.botWins; else ++stats_.humanWins;
        stats_.totalTurns += w.turns();
        saveStats(Config::STATS_FILE, stats_);
        appendHistory(Config::HISTORY_FILE, w, count_);
    } catch (const FileIOException& e) {                           // [U5] error handling in file I/O
        say(e.what());
    }
}

void Game::restart() {
    for (int i = 0; i < count_; ++i) players_[i]->reset();         // chained through Player&
    current_ = 0;
    state_ = GameState::WaitingRoll;
    timer_ = 0.0f; extraTurn_ = false; slide_ = nullptr;
    rolls_.clear();
    fireworks_.reset();
    say("New game - good luck!");
}

void Game::saveGame(const std::string& path) const {
    std::ofstream out(path.c_str());
    if (!out.is_open()) throw FileIOException("cannot open " + path + " for writing");
    out << "SNAKELADDER 1\n" << count_ << ' ' << current_ << '\n';
    for (int i = 0; i < count_; ++i) out << *players_[i] << '\n';  // uses overloaded operator<<
    out.flush();
    if (!out.good()) throw FileIOException("write failed: " + path);
}

void Game::loadGame(const std::string& path) {
    std::ifstream in(path.c_str());
    if (!in.is_open()) throw FileIOException("no save file found (" + path + ")");
    std::string magic;
    int version = 0, n = 0, cur = 0;
    in >> magic >> version >> n >> cur;
    if (!in || magic != "SNAKELADDER" || version != 1) throw FileIOException("not a valid save file");
    if (n < 2 || n > Config::MAX_PLAYERS || cur < 0 || cur >= n) throw FileIOException("save file is corrupt");

    Player* fresh[Config::MAX_PLAYERS] = {};
    try {
        for (int i = 0; i < n; ++i) {
            std::streampos mark = in.tellg();                      // remember the file position ...
            int k = -1;
            in >> k;                                               // ... peek at the player kind ...
            if (!in) throw FileIOException("unreadable player record");
            in.seekg(mark);                                        // ... and jump back
            fresh[i] = makePlayer(static_cast<PlayerKind>(k), "?", playerColor(i));
            in >> *fresh[i];                                       // overloaded operator>>
            if (!in) throw FileIOException("bad player record #" + Util::str(i + 1));
            fresh[i]->setSlot(i);
        }
    } catch (...) {                                                // [U4] catch-all: clean up, then rethrow
        for (int i = 0; i < Config::MAX_PLAYERS; ++i) delete fresh[i];
        throw;
    }
    destroyPlayers();
    for (int i = 0; i < n; ++i) players_[i] = fresh[i];
    count_ = n; current_ = cur;
    state_ = GameState::WaitingRoll;
    timer_ = 0.0f; extraTurn_ = false; slide_ = nullptr;
}

// ---------------------------------------------------------------- input
void Game::onClick(float wx, float wy) {
    if (state_ == GameState::GameOver) { restart(); return; }
    if (!canHumanRoll()) return;
    const float dieX = Config::PANEL_X + 75.0f, dieY = 292.0f;
    bool onDie = std::fabs(wx - dieX) < 50.0f && std::fabs(wy - dieY) < 50.0f;
    bool onBtn = wx >= Config::PANEL_X + 160.0f && wx <= Config::PANEL_X + 370.0f && wy >= 262.0f && wy <= 310.0f;
    if (onDie || onBtn) beginRoll();
}

void Game::onKey(unsigned char key) {
    switch (key) {
        case ' ': case 13: case 'r': case 'R':
            if (state_ == GameState::GameOver) restart();
            else if (canHumanRoll()) beginRoll();
            break;
        case 'n': case 'N':
            restart();
            break;
        case 's': case 'S':
            if (state_ != GameState::WaitingRoll) { say("Save while waiting to roll."); break; }
            try { saveGame(Config::SAVE_FILE); say("Game saved to " + std::string(Config::SAVE_FILE)); }
            catch (const FileIOException& e) { say(e.what()); }
            catch (const GameException& e)   { say(e.what()); }
            break;
        case 'l': case 'L':
            if (state_ != GameState::WaitingRoll) { say("Load while waiting to roll."); break; }
            try { loadGame(Config::SAVE_FILE); say("Game loaded."); }
            catch (const FileIOException& e) { say(e.what()); }
            catch (const GameException& e)   { say(e.what()); }
            catch (const std::exception& e)  { say(std::string("Unexpected: ") + e.what()); }
            break;
        case 27:
            std::exit(0);
        default:
            break;
    }
}

// ---------------------------------------------------------------- update
void Game::update(float dt) {
    Anim::now += dt;
    switch (state_) {
        case GameState::WaitingRoll:
            if (cur()->isAutomatic()) {                            // bots roll on their own
                timer_ += dt;
                if (timer_ >= Config::BOT_DELAY) beginRoll();
            }
            break;
        case GameState::DiceRolling:
            timer_ += dt;
            if (timer_ - lastFlip_ > 0.07f) { lastFlip_ = timer_; shownFace_ = 1 + std::rand() % 6; }
            if (timer_ >= Config::ROLL_TIME) startMove();
            break;
        case GameState::Moving:    updateMove(dt); break;
        case GameState::Sliding:   updateSlide(dt); break;
        case GameState::TurnPause:
            timer_ += dt;
            if (timer_ >= Config::PAUSE_TIME) nextTurn();
            break;
        case GameState::GameOver:  fireworks_.update(); break;
    }
}

// ---------------------------------------------------------------- drawing
std::string Game::promptText() const {
    const Player& p = *cur();
    switch (state_) {
        case GameState::WaitingRoll: return p.isAutomatic() ? p.name() + " is thinking..." : p.name() + ", it's your turn!";
        case GameState::DiceRolling: return "Rolling the dice...";
        case GameState::Moving:      return p.name() + " is moving...";
        case GameState::Sliding:     return (slide_ && slide_->isSnake()) ? "Ssssnake!" : "Climbing up!";
        case GameState::TurnPause:   return "...";
        case GameState::GameOver:    return "Game over!";
    }
    return "";
}

void Game::drawBackground() const {
    glBegin(GL_QUADS);
    Renderer::color(0.13f, 0.17f, 0.32f);
    glVertex2f(0.0f, static_cast<float>(Config::WORLD_H)); glVertex2f(static_cast<float>(Config::WORLD_W), static_cast<float>(Config::WORLD_H));
    Renderer::color(0.04f, 0.05f, 0.12f);
    glVertex2f(static_cast<float>(Config::WORLD_W), 0.0f); glVertex2f(0.0f, 0.0f);
    glEnd();
}

void Game::drawTokens() const {
    if ((state_ == GameState::WaitingRoll || state_ == GameState::DiceRolling) && cur()->position() > 0) {
        int row = 0, col = 0;
        Geometry::rowCol(cur()->position(), row, col);
        Renderer::color(cur()->color(), 0.22f + 0.15f * std::sin(Anim::now * 5.0f));
        Renderer::fillRect(Config::BOARD_X + col * Config::CELL + 1.0f, Config::BOARD_Y + row * Config::CELL + 1.0f,
                           Config::CELL - 2.0f, Config::CELL - 2.0f);
    }
    // upper tokens first so the lower ones overlap them naturally
    static const int order[4] = { 2, 3, 0, 1 };
    for (int k = 0; k < 4; ++k)
        if (order[k] < count_) players_[order[k]]->draw();         // [U3] polymorphic draw
}

void Game::drawCards() const {
    using namespace Config;
    for (int i = 0; i < count_; ++i) {
        const Player& p = *players_[i];
        float top = 620.0f - i * 66.0f;
        bool active = (i == current_ && state_ != GameState::GameOver);
        Renderer::color(active ? Color(0.18f, 0.24f, 0.42f) : Color(0.11f, 0.15f, 0.28f));
        Renderer::fillRoundRect(PANEL_X, top - 58.0f, PANEL_W, 58.0f, 12.0f);
        Renderer::color(p.color(), active ? 1.0f : 0.35f);
        Renderer::strokeRoundRect(PANEL_X, top - 58.0f, PANEL_W, 58.0f, 12.0f, active ? 3.0f : 1.5f);
        // token badge
        Renderer::color(p.color().scaled(0.5f));
        Renderer::fillCircle(PANEL_X + 34.0f, top - 29.0f, 19.0f);
        Renderer::color(p.color());
        Renderer::fillCircle(PANEL_X + 34.0f, top - 29.0f, 16.0f);
        Renderer::color(1.0f, 1.0f, 1.0f);
        Renderer::textCentered(PANEL_X + 34.0f, top - 35.0f, Util::str(i + 1), fontBody());
        // name + kind
        Renderer::color(1.0f, 1.0f, 1.0f);
        Renderer::text(PANEL_X + 64.0f, top - 25.0f, p.name(), fontBody());
        Renderer::color(0.60f, 0.70f, 0.92f);
        Renderer::text(PANEL_X + 64.0f, top - 46.0f, p.label(), fontTiny());
        // numbers
        std::ostringstream cell;                                   // [U5] memory as a stream
        if (p.position() == 0) cell << "Start"; else cell << "Cell " << p.position();
        Renderer::color(0.95f, 0.95f, 1.0f);
        Renderer::text(PANEL_X + 290.0f, top - 25.0f, cell.str(), fontBody());
        Renderer::color(0.60f, 0.70f, 0.92f);
        Renderer::text(PANEL_X + 290.0f, top - 46.0f, "Turns: " + Util::str(p.turns()), fontTiny());
        Renderer::color(1.0f, 0.85f, 0.25f);
        Renderer::textRight(PANEL_X + PANEL_W - 16.0f, top - 33.0f, "#" + Util::str(rankOf(i)), fontBig());
    }
}

void Game::drawDiceZone() const {
    using namespace Config;
    const float dieX = PANEL_X + 75.0f, dieY = 292.0f;
    float tilt = 0.0f, sx = 0.0f, sy = 0.0f;
    if (state_ == GameState::DiceRolling) {
        tilt = std::sin(Anim::now * 38.0f) * 16.0f;
        sx = std::sin(Anim::now * 47.0f) * 5.0f;
        sy = std::cos(Anim::now * 41.0f) * 5.0f;
    }
    Dice::drawFace(dieX + sx, dieY + sy, 88.0f, shownFace_, tilt);

    Renderer::color(0.95f, 0.95f, 1.0f);
    Renderer::text(PANEL_X + 160.0f, 340.0f, promptText(), fontBody());

    bool enabled = canHumanRoll();
    float pulse = 0.5f + 0.5f * std::sin(Anim::now * 6.0f);
    Renderer::color(enabled ? Color(0.18f, 0.62f, 0.34f).mix(Color(0.30f, 0.80f, 0.45f), pulse) : Color(0.25f, 0.28f, 0.38f));
    Renderer::fillRoundRect(PANEL_X + 160.0f, 262.0f, 210.0f, 48.0f, 12.0f);
    Renderer::color(1.0f, 1.0f, 1.0f, enabled ? 0.9f : 0.2f);
    Renderer::strokeRoundRect(PANEL_X + 160.0f, 262.0f, 210.0f, 48.0f, 12.0f, 2.0f);
    Renderer::color(1.0f, 1.0f, 1.0f, enabled ? 1.0f : 0.45f);
    Renderer::textCentered(PANEL_X + 265.0f, 279.0f, "ROLL DICE", fontBody());

    std::ostringstream os;
    os << "Recent rolls:";
    for (std::size_t i = rolls_.size(); i > 0; --i) os << ' ' << rolls_.fromNewest(i - 1);
    Renderer::color(0.60f, 0.70f, 0.92f);
    Renderer::text(PANEL_X + 160.0f, 240.0f, os.str(), fontTiny());
}

void Game::drawLog() const {
    using namespace Config;
    Renderer::color(0.08f, 0.10f, 0.20f, 0.9f);
    Renderer::fillRoundRect(PANEL_X, 40.0f, PANEL_W, 170.0f, 12.0f);
    Renderer::color(0.35f, 0.42f, 0.62f);
    Renderer::strokeRoundRect(PANEL_X, 40.0f, PANEL_W, 170.0f, 12.0f, 1.5f);
    Renderer::color(1.0f, 0.85f, 0.25f);
    Renderer::text(PANEL_X + 14.0f, 188.0f, "EVENT LOG", fontTiny());
    for (std::size_t i = 0; i < log_.size(); ++i) {
        Renderer::color(1.0f, 1.0f, 1.0f, i == 0 ? 1.0f : 0.78f - 0.07f * static_cast<float>(i));
        Renderer::text(PANEL_X + 14.0f, 166.0f - 20.0f * static_cast<float>(i), log_.fromNewest(i), fontTiny());
    }
}

void Game::drawPanel() const {
    using namespace Config;
    Renderer::color(1.0f, 0.85f, 0.25f);
    Renderer::textCentered(PANEL_X + PANEL_W * 0.5f, 685.0f, "SNAKES & LADDERS", fontBig());
    std::ostringstream os;
    os << count_ << " players";
    int bots = countBots();
    if (bots > 0) os << " (" << bots << (bots == 1 ? " bot)" : " bots)");
    os << "  |  " << board_.elements_.size() << " snakes & ladders";   // friend class: reads Board's private data
    Renderer::color(0.65f, 0.72f, 0.92f);
    Renderer::textCentered(PANEL_X + PANEL_W * 0.5f, 655.0f, os.str(), fontTiny());
    drawCards();
    drawDiceZone();
    drawLog();
    Renderer::color(0.55f, 0.62f, 0.82f);
    Renderer::textCentered(PANEL_X + PANEL_W * 0.5f, 18.0f,
                           "SPACE/click = roll    S = save    L = load    N = new game    ESC = quit", fontTiny());
}

void Game::drawVictory() const {
    using namespace Config;
    Renderer::color(0.0f, 0.0f, 0.0f, 0.55f);
    Renderer::fillRect(0.0f, 0.0f, static_cast<float>(WORLD_W), static_cast<float>(WORLD_H));
    fireworks_.draw();

    const float bx = 100.0f, by = 160.0f, bw = 540.0f, bh = 380.0f, cx = bx + bw * 0.5f;
    Renderer::color(0.08f, 0.10f, 0.22f, 0.94f);
    Renderer::fillRoundRect(bx, by, bw, bh, 20.0f);
    Renderer::color(1.0f, 0.85f, 0.0f);
    Renderer::strokeRoundRect(bx, by, bw, bh, 20.0f, 4.0f);
    Renderer::color(1.0f, 0.5f, 0.0f);
    Renderer::strokeRoundRect(bx + 7.0f, by + 7.0f, bw - 14.0f, bh - 14.0f, 16.0f, 1.5f);

    Renderer::color(1.0f, 0.85f, 0.0f);
    Renderer::textCentered(cx, by + bh - 55.0f, "*** VICTORY! ***", fontBig());
    if (champion_) {
        Renderer::color(champion_->color().mix(Color(1.0f, 1.0f, 1.0f), 0.25f));
        Renderer::textCentered(cx, by + bh - 100.0f,
                               champion_->name() + " wins in " + Util::str(champion_->turns()) + " turns!", fontBig());
    }
    Player* ranked[Config::MAX_PLAYERS] = {};
    for (int i = 0; i < count_; ++i) ranked[i] = players_[i];
    rankPlayers(ranked, count_);                                   // pointer-to-pointer
    Renderer::color(0.0f, 1.0f, 1.0f);
    Renderer::textCentered(cx, by + bh - 140.0f, "FINAL STANDINGS", fontBody());
    for (int i = 0; i < count_; ++i) {
        std::ostringstream line;
        line << (i + 1) << ".  " << ranked[i]->name() << "   -   cell " << ranked[i]->position();
        Renderer::color(ranked[i]->color().mix(Color(1.0f, 1.0f, 1.0f), 0.3f));
        Renderer::textCentered(cx, by + bh - 172.0f - 26.0f * i, line.str(), fontBody());
    }
    std::ostringstream st;
    st << "Games played: " << stats_.gamesPlayed << "   Human wins: " << stats_.humanWins
       << "   Bot wins: " << stats_.botWins;
    Renderer::color(0.65f, 0.72f, 0.92f);
    Renderer::textCentered(cx, by + 62.0f, st.str(), fontTiny());
    Renderer::color(1.0f, 1.0f, 1.0f, 0.65f + 0.35f * std::sin(Anim::now * 4.0f));
    Renderer::textCentered(cx, by + 30.0f, "Press SPACE, ENTER or click to play again", fontBody());
}

void Game::render() const {
    drawBackground();
    board_.draw();
    drawTokens();
    drawPanel();
    if (state_ == GameState::GameOver) drawVictory();
}

// =============================================================================
// 15. COMMAND-LINE ARGUMENTS                       [U5]
// =============================================================================
struct Options {
    int players;
    int bots;
    unsigned seed;
    bool aa;
    Options() : players(2), bots(0), seed(0), aa(true) {}
};

// returns false when --help was requested; throws GameException for bad input
bool parseArgs(int argc, char** argv, Options& o) {
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--help" || a == "-h") return false;
        if (a == "--no-aa") { o.aa = false; continue; }
        if (a == "--players" || a == "--bots" || a == "--seed") {
            if (i + 1 >= argc) throw GameException("missing value after " + a);
            int v = 0;
            if (!Util::parseInt(argv[i + 1], v)) throw GameException(std::string("not a whole number: ") + argv[i + 1]);
            ++i;
            if (a == "--players") o.players = v;
            else if (a == "--bots") o.bots = v;
            else o.seed = static_cast<unsigned>(v);
            continue;
        }
        // glutInit() already consumed the options it knows; anything else is an error
        throw GameException("unknown option " + a);
    }
    if (o.players < 2 || o.players > Config::MAX_PLAYERS) throw GameException("--players must be 2, 3 or 4");
    if (o.bots < 0 || o.bots > o.players) throw GameException("--bots must be between 0 and --players");
    return true;
}

} // namespace SnL

// =============================================================================
// 16. GLUT GLUE (callbacks must be plain functions, so they talk to one Game*)
// =============================================================================
using namespace SnL;

namespace {
    Game* g_game = nullptr;
    int   g_vx = 0, g_vy = 0, g_winH = 1;
    float g_scale = 1.0f;

    void echoToConsole(const std::string& msg) { std::cout << "[event] " << msg << '\n'; }

    void cleanup() { delete g_game; g_game = nullptr; }

    void onTerminate() {                                          // [U4] unexpected exceptions end up here
        std::cerr << "[fatal] unexpected exception - closing the game\n";
        std::exit(1);
    }

    void printUsage() {
        std::cout << "Usage: snake_ladder [--players 2..4] [--bots 0..players] [--seed N] [--no-aa]\n"
                  << "  keys: SPACE/ENTER/R roll, S save, L load, N new game, ESC quit\n";
    }

    void displayCB() {
        glClearColor(0.03f, 0.04f, 0.09f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        if (g_game) g_game->render();
        glutSwapBuffers();
    }

    void reshapeCB(int w, int h) {
        if (h <= 0) h = 1;
        g_winH = h;
        float sx = static_cast<float>(w) / Config::WORLD_W, sy = static_cast<float>(h) / Config::WORLD_H;
        g_scale = (sx < sy) ? sx : sy;
        int vw = static_cast<int>(Config::WORLD_W * g_scale), vh = static_cast<int>(Config::WORLD_H * g_scale);
        g_vx = (w - vw) / 2; g_vy = (h - vh) / 2;                 // letter-box: keep the aspect ratio
        glViewport(g_vx, g_vy, vw, vh);
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0.0, Config::WORLD_W, 0.0, Config::WORLD_H, -1.0, 1.0);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
    }

    void timerCB(int) {
        static int last = glutGet(GLUT_ELAPSED_TIME);
        int now = glutGet(GLUT_ELAPSED_TIME);
        float dt = Util::clampValue((now - last) / 1000.0f, 0.0f, 0.05f);
        last = now;
        try { if (g_game) g_game->update(dt); }
        catch (const std::exception& e) { std::cerr << "[error] " << e.what() << '\n'; }
        glutPostRedisplay();
        glutTimerFunc(16, timerCB, 0);
    }

    void mouseCB(int button, int state, int x, int y) {
        if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN || !g_game) return;
        float wx = (x - g_vx) / g_scale;                          // window pixels -> world units
        float wy = (g_winH - y - g_vy) / g_scale;
        g_game->onClick(wx, wy);
    }

    void keyboardCB(unsigned char key, int, int) { if (g_game) g_game->onKey(key); }
}

int main(int argc, char** argv) {
    std::set_terminate(onTerminate);
    glutInit(&argc, argv);

    Options opt;
    try {
        if (!parseArgs(argc, argv, opt)) { printUsage(); return 0; }
    } catch (const GameException& e) {
        std::cerr << "Error: " << e.what() << "\n\n";
        printUsage();
        return 1;
    }
    std::srand(opt.seed != 0 ? opt.seed : static_cast<unsigned>(std::time(nullptr)));

    try {
        g_game = new Game(opt.players, opt.bots);
    } catch (const GameException& e) {                           // constructor failed -> nothing to clean up
        std::cerr << e.what() << '\n';
        return 1;
    }
    g_game->setEventHandler(echoToConsole);                      // pass a function pointer
    std::atexit(cleanup);

    unsigned int mode = GLUT_DOUBLE | GLUT_RGB;
#ifdef GLUT_MULTISAMPLE
    if (opt.aa) mode |= GLUT_MULTISAMPLE;                        // smoother edges when supported
#endif
    glutInitDisplayMode(mode);
    glutInitWindowSize(1152, 648);
    glutInitWindowPosition(40, 20);
    glutCreateWindow("Snakes & Ladders - OOP Project");

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    glEnable(GL_POINT_SMOOTH);

    glutDisplayFunc(displayCB);
    glutReshapeFunc(reshapeCB);
    glutMouseFunc(mouseCB);
    glutKeyboardFunc(keyboardCB);
    glutTimerFunc(16, timerCB, 0);
    glutMainLoop();
    return 0;
}
