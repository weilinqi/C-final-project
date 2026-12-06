// =====================================================================
//  星梦游乐园 · 票务系统（控制台版）
//  文件：ticket_system.cpp
//  标准：C++17
//  编译：g++ -std=c++17 -O2 -Wall -o ticket_system ticket_system.cpp
//  运行：./ticket_system      (Windows: ticket_system.exe)
//
//  功能：
//    1. 查询票价      —— 选择票种，查看四档日期的票价（可再指定入园日期）
//    2. 日期类型查询  —— 以月历形式展示每一天属于哪一档日期
//    3. 购买门票      —— 输入入园日期、票型、游客出生日期，自动判定票种并结算
//    4. 票价与规则说明
//    0. 退出（程序支持多次查询 / 多次购买）
// =====================================================================

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace park {

// =====================================================================
// 一、日期工具：用“距 1970-01-01 的天数”作为内部表示，便于做区间运算
// =====================================================================

inline bool isLeap(int y) { return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0); }

inline int daysInMonth(int y, int m) {
    static const int kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m < 1 || m > 12) return 0;
    if (m == 2 && isLeap(y)) return 29;
    return kDays[m - 1];
}

struct Date {
    int y = 1970;
    int m = 1;
    int d = 1;

    bool valid() const {
        return y >= 1900 && y <= 2100 && m >= 1 && m <= 12 && d >= 1 &&
               d <= daysInMonth(y, m);
    }

    // Howard Hinnant 的 days_from_civil 算法（与 from_civil 互逆）
    long serial() const {
        int yy = y - (m <= 2 ? 1 : 0);
        const int era = (yy >= 0 ? yy : yy - 399) / 400;
        const unsigned yoe = static_cast<unsigned>(yy - era * 400);
        const unsigned doy =
            static_cast<unsigned>((153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1);
        const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        return static_cast<long>(era) * 146097L + static_cast<long>(doe) - 719468L;
    }

    static Date fromSerial(long z) {
        z += 719468;
        const long era = (z >= 0 ? z : z - 146096) / 146097;
        const unsigned doe = static_cast<unsigned>(z - era * 146097);
        const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
        const long yy = static_cast<long>(yoe) + era * 400;
        const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
        const unsigned mp = (5 * doy + 2) / 153;
        const unsigned dd = doy - (153 * mp + 2) / 5 + 1;
        const unsigned mm = mp + (mp < 10 ? 3 : -9);
        Date r;
        r.y = static_cast<int>(yy + (mm <= 2 ? 1 : 0));
        r.m = static_cast<int>(mm);
        r.d = static_cast<int>(dd);
        return r;
    }

    Date plusDays(int n) const { return fromSerial(serial() + n); }

    // 0 = 星期日, 1 = 星期一 ... 6 = 星期六（1970-01-01 是星期四）
    int weekday() const {
        return static_cast<int>(((serial() % 7) + 7 + 4) % 7);
    }

    static const char* weekdayCN(int w) {
        static const char* kNames[7] = {"周日", "周一", "周二", "周三",
                                        "周四", "周五", "周六"};
        return kNames[(w % 7 + 7) % 7];
    }

    std::string toString() const {
        std::ostringstream os;
        os << y << '-' << std::setw(2) << std::setfill('0') << m << '-'
           << std::setw(2) << std::setfill('0') << d;
        return os.str();
    }

    std::string toStringCN() const {
        return toString() + "（" + weekdayCN(weekday()) + "）";
    }
};

// 支持 2026-07-20 / 2026/7/20 / 2026.7.20 / 20260720 四种写法
inline bool parseDate(const std::string& raw, Date& out) {
    // 去首尾空白
    const size_t b = raw.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return false;
    const size_t e = raw.find_last_not_of(" \t\r\n");
    const std::string s = raw.substr(b, e - b + 1);

    int y = 0, m = 0, d = 0;
    const bool allDigit = std::all_of(s.begin(), s.end(), [](char c) {
        return std::isdigit(static_cast<unsigned char>(c)) != 0;
    });

    if (allDigit) {
        // 形式一：8 位纯数字 YYYYMMDD
        if (s.size() != 8) return false;
        y = std::stoi(s.substr(0, 4));
        m = std::stoi(s.substr(4, 2));
        d = std::stoi(s.substr(6, 2));
    } else {
        // 形式二：三段数字，段间为同一种分隔符（- 或 / 或 .），每段不得为空
        int seg[3] = {0, 0, 0};
        size_t segLen[3] = {0, 0, 0};
        int n = 0;
        char sep = 0;
        size_t i = 0;
        while (i < s.size()) {
            if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
            size_t j = i;
            while (j < s.size() && std::isdigit(static_cast<unsigned char>(s[j]))) ++j;
            if (n >= 3) return false;
            const size_t len = j - i;
            if (len > 4) return false;
            seg[n] = std::stoi(s.substr(i, len));
            segLen[n] = len;
            ++n;
            if (j == s.size()) break;
            const char c = s[j];
            if (c != '-' && c != '/' && c != '.') return false;
            if (sep == 0) sep = c;
            else if (c != sep) return false;   // 混用分隔符
            i = j + 1;
            if (i == s.size()) return false;   // 分隔符结尾
        }
        if (n != 3) return false;
        if (segLen[1] > 2 || segLen[2] > 2) return false;   // 月份/日期最多两位
        y = seg[0];
        m = seg[1];
        d = seg[2];
    }

    Date t{y, m, d};
    if (!t.valid()) return false;
    out = t;
    return true;
}

inline Date todayDate() {
    // 用 std::localtime：MSVC / MinGW / GCC / Clang 签名一致，避免 localtime_s/localtime_r 的平台差异
    const std::time_t now = std::time(nullptr);
    const std::tm* t = std::localtime(&now);
    if (!t) return Date{1970, 1, 1};
    return Date{t->tm_year + 1900, t->tm_mon + 1, t->tm_mday};
}

inline double round2(double x) { return std::round(x * 100.0) / 100.0; }

// 控制台排版：中文按 2 列宽估算，使表格对齐
inline size_t displayWidth(const std::string& s) {
    size_t w = 0;
    for (size_t i = 0; i < s.size();) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) { w += 1; i += 1; }
        else if ((c >> 5) == 0x6) { w += 1; i += 2; }
        else if ((c >> 4) == 0xE) { w += 2; i += 3; }
        else { w += 2; i += 4; }
    }
    return w;
}

inline std::string padTo(const std::string& s, size_t width) {
    const size_t w = displayWidth(s);
    return w >= width ? s : s + std::string(width - w, ' ');
}

inline std::string money(double v) {
    std::ostringstream os;
    os << "￥" << std::fixed << std::setprecision(2) << v;
    return os.str();
}

inline std::string num2(double v) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(2) << v;
    return os.str();
}

// =====================================================================
// 二、日期类型（季节）与规则引擎
// =====================================================================

enum class Season { Regular = 0, SpecialRegular = 1, Peak = 2, SpecialPeak = 3 };
constexpr int kSeasonCount = 4;

inline const char* seasonName(Season s) {
    switch (s) {
        case Season::Regular: return "常规日";
        case Season::SpecialRegular: return "特殊常规日";
        case Season::Peak: return "高峰日";
        case Season::SpecialPeak: return "特别高峰日";
    }
    return "常规日";
}

inline const char* seasonMark(Season s) {
    switch (s) {
        case Season::Regular: return " ";
        case Season::SpecialRegular: return "*";
        case Season::Peak: return "#";
        case Season::SpecialPeak: return "@";
    }
    return " ";
}

// 标准票一日票基准价（元）：常规日 / 特殊常规日 / 高峰日 / 特别高峰日
inline double seasonBase(Season s) {
    static const double kBase[kSeasonCount] = {475.0, 539.0, 659.0, 799.0};
    return kBase[static_cast<int>(s)];
}

// ---------------------------------------------------------------------
//  票种与票型
// ---------------------------------------------------------------------

enum class Category { Standard = 0, Child = 1, Senior = 2, Disabled = 3, Infant = 4 };
constexpr int kCategoryCount = 5;

inline const char* categoryName(Category c) {
    switch (c) {
        case Category::Standard: return "标准票";
        case Category::Child: return "儿童票";
        case Category::Senior: return "老年票";
        case Category::Disabled: return "残障票";
        case Category::Infant: return "婴幼儿";
    }
    return "标准票";
}

inline const char* categoryNote(Category c) {
    switch (c) {
        case Category::Standard: return "（标准票价，100%）";
        case Category::Child: return "（游园当日年龄 3～11 周岁，按标准票 75%）";
        case Category::Senior: return "（游园当日年龄 60 周岁及以上，按标准票 75%）";
        case Category::Disabled: return "（持有效残障证明，按标准票 75%）";
        case Category::Infant: return "（游园当日未满 3 周岁，免票）";
    }
    return "";
}

inline double categoryRatio(Category c) {
    switch (c) {
        case Category::Standard: return 1.00;
        case Category::Child: return 0.75;
        case Category::Senior: return 0.75;
        case Category::Disabled: return 0.75;
        case Category::Infant: return 0.00;
    }
    return 1.00;
}

enum class TicketKind { OneDay = 0, TwoDay = 1 };

inline const char* ticketKindName(TicketKind k) {
    return k == TicketKind::OneDay ? "一日票" : "二日票";
}

// 二日票：连续两日入园，两日合计 9 折 => 一日票价 × 2 × 0.9 = 1.8 倍
constexpr double kTwoDayFactor = 1.8;

inline double unitPrice(Season s, Category c, TicketKind k) {
    const double base = seasonBase(s);
    const double ratio = categoryRatio(c);
    const double factor = (k == TicketKind::TwoDay) ? kTwoDayFactor : 1.0;
    return round2(base * ratio * factor);
}

// 游园当日周岁（按周岁计，生日当天即长一岁）
inline int ageOn(const Date& birth, const Date& visit) {
    // 2 月 29 日出生者：入园年非闰年时，把 2/28 视为生日
    int bd = birth.d;
    if (birth.m == 2 && birth.d == 29 && !isLeap(visit.y)) bd = 28;
    int age = visit.y - birth.y;
    if (visit.m < birth.m || (visit.m == birth.m && visit.d < bd)) --age;
    return age;
}

// 票种判定：婴幼儿 -> 残障 -> 儿童 -> 老年 -> 标准
inline Category classify(int age, bool hasDisabilityCert) {
    if (age < 3) return Category::Infant;
    if (hasDisabilityCert) return Category::Disabled;
    if (age <= 11) return Category::Child;
    if (age >= 60) return Category::Senior;
    return Category::Standard;
}

// ---------------------------------------------------------------------
//  票务日历：规则表 + 逐日查询
//  判定优先级：特别高峰日 > 高峰日 > 特殊常规日 > 常规日
// ---------------------------------------------------------------------
class Calendar {
public:
    struct Info {
        Season season;
        std::string reason;
    };

    static const Calendar& get() {
        static const Calendar inst;
        return inst;
    }

    static constexpr int kYearLo = 2024;    // 月历可浏览的年份范围
    static constexpr int kYearHi = 2035;
    static constexpr int kLunarLo = 2024;   // 农历节日表覆盖的年份范围
    static constexpr int kLunarHi = 2030;

    static bool lunarCovered(int year) { return year >= kLunarLo && year <= kLunarHi; }

    // 档位判定：公历规则（任意年份）与农历节日（按年维护）取最高档，最后按周末兜底
    Info lookup(const Date& d) const {
        const long s = d.serial();
        int best = -1;
        std::string why;

        for (const MdRule& r : md_) {
            const long a = Date{d.y, r.m1, r.d1}.serial();
            const long b = Date{d.y, r.m2, r.d2}.serial();
            if (s >= a && s <= b && static_cast<int>(r.season) > best) {
                best = static_cast<int>(r.season);
                why = r.reason;
            }
        }
        for (const Span& sp : lunar_) {
            if (s >= sp.start && s <= sp.end && static_cast<int>(sp.season) > best) {
                best = static_cast<int>(sp.season);
                why = sp.reason;
            }
        }
        if (best >= 0) return {static_cast<Season>(best), why};

        const int wd = d.weekday();
        if (wd == 0 || wd == 6) return {Season::SpecialRegular, "周末"};
        return {Season::Regular, "平日"};
    }

private:
    struct MdRule {
        int m1, d1, m2, d2;
        Season season;
        std::string reason;
    };
    struct Span {
        long start;
        long end;
        Season season;
        std::string reason;
    };

    std::vector<MdRule> md_;
    std::vector<Span> lunar_;

    Calendar() { build(); }

    void md(int m1, int d1, int m2, int d2, Season se, const char* why) {
        md_.push_back({m1, d1, m2, d2, se, why});
    }
    void addLunar(long s, long e, Season se, const char* why) {
        lunar_.push_back({s, e, se, why});
    }
    void addRel(int y, int m, int d, int from, int to, Season se, const char* why) {
        const long base = Date{y, m, d}.serial();
        addLunar(base + from, base + to, se, why);
    }

    void build() {
        // ---- 1. 公历规则：与年份无关，任意年份可用 ----
        md(1, 1, 1, 1, Season::SpecialPeak, "元旦");
        md(1, 2, 1, 3, Season::Peak, "元旦前后");
        md(12, 30, 12, 31, Season::Peak, "元旦前后");

        md(4, 4, 4, 6, Season::Peak, "清明假期");

        md(4, 30, 4, 30, Season::Peak, "五一前后");
        md(5, 1, 5, 3, Season::SpecialPeak, "五一假期");
        md(5, 4, 5, 5, Season::Peak, "五一假期");

        md(6, 1, 6, 1, Season::Peak, "国际儿童节");

        md(7, 1, 7, 14, Season::Peak, "暑期");
        md(7, 15, 8, 15, Season::SpecialPeak, "暑期客流高峰");
        md(8, 16, 8, 31, Season::Peak, "暑期");

        md(9, 30, 9, 30, Season::Peak, "国庆前后");
        md(10, 1, 10, 5, Season::SpecialPeak, "国庆假期");
        md(10, 6, 10, 7, Season::Peak, "国庆假期");
        md(10, 8, 10, 8, Season::Peak, "国庆前后");

        md(10, 24, 11, 1, Season::Peak, "万圣节特别活动");
        md(12, 24, 12, 25, Season::Peak, "圣诞季特别活动");

        // ---- 2. 农历节日：按年维护（2024～2030），区间由节日日期加减天数生成 ----
        struct MDY { int y, m, d; };
        static const MDY kSpring[] = {{2024, 2, 10}, {2025, 1, 29}, {2026, 2, 17}, {2027, 2, 6},
                                      {2028, 1, 26}, {2029, 2, 13}, {2030, 2, 3}};
        static const MDY kDuanwu[] = {{2024, 6, 10}, {2025, 5, 31}, {2026, 6, 19}, {2027, 6, 9},
                                      {2028, 5, 28}, {2029, 6, 16}, {2030, 6, 5}};
        static const MDY kMidAutumn[] = {{2024, 9, 17}, {2025, 10, 6}, {2026, 9, 25}, {2027, 9, 15},
                                         {2028, 10, 3}, {2029, 9, 22}, {2030, 9, 12}};

        // 除夕(D-1)～初五(D+4) 特别高峰；节前两日与初六～初八(D+5～D+7) 高峰
        for (const MDY& f : kSpring) {
            addRel(f.y, f.m, f.d, -1, 4, Season::SpecialPeak, "春节假期");
            addRel(f.y, f.m, f.d, -3, -2, Season::Peak, "春节前后");
            addRel(f.y, f.m, f.d, 5, 7, Season::Peak, "春节假期");
        }
        for (const MDY& f : kDuanwu) {
            addRel(f.y, f.m, f.d, -1, 1, Season::Peak, "端午假期");
        }
        for (const MDY& f : kMidAutumn) {
            addRel(f.y, f.m, f.d, -1, 1, Season::Peak, "中秋假期");
        }
    }
};

// =====================================================================
// 三、订单与结算
// =====================================================================

struct Visitor {
    Date birth;
    bool hasDisabilityCert = false;
};

struct VisitorInfo {
    Date birth;
    bool hasDisabilityCert = false;
    int age = 0;
    Category category = Category::Standard;
};

struct LineItem {
    Category category;
    int count;
    double unitPrice;
    double subtotal;
};

struct Order {
    std::string id;
    Date entry;
    TicketKind kind = TicketKind::OneDay;
    Season season = Season::Regular;
    std::string reason;
    std::vector<VisitorInfo> visitors;
    std::vector<LineItem> items;
    double total = 0.0;
};

class TicketOffice {
public:
    Order checkout(const Date& entry, TicketKind kind,
                   const std::vector<Visitor>& visitors) const {
        const Calendar::Info info = Calendar::get().lookup(entry);

        Order o;
        o.entry = entry;
        o.kind = kind;
        o.season = info.season;
        o.reason = info.reason;
        o.id = makeOrderId(entry);

        std::array<int, kCategoryCount> counts{};
        for (const Visitor& v : visitors) {
            VisitorInfo vi;
            vi.birth = v.birth;
            vi.hasDisabilityCert = v.hasDisabilityCert;
            vi.age = ageOn(v.birth, entry);
            vi.category = classify(vi.age, vi.hasDisabilityCert);
            ++counts[static_cast<int>(vi.category)];
            o.visitors.push_back(vi);
        }

        for (int i = 0; i < kCategoryCount; ++i) {
            if (counts[i] == 0) continue;
            const Category cat = static_cast<Category>(i);
            const double unit = unitPrice(o.season, cat, kind);
            const double sub = round2(unit * counts[i]);
            o.items.push_back({cat, counts[i], unit, sub});
            o.total = round2(o.total + sub);
        }
        return o;
    }

private:
    static std::string makeOrderId(const Date& entry) {
        static int seq = 0;
        ++seq;
        std::ostringstream os;
        os << "SD" << entry.y << std::setw(2) << std::setfill('0') << entry.m
           << std::setw(2) << std::setfill('0') << entry.d << '-'
           << std::setw(4) << std::setfill('0') << ((seq * 137 + 41) % 10000);
        return os.str();
    }
};

// =====================================================================
// 四、控制台界面
// =====================================================================

class ConsoleUI {
public:
    void run();

private:
    void banner() const;
    void menu() const;
    void queryPrice();
    void calendarView();
    void purchase();
    void rules() const;

    bool readLine(std::string& out) const;
    bool readInt(const std::string& prompt, int lo, int hi, int& out) const;
    bool readDate(const std::string& prompt, Date& out, bool& empty) const;

    void printPriceRow(Season s, Category c, const std::string& mark) const;
    void printOrder(const Order& o) const;
};

void ConsoleUI::banner() const {
    std::cout << "\n";
    std::cout << "  ============================================================\n";
    std::cout << "        星 梦 游 乐 园   ·   票 务 系 统\n";
    std::cout << "        指定日门票 | 一日票 · 二日票 | 多客群优惠\n";
    std::cout << "  ============================================================\n";
    std::cout << "  提示：所有输入项都可输入 q 返回上一级菜单\n\n";
}

void ConsoleUI::menu() const {
    std::cout << "  ------------------------------------------------------------\n";
    std::cout << "   1. 查询票价              2. 查询日期类型（月历）\n";
    std::cout << "   3. 购买门票              4. 票价与规则说明\n";
    std::cout << "   0. 退出系统\n";
    std::cout << "  ------------------------------------------------------------\n";
}

bool ConsoleUI::readLine(std::string& out) const {
    if (!std::getline(std::cin, out)) return false;
    const size_t b = out.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) {
        out.clear();
    } else {
        const size_t e = out.find_last_not_of(" \t\r\n");
        out = out.substr(b, e - b + 1);
    }
    return true;
}

bool ConsoleUI::readInt(const std::string& prompt, int lo, int hi, int& out) const {
    std::string line;
    for (;;) {
        std::cout << prompt;
        std::cout.flush();
        if (!readLine(line)) { std::cout << "\n"; return false; }
        if (line.empty()) continue;
        if (line == "q" || line == "Q") return false;
        try {
            size_t pos = 0;
            const int v = std::stoi(line, &pos);
            if (pos == line.size() && v >= lo && v <= hi) {
                out = v;
                std::cout << "\n";
                return true;
            }
        } catch (...) {
            // 非数字输入，落入下方提示
        }
        std::cout << "    ⚠ 请输入 " << lo << "～" << hi << " 之间的整数（q 返回）\n";
    }
}

bool ConsoleUI::readDate(const std::string& prompt, Date& out, bool& empty) const {
    std::string line;
    empty = false;
    for (;;) {
        std::cout << prompt;
        std::cout.flush();
        if (!readLine(line)) { std::cout << "\n"; return false; }
        if (line == "q" || line == "Q") return false;
        if (line.empty()) { empty = true; std::cout << "\n"; return true; }
        if (parseDate(line, out)) { std::cout << "\n"; return true; }
        std::cout << "    ⚠ 日期格式无效，示例：2026-10-02 / 2026/10/2 / 20261002\n";
    }
}

void ConsoleUI::printPriceRow(Season s, Category c, const std::string& mark) const {
    const double p1 = unitPrice(s, c, TicketKind::OneDay);
    const double p2 = unitPrice(s, c, TicketKind::TwoDay);
    std::cout << "  " << padTo(mark, 3) << padTo(seasonName(s), 12) << "一日票 "
              << padTo(money(p1), 11) << "二日票 " << money(p2) << "\n";
}

// ---------------------------------------------------------------------
// 功能 1：查询票价
// ---------------------------------------------------------------------
void ConsoleUI::queryPrice() {
    std::cout << "\n  ===== 查询票价 =====\n";
    int pick = 0;
    if (!readInt("  选择票种  1 标准票  2 儿童票  3 老年票  4 残障票  5 婴幼儿\n"
                 "  >> ",
                 1, 5, pick)) {
        return;
    }
    const Category cat = static_cast<Category>(pick - 1);

    std::cout << "\n  票种：" << categoryName(cat) << " " << categoryNote(cat) << "\n\n";

    Date probe;
    bool empty = false;
    // 先询问日期：直接回车表示只查看四档总表
    if (!readDate("  入园日期（直接回车=查看全部四档，输入 q 返回）：", probe, empty)) {
        return;
    }
    const bool hasDate = !empty;

    std::cout << "  " << padTo("日期类型", 14) << padTo("一日票价格", 14)
              << "二日票价格（连续两日 9 折）\n";
    std::cout << "  " << std::string(66, '-') << "\n";

    if (!hasDate) {
        for (int i = 0; i < kSeasonCount; ++i) {
            printPriceRow(static_cast<Season>(i), cat, " ");
        }
    } else {
        const Calendar::Info info = Calendar::get().lookup(probe);
        for (int i = 0; i < kSeasonCount; ++i) {
            const Season s = static_cast<Season>(i);
            const bool hit = (s == info.season);
            printPriceRow(s, cat, hit ? "→" : " ");
        }
        std::cout << "  " << std::string(66, '-') << "\n";
        std::cout << "  你的入园日期 " << probe.toStringCN() << " 属于【"
                  << seasonName(info.season) << "】（判定依据：" << info.reason << "）\n";
        if (!Calendar::lunarCovered(probe.y)) {
            std::cout << "  ⚠ " << probe.y << " 年农历节日未维护，仅按公历与周末规则判定\n";
        }
    }
    std::cout << "  " << std::string(66, '-') << "\n";
}

// ---------------------------------------------------------------------
// 功能 2：月历查询
// ---------------------------------------------------------------------
void ConsoleUI::calendarView() {
    std::cout << "\n  ===== 日期类型查询（月历）=====\n";
    const Date today = todayDate();
    int y = today.y, m = today.m;
    if (!readInt("  年份（2024～2035，q 返回）：", Calendar::kYearLo, Calendar::kYearHi, y)) return;
    if (!readInt("  月份（1～12）：", 1, 12, m)) return;

    std::cout << "\n            " << y << " 年 " << m << " 月\n";
    if (!Calendar::lunarCovered(y)) {
        std::cout << "    ⚠ " << y << " 年农历节日（春节/端午/中秋）未维护，仅按公历与周末规则判定\n";
    }
    std::cout << "\n";
    std::cout << "    ";
    for (const char* w : {"日", "一", "二", "三", "四", "五", "六"}) {
        std::cout << padTo(w, 4);
    }
    std::cout << "\n";

    const Date first{y, m, 1};
    const int startWd = first.weekday();
    const int dim = daysInMonth(y, m);

    std::array<int, kSeasonCount> counts{};
    std::cout << "    ";
    for (int i = 0; i < startWd; ++i) std::cout << "    ";

    for (int d = 1; d <= dim; ++d) {
        const Date cur{y, m, d};
        const Calendar::Info info = Calendar::get().lookup(cur);
        ++counts[static_cast<int>(info.season)];
        std::ostringstream cell;
        cell << std::setw(2) << d << (info.season == Season::Regular ? " " : seasonMark(info.season));
        std::cout << padTo(cell.str(), 4);
        if ((startWd + d) % 7 == 0) std::cout << "\n    ";
    }
    std::cout << "\n\n";
    std::cout << "  图例：空格=常规日  *=特殊常规日  #=高峰日  @=特别高峰日\n";
    std::cout << "  本月统计：";
    for (int i = 0; i < kSeasonCount; ++i) {
        std::cout << seasonName(static_cast<Season>(i)) << " " << counts[i] << " 天";
        std::cout << (i + 1 < kSeasonCount ? "，" : "\n");
    }
}

// ---------------------------------------------------------------------
// 功能 3：购买门票
// ---------------------------------------------------------------------
void ConsoleUI::purchase() {
    std::cout << "\n  ===== 购买门票 =====\n";

    Date entry;
    bool empty = false;
    if (!readDate("  入园日期（如 2026-10-24，q 返回）：", entry, empty)) return;
    if (empty) {
        std::cout << "    ⚠ 入园日期不能为空。\n";
        return;
    }

    const Date today = todayDate();
    if (entry.serial() < today.serial()) {
        std::cout << "    ⚠ 该日期早于今天，实际售卖需选择今日及以后的日期（演示模式继续）。\n";
    }
    if (!Calendar::lunarCovered(entry.y)) {
        std::cout << "    ⚠ " << entry.y << " 年的农历节日（春节/端午/中秋）未维护"
                     "（覆盖 " << Calendar::kLunarLo << "～" << Calendar::kLunarHi
                  << "），档位仅按公历与周末规则判定。\n";
    }

    int kindPick = 0;
    if (!readInt("  票的类型  1 一日票   2 二日票（q 返回）：", 1, 2, kindPick)) return;
    const TicketKind kind = (kindPick == 1) ? TicketKind::OneDay : TicketKind::TwoDay;

    int n = 0;
    if (!readInt("  本单游客人数（1～20，q 返回）：", 1, 20, n)) return;

    std::vector<Visitor> visitors;
    for (int i = 0; i < n; ++i) {
        std::cout << "\n  —— 第 " << (i + 1) << " 位游客 ——\n";
        Date birth;
        for (;;) {
            if (!readDate("  出生日期（如 2015-03-08，q 返回）：", birth, empty)) return;
            if (empty) {
                std::cout << "    ⚠ 出生日期不能为空。\n";
                continue;
            }
            if (birth.serial() > entry.serial()) {
                std::cout << "    ⚠ 出生日期不能晚于入园日期，请重新输入。\n";
                continue;
            }
            if (ageOn(birth, entry) > 120) {
                std::cout << "    ⚠ 游园当日年龄超过 120 岁，请检查出生日期。\n";
                continue;
            }
            break;
        }
        int dis = 0;
        if (!readInt("  是否持有效残障证明  1 是  0 否（q 返回）：", 0, 1, dis)) return;
        visitors.push_back(Visitor{birth, dis == 1});
    }

    const TicketOffice office;
    printOrder(office.checkout(entry, kind, visitors));
}

void ConsoleUI::printOrder(const Order& o) const {
    std::cout << "\n  ============================================================\n";
    std::cout << "   订单凭证\n";
    std::cout << "  ------------------------------------------------------------\n";
    std::cout << "   订单号：" << o.id << "\n";
    std::cout << "   入园日期：" << o.entry.toStringCN() << "\n";
    std::cout << "   日期类型：" << seasonName(o.season) << "（" << o.reason << "）\n";
    std::cout << "   票的类型：" << ticketKindName(o.kind);
    if (o.kind == TicketKind::TwoDay) {
        const Date day2 = o.entry.plusDays(1);
        std::cout << "（两日合计价，按入园首日档位定价）\n";
        std::cout << "   有效日期：" << o.entry.toString() << " 至 " << day2.toString()
                  << "（连续两日入园）";
        const Season s2 = Calendar::get().lookup(day2).season;
        if (s2 != o.season) {
            std::cout << "\n   提示：次日为【" << seasonName(s2)
                      << "】，本次按首日档位计价，次日不补差价";
        }
    }
    std::cout << "\n  ------------------------------------------------------------\n";
    std::cout << "   游客明细\n";
    for (size_t i = 0; i < o.visitors.size(); ++i) {
        const VisitorInfo& v = o.visitors[i];
        std::cout << "     " << (i + 1) << ". " << v.birth.toString() << "   游园当日 "
                  << padTo(std::to_string(v.age) + " 岁", 7) << categoryName(v.category);
        // 持证游客：婴幼儿判为免票；其余一律按残障票出票
        if (v.hasDisabilityCert) {
            if (v.age < 3)        std::cout << "（未满 3 周岁，免票）";
            else if (v.age <= 11) std::cout << "（持证出票，与儿童票同为 75%）";
            else if (v.age >= 60) std::cout << "（持证出票，与老年票同为 75%）";
        }
        std::cout << "\n";
    }
    std::cout << "  ------------------------------------------------------------\n";
    std::cout << "   购票汇总\n";
    for (const LineItem& it : o.items) {
        std::string unitText = money(it.unitPrice);
        if (o.kind == TicketKind::TwoDay) unitText += "（两日）";
        std::cout << "     · " << padTo(std::string(categoryName(it.category)) + " × " +
                                       std::to_string(it.count), 16)
                  << "单价 " << padTo(unitText, 20)
                  << "小计 " << money(it.subtotal) << "\n";
    }
    std::cout << "  ------------------------------------------------------------\n";
    std::cout << "   应付金额：" << money(o.total) << "\n";
    std::cout << "   提示：所有门票均为指定日票，请按票面日期入园。\n";
    std::cout << "  ============================================================\n";
}

// ---------------------------------------------------------------------
// 功能 4：规则说明
// ---------------------------------------------------------------------
void ConsoleUI::rules() const {
    std::cout << "\n  ===== 票价与规则说明 =====\n\n";
    std::cout << "  【基准价】标准票 · 一日票\n";
    std::cout << "     常规日 " << money(475) << "   特殊常规日 " << money(539)
              << "   高峰日 " << money(659) << "   特别高峰日 " << money(799) << "\n";
    std::cout << "     特殊常规日取题面 ￥539/￥599 的低档，高峰日取 ￥659/￥719 的低档；\n";
    std::cout << "     两档简化为单档是题注允许的简化，换高档只需改 seasonBase 的两个数。\n\n";
    std::cout << "  【票种折扣】75 折 / 免票对四档日期均生效（表 1 中为合并单元格）\n";
    std::cout << "     儿童票（游园当日 3～11 周岁，含）  标准票 × 75%\n";
    std::cout << "     老年票（游园当日 ≥60 周岁）        标准票 × 75%\n";
    std::cout << "     残障票（持有效残障证明）           标准票 × 75%\n";
    std::cout << "     婴幼儿（游园当日未满 3 周岁）      免票（仍需预约入园）\n";
    std::cout << "     同一游客只取一档优惠，不可叠加；持证游客一律按残障票出票。\n\n";
    std::cout << "  【二日票】连续两日入园的指定日门票，两日合计 9 折：\n";
    std::cout << "     单价 = 一日票价 × 2 × 90% = 一日票价 × 1.8（两日合计价，折合每日 9 折）\n";
    std::cout << "     按入园首日档位定价；次日档位不同不补差价，也不退差价。\n";
    std::cout << "     若乘在单日价上，二日票会低于一日票（常规日 427.50 < 475），故不采用。\n\n";
    std::cout << "  【日期类型判定优先级】特别高峰日 > 高峰日 > 特殊常规日 > 常规日\n";
    std::cout << "     特别高峰日：元旦、春节（除夕～初五）、五一（5/1～5/3）、\n";
    std::cout << "                 国庆（10/1～10/5）、暑期客流高峰（7/15～8/15）\n";
    std::cout << "     高峰日：清明、端午、中秋、春节节前两日与初六～初八、国庆前后、\n";
    std::cout << "             暑期（7/1～8/31 其余日期）、儿童节、万圣节与圣诞特别活动\n";
    std::cout << "     特殊常规日：普通周末；常规日：其余平日\n\n";
    std::cout << "  【覆盖范围与简化】\n";
    std::cout << "     公历规则（元旦/清明/五一/暑期/国庆/特别活动）与年份无关，任意年份适用；\n";
    std::cout << "     农历节日表覆盖 " << Calendar::kLunarLo << "～" << Calendar::kLunarHi
              << " 年，表外年份仅按公历与周末规则判定并给出提示。\n";
    std::cout << "     2 月 29 日出生者，在非闰年按 2 月 28 日计生日。\n";
    std::cout << "     非节假日周末一律按特殊常规日（题面「部分周末 / 部分平日」的简化）；\n";
    std::cout << "     清明按 4/4～4/6、暑期高峰按 7/15～8/15 近似，未逐日对照官方日历。\n\n";
    std::cout << "  【指定日票】所有门票仅限票面日期入园；本系统不办理改期与退票。\n";
    std::cout << "     演示模式允许选择已过去的日期，正式售票应限制为今日及以后。\n";
}

// ---------------------------------------------------------------------
// 主流程
// ---------------------------------------------------------------------
void ConsoleUI::run() {
    banner();
    for (;;) {
        menu();
        int choice = -1;
        if (!readInt("  请输入功能编号：", 0, 4, choice)) break;
        if (choice == 0) break;

        switch (choice) {
            case 1: queryPrice(); break;
            case 2: calendarView(); break;
            case 3: purchase(); break;
            case 4: rules(); break;
            default: break;
        }

        std::cout << "\n  按回车键返回主菜单...";
        std::cout.flush();
        std::string pauseLine;
        if (!std::getline(std::cin, pauseLine)) break;
    }
    std::cout << "\n  感谢使用星梦游乐园票务系统，祝您玩得开心！\n\n";
}

}  // namespace park

int main() {
    std::ios::sync_with_stdio(false);
    park::ConsoleUI ui;
    ui.run();
    return 0;
}
