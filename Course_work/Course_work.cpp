// =====================================================================
//  C++ COURSE PROJECT
//  Topic: "Poker" (Texas Holdem) - Player vs Bot
// =====================================================================

#define WIN32_LEAN_AND_MEAN  
#define NOMINMAX              //убирає помилкі
#include <iostream>
#include <vector>
#include <string>
#include <windows.h>
#include <fstream>

using namespace std;

const int SMALL_BLIND = 5;
const int BIG_BLIND = 10;
const int MIN_CHIPS = 100;
const int MAX_CHIPS = 100000;

bool g_eof = false;
unsigned int g_seed = 2463534242u;     // стандартне початкове значення для швидкого генератора

unsigned int rnd32() {
    g_seed ^= g_seed << 13;
    g_seed ^= g_seed >> 17;
    g_seed ^= g_seed << 5;
    return g_seed;
}

// рандомне число в діапазоні
int rndRange(int a, int b)
{
    return a + (int)(rnd32() % (unsigned int)(b - a + 1));
}

int imin(int a, int b) { return a < b ? a : b; }
int imax(int a, int b) { return a > b ? a : b; }

//перетворює чар в стрінг
string chr(int code) { return string(1, (char)code); }

string sym(int a, int b, int c) { return chr(a) + chr(b) + chr(c); }

string repeatStr(const string& s, int n) {
    string r;
    for (int i = 0; i < n; i++) r += s;
    return r;
}

// Reads a line (handles closed input)
string readLine()
{
    string s;
    if (!getline(cin, s))
    {
        g_eof = true;
        return "";
    }
    return s;
}

//перетворює стрінгу в намбер
bool parseInt(const string& s, int& out)
{
    int i = 0, j = (int)s.size();
    while (i < j && (s[i] == ' ' || s[i] == '\t')) i++;
    while (j > i && (s[j - 1] == ' ' || s[j - 1] == '\t' || s[j - 1] == '\r')) j--;
    if (i >= j || j - i > 9) return false;
    int v = 0;
    for (int k = i; k < j; k++)
    {
        if (s[k] < '0' || s[k] > '9') return false;
        v = v * 10 + (s[k] - '0');
    }
    out = v;
    return true;
}

//просить число в діапазоні
bool askInt(const string& prompt, int lo, int hi, int& out)
{
    while (true)
    {
        cout << prompt;
        string s = readLine();
        if (g_eof) return false;
        int v;
        if (parseInt(s, v) && v >= lo && v <= hi)
        {
            out = v;
            return true;
        }
        cout << "  Invalid value. Enter a number from " << lo << " to " << hi << ".\n";
    }
}

// true  - пароль при введенні показується як ******
// false - пароль видно на екрані (якщо захочете перевірити, що вводиться)
const bool HIDE_PASSWORD = true;

// символ UTF-16 -> байти UTF-8 (для збереження імені/пароля)
void appendUtf8(string& s, unsigned int cp)
{
    if (cp < 0x80) s += (char)cp;
    else if (cp < 0x800)
    {
        s += (char)(0xC0 | (cp >> 6));
        s += (char)(0x80 | (cp & 0x3F));
    }
    else
    {
        s += (char)(0xE0 | (cp >> 12));
        s += (char)(0x80 | ((cp >> 6) & 0x3F));
        s += (char)(0x80 | (cp & 0x3F));
    }
}

// Читає рядок прямо з клавіатури (події клавіш з windows.h), тому працює
// незалежно від кодової сторінки і розкладки. mask = true - замість символів '*'.
// Якщо введення не з консолі або консоль не відповідає - звичайне читання рядка.
string readText(bool mask)
{
    HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    if (!GetConsoleMode(hIn, &mode)) return readLine();

    SetConsoleMode(hIn, mode & ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT));
    vector<unsigned int> chars;
    bool failed = false;
    bool done = false;
    while (!done)
    {
        INPUT_RECORD rec;
        DWORD got = 0;
        if (!ReadConsoleInputW(hIn, &rec, 1, &got) || got == 0)
        {
            failed = true;
            break;
        }
        if (rec.EventType != KEY_EVENT || !rec.Event.KeyEvent.bKeyDown) continue;

        unsigned int c = (unsigned int)rec.Event.KeyEvent.uChar.UnicodeChar;
        if (c == '\r' || c == '\n') done = true;                   // Enter
        else if (c == 8 || c == 127)                               // Backspace
        {
            if (!chars.empty())
            {
                chars.pop_back();
                cout << "\b \b" << flush;
            }
        }
        else if (c >= 32)                                          // будь-який символ
        {
            chars.push_back(c);
            if (mask) cout << '*' << flush;
            else
            {
                string one;
                appendUtf8(one, c);
                cout << one << flush;
            }
        }
    }
    SetConsoleMode(hIn, mode);

    if (failed && chars.empty()) return readLine();   // запасний варіант: звичайне читання
    cout << "\n";
    string s;
    for (size_t i = 0; i < chars.size(); i++) appendUtf8(s, chars[i]);
    return s;
}

string readPassword() { return readText(HIDE_PASSWORD); }

struct Card {
    int rank;   // для королів, тузів, дам, вальтів
    int suit;
};

const string SUIT_SYMBOL[4] =
{
    sym(0xE2, 0x99, 0xA5),   // чірва
    sym(0xE2, 0x99, 0xA6),   // бубна
    sym(0xE2, 0x99, 0xA3),   // хреста
    sym(0xE2, 0x99, 0xA0)    // піка
};
const string B_TL = sym(0xE2, 0x94, 0x8C);   //верх ліво угол
const string B_TR = sym(0xE2, 0x94, 0x90);   // верх право угол
const string B_BL = sym(0xE2, 0x94, 0x94);   // низ ліво угол
const string B_BR = sym(0xE2, 0x94, 0x98);   // низ право угол
const string B_H = sym(0xE2, 0x94, 0x80);   // горизонтальна
const string B_V = sym(0xE2, 0x94, 0x82);   // вертикальна
const string B_BACK = sym(0xE2, 0x96, 0x92);   // сорочка карти

char rankChar(int r)
{
    if (r <= 9) return (char)('0' + r);
    switch (r) {
    case 10: return 'T';
    case 11: return 'J';
    case 12: return 'Q';
    case 13: return 'K';
    default: return 'A';
    }
}

// малює карту
vector<string> cardLines(const Card& c, bool faceUp)
{
    vector<string> L;
    L.push_back(B_TL + repeatStr(B_H, 9) + B_TR);
    if (faceUp)
    {
        string rc(1, rankChar(c.rank));
        const string& su = SUIT_SYMBOL[c.suit];
        L.push_back(B_V + rc + string(8, ' ') + B_V);
        L.push_back(B_V + su + string(8, ' ') + B_V);
        for (int i = 0; i < 3; i++) L.push_back(B_V + string(9, ' ') + B_V);
        L.push_back(B_V + string(8, ' ') + su + B_V);
        L.push_back(B_V + string(8, ' ') + rc + B_V);
    }
    else
    {
        for (int i = 0; i < 7; i++) L.push_back(B_V + repeatStr(B_BACK, 9) + B_V);
    }
    L.push_back(B_BL + repeatStr(B_H, 9) + B_BR);
    return L;
}

// карти на столі
void printCardRow(const vector<Card>& cards, const vector<bool>& faceUp)
{
    vector<vector<string> > lines;
    for (size_t i = 0; i < cards.size(); i++)
        lines.push_back(cardLines(cards[i], faceUp[i]));
    for (int row = 0; row < 9; row++)
    {
        cout << "  ";
        for (size_t i = 0; i < cards.size(); i++)
            cout << lines[i][row] << "  ";
        cout << "\n";
    }
}

// перевертає карти
void printFaceUp(const vector<Card>& cards)
{
    printCardRow(cards, vector<bool>(cards.size(), true));
}

//сорочкою вверх
void printHidden(int n)
{
    Card dummy = { 2, 0 };
    printCardRow(vector<Card>(n, dummy), vector<bool>(n, false));
}

// вскирться
void printBoard(const vector<Card>& board)
{
    Card dummy = { 2, 0 };
    vector<Card> cards(5, dummy);
    vector<bool> up(5, false);
    for (size_t i = 0; i < board.size(); i++)
    {
        cards[i] = board[i];
        up[i] = true;
    }
    printCardRow(cards, up);
}

class Deck
{
    vector<Card> cards;
    int top;
public:
    Deck() : top(0) { reset(); }

    void reset()
    {
        cards.clear();
        for (int s = 0; s < 4; s++)
            for (int r = 2; r <= 14; r++)
            {
                Card c = { r, s };
                cards.push_back(c);
            }
        top = 0;
    }

    // тасовка
    void shuffle()
    {
        for (int i = (int)cards.size() - 1; i > 0; i--)
        {
            int j = rndRange(0, i);
            Card tmp = cards[i];
            cards[i] = cards[j];
            cards[j] = tmp;
        }
        top = 0;
    }

    Card draw() { return cards[top++]; }
};

// ---------------------------------------------------------------------
//  розценка комбінацій
//  комбінації по возростанію
//  Categories: 0 high card, 1 pair, 2 two pair, 3 three of a kind,
//              4 straight, 5 flush, 6 full house, 7 four of a kind,
//              8 straight flush (royal flush)
// ---------------------------------------------------------------------
const int CAT_MUL = 759375;   // шоб різні комбінації не мали спільний рахунок

// рахує комбінацию
int evaluate5(const Card* c)
{
    int cnt[15] = { 0 };
    bool flush = true;
    for (int i = 0; i < 5; i++)
    {
        cnt[c[i].rank]++;
        if (c[i].suit != c[0].suit) flush = false;
    }

    // групує комбінації
    int order[5] = { 0, 0, 0, 0, 0 };
    int grp[5] = { 0, 0, 0, 0, 0 };
    int n = 0;
    for (int g = 4; g >= 1; g--)
        for (int r = 14; r >= 2; r--)
            if (cnt[r] == g) {
                order[n] = r;
                grp[n] = g;
                n++;
            }

    // Straight (including the wheel A-2-3-4-5)
    bool straight = false;
    int hi = 0;
    if (n == 5)
    {
        if (order[0] - order[4] == 4) { straight = true; hi = order[0]; }
        else if (order[0] == 14 && order[1] == 5) { straight = true; hi = 5; }
    }

    int cat;
    if (straight && flush)               cat = 8;
    else if (grp[0] == 4)                cat = 7;
    else if (grp[0] == 3 && grp[1] == 2) cat = 6;
    else if (flush)                      cat = 5;
    else if (straight)                   cat = 4;
    else if (grp[0] == 3)                cat = 3;
    else if (grp[0] == 2 && grp[1] == 2) cat = 2;
    else if (grp[0] == 2)                cat = 1;
    else                                 cat = 0;

    if (straight)
    {
        order[0] = hi;
        for (int i = 1; i < 5; i++) order[i] = 0;
    }

    int score = cat;
    for (int i = 0; i < 5; i++) score = score * 15 + order[i];
    return score;
}

// вибирає найкращу комбінацію з твоїх і карт на столі
int bestScore(const vector<Card>& cards)
{
    int n = (int)cards.size();
    int best = -1;
    Card h[5];
    for (int a = 0; a < n; a++)
        for (int b = a + 1; b < n; b++)
            for (int c = b + 1; c < n; c++)
                for (int d = c + 1; d < n; d++)
                    for (int e = d + 1; e < n; e++)
                    {
                        h[0] = cards[a]; h[1] = cards[b]; h[2] = cards[c];
                        h[3] = cards[d]; h[4] = cards[e];
                        int s = evaluate5(h);
                        if (s > best) best = s;
                    }
    return best;
}

string handName(int score)
{
    int cat = score / CAT_MUL;
    switch (cat) {
    case 0: return "High card";
    case 1: return "Pair";
    case 2: return "Two pair";
    case 3: return "Three of a kind";
    case 4: return "Straight";
    case 5: return "Flush";
    case 6: return "Full house";
    case 7: return "Four of a kind";
    default:
        if ((score / 50625) % 15 == 14) return "Royal flush";
        return "Straight flush";
    }
}

vector<Card> joinCards(const vector<Card>& a, const vector<Card>& b)
{
    vector<Card> r = a;
    for (size_t i = 0; i < b.size(); i++) r.push_back(b[i]);
    return r;
}

// назва комбінації яка можу утворитись з твоюх карт прямо зараз
string describeHand(const vector<Card>& hole, const vector<Card>& board)
{
    vector<Card> all = joinCards(hole, board);
    if (all.size() >= 5) return handName(bestScore(all));
    if (hole.size() == 2 && hole[0].rank == hole[1].rank) return "Pair";
    return "High card";
}

// ---------------------------------------------------------------------
//  оцінка сили по шкалі від 1 до 100
// ---------------------------------------------------------------------
bool holeHas(const vector<Card>& h, int r)
{
    for (size_t i = 0; i < h.size(); i++)
        if (h[i].rank == r) return true;
    return false;
}

int clamp100(int v) { return v < 0 ? 0 : (v > 100 ? 100 : v); }

// перед відкриття карт
int preflopStrength(const vector<Card>& h)
{
    int r1 = h[0].rank, r2 = h[1].rank;
    if (r1 < r2) { int t = r1; r1 = r2; r2 = t; }
    int s;
    if (r1 == r2) {
        s = 50 + (r1 - 2) * 45 / 12;
    }
    else {
        s = 10 + ((r1 * 2 + r2) - 8) * 40 / 33;
        if (h[0].suit == h[1].suit) s += 5;
        int gap = r1 - r2;
        if (gap == 1) s += 4;
        else if (gap == 2) s += 2;
    }
    return clamp100(s);
}

int postflopStrength(const vector<Card>& hole, const vector<Card>& board)
{
    vector<Card> all = joinCards(hole, board);
    int sc = bestScore(all);
    int cat = sc / CAT_MUL;
    int k1 = (sc / 50625) % 15;
    int k2 = (sc / 3375) % 15;

    //чи всі карти вже на столі
    bool part = holeHas(hole, k1) or ((cat == 2 || cat == 6) and holeHas(hole, k2));

    static const int base[9] = { 18, 42, 64, 74, 82, 86, 92, 97, 100 };
    int s = base[cat];

    if (cat == 0)
    {
        s = 10 + (imax(hole[0].rank, hole[1].rank) - 2);
    }
    else if (cat == 1)
    {
        s = part ? 40 + (k1 - 2) * 2 : 28;
    }
    else if (cat == 2 || cat == 3 || cat == 6 || cat == 7)
    {
        if (!part) s -= 30;
    }

    // нічия
    if (board.size() < 5 && cat < 4)
    {
        int suitCnt[4] = { 0, 0, 0, 0 };
        for (size_t i = 0; i < all.size(); i++) suitCnt[all[i].suit]++;
        for (int su = 0; su < 4; su++)
            if (suitCnt[su] == 4 && (hole[0].suit == su || hole[1].suit == su)) s += 14;

        bool has[16] = { false };
        for (size_t i = 0; i < all.size(); i++) {
            has[all[i].rank] = true;
            if (all[i].rank == 14) has[1] = true;
        }
        bool drawStraight = false;
        for (int st = 1; st <= 10; st++) {
            int c = 0;
            bool holeIn = false;
            for (int k = st; k < st + 5; k++)
            {
                if (has[k]) c++;
                for (int q = 0; q < 2; q++)
                    if (hole[q].rank == k || (k == 1 && hole[q].rank == 14)) holeIn = true;
            }
            if (c == 4 && holeIn) drawStraight = true;
        }
        if (drawStraight) s += 8;
    }
    return clamp100(s);
}


class Player
{
protected:
    string name;
    int  chips;
    int  bet;
    bool folded;
    bool allIn;
    bool acted;
    vector<Card> hand;

public:
    Player(const string& n) : name(n), chips(0), bet(0), folded(false), allIn(false), acted(false) {}
    virtual ~Player() {}

    const string& getName() const { return name; }
    int  getChips() const { return chips; }
    int  getBet() const { return bet; }
    bool isFolded() const { return folded; }
    bool isAllIn() const { return allIn; }
    const vector<Card>& getHand() const { return hand; }

    void addChips(int c) { chips += c; }
    void setName(const string& n) { name = n; }   // ім'я гравця = ім'я акаунта


    void newHand() {
        hand.clear();
        bet = 0;
        folded = false;
        allIn = false;
        acted = false;
    }
    void newStreet() { bet = 0; acted = false; }
    void takeCard(const Card& c) { hand.push_back(c); }


    int payToPot(int amount, int& pot) {
        if (amount > chips) amount = chips;
        if (amount < 0) amount = 0;
        chips -= amount;
        bet += amount;
        pot += amount;
        if (chips == 0) allIn = true;
        return amount;
    }


    void refund(int amount, int& pot)
    {
        chips += amount;
        bet -= amount;
        pot -= amount;
    }

    // помагає рахувать результат
    int toCall(const Player& opp) const { return opp.bet > bet ? opp.bet - bet : 0; }

    //максимальний рейс(не більше ніж може протівнік)
    int maxRaise(const Player& opp) const {
        int cap = imin(bet + chips, opp.bet + opp.chips);
        int highest = imax(bet, opp.bet);
        return cap > highest ? cap - highest : 0;
    }

    // чі обовязково ігратьт далі(якшо фолд)
    bool mustAct(const Player& opp) const
    {
        if (folded || allIn) return false;
        if (opp.allIn && bet >= opp.bet) return false;
        return !acted || bet < opp.bet;
    }

    // начало ігри
    virtual bool startGame(int /*chipsOfOpponent*/)
    {
        cout << "\n=== START OF THE GAME ===\n";
        int c;
        string prompt = "Enter the number of chips to play with (" + to_string(MIN_CHIPS) + " - " +
            to_string(MAX_CHIPS) + "): ";
        if (!askInt(prompt, MIN_CHIPS, MAX_CHIPS, c)) return false;
        chips = c;
        cout << name << " sits down at the table with " << chips << " chips.\n";
        return true;
    }

    // 2. затвердить ставку
    void confirmBet(Player& opp, int& pot)
    {
        int need = toCall(opp);
        if (need == 0)
        {
            cout << "  >> " << name << " confirms the bet: CHECK\n";
        }
        else {
            int paid = payToPot(need, pot);
            cout << "  >> " << name << " confirms the bet: calls " << paid << " chips";
            if (allIn) cout << " (all-in)";
            cout << "\n";
        }
        acted = true;
    }

    // 3. рейс
    void raiseBet(Player& opp, int& pot, int extra)
    {
        int highest = imax(bet, opp.bet);
        int target = highest + extra;
        payToPot(target - bet, pot);
        cout << "  >> " << name << " raises the bet by " << extra
            << " (total bet in this round: " << bet << ")\n";
        acted = true;
    }

    // 4. олл ін
    void goAllIn(Player& opp, int& pot)
    {
        int cap = imin(bet + chips, opp.bet + opp.chips);
        int pay = cap - bet;
        if (pay <= 0) {            // нема для повищення ставкі
            confirmBet(opp, pot);
            return;
        }
        payToPot(pay, pot);
        cout << "  >> " << name << " GOES ALL-IN! (total bet in this round: " << bet << ")\n";
        acted = true;
    }

    // 5. фолд
    void fold() {
        folded = true;
        acted = true;
        cout << "  >> " << name << " folds (FOLD)\n";
    }

    // 6.подивитись карти
    virtual void viewCards(const vector<Card>& board)
    {
        cout << "\n--- Your cards ---\n";
        printFaceUp(hand);
        if (!board.empty()) {
            cout << "--- Community cards ---\n";
            printBoard(board);
        }
        cout << "Your hand: " << describeHand(hand, board) << "\n";
    }

    // 7.вскриваємся
    virtual void showdown(const vector<Card>& board)
    {
        cout << "\n" << name << " shows the cards:\n";
        printFaceUp(hand);
        cout << "Hand: " << describeHand(hand, board) << "\n";
    }
};

class Bot : public Player
{
    int strength;

    // рейс
    int pickRaise(int pot, int mr, int s)
    {
        int pct = (s >= 85) ? rndRange(60, 110) : rndRange(35, 70);
        int x = pot * pct / 100;
        x = x / 5 * 5;
        if (x < BIG_BLIND) x = BIG_BLIND;
        if (x > mr) x = mr;
        return x;
    }

    void doRaise(Player& opp, int& pot, int extra, int mr)
    {
        if (extra >= mr) goAllIn(opp, pot);
        else raiseBet(opp, pot, extra);
    }

public:
    Bot() : Player("Bot"), strength(0) {}

    // 1.однакова кількість фішок як і у бота
    virtual bool startGame(int chipsOfOpponent)
    {
        chips = chipsOfOpponent;
        cout << name << " sits down at the table with " << chips << " chips.\n";
        return true;
    }

    // 6. бот дивиться на карти і рахує силу
    virtual void viewCards(const vector<Card>& board)
    {
        if (board.empty()) strength = preflopStrength(hand);
        else strength = postflopStrength(hand, board);
        cout << "  (Bot looks at its cards...)\n";
    }

    // вибір бота
    void takeTurn(Player& opp, int& pot, const vector<Card>& board)
    {
        viewCards(board);
        Sleep(900);

        int need = toCall(opp);
        int mr = maxRaise(opp);
        int s = strength + rndRange(-8, 8);
        int roll = rndRange(1, 100);

        if (need == 0) {
            // ніхто не підняв - кол
            if (rndRange(1, 100) <= 8) s = 85;   // блєф
            if (mr >= BIG_BLIND && s >= 72 && roll <= 75)
                doRaise(opp, pot, pickRaise(pot, mr, s), mr);
            else if (mr >= BIG_BLIND && s >= 55 && roll <= 30)
                doRaise(opp, pot, pickRaise(pot, mr, s), mr);
            else
                confirmBet(opp, pot);
        }
        else {
            // відповідає
            int potOdds = need * 100 / (pot + need);
            int required = 20 + potOdds * 65 / 100;
            if (mr >= BIG_BLIND && s >= 90 && roll <= 55)
                doRaise(opp, pot, pickRaise(pot, mr, s), mr);
            else if (mr >= BIG_BLIND && s >= 75 && roll <= 25)
                doRaise(opp, pot, pickRaise(pot, mr, s), mr);
            else if (s >= required || roll <= 4)
                confirmBet(opp, pot);
            else
                fold();
        }
    }

    // звук виграшу бота
    void playWinSound() {
        cout << "  [Bot celebrates the victory!]\n";
        Beep(523, 150);
        Beep(659, 150);
        Beep(784, 150);
        Beep(1047, 400);
    }

    // звук програшу бота
    void playLoseSound() {
        cout << "  [Bot lost...]\n";
        Beep(392, 300);
        Beep(349, 300);
        Beep(311, 300);
        Beep(262, 600);
    }
};

// ---------------------------------------------------------------------
//  акаунти гравців і їх статистика (зберігається у файлах)
// ---------------------------------------------------------------------
const string ACCOUNTS_FILE = "accounts.txt";   // всі акаунти (для програми)

// статистика одного гравця
struct Stats
{
    int gamesPlayed;     // розпочато ігор
    int gamesWon;        // ігор виграно (бот втратив усі фішки)
    int gamesLost;       // ігор програно (гравець втратив усі фішки)
    int handsPlayed;     // зіграно роздач
    int handsWon;
    int handsLost;
    int handsTied;
    int biggestPot;      // найбільший виграний банк
    int netChips;        // сума виграшів мінус програшів за всі роздачі
    int bestHandScore;   // найкраща комбінація на вскритті (-1 = ще не було)

    Stats() : gamesPlayed(0), gamesWon(0), gamesLost(0), handsPlayed(0), handsWon(0),
        handsLost(0), handsTied(0), biggestPot(0), netChips(0), bestHandScore(-1) {
    }
};

struct Account
{
    string name;
    unsigned long long passHash;   // пароль у відкритому вигляді не зберігається
    Stats st;

    Account() : passHash(0) {}
};

string toLower(const string& s)
{
    string r = s;
    for (size_t i = 0; i < r.size(); i++)
        if (r[i] >= 'A' && r[i] <= 'Z') r[i] = (char)(r[i] + 32);
    return r;
}

// простий 64-бітний хеш FNV-1a (ім'я додається до пароля як "сіль")
unsigned long long hashPassword(const string& name, const string& password)
{
    string s = toLower(name) + ":" + password;
    unsigned long long h = 1469598103934665603ULL;
    for (size_t i = 0; i < s.size(); i++)
    {
        h ^= (unsigned char)s[i];
        h *= 1099511628211ULL;
    }
    return h;
}

// ім'я: 3-15 символів, лише літери, цифри та _
bool validUsername(const string& n, string& err)
{
    if (n.size() < 3 || n.size() > 15)
    {
        err = "Username must be 3-15 characters long.";
        return false;
    }
    for (size_t i = 0; i < n.size(); i++)
    {
        char c = n[i];
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
        if (!ok)
        {
            err = "Username may contain only Latin letters, digits and '_' (switch to the English keyboard layout).";
            return false;
        }
    }
    if (toLower(n) == "bot")
    {
        err = "This username is reserved.";
        return false;
    }
    return true;
}

// текст статистики (виводиться на екран і записується у файл)
string statsText(const Account& a)
{
    const Stats& s = a.st;
    int unfinished = s.gamesPlayed - s.gamesWon - s.gamesLost;
    if (unfinished < 0) unfinished = 0;
    int rate = s.handsPlayed > 0 ? s.handsWon * 100 / s.handsPlayed : 0;
    string net = (s.netChips > 0 ? "+" : "") + to_string(s.netChips);

    string r;
    r += "Player: " + a.name + "\n";
    r += "--------------------------------------\n";
    r += "Games played:           " + to_string(s.gamesPlayed) + "\n";
    r += "Games won:              " + to_string(s.gamesWon) + "\n";
    r += "Games lost:             " + to_string(s.gamesLost) + "\n";
    r += "Games left unfinished:  " + to_string(unfinished) + "\n";
    r += "Hands played:           " + to_string(s.handsPlayed) + "\n";
    r += "Hands won:              " + to_string(s.handsWon) + " (" + to_string(rate) + "%)\n";
    r += "Hands lost:             " + to_string(s.handsLost) + "\n";
    r += "Hands tied:             " + to_string(s.handsTied) + "\n";
    r += "Biggest pot won:        " + to_string(s.biggestPot) + "\n";
    r += "Net chips (all hands):  " + net + "\n";
    r += "Best hand at showdown:  " + (s.bestHandScore >= 0 ? handName(s.bestHandScore) : string("none yet")) + "\n";
    return r;
}

class AccountManager
{
    vector<Account> accounts;

public:
    AccountManager() { load(); }

    // читає всі акаунти з файлу
    void load()
    {
        accounts.clear();
        ifstream in(ACCOUNTS_FILE.c_str());
        if (!in) return;   // файлу ще немає - це нормально
        Account a;
        while (in >> a.name >> a.passHash
            >> a.st.gamesPlayed >> a.st.gamesWon >> a.st.gamesLost
            >> a.st.handsPlayed >> a.st.handsWon >> a.st.handsLost >> a.st.handsTied
            >> a.st.biggestPot >> a.st.netChips >> a.st.bestHandScore)
        {
            accounts.push_back(a);
        }
    }

    // записує всі акаунти у файл
    bool save() const
    {
        ofstream out(ACCOUNTS_FILE.c_str());
        if (!out) return false;
        for (size_t i = 0; i < accounts.size(); i++)
        {
            const Account& a = accounts[i];
            out << a.name << ' ' << a.passHash << ' '
                << a.st.gamesPlayed << ' ' << a.st.gamesWon << ' ' << a.st.gamesLost << ' '
                << a.st.handsPlayed << ' ' << a.st.handsWon << ' ' << a.st.handsLost << ' '
                << a.st.handsTied << ' ' << a.st.biggestPot << ' ' << a.st.netChips << ' '
                << a.st.bestHandScore << '\n';
        }
        return out.good();
    }

    // читабельний звіт зі статистикою одного гравця: stats_<ім'я>.txt
    bool writeReport(const Account& a) const
    {
        ofstream out(("stats_" + a.name + ".txt").c_str());
        if (!out) return false;
        out << statsText(a);
        return out.good();
    }

    // індекс акаунта за іменем (великі/малі літери не важливі), -1 якщо немає
    int find(const string& name) const
    {
        string low = toLower(name);
        for (size_t i = 0; i < accounts.size(); i++)
            if (toLower(accounts[i].name) == low) return (int)i;
        return -1;
    }

    int add(const string& name, const string& password)
    {
        Account a;
        a.name = name;
        a.passHash = hashPassword(name, password);
        accounts.push_back(a);
        return (int)accounts.size() - 1;
    }

    // перевірка логіна і пароля: індекс акаунта або -1
    int check(const string& name, const string& password) const
    {
        int i = find(name);
        if (i < 0) return -1;
        if (accounts[i].passHash != hashPassword(accounts[i].name, password)) return -1;
        return i;
    }

    int count() const { return (int)accounts.size(); }

    Account& get(int i) { return accounts[i]; }
};

class Game {
    Player human;
    Bot    bot;
    Deck   deck;
    vector<Card> board;
    int  pot;
    bool humanDealer;
    int  handNo;

    AccountManager accounts;
    int  current;          // індекс акаунта, що увійшов (-1 = ніхто)
    bool saveWarned;
    int  handResult;       // результат роздачі: 1 виграш, -1 програш, 0 нічия
    int  handPot;          // розмір банку в кінці роздачі
    int  handBestScore;    // комбінація гравця на вскритті (-1 = не було вскриття)

public:
    Game() : human("Player"), pot(0), humanDealer(false), handNo(0),
        current(-1), saveWarned(false), handResult(0), handPot(0), handBestScore(-1) {
    }

    // заставка
    void welcome()
    {
        cout << "==============================================================\n";
        cout << "         POKER (Texas Hold'em): Player vs Bot\n";
        cout << "==============================================================\n";
    }

    // реєстрація / вхід в акаунт (викликається з main перед грою)
    // true - гравець увійшов в акаунт, false - гравець обрав вихід
    bool authenticate()
    {
        while (!g_eof && current < 0)
        {
            if (accounts.count() == 0)
            {
                // акаунтів ще немає - одразу відкриваємо реєстрацію
                cout << "\nNo accounts found. Please create the first one.\n";
                registerDialog();
                if (current < 0)
                {
                    cout << "Registration cancelled.\n";
                    return false;
                }
            }
            else if (!authMenu()) return false;
        }
        return current >= 0;
    }

    //  меню гравця, що увійшов
    // true - гравець вийшов з акаунта (потрібен новий вхід), false - вихід з програми
    bool run() {
        while (!g_eof)
        {
            if (!accountMenu()) return false;
            if (current < 0) return true;   // Log out
        }
        return false;
    }

private:
    // меню входу (поки ніхто не увійшов в акаунт)
    bool authMenu()
    {
        cout << "\n=== WELCOME ===\n";
        cout << "  1. Log in\n";
        cout << "  2. Register\n";
        cout << "  0. Exit\n";
        int ch;
        if (!askInt("Your choice: ", 0, 2, ch)) return false;
        if (ch == 0) return false;
        if (ch == 1) loginDialog();
        else registerDialog();
        return true;
    }

    // головне меню гравця, що увійшов
    bool accountMenu()
    {
        cout << "\n=== MAIN MENU (player: " << human.getName() << ") ===\n";
        cout << "  1. Start game\n";
        cout << "  2. My statistics\n";
        cout << "  3. Log out\n";
        cout << "  0. Exit\n";
        int ch;
        if (!askInt("Your choice: ", 0, 3, ch)) return false;
        if (ch == 0) return false;
        if (ch == 1) playSession();
        else if (ch == 2) showStats();
        else
        {
            current = -1;
            cout << "\nYou have logged out.\n";
        }
        return true;
    }

    void registerDialog()
    {
        cout << "\n=== REGISTRATION ===\n";
        string name, err;
        while (true)
        {
            cout << "Choose a username (3-15 Latin letters, digits or _; empty line = cancel): ";
            name = readText(false);
            if (g_eof || name.empty()) return;
            if (!validUsername(name, err)) { cout << "  " << err << "\n"; continue; }
            if (accounts.find(name) >= 0) { cout << "  This username is already taken.\n"; continue; }
            break;
        }
        while (true)
        {
            cout << "Choose a password (at least 4 characters): ";
            string p1 = readPassword();
            if (g_eof) return;
            if (p1.size() < 4) { cout << "  The password is too short.\n"; continue; }
            cout << "Repeat the password: ";
            string p2 = readPassword();
            if (g_eof) return;
            if (p1 != p2) { cout << "  Passwords do not match. Try again.\n"; continue; }
            current = accounts.add(name, p1);
            break;
        }
        human.setName(accounts.get(current).name);
        saveAll();
        cout << "\nAccount \"" << human.getName() << "\" created. You are logged in.\n";
    }

    void loginDialog()
    {
        cout << "\n=== LOG IN ===\n";
        for (int attempt = 0; attempt < 3; attempt++)
        {
            cout << "Username (empty line = cancel): ";
            string name = readText(false);
            if (g_eof || name.empty()) return;
            cout << "Password: ";
            string pass = readPassword();
            if (g_eof) return;
            int idx = accounts.check(name, pass);
            if (idx >= 0)
            {
                current = idx;
                human.setName(accounts.get(idx).name);
                cout << "\nWelcome back, " << human.getName() << "!\n";
                return;
            }
            cout << "  Wrong username or password.\n";
        }
        cout << "  Too many failed attempts.\n";
    }

    void showStats()
    {
        cout << "\n=== STATISTICS ===\n";
        cout << statsText(accounts.get(current));
        cout << "(saved in " << ACCOUNTS_FILE << " and stats_" << human.getName() << ".txt)\n";
    }

    // записує акаунти та звіт поточного гравця у файли
    void saveAll()
    {
        bool ok = accounts.save();
        if (current >= 0) accounts.writeReport(accounts.get(current));
        if (!ok && !saveWarned)
        {
            cout << "  [Warning: could not write " << ACCOUNTS_FILE << " - statistics will not be saved]\n";
            saveWarned = true;
        }
    }

    // оновлює статистику після кожної роздачі
    void recordHand(int chipsBefore)
    {
        Stats& st = accounts.get(current).st;
        st.handsPlayed++;
        if (handResult == 1)
        {
            st.handsWon++;
            if (handPot > st.biggestPot) st.biggestPot = handPot;
        }
        else if (handResult == -1) st.handsLost++;
        else st.handsTied++;
        st.netChips += human.getChips() - chipsBefore;
        if (handBestScore > st.bestHandScore) st.bestHandScore = handBestScore;
        saveAll();
    }

    //  одна ігра 
    void playSession() {
        if (!human.startGame(0)) return;
        bot.startGame(human.getChips());
        int startChips = human.getChips();
        handNo = 0;
        humanDealer = (rndRange(0, 1) == 1);
        accounts.get(current).st.gamesPlayed++;
        saveAll();

        while (human.getChips() > 0 && bot.getChips() > 0 && !g_eof) {
            handNo++;
            int chipsBefore = human.getChips();
            playHand();
            recordHand(chipsBefore);
            humanDealer = !humanDealer;

            if (human.getChips() == 0 || bot.getChips() == 0) break;
            cout << "\nPress Enter for the next hand, or type 0 to end the game: ";
            string s = readLine();
            if (g_eof || s == "0") break;
        }

        cout << "\n================== GAME SUMMARY ==================\n";
        if (human.getChips() == 0)
        {
            cout << "You lost all your chips. The bot won the game!\n";
            accounts.get(current).st.gamesLost++;
        }
        else if (bot.getChips() == 0)
        {
            cout << "The bot lost all its chips. YOU WON THE GAME!\n";
            accounts.get(current).st.gamesWon++;
        }
        else
            cout << "The game is over.\n";
        cout << "Starting chips: " << startChips
            << ", you now have: " << human.getChips() << "\n";
        saveAll();
    }

    void playHand()
    {
        human.newHand();
        bot.newHand();
        board.clear();
        pot = 0;
        handResult = 0;
        handPot = 0;
        handBestScore = -1;

        cout << "\n\n##############################################################\n";
        cout << "  HAND #" << handNo << "   (dealer: " << (humanDealer ? human.getName() : bot.getName()) << ")\n";
        cout << "##############################################################\n";

        dealCards();
        postBlinds();

        bool folded = false, runout = false;
        for (int stage = 0; stage < 4; stage++)
            // поступове відкриття карт на столі
        {
            if (stage == 1) revealFlop();
            else if (stage == 2) revealTurn();
            else if (stage == 3) revealRiver();

            bool humanFirst = (stage == 0) ? humanDealer : !humanDealer;
            if (!bettingRound(humanFirst)) { folded = true; break; }
            if (human.isAllIn() || bot.isAllIn()) { runout = true; break; }
        }

        if (folded)
        {
            awardByFold();
        }
        else if (runout)
        {
            runOutBoard();
            showdownPhase(true);
        }
        else
        {
            showdownPhase(false);
        }

        cout << "\n--- Summary of hand #" << handNo << " ---\n";
        cout << "  " << human.getName() << ": " << human.getChips() << " chips   |   Bot: " << bot.getChips() << " chips\n";
    }


    void dealCards()
    {
        deck.reset();
        deck.shuffle();
        cout << "\nDealing cards...\n";
        for (int i = 0; i < 2; i++)
        {
            human.takeCard(deck.draw());
            bot.takeCard(deck.draw());
        }
        Sleep(400);
        cout << "Bot's cards (hidden):\n";
        printHidden(2);
        cout << "Your cards (choose option 6 to look at them):\n";
        printHidden(2);
    }


    void postBlinds() {
        Player* sb = humanDealer ? &human : static_cast<Player*>(&bot);
        Player* bb = humanDealer ? static_cast<Player*>(&bot) : &human;
        int a = sb->payToPot(SMALL_BLIND, pot);
        int b = bb->payToPot(BIG_BLIND, pot);
        cout << "\n" << sb->getName() << " posts the small blind (" << a << "), "
            << bb->getName() << " posts the big blind (" << b << ").\n";
    }

    // карти на столі
    void revealFlop()
    {
        for (int i = 0; i < 3; i++) board.push_back(deck.draw());
        cout << "\n=============== FLOP (first three cards) ===============\n";
        printBoard(board);
    }
    void revealTurn()
    {
        board.push_back(deck.draw());
        cout << "\n================== TURN (fourth card) ==================\n";
        printBoard(board);
    }
    void revealRiver()
    {
        board.push_back(deck.draw());
        cout << "\n================== RIVER (fifth card) ==================\n";
        printBoard(board);
    }

    // автоматичне відкриття карт якщо ол ін
    void runOutBoard()
    {
        cout << "\nAll chips are in - the cards are opened automatically...\n";
        while (board.size() < 5)
        {
            Sleep(1000);
            if (board.empty()) revealFlop();
            else if (board.size() == 3) revealTurn();
            else revealRiver();
        }
    }

    bool bettingRound(bool humanFirst)
    {
        bool humanNow = humanFirst;
        while (true) {
            if (human.isFolded() || bot.isFolded()) return false;
            bool hm = human.mustAct(bot);
            bool bm = bot.mustAct(human);
            if (!hm && !bm) break;

            if (humanNow)
            {
                if (!hm) { humanNow = false; continue; }
                humanTurn();
            }
            else {
                if (!bm) { humanNow = true; continue; }
                bot.takeTurn(human, pot, board);
            }
            humanNow = !humanNow;
        }

        if (human.getBet() > bot.getBet()) human.refund(human.getBet() - bot.getBet(), pot);
        else if (bot.getBet() > human.getBet()) bot.refund(bot.getBet() - human.getBet(), pot);

        human.newStreet();
        bot.newStreet();
        return true;
    }


    void humanTurn()
    {
        while (true)
        {
            int need = human.toCall(bot);
            int pay = imin(need, human.getChips());

            cout << "\n--------------------------------------------------------------\n";
            cout << " Pot: " << pot << "  |  Your chips: " << human.getChips()
                << "  |  Bot's chips: " << bot.getChips() << "\n";
            cout << " Your bet in this round: " << human.getBet()
                << "  |  Bot's bet: " << bot.getBet() << "\n";
            cout << " Your turn:\n";
            if (need == 0) cout << "  2. Confirm bet (check)\n";
            else cout << "  2. Confirm bet (call " << pay << ")\n";
            cout << "  3. Raise bet\n";
            cout << "  4. All-in\n";
            cout << "  5. Fold\n";
            cout << "  6. View cards\n";
            cout << "  7. Showdown\n";

            int ch;
            if (!askInt("Your choice: ", 2, 7, ch))
            {
                human.fold();
                return;
            }

            if (ch == 2)
            {
                human.confirmBet(bot, pot);
                return;
            }
            else if (ch == 3)
            {
                int mr = human.maxRaise(bot);
                if (mr <= 0) {
                    cout << "  Raising is impossible (you or the bot have no chips for it).\n";
                }
                else if (mr < BIG_BLIND)
                {
                    cout << "  The minimum raise is " << BIG_BLIND
                        << ", but only " << mr << " is possible. Choose \"All-in\".\n";
                }
                else
                {
                    int extra;
                    string p = "  By how much do you raise the bet? (" + to_string(BIG_BLIND) + " - " +
                        to_string(mr) + "): ";
                    if (!askInt(p, BIG_BLIND, mr, extra)) { human.fold(); return; }
                    if (extra == mr) human.goAllIn(bot, pot);
                    else human.raiseBet(bot, pot, extra);
                    return;
                }
            }
            else if (ch == 4)
            {
                human.goAllIn(bot, pot);
                return;
            }
            else if (ch == 5)
            {
                human.fold();
                return;
            }
            else if (ch == 6)
            {
                human.viewCards(board);
            }
            else
            {
                cout << "  Showdown is only possible after the betting on the river is finished.\n";
            }
        }
    }


    void awardByFold()
    {
        Player* winner = human.isFolded() ? static_cast<Player*>(&bot) : &human;
        cout << "\n" << winner->getName() << " wins the pot: " << pot << " chips.\n";
        handPot = pot;
        handResult = (winner == &human) ? 1 : -1;
        winner->addChips(pot);
        pot = 0;
        if (winner == &human) bot.playLoseSound();
        else bot.playWinSound();
    }

    void showdownPhase(bool autoMode)
    {
        cout << "\n================== SHOWDOWN ==================\n";
        if (!autoMode)
        {
            cout << "Betting is finished.\n";
            while (true)
            {
                cout << "  6. View cards\n";
                cout << "  7. Showdown\n";
                int ch;
                if (!askInt("Your choice: ", 2, 7, ch)) break;
                if (ch == 6) human.viewCards(board);
                else if (ch == 7) break;
                else cout << "  Betting is already over - only options 6 and 7 are available.\n";
            }
        }

        cout << "\nCommunity cards:\n";
        printBoard(board);
        human.showdown(board);
        bot.showdown(board);

        int hs = bestScore(joinCards(human.getHand(), board));
        int bs = bestScore(joinCards(bot.getHand(), board));
        handBestScore = hs;
        handPot = pot;
        cout << "\n" << human.getName() << "'s hand: " << handName(hs) << "\n";
        cout << "Bot's hand: " << handName(bs) << "\n\n";

        if (hs > bs) {
            cout << "*** WINNER: " << human.getName() << "! Pot: " << pot << " chips ***\n";
            handResult = 1;
            human.addChips(pot);
            pot = 0;
            bot.playLoseSound();
        }
        else if (bs > hs) {
            cout << "*** WINNER: BOT! Pot: " << pot << " chips ***\n";
            handResult = -1;
            bot.addChips(pot);
            pot = 0;
            bot.playWinSound();
        }
        else {
            cout << "*** TIE! The pot is split equally ***\n";
            handResult = 0;
            human.addChips(pot - pot / 2);
            bot.addChips(pot / 2);
            pot = 0;
        }
    }
};

int main()
{
    SetConsoleOutputCP(65001);   // для символів
    SetConsoleCP(65001);

    g_seed = (unsigned int)GetTickCount() * 2654435761u + 12345u;
    if (g_seed == 0) g_seed = 1;
    for (int i = 0; i < 10; i++) rnd32();   // розминка генератора функцій щоб варіанти не повторювались кожної ігри

    Game game;
    game.welcome();
    while (game.authenticate())   // спочатку з'являється реєстрація / вхід
    {
        if (!game.run()) break;   // run() повертає true після виходу з акаунта
    }
    cout << "\nThanks for playing!\n";
    return 0;
}