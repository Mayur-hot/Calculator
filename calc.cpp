#include <gtk/gtk.h>
#include <glib/gstdio.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

enum class Mode { Standard, Scientific, Programmer };
enum class AngleUnit { Deg, Rad, Grad };
enum class Theme { Win7, Dark, ClassicGray, Mint, XP, Win98, System };

static std::string pretty_op(const std::string& op) {
    if (op == "*") return "×";
    if (op == "/") return "÷";
    if (op == "-") return "−";
    if (op == "AND") return "And";
    if (op == "OR") return "Or";
    if (op == "XOR") return "Xor";
    if (op == "LSH") return "≪";
    if (op == "RSH") return "≫";
    if (op == "MOD") return "Mod";
    return op;
}

static std::string prettify_expr(const std::string& expr) {
    std::istringstream iss(expr);
    std::string tok, out;
    while (iss >> tok) {
        if (!out.empty()) out.push_back(' ');
        out += pretty_op(tok);
    }
    if (!expr.empty() && expr.back() == ' ' && !out.empty()) out.push_back(' ');
    return out;
}

struct UnitDef {
    const char* name;
    double factor;
};

static const UnitDef kLenUnits[] = {
    {"Meter (m)", 1.0}, {"Kilometer (km)", 1000.0}, {"Centimeter (cm)", 0.01},
    {"Millimeter (mm)", 0.001}, {"Inch (in)", 0.0254}, {"Foot (ft)", 0.3048},
    {"Yard (yd)", 0.9144}, {"Mile (mi)", 1609.344},
};
static const UnitDef kMassUnits[] = {
    {"Kilogram (kg)", 1.0}, {"Gram (g)", 0.001}, {"Milligram (mg)", 1e-6},
    {"Metric ton (t)", 1000.0}, {"Pound (lb)", 0.45359237}, {"Ounce (oz)", 0.028349523125},
};
static const UnitDef kTempUnits[] = {
    {"Celsius (C)", 0.0}, {"Fahrenheit (F)", 1.0}, {"Kelvin (K)", 2.0},
};
static const UnitDef kDataUnits[] = {
    {"Bit (b)", 0.125}, {"Byte (B)", 1.0},
    {"Kilobyte (KB, 1000)", 1e3}, {"Megabyte (MB, 1000^2)", 1e6},
    {"Gigabyte (GB, 1000^3)", 1e9}, {"Terabyte (TB, 1000^4)", 1e12},
    {"Kibibyte (KiB, 1024)", 1024.0}, {"Mebibyte (MiB, 1024^2)", 1048576.0},
    {"Gibibyte (GiB, 1024^3)", 1073741824.0}, {"Tebibyte (TiB, 1024^4)", 1099511627776.0},
};
static const UnitDef kAreaUnits[] = {
    {"Sq meter (m²)", 1.0}, {"Sq kilometer (km²)", 1e6}, {"Sq foot (ft²)", 0.09290304},
    {"Sq yard (yd²)", 0.83612736}, {"Acre", 4046.8564224}, {"Hectare (ha)", 10000.0},
    {"Bigha (Gujarat)", 1618.74256896},
};
static const UnitDef kVolUnits[] = {
    {"Liter (L)", 1.0}, {"Milliliter (mL)", 0.001}, {"Cubic meter (m³)", 1000.0},
    {"US gallon (gal)", 3.785411784}, {"US cup", 0.2365882365}, {"Fluid oz (fl oz)", 0.0295735295625},
};
static const UnitDef kSpeedUnits[] = {
    {"m/s", 1.0}, {"km/h", 1.0 / 3.6}, {"mph", 0.44704}, {"Knot (kn)", 1852.0 / 3600.0},
};
static const UnitDef kPressUnits[] = {
    {"Pascal (Pa)", 1.0}, {"Kilopascal (kPa)", 1000.0}, {"Bar", 1e5},
    {"Atmosphere (atm)", 101325.0}, {"psi", 6894.757293168}, {"mmHg", 133.322387415},
};
static const UnitDef kEnergyUnits[] = {
    {"Joule (J)", 1.0}, {"Kilojoule (kJ)", 1e3}, {"Calorie (cal)", 4.184},
    {"Kilocalorie (kcal)", 4184.0}, {"Watt-hour (Wh)", 3600.0}, {"Kilowatt-hour (kWh)", 3.6e6},
};
static const UnitDef kFuelUnits[] = {
    {"km/L", 0.0}, {"L/100 km", 1.0}, {"mpg (US)", 2.0}, {"mpg (UK)", 3.0},
};
static const UnitDef kPowerUnits[] = {
    {"Watt (W)", 1.0}, {"Kilowatt (kW)", 1000.0}, {"Megawatt (MW)", 1e6},
    {"Horsepower (hp)", 745.6998715822702}, {"Metric hp (PS)", 735.49875},
    {"BTU/h", 1055.05585262 / 3600.0},
};
static const UnitDef kTimeUnits[] = {
    {"Nanosecond (ns)", 1e-9}, {"Microsecond (µs)", 1e-6}, {"Millisecond (ms)", 1e-3},
    {"Second (s)", 1.0}, {"Minute (min)", 60.0}, {"Hour (h)", 3600.0},
    {"Day (d)", 86400.0}, {"Week (wk)", 604800.0},
};
static const UnitDef kFreqUnits[] = {
    {"Hertz (Hz)", 1.0}, {"Kilohertz (kHz)", 1e3},
    {"Megahertz (MHz)", 1e6}, {"Gigahertz (GHz)", 1e9},
};
static const UnitDef kAngleUnits[] = {
    {"Degree (deg)", 1.0}, {"Radian (rad)", 180.0 / 3.14159265358979323846},
    {"Gradian (grad)", 0.9}, {"Arcminute (')", 1.0 / 60.0},
    {"Arcsecond (\")", 1.0 / 3600.0}, {"Turn", 360.0},
};

static void unit_table(int cat, const UnitDef*& arr, int& count) {
    if (cat == 0) { arr = kLenUnits; count = 8; }
    else if (cat == 1) { arr = kMassUnits; count = 6; }
    else if (cat == 2) { arr = kTempUnits; count = 3; }
    else if (cat == 3) { arr = kDataUnits; count = 10; }
    else if (cat == 4) { arr = kAreaUnits; count = 7; }
    else if (cat == 5) { arr = kVolUnits; count = 6; }
    else if (cat == 6) { arr = kSpeedUnits; count = 4; }
    else if (cat == 7) { arr = kPressUnits; count = 6; }
    else if (cat == 8) { arr = kEnergyUnits; count = 6; }
    else if (cat == 9) { arr = kFuelUnits; count = 4; }
    else if (cat == 10) { arr = kPowerUnits; count = 6; }
    else if (cat == 11) { arr = kTimeUnits; count = 8; }
    else if (cat == 12) { arr = kFreqUnits; count = 4; }
    else { arr = kAngleUnits; count = 6; }
}

static double convert_unit(int cat, int from_i, int to_i, double val) {
    if (cat == 9) {
        if (from_i == to_i) return val;
        constexpr double kMpgUs = 1.609344 / 3.785411784;
        constexpr double kMpgUk = 1.609344 / 4.54609;
        double kml = val;
        if (from_i == 1) {
            if (val <= 0.0) return std::numeric_limits<double>::quiet_NaN();
            kml = 100.0 / val;
        } else if (from_i == 2) {
            kml = val * kMpgUs;
        } else if (from_i == 3) {
            kml = val * kMpgUk;
        }
        if (to_i == 1) {
            if (kml <= 0.0) return std::numeric_limits<double>::quiet_NaN();
            return 100.0 / kml;
        }
        if (to_i == 2) return kml / kMpgUs;
        if (to_i == 3) return kml / kMpgUk;
        return kml;
    }
    if (cat == 2) {
        double c = val;
        if (from_i == 1) c = (val - 32.0) * 5.0 / 9.0;
        else if (from_i == 2) c = val - 273.15;
        if (to_i == 1) return c * 9.0 / 5.0 + 32.0;
        if (to_i == 2) return c + 273.15;
        return c;
    }
    const UnitDef* arr = nullptr;
    int n = 0;
    unit_table(cat, arr, n);
    if (from_i < 0 || from_i >= n || to_i < 0 || to_i >= n) return val;
    return val * arr[from_i].factor / arr[to_i].factor;
}

static bool parse_ymd(const char* text, GDate& out) {
    int a = 0, b = 0, c = 0;
    char sep1 = 0, sep2 = 0, extra = 0;
    if (std::sscanf(text, " %d%c%d%c%d %c", &a, &sep1, &b, &sep2, &c, &extra) != 5) return false;
    if ((sep1 != '-' && sep1 != '/') || sep2 != sep1) return false;
    int y = 0, m = 0, d = 0;
    if (a >= 100) {
        y = a; m = b; d = c;
    } else if (c >= 100) {
        d = a; m = b; y = c;
    } else {
        return false;
    }
    if (y < 1 || y > 9999 || m < 1 || m > 12 || d < 1 || d > 31) return false;
    if (!g_date_valid_dmy(static_cast<GDateDay>(d), static_cast<GDateMonth>(m), static_cast<GDateYear>(y)))
        return false;
    g_date_set_dmy(&out, static_cast<GDateDay>(d), static_cast<GDateMonth>(m), static_cast<GDateYear>(y));
    return true;
}

static void ymd_diff(const GDate& earlier, const GDate& later, int& yrs, int& mos, int& days) {
    int y1 = g_date_get_year(&earlier), m1 = g_date_get_month(&earlier), d1 = g_date_get_day(&earlier);
    int y2 = g_date_get_year(&later), m2 = g_date_get_month(&later), d2 = g_date_get_day(&later);
    yrs = y2 - y1;
    mos = m2 - m1;
    days = d2 - d1;
    if (days < 0) {
        --mos;
        int pm = (m2 == 1) ? 12 : (m2 - 1);
        int py = (m2 == 1) ? (y2 - 1) : y2;
        days += g_date_get_days_in_month(static_cast<GDateMonth>(pm), static_cast<GDateYear>(py));
    }
    if (mos < 0) {
        --yrs;
        mos += 12;
    }
}

static std::string today_ymd() {
    GDateTime* now = g_date_time_new_now_local();
    std::ostringstream oss;
    oss << std::setfill('0') << std::setw(4) << g_date_time_get_year(now) << "-"
        << std::setw(2) << g_date_time_get_month(now) << "-"
        << std::setw(2) << g_date_time_get_day_of_month(now);
    g_date_time_unref(now);
    return oss.str();
}

static std::string strip_commas_ws(const std::string& raw) {
    std::string out;
    for (char c : raw) {
        if (c == ',' || std::isspace(static_cast<unsigned char>(c))) continue;
        out.push_back(c);
    }
    return out;
}

static std::string trim_ws(const std::string& raw) {
    size_t a = 0;
    while (a < raw.size() && std::isspace(static_cast<unsigned char>(raw[a]))) ++a;
    size_t b = raw.size();
    while (b > a && std::isspace(static_cast<unsigned char>(raw[b - 1]))) --b;
    return raw.substr(a, b - a);
}

static int precedence(const std::string& op) {
    if (op == "+" || op == "-") return 1;
    if (op == "*" || op == "/") return 2;
    if (op == "^") return 3;
    return 0;
}

static double apply_op(double a, double b, const std::string& op, bool& err) {
    if (op == "+") return a + b;
    if (op == "-") return a - b;
    if (op == "*") return a * b;
    if (op == "/") {
        if (b == 0.0) {
            err = true;
            return 0.0;
        }
        return a / b;
    }
    if (op == "^") return std::pow(a, b);
    return b;
}

static double eval_expression(const std::string& expr, bool& err) {
    std::vector<double> vals;
    std::vector<std::string> ops;

    auto reduce_top = [&]() {
        if (ops.empty() || vals.size() < 2) {
            err = true;
            return;
        }
        std::string op = ops.back();
        ops.pop_back();
        double b = vals.back();
        vals.pop_back();
        double a = vals.back();
        vals.pop_back();
        double r = apply_op(a, b, op, err);
        if (!std::isfinite(r)) err = true;
        vals.push_back(r);
    };

    size_t i = 0;
    bool expect_value = true;

    while (i < expr.size() && !err) {
        if (std::isspace(static_cast<unsigned char>(expr[i]))) {
            ++i;
            continue;
        }
        if (expr[i] == '(') {
            ops.push_back("(");
            expect_value = true;
            ++i;
            continue;
        }
        if (expr[i] == ')') {
            while (!ops.empty() && ops.back() != "(" && !err) reduce_top();
            if (ops.empty()) {
                err = true;
                break;
            }
            ops.pop_back();
            expect_value = false;
            ++i;
            continue;
        }

        bool signed_num = expect_value && (expr[i] == '-' || expr[i] == '+') &&
                          i + 1 < expr.size() &&
                          (std::isdigit(static_cast<unsigned char>(expr[i + 1])) || expr[i + 1] == '.');

        if (signed_num || std::isdigit(static_cast<unsigned char>(expr[i])) || expr[i] == '.') {
            size_t start = i;
            if (expr[i] == '-' || expr[i] == '+') ++i;
            while (i < expr.size() &&
                   (std::isdigit(static_cast<unsigned char>(expr[i])) || expr[i] == '.')) {
                ++i;
            }
            if (i < expr.size() && (expr[i] == 'e' || expr[i] == 'E')) {
                ++i;
                if (i < expr.size() && (expr[i] == '+' || expr[i] == '-')) ++i;
                while (i < expr.size() && std::isdigit(static_cast<unsigned char>(expr[i]))) ++i;
            }
            try {
                vals.push_back(std::stod(expr.substr(start, i - start)));
            } catch (...) {
                err = true;
                break;
            }
            expect_value = false;
            continue;
        }

        std::string op(1, expr[i]);
        if (precedence(op) > 0) {
            while (!ops.empty() && ops.back() != "(" && !err) {
                int top_p = precedence(ops.back());
                int cur_p = precedence(op);
                bool pop = (op == "^") ? (top_p > cur_p) : (top_p >= cur_p);
                if (!pop) break;
                reduce_top();
            }
            ops.push_back(op);
            expect_value = true;
            ++i;
            continue;
        }
        err = true;
    }

    while (!ops.empty() && !err) {
        if (ops.back() == "(") {
            ops.pop_back();
            continue;
        }
        reduce_top();
    }

    if (err || vals.size() != 1 || !std::isfinite(vals[0])) {
        err = true;
        return 0.0;
    }
    return vals[0];
}

class CalcEngine {
public:
    void set_mode(Mode m) {
        mode_ = m;
        clear_all();
    }
    Mode mode() const { return mode_; }

    void set_angle(AngleUnit a) { angle_ = a; }
    void toggle_inv() { inv_ = !inv_; }
    bool inv() const { return inv_; }
    void set_base(int b) { base_ = b; entry_ = format_int(current_int()); fresh_entry_ = true; }
    void set_word_bits(int bits) {
        word_bits_ = bits;
        prog_acc_ = mask_int(prog_acc_);
        prog_last_rhs_ = mask_int(prog_last_rhs_);
        prog_memory_ = mask_int(prog_memory_);
        entry_ = format_int(mask_int(current_int()));
        fresh_entry_ = true;
    }
    int base() const { return base_; }
    int word_bits() const { return word_bits_; }
    uint64_t unsigned_bits() const {
        uint64_t u = static_cast<uint64_t>(mask_int(current_int()));
        if (word_bits_ < 64) u &= ((1ULL << word_bits_) - 1ULL);
        return u;
    }
    std::string format_in_base(int b) const {
        if (error_) return "-";
        int64_t v = mask_int(current_int());
        uint64_t u = static_cast<uint64_t>(v);
        if (word_bits_ < 64) u &= ((1ULL << word_bits_) - 1ULL);
        if (b == 10) {
            std::string dec = std::to_string(v);
            return grouping_ ? group_digits(dec) : dec;
        }
        std::string raw;
        if (b == 2) {
            if (u == 0) raw = "0";
            while (u > 0) {
                raw.push_back((u & 1ULL) ? '1' : '0');
                u >>= 1;
            }
            raw.assign(raw.rbegin(), raw.rend());
        } else {
            std::ostringstream oss;
            oss << std::uppercase << (b == 16 ? std::hex : std::oct) << u;
            raw = oss.str();
        }
        if (b != 16 && b != 2) return raw;
        std::string grouped;
        for (size_t i = 0; i < raw.size(); ++i) {
            if (i > 0 && (raw.size() - i) % 4 == 0) grouped.push_back(' ');
            grouped.push_back(raw[i]);
        }
        return grouped;
    }
    bool has_memory() const { return mode_ == Mode::Programmer ? (prog_memory_ != 0) : (memory_ != 0.0); }
    std::string take_history_line() {
        std::string out;
        out.swap(last_history_);
        return out;
    }

    void set_grouping(bool on) { grouping_ = on; }
    void set_indian_grouping(bool on) { indian_grouping_ = on; }
    bool indian_grouping() const { return indian_grouping_; }
    bool grouping() const { return grouping_; }

    void input_digit(char d) {
        if (error_) clear_all();
        if (mode_ == Mode::Programmer) {
            char u = static_cast<char>(std::toupper(static_cast<unsigned char>(d)));
            int v = (u >= '0' && u <= '9') ? (u - '0') : (u >= 'A' && u <= 'F' ? 10 + (u - 'A') : 99);
            if (v >= base_) return;
            std::string cand = (fresh_entry_ || entry_ == "0") ? std::string(1, u) : (entry_ + u);
            bool neg_dec = (base_ == 10 && !cand.empty() && cand[0] == '-');
            try {
                uint64_t val = std::stoull(neg_dec ? cand.substr(1) : cand, nullptr, base_);
                uint64_t max_u = 0;
                if (base_ == 10) {
                    uint64_t pos_max = (word_bits_ == 64)
                        ? static_cast<uint64_t>(INT64_MAX)
                        : ((1ULL << (word_bits_ - 1)) - 1ULL);
                    max_u = neg_dec ? (pos_max + 1ULL) : pos_max;
                } else {
                    max_u = (word_bits_ == 64) ? UINT64_MAX : ((1ULL << word_bits_) - 1ULL);
                }
                if (val > max_u) return;
            } catch (...) {
                return;
            }
            entry_ = cand;
            fresh_entry_ = false;
            return;
        }
        if (d < '0' || d > '9') return;
        if (mode_ == Mode::Scientific && sci_just_closed_) {
            sci_expr_ += "* ";
            sci_just_closed_ = false;
        }
        last_unary_.clear();
        if (fresh_entry_) {
            entry_ = std::string(1, d);
            fresh_entry_ = false;
        } else if (entry_ == "0") {
            entry_ = std::string(1, d);
        } else if (entry_.size() < 16) {
            entry_.push_back(d);
        }
    }

    void input_decimal() {
        if (mode_ == Mode::Programmer) return;
        if (error_) clear_all();
        if (fresh_entry_) {
            entry_ = "0.";
            fresh_entry_ = false;
        } else if (entry_.find('.') == std::string::npos) {
            entry_.push_back('.');
        }
    }

    void input_pi() {
        if (error_) clear_all();
        last_unary_.clear();
        sci_just_closed_ = false;
        entry_ = format_num(kPi);
        fresh_entry_ = false;
    }

    void set_from_decimal(const std::string& raw) {
        std::string cleaned = strip_commas_ws(raw);
        if (cleaned.empty()) return;
        if (mode_ == Mode::Programmer) {
            try {
                size_t idx = 0;
                int64_t iv = 0;
                if (cleaned[0] == '-') {
                    iv = std::stoll(cleaned, &idx, 10);
                } else {
                    iv = static_cast<int64_t>(std::stoull(cleaned, &idx, 10));
                }
                if (idx == cleaned.size()) {
                    if (error_) clear_all();
                    entry_ = format_int(mask_int(iv));
                    fresh_entry_ = true;
                    return;
                }
            } catch (...) {
            }
            try {
                size_t idx = 0;
                double dv = std::stod(cleaned, &idx);
                if (idx != cleaned.size() || !std::isfinite(dv)) return;
                if (error_) clear_all();
                entry_ = format_int(mask_int(static_cast<int64_t>(dv)));
                fresh_entry_ = true;
            } catch (...) {
            }
            return;
        }
        set_from_paste(cleaned);
        fresh_entry_ = true;
    }

    void set_from_paste(const std::string& raw) {
        std::string cleaned = strip_commas_ws(raw);
        if (cleaned.empty()) return;
        if (mode_ == Mode::Programmer) {
            if (base_ == 16 && cleaned.size() > 2 && cleaned[0] == '0' &&
                (cleaned[1] == 'x' || cleaned[1] == 'X')) {
                cleaned = cleaned.substr(2);
            } else if (base_ == 2 && cleaned.size() > 2 && cleaned[0] == '0' &&
                (cleaned[1] == 'b' || cleaned[1] == 'B')) {
                cleaned = cleaned.substr(2);
            }
            if (cleaned.empty()) return;
            try {
                size_t idx = 0;
                int64_t v = 0;
                if (base_ == 10 && cleaned[0] == '-') {
                    v = std::stoll(cleaned, &idx, 10);
                } else {
                    uint64_t u = std::stoull(cleaned, &idx, base_);
                    v = static_cast<int64_t>(u);
                }
                if (idx != cleaned.size()) return;
                if (error_) clear_all();
                entry_ = format_int(mask_int(v));
                fresh_entry_ = false;
            } catch (...) {
            }
            return;
        }
        try {
            size_t idx = 0;
            double v = std::stod(cleaned, &idx);
            if (idx != cleaned.size() || !std::isfinite(v)) return;
            if (error_) clear_all();
            entry_ = format_num(v);
            fresh_entry_ = false;
        } catch (...) {
        }
    }

    void backspace() {
        if (error_ || fresh_entry_) return;
        last_unary_.clear();
        if (entry_.size() <= 1 || (entry_.size() == 2 && entry_[0] == '-')) {
            entry_ = "0";
            fresh_entry_ = true;
        } else {
            entry_.pop_back();
        }
    }

    void clear_entry() {
        entry_ = "0";
        fresh_entry_ = true;
        error_ = false;
    }

    void clear_all() {
        clear_entry();
        acc_ = 0.0;
        last_unary_.clear();
        pending_op_.clear();
        last_op_.clear();
        last_rhs_ = 0.0;
        last_unary_.clear();
        sci_expr_.clear();
        sci_just_closed_ = false;
        open_parens_ = 0;
    }

    void negate() {
        if (error_) return;
        if (mode_ == Mode::Programmer) {
            uint64_t neg_u = 0ULL - static_cast<uint64_t>(current_int());
            entry_ = format_int(mask_int(static_cast<int64_t>(neg_u)));
            return;
        }
        entry_ = format_num(-current_value());
    }

    void percent() {
        if (error_) return;
        if (mode_ == Mode::Standard && !pending_op_.empty()) {
            entry_ = format_num(acc_ * current_value() / 100.0);
        } else {
            entry_ = format_num(current_value() / 100.0);
        }
        fresh_entry_ = true;
    }

    void unary(const std::string& op) {
        if (error_) return;
        if (mode_ == Mode::Scientific && sci_just_closed_) {
            int depth = 0;
            size_t cut = std::string::npos;
            for (size_t i = sci_expr_.size(); i > 0; --i) {
                char ch = sci_expr_[i - 1];
                if (ch == ')') ++depth;
                else if (ch == '(') {
                    --depth;
                    if (depth == 0) { cut = i - 1; break; }
                }
            }
            if (cut != std::string::npos) {
                double grp = eval_expression(sci_expr_.substr(cut), error_);
                sci_expr_.erase(cut);
                sci_just_closed_ = false;
                open_parens_ = 0;
                for (char ch : sci_expr_) {
                    if (ch == '(') ++open_parens_;
                    else if (ch == ')' && open_parens_ > 0) --open_parens_;
                }
                if (error_) { entry_ = "Invalid expression"; fresh_entry_ = true; return; }
                entry_ = format_num(grp);
            }
        }
        double x = current_value();
        double r = x;

        if (op == "NOT" && mode_ == Mode::Programmer) {
            std::string src = entry_;
            entry_ = format_int(mask_int(~current_int()));
            last_unary_ = "Not(" + src + ")";
            fresh_entry_ = true;
            return;
        }
        std::string unary_src = entry_;
        if (op == "sqrt") {
            if (x < 0.0) error_ = true;
            else r = std::sqrt(x);
        } else if (op == "recip") {
            if (x == 0.0) error_ = true;
            else r = 1.0 / x;
        } else if (op == "sq") {
            r = x * x;
        } else if (op == "sin") {
            if (inv_ && (x < -1.0 || x > 1.0)) error_ = true;
            else r = inv_ ? from_radians(std::asin(x)) : std::sin(to_radians(x));
        } else if (op == "cos") {
            if (inv_ && (x < -1.0 || x > 1.0)) error_ = true;
            else r = inv_ ? from_radians(std::acos(x)) : std::cos(to_radians(x));
        } else if (op == "tan") {
            r = inv_ ? from_radians(std::atan(x)) : std::tan(to_radians(x));
        } else if (op == "ln") {
            if (!inv_ && x <= 0.0) error_ = true;
            else r = inv_ ? std::exp(x) : std::log(x);
        } else if (op == "log") {
            if (!inv_ && x <= 0.0) error_ = true;
            else r = inv_ ? std::pow(10.0, x) : std::log10(x);
        } else if (op == "fact") {
            if (x < 0.0 || x > 170.0 || std::floor(x) != x) error_ = true;
            else r = std::tgamma(x + 1.0);
        }

        if (!std::isfinite(r)) error_ = true;
        entry_ = error_ ? "Invalid input" : format_num(r);
        if (!error_) {
            std::string tag = op;
            if (op == "sqrt") tag = "√";
            else if (op == "recip") tag = "1/";
            else if (op == "sq") tag = "sqr";
            else if (op == "fact") tag = "fact";
            else if (inv_ && op == "sin") tag = "sin⁻¹";
            else if (inv_ && op == "cos") tag = "cos⁻¹";
            else if (inv_ && op == "tan") tag = "tan⁻¹";
            else if (inv_ && op == "ln") tag = "e^";
            else if (inv_ && op == "log") tag = "10^";
            last_unary_ = tag + "(" + unary_src + ")";
            if (mode_ != Mode::Scientific) last_history_ = last_unary_ + " = " + display_text();
        }
        fresh_entry_ = true;
    }

    void binary(const std::string& op) {
        if (error_) return;
        if (mode_ == Mode::Programmer) {
            int64_t v = current_int();
            if (pending_op_.empty()) {
                prog_acc_ = v;
            } else if (!fresh_entry_) {
                prog_acc_ = apply_int_op(prog_acc_, v, pending_op_);
                entry_ = error_ ? "Cannot divide by zero" : format_int(prog_acc_);
            }
            pending_op_ = op;
            fresh_entry_ = true;
            return;
        }
        if (mode_ == Mode::Scientific) {
            if (sci_just_closed_) {
                sci_expr_ += op + " ";
                sci_just_closed_ = false;
            } else {
                sci_expr_ += entry_ + " " + op + " ";
            }
            fresh_entry_ = true;
            return;
        }

        double v = current_value();
        if (pending_op_.empty()) {
            acc_ = v;
        } else if (!fresh_entry_) {
            acc_ = apply_op(acc_, v, pending_op_, error_);
            entry_ = error_ ? "Cannot divide by zero" : format_num(acc_);
        }
        pending_op_ = op;
        fresh_entry_ = true;
    }

    void open_paren() {
        if (mode_ != Mode::Scientific || error_) return;
        if (sci_just_closed_) {
            sci_expr_ += "* ( ";
        } else if (!fresh_entry_) {
            sci_expr_ += entry_ + " * ( ";
        } else {
            sci_expr_ += "( ";
        }
        ++open_parens_;
        sci_just_closed_ = false;
        fresh_entry_ = true;
    }

    void close_paren() {
        if (mode_ != Mode::Scientific || error_ || open_parens_ == 0) return;
        if (sci_just_closed_) sci_expr_ += ") ";
        else sci_expr_ += entry_ + " ) ";
        --open_parens_;
        sci_just_closed_ = true;
        fresh_entry_ = true;
    }

    void equals() {
        if (error_) return;
        if (mode_ == Mode::Programmer) {
            if (!pending_op_.empty()) {
                prog_last_rhs_ = current_int();
                last_op_ = pending_op_;
                prog_acc_ = apply_int_op(prog_acc_, prog_last_rhs_, last_op_);
                pending_op_.clear();
            } else if (!last_op_.empty()) {
                prog_acc_ = apply_int_op(current_int(), prog_last_rhs_, last_op_);
            } else {
                prog_acc_ = current_int();
            }
            entry_ = error_ ? "Cannot divide by zero" : format_int(prog_acc_);
            fresh_entry_ = true;
            return;
        }
        if (mode_ == Mode::Scientific) {
            if (!sci_just_closed_ && fresh_entry_ && !sci_expr_.empty()) {
                entry_ = "Invalid expression";
                sci_expr_.clear();
                open_parens_ = 0;
                error_ = true;
                fresh_entry_ = true;
                return;
            }
            std::string full = sci_just_closed_ ? sci_expr_ : (sci_expr_ + entry_);
            for (int p = 0; p < open_parens_; ++p) full += " )";
            double r = eval_expression(full, error_);
            sci_expr_.clear();
            sci_just_closed_ = false;
            open_parens_ = 0;
            entry_ = error_ ? "Invalid expression" : format_num(r);
            if (!error_ && !full.empty()) last_history_ = prettify_expr(full) + " = " + display_text();
            fresh_entry_ = true;
            return;
        }

        std::string hist_lhs;
        if (!pending_op_.empty()) {
            last_rhs_ = current_value();
            last_op_ = pending_op_;
            hist_lhs = format_num(acc_) + " " + pretty_op(last_op_) + " " + format_num(last_rhs_);
            acc_ = apply_op(acc_, last_rhs_, last_op_, error_);
            pending_op_.clear();
        } else if (!last_op_.empty()) {
            hist_lhs = format_num(current_value()) + " " + pretty_op(last_op_) + " " + format_num(last_rhs_);
            acc_ = apply_op(current_value(), last_rhs_, last_op_, error_);
        } else {
            acc_ = current_value();
        }
        entry_ = error_ ? "Cannot divide by zero" : format_num(acc_);
        if (!error_ && !hist_lhs.empty()) last_history_ = hist_lhs + " = " + display_text();
        fresh_entry_ = true;
    }

    void memory(const std::string& op) {
        if (error_) return;
        if (mode_ == Mode::Programmer) {
            if (op == "MC") prog_memory_ = 0;
            else if (op == "MR") { entry_ = format_int(mask_int(prog_memory_)); fresh_entry_ = true; }
            else if (op == "MS") { prog_memory_ = current_int(); fresh_entry_ = true; }
            else if (op == "M+") { prog_memory_ = mask_int(prog_memory_ + current_int()); fresh_entry_ = true; }
            else if (op == "M-") { prog_memory_ = mask_int(prog_memory_ - current_int()); fresh_entry_ = true; }
            return;
        }
        if (op == "MC") memory_ = 0.0;
        else if (op == "MR") { entry_ = format_num(memory_); fresh_entry_ = true; }
        else if (op == "MS") { memory_ = current_value(); fresh_entry_ = true; }
        else if (op == "M+") { memory_ += current_value(); fresh_entry_ = true; }
        else if (op == "M-") { memory_ -= current_value(); fresh_entry_ = true; }
    }

    std::string expression_text() const {
        if (mode_ == Mode::Programmer) return pending_op_.empty() ? last_unary_ : (format_int(prog_acc_) + " " + pretty_op(pending_op_));
        if (mode_ == Mode::Scientific) return sci_expr_.empty() ? last_unary_ : prettify_expr(sci_expr_);
        if (pending_op_.empty()) return last_unary_;
        std::string base = format_num(acc_) + " " + pretty_op(pending_op_);
        return last_unary_.empty() ? base : (base + " " + last_unary_);
    }

    std::string raw_display_text() const { return entry_; }
    std::string preview_text() const {
        if (error_) return "";
        if (mode_ == Mode::Standard) {
            if (pending_op_.empty() || fresh_entry_) return "";
            bool err = false;
            double r = apply_op(acc_, current_value(), pending_op_, err);
            if (err || !std::isfinite(r)) return "";
            std::string f = format_num(r);
            return "= " + (grouping_ ? group_digits(f) : f);
        }
        if (mode_ == Mode::Scientific) {
            if (sci_expr_.empty()) return "";
            if (!sci_just_closed_ && fresh_entry_) return "";
            std::string full = sci_just_closed_ ? sci_expr_ : (sci_expr_ + entry_);
            for (int p = 0; p < open_parens_; ++p) full += " )";
            bool err = false;
            double r = eval_expression(full, err);
            if (err || !std::isfinite(r)) return "";
            std::string f = format_num(r);
            return "= " + (grouping_ ? group_digits(f) : f);
        }
        if (pending_op_.empty() || fresh_entry_) return "";
        bool err = false;
        int64_t res = eval_prog_op(prog_acc_, current_int(), pending_op_, word_bits_, err);
        if (err) return "";
        std::string f = format_int(res);
        if (grouping_ && base_ == 10) f = group_digits(f);
        return "= " + f;
    }

    std::string display_text() const {
        return (error_ || !grouping_ || (mode_ == Mode::Programmer && base_ != 10)) ? entry_ : group_digits(entry_);
    }

private:
    static constexpr double kPi = 3.14159265358979323846;

    static int64_t mask_bits(int64_t v, int bits) {
        if (bits == 8) return static_cast<int8_t>(v);
        if (bits == 16) return static_cast<int16_t>(v);
        if (bits == 32) return static_cast<int32_t>(v);
        return v;
    }
    static int64_t eval_prog_op(int64_t a, int64_t b, const std::string& op, int bits, bool& err) {
        a = mask_bits(a, bits);
        b = mask_bits(b, bits);
        uint64_t ua = static_cast<uint64_t>(a);
        uint64_t ub = static_cast<uint64_t>(b);
        if (bits < 64) {
            uint64_t m = (1ULL << bits) - 1ULL;
            ua &= m;
            ub &= m;
        }
        if (op == "+") return mask_bits(static_cast<int64_t>(ua + ub), bits);
        if (op == "-") return mask_bits(static_cast<int64_t>(ua - ub), bits);
        if (op == "*") return mask_bits(static_cast<int64_t>(ua * ub), bits);
        if (op == "/" || op == "MOD") {
            if (b == 0) { err = true; return 0; }
            if (bits == 64 && a == INT64_MIN && b == -1) return (op == "/") ? INT64_MIN : 0;
            return mask_bits(op == "/" ? (a / b) : (a % b), bits);
        }
        if (op == "AND") return mask_bits(a & b, bits);
        if (op == "OR") return mask_bits(a | b, bits);
        if (op == "XOR") return mask_bits(a ^ b, bits);
        if (op == "LSH") return (b < 0 || b >= bits) ? 0 : mask_bits(static_cast<int64_t>(ua << b), bits);
        if (op == "RSH") return (b < 0 || b >= bits) ? mask_bits(a < 0 ? -1 : 0, bits) : mask_bits(a >> b, bits);
        err = true;
        return 0;
    }
    int64_t mask_int(int64_t v) const {
        if (word_bits_ == 8) return static_cast<int8_t>(v);
        if (word_bits_ == 16) return static_cast<int16_t>(v);
        if (word_bits_ == 32) return static_cast<int32_t>(v);
        return v;
    }
    int64_t current_int() const {
        if (entry_.empty()) return 0;
        try {
            if (base_ == 10 && entry_[0] == '-') return mask_int(std::stoll(entry_, nullptr, 10));
            return mask_int(static_cast<int64_t>(std::stoull(entry_, nullptr, base_)));
        } catch (...) {
            return 0;
        }
    }
    int64_t apply_int_op(int64_t a, int64_t b, const std::string& op) {
        return eval_prog_op(a, b, op, word_bits_, error_);
    }
    std::string format_int(int64_t v) const {
        uint64_t u = static_cast<uint64_t>(mask_int(v));
        if (word_bits_ < 64) u &= ((1ULL << word_bits_) - 1ULL);
        if (base_ == 10) return std::to_string(mask_int(v));
        if (base_ == 2) {
            if (u == 0) return "0";
            std::string s;
            while (u > 0) { s.push_back((u & 1ULL) ? '1' : '0'); u >>= 1; }
            return std::string(s.rbegin(), s.rend());
        }
        std::ostringstream oss;
        oss << std::uppercase << (base_ == 16 ? std::hex : std::oct) << u;
        return oss.str();
    }
    double current_value() const {
        try { return std::stod(entry_); } catch (...) { return 0.0; }
    }

    double to_radians(double x) const {
        if (angle_ == AngleUnit::Deg) return x * kPi / 180.0;
        if (angle_ == AngleUnit::Grad) return x * kPi / 200.0;
        return x;
    }

    double from_radians(double r) const {
        if (angle_ == AngleUnit::Deg) return r * 180.0 / kPi;
        if (angle_ == AngleUnit::Grad) return r * 200.0 / kPi;
        return r;
    }

    static std::string format_num(double v) {
        if (std::abs(v) < 1e-15) v = 0.0;
        std::ostringstream oss;
        oss << std::setprecision(15) << v;
        return oss.str();
    }

    std::string group_digits(const std::string& s) const {
        if (s.find('e') != std::string::npos || s.find('E') != std::string::npos) return s;
        size_t start = (!s.empty() && s[0] == '-') ? 1 : 0;
        size_t dot = s.find('.', start);
        size_t end = (dot == std::string::npos) ? s.size() : dot;
        if (end - start <= 3) return s;

        std::string out = s.substr(0, start);
        for (size_t i = start; i < end; ++i) {
            size_t rem = end - i;
            bool comma = indian_grouping_
                ? (i > start && rem >= 3 && (rem == 3 || (rem > 3 && (rem - 3) % 2 == 0)))
                : (i > start && rem % 3 == 0);
            if (comma) out.push_back(',');
            out.push_back(s[i]);
        }
        if (dot != std::string::npos) out += s.substr(dot);
        return out;
    }

    Mode mode_ = Mode::Standard;
    AngleUnit angle_ = AngleUnit::Deg;
    bool inv_ = false;
    int base_ = 10;
    int word_bits_ = 64;
    int64_t prog_acc_ = 0;
    int64_t prog_last_rhs_ = 0;
    bool grouping_ = true;
    bool indian_grouping_ = false;
    std::string last_history_;
    std::string last_unary_;

    std::string entry_ = "0";
    bool fresh_entry_ = true;
    bool error_ = false;

    double acc_ = 0.0;
    std::string pending_op_;
    double last_rhs_ = 0.0;
    std::string last_op_;

    std::string sci_expr_;
    bool sci_just_closed_ = false;
    int open_parens_ = 0;
    double memory_ = 0.0;
    int64_t prog_memory_ = 0;
};

static const char* theme_css(Theme t) {
    switch (t) {
    case Theme::Dark:
        return R"(
window { background-color: #1e2126; }
#base-readout { background-color: #14171b; border: 1px solid #3c4352; border-radius: 3px; padding: 4px 6px; }
#base-readout label.base-tag { color: #7cb7ff; }
#base-readout label.base-val { color: #f4f7fb; }
menubar { background-color: #272b33; color: #e8ecf2; border-bottom: 1px solid #383e4a; }
#display-box { background-color: #14171b; border: 1px solid #3c4352; border-radius: 3px; padding: 6px 10px; }
#mem-label { color: #7cb7ff; font-family: "DejaVu Sans", sans-serif; font-size: 11px; font-weight: 700; }
#expr-label { color: #9aa4b5; font-family: "DejaVu Sans", sans-serif; font-size: 12px; }
#main-label { color: #f4f7fb; font-family: "DejaVu Sans", sans-serif; font-size: 26px; font-weight: 600; }
#angle-box { border: 1px solid #3c4352; border-radius: 3px; padding: 2px 6px; color: #dce3ee; }
button.calc-key { min-width: 44px; min-height: 32px; padding: 2px 6px; border-radius: 3px; border: 1px solid #434b5c; color: #dce3ee; background-image: none; background-color: #2b303a; }
button.calc-key.digit { background-color: #363c48; font-weight: 600; color: #ffffff; }
button.calc-key.active-inv { border-color: #6aa9ff; background-color: #264873; }
button.calc-key:hover { border-color: #7cb7ff; background-color: #434b5b; }
radiobutton, radiobutton label { color: #dce3ee; }
radiobutton:checked, radiobutton:checked > label { color: #7cb7ff; font-weight: 600; }
menubar > menuitem, menubar > menuitem label { color: #e8ecf2; }
menubar > menuitem:hover { background-color: #383e4a; }
menu { background-image: none; background-color: #272b33; border: 1px solid #3c4352; }
menu menuitem { background-image: none; background-color: transparent; }
menu menuitem, menu menuitem label { color: #e8ecf2; }
menu menuitem:hover { background-color: #264873; }
menu menuitem:hover, menu menuitem:hover label { color: #ffffff; }
#history-title { color: #7cb7ff; font-weight: 700; }
#history-panel list { background-image: none; background-color: #14171b; border: 1px solid #3c4352; }
#history-panel row, #history-panel row label { color: #f4f7fb; }
#history-panel row:selected, #history-panel row:hover { background-color: #264873; }
#tool-panel label { color: #f4f7fb; }
#tool-panel { background-image: none; background-color: #1e2126; border: 1px solid #3c4352; border-radius: 3px; padding: 6px; }
#tool-panel entry { background-image: none; background-color: #14171b; color: #f4f7fb; border: 1px solid #3c4352; caret-color: #f4f7fb; }
#tool-panel entry:focus { border-color: #7cb7ff; }
#tool-panel combobox button.combo { background-image: none; background-color: #2b303a; color: #dce3ee; border: 1px solid #3c4352; }
#tool-panel combobox button.combo cellview, #tool-panel combobox button.combo label { color: #dce3ee; }
#tool-panel combobox button.combo:hover { border-color: #7cb7ff; }
#preview-label { color: #7cb7ff; font-family: "DejaVu Sans", sans-serif; font-size: 13px; }
#notepad-view, #notepad-view text { background-image: none; background-color: #14171b; color: #f4f7fb; font-family: monospace; font-size: 13px; }
)";
    case Theme::ClassicGray:
        return R"(
window { background-color: #d4d0c8; }
#base-readout { background-color: #ffffff; border: 1px solid #7f7c75; border-radius: 0px; padding: 4px 6px; }
#base-readout label.base-tag { color: #000080; }
#base-readout label.base-val { color: #000000; }
menubar { background-color: #d4d0c8; color: #111111; border-bottom: 1px solid #9c9890; }
#display-box { background-color: #ffffff; border: 1px solid #7f7c75; border-radius: 0px; padding: 6px 10px; }
#mem-label { color: #000080; font-family: "DejaVu Sans", sans-serif; font-size: 11px; font-weight: 700; }
#expr-label { color: #555555; font-family: "DejaVu Sans", sans-serif; font-size: 12px; }
#main-label { color: #000000; font-family: "DejaVu Sans", sans-serif; font-size: 26px; font-weight: 600; }
#angle-box { border: 1px solid #8f8b83; border-radius: 0px; padding: 2px 6px; }
button.calc-key { min-width: 44px; min-height: 32px; padding: 2px 6px; border-radius: 0px; border: 1px solid #7f7c75; color: #111111; background-image: none; background-color: #e4e1da; }
button.calc-key.digit { background-color: #f3f1ec; font-weight: 600; }
button.calc-key.active-inv { border-color: #000080; background-color: #c7d4ea; }
button.calc-key:hover { background-color: #ece9e2; }
radiobutton, radiobutton label { color: #111111; }
radiobutton:checked, radiobutton:checked > label { color: #000080; font-weight: 600; }
menubar > menuitem, menubar > menuitem label { color: #111111; }
menubar > menuitem:hover { background-color: #000080; }
menu { background-image: none; background-color: #d4d0c8; border-top: 1px solid #ffffff; border-left: 1px solid #ffffff; border-right: 1px solid #404040; border-bottom: 1px solid #404040; padding: 2px; }
menu menuitem { background-image: none; background-color: #d4d0c8; padding: 3px 8px; }
menu menuitem, menu menuitem label, menu menuitem cellview { color: #000000; }
menu menuitem:hover, menu menuitem:selected { background-image: none; background-color: #0a246a; }
menu menuitem:hover label, menu menuitem:selected label { color: #ffffff; }
menu menuitem check { color: #000000; }
menu menuitem:hover check, menu menuitem:selected check { color: #ffffff; }
menu separator { background-color: #808080; min-height: 1px; margin: 3px 4px; }
menu menuitem, menu menuitem label { color: #111111; }
menu menuitem:hover { background-color: #000080; }
menu menuitem:hover, menu menuitem:hover label { color: #ffffff; }
#history-title { color: #000080; font-weight: 700; }
#history-panel list { background-image: none; background-color: #ffffff; border: 1px solid #7f7c75; }
#history-panel row, #history-panel row label { color: #000000; }
#history-panel row:selected, #history-panel row:hover { background-color: #000080; }
#history-panel row:selected label, #history-panel row:hover label { color: #ffffff; }
#tool-panel label { color: #111111; }
#tool-panel { background-image: none; background-color: #d4d0c8; border: 1px solid #7f7c75; border-radius: 3px; padding: 6px; }
#tool-panel entry { background-image: none; background-color: #ffffff; color: #000000; border: 1px solid #7f7c75; caret-color: #000000; }
#tool-panel entry:focus { border-color: #000080; }
#tool-panel combobox button.combo { background-image: none; background-color: #e4e1da; color: #111111; border: 1px solid #7f7c75; }
#tool-panel combobox button.combo cellview, #tool-panel combobox button.combo label { color: #111111; }
#tool-panel combobox button.combo:hover { border-color: #000080; }
menu menuitem > label, menu menuitem > box > label, menu menuitem accel { color: #000000; }
menu menuitem:hover > label, menu menuitem:hover > box > label, menu menuitem:hover accel,
menu menuitem:selected > label, menu menuitem:selected > box > label, menu menuitem:selected accel { color: #ffffff; }
#preview-label { color: #000080; font-family: "DejaVu Sans", sans-serif; font-size: 13px; }
#notepad-view, #notepad-view text { background-image: none; background-color: #ffffff; color: #000000; font-family: monospace; font-size: 13px; }
)";
    case Theme::Mint:
        return R"(
window { background-image: linear-gradient(to bottom, #eef8f3, #d7ede2); }
#base-readout { background-color: #f7fcf9; border: 1px solid #7fa893; border-radius: 4px; padding: 4px 6px; }
#base-readout label.base-tag { color: #185c3e; }
#base-readout label.base-val { color: #10241a; }
menubar { background-image: linear-gradient(to bottom, #f9fdfb, #e1f1e8); border-bottom: 1px solid #a9cbb9; }
#display-box { background-image: linear-gradient(to bottom, #e4f5ec, #ffffff 65%); border: 1px solid #7fa893; border-radius: 4px; padding: 6px 10px; }
#mem-label { color: #185c3e; font-family: "DejaVu Sans", sans-serif; font-size: 11px; font-weight: 700; }
#expr-label { color: #4c6d5d; font-family: "DejaVu Sans", sans-serif; font-size: 12px; }
#main-label { color: #10241a; font-family: "DejaVu Sans", sans-serif; font-size: 26px; font-weight: 600; }
#angle-box { border: 1px solid #9cc0ad; border-radius: 4px; padding: 2px 6px; }
button.calc-key { min-width: 44px; min-height: 32px; padding: 2px 6px; border-radius: 4px; border: 1px solid #7fa692; color: #154530; background-image: linear-gradient(to bottom, #eff9f4, #dceddf 49%, #cce4d5 50%, #d8ece0); }
button.calc-key.digit { background-image: linear-gradient(to bottom, #ffffff, #f2faf6 49%, #e4f3eb 50%, #edf7f2); font-weight: 600; }
button.calc-key.active-inv { border-color: #2b8a5e; background-image: linear-gradient(to bottom, #c9f2dc, #a3e6c3); }
button.calc-key:hover { border-color: #2b8a5e; background-image: linear-gradient(to bottom, #dcf7e8, #bcecd2); }
radiobutton, radiobutton label { color: #154530; }
radiobutton:checked, radiobutton:checked > label { color: #0f3826; font-weight: 600; }
menubar > menuitem, menubar > menuitem label { color: #154530; }
menubar > menuitem:hover { background-color: #cce8d8; }
menu { background-image: none; background-color: #f3fbf7; border: 1px solid #7fa893; }
menu menuitem { background-image: none; background-color: transparent; }
menu menuitem, menu menuitem label { color: #154530; }
menu menuitem:hover { background-color: #2b8a5e; }
menu menuitem:hover, menu menuitem:hover label { color: #ffffff; }
#history-title { color: #185c3e; font-weight: 700; }
#history-panel list { background-image: none; background-color: #f7fcf9; border: 1px solid #7fa893; }
#history-panel row, #history-panel row label { color: #10241a; }
#history-panel row:selected, #history-panel row:hover { background-color: #cce8d8; }
#tool-panel label { color: #10241a; }
#tool-panel { background-image: none; background-color: #e6f4ec; border: 1px solid #7fa893; border-radius: 3px; padding: 6px; }
#tool-panel entry { background-image: none; background-color: #f7fcf9; color: #10241a; border: 1px solid #7fa893; caret-color: #10241a; }
#tool-panel entry:focus { border-color: #2b8a5e; }
#tool-panel combobox button.combo { background-image: none; background-color: #dff1e7; color: #154530; border: 1px solid #7fa893; }
#tool-panel combobox button.combo cellview, #tool-panel combobox button.combo label { color: #154530; }
#tool-panel combobox button.combo:hover { border-color: #2b8a5e; }
#preview-label { color: #185c3e; font-family: "DejaVu Sans", sans-serif; font-size: 13px; }
#notepad-view, #notepad-view text { background-image: none; background-color: #f7fcf9; color: #10241a; font-family: monospace; font-size: 13px; }
)";
    case Theme::Win98:
        return R"(
window { background-color: #c0c0c0; }
menubar { background-color: #c0c0c0; color: #000000; border-bottom: 1px solid #808080; }
#display-box {
  background-color: #ffffff;
  border-top: 2px solid #808080;
  border-left: 2px solid #808080;
  border-right: 2px solid #ffffff;
  border-bottom: 2px solid #ffffff;
  border-radius: 0px;
  padding: 6px 10px;
}
#mem-label { color: #000080; font-family: "DejaVu Sans", sans-serif; font-size: 11px; font-weight: 700; }
#expr-label { color: #404040; font-family: "DejaVu Sans", sans-serif; font-size: 12px; }
#main-label { color: #000000; font-family: "DejaVu Sans", sans-serif; font-size: 26px; font-weight: 600; }
#angle-box { border: 1px solid #808080; border-radius: 0px; padding: 2px 6px; color: #000000; }
#base-readout {
  background-color: #ffffff;
  border-top: 2px solid #808080;
  border-left: 2px solid #808080;
  border-right: 2px solid #ffffff;
  border-bottom: 2px solid #ffffff;
  border-radius: 0px;
  padding: 4px 6px;
}
#base-readout label.base-tag { color: #000080; }
#base-readout label.base-val { color: #000000; }
button.calc-key {
  min-width: 44px;
  min-height: 32px;
  padding: 2px 6px;
  border-radius: 0px;
  border-top: 2px solid #ffffff;
  border-left: 2px solid #ffffff;
  border-right: 2px solid #808080;
  border-bottom: 2px solid #808080;
  color: #800000;
  background-image: none;
  background-color: #c0c0c0;
}
button.calc-key.digit { color: #0000ff; font-weight: 700; }
button.calc-key.active-inv { background-color: #000080; color: #ffffff; }
button.calc-key:hover { background-color: #d0d0d0; }
button.calc-key:active {
  border-top: 2px solid #808080;
  border-left: 2px solid #808080;
  border-right: 2px solid #ffffff;
  border-bottom: 2px solid #ffffff;
}
radiobutton, radiobutton label { color: #000000; }
radiobutton:checked, radiobutton:checked > label { color: #000080; font-weight: 700; }
menubar > menuitem, menubar > menuitem label { color: #000000; }
menubar > menuitem:hover { background-color: #000080; }
menu { background-image: none; background-color: #c0c0c0; border-top: 2px solid #ffffff; border-left: 2px solid #ffffff; border-right: 2px solid #404040; border-bottom: 2px solid #404040; padding: 2px; }
menu menuitem { background-image: none; background-color: #c0c0c0; padding: 3px 8px; }
menu menuitem, menu menuitem label, menu menuitem cellview { color: #000000; }
menu menuitem:hover, menu menuitem:selected { background-image: none; background-color: #000080; }
menu menuitem:hover label, menu menuitem:selected label { color: #ffffff; }
menu menuitem check { color: #000000; }
menu menuitem:hover check, menu menuitem:selected check { color: #ffffff; }
menu separator { background-color: #808080; min-height: 1px; margin: 3px 4px; }
menu menuitem, menu menuitem label { color: #000000; }
menu menuitem:hover { background-color: #000080; }
menu menuitem:hover, menu menuitem:hover label { color: #ffffff; }
#history-title { color: #000080; font-weight: 700; }
#history-panel list { background-image: none; background-color: #ffffff; border: 1px solid #808080; }
#history-panel row, #history-panel row label { color: #000000; }
#history-panel row:selected, #history-panel row:hover { background-color: #000080; }
#history-panel row:selected label, #history-panel row:hover label { color: #ffffff; }
#tool-panel label { color: #000000; }
#tool-panel { background-image: none; background-color: #c0c0c0; border: 1px solid #808080; border-radius: 3px; padding: 6px; }
#tool-panel entry { background-image: none; background-color: #ffffff; color: #000000; border: 1px solid #808080; caret-color: #000000; }
#tool-panel entry:focus { border-color: #000080; }
#tool-panel combobox button.combo { background-image: none; background-color: #c0c0c0; color: #000000; border: 1px solid #808080; }
#tool-panel combobox button.combo cellview, #tool-panel combobox button.combo label { color: #000000; }
#tool-panel combobox button.combo:hover { border-color: #000080; }
menu menuitem > label, menu menuitem > box > label, menu menuitem accel { color: #000000; }
menu menuitem:hover > label, menu menuitem:hover > box > label, menu menuitem:hover accel,
menu menuitem:selected > label, menu menuitem:selected > box > label, menu menuitem:selected accel { color: #ffffff; }
#preview-label { color: #000080; font-family: "DejaVu Sans", sans-serif; font-size: 13px; }
menubar > menuitem:hover, menubar > menuitem:selected { background-image: none; background-color: #000080; }
menubar > menuitem:hover > label, menubar > menuitem:selected > label { color: #ffffff; }
menu * { color: #000000; }
menu > menuitem { background-image: none; background-color: #c0c0c0; }
menu > menuitem:hover, menu > menuitem:selected { background-image: none; background-color: #000080; }
menu > menuitem:hover *, menu > menuitem:selected * { color: #ffffff; }
menu > menuitem:disabled * { color: #606060; }
#notepad-view, #notepad-view text { background-image: none; background-color: #ffffff; color: #000000; font-family: monospace; font-size: 13px; }
)";
    case Theme::System:
        return R"(
#display-box {
  background-color: @theme_base_color;
  border: 1px solid @borders;
  border-radius: 3px;
  padding: 6px 10px;
}
#mem-label { color: @theme_selected_bg_color; font-size: 11px; font-weight: 700; }
#expr-label { color: @theme_fg_color; opacity: 0.72; font-size: 12px; }
#main-label { color: @theme_text_color; font-size: 26px; font-weight: 600; }
#angle-box { border: 1px solid @borders; border-radius: 3px; padding: 2px 6px; }
#base-readout {
  background-color: @theme_base_color;
  border: 1px solid @borders;
  border-radius: 3px;
  padding: 4px 6px;
}
#base-readout label.base-tag { color: @theme_selected_bg_color; }
#base-readout label.base-val { color: @theme_text_color; }
#history-title { color: @theme_fg_color; font-weight: 700; }
#tool-panel { border: 1px solid @borders; border-radius: 3px; padding: 6px; }
button.calc-key { min-width: 44px; min-height: 32px; padding: 2px 6px; }
button.calc-key.digit { font-weight: 600; }
button.calc-key.active-inv {
  background-image: none;
  background-color: @theme_selected_bg_color;
  color: @theme_selected_fg_color;
}
#preview-label { color: @theme_selected_bg_color; font-family: "DejaVu Sans", sans-serif; font-size: 13px; }
#notepad-view, #notepad-view text { background-image: none; background-color: @theme_base_color; color: @theme_text_color; font-family: monospace; font-size: 13px; }
)";
    case Theme::XP:
        return R"(
window { background-color: #ece9d8; }
menubar { background-image: linear-gradient(to bottom, #2a7ae2, #1956b8); color: #ffffff; border-bottom: 1px solid #0f3d8c; }
#display-box { background-color: #ffffff; border: 1px solid #7f9db9; border-radius: 2px; padding: 6px 10px; }
#mem-label { color: #003399; font-family: "DejaVu Sans", sans-serif; font-size: 11px; font-weight: 700; }
#expr-label { color: #3d5575; font-family: "DejaVu Sans", sans-serif; font-size: 12px; }
#main-label { color: #000000; font-family: "DejaVu Sans", sans-serif; font-size: 26px; font-weight: 600; }
#angle-box { border: 1px solid #aca899; border-radius: 3px; padding: 2px 6px; color: #000000; }
#base-readout { background-color: #ffffff; border: 1px solid #7f9db9; border-radius: 2px; padding: 4px 6px; }
#base-readout label.base-tag { color: #003399; }
#base-readout label.base-val { color: #000000; }
button.calc-key { min-width: 44px; min-height: 32px; padding: 2px 6px; border-radius: 4px; border: 1px solid #003c74; color: #003399; background-image: linear-gradient(to bottom, #ffffff, #e3e8f2 60%, #d4dcee); }
button.calc-key.digit { color: #000000; font-weight: 600; background-image: linear-gradient(to bottom, #ffffff, #f3f2ec 65%, #e4e1d5); }
button.calc-key.active-inv { border-color: #2f7d2f; background-image: linear-gradient(to bottom, #6ad158, #38a832); color: #ffffff; }
button.calc-key:hover { border-color: #e68b2c; background-image: linear-gradient(to bottom, #fff5dc, #ffd98a); }
radiobutton, radiobutton label { color: #000000; }
radiobutton:checked, radiobutton:checked > label { color: #003399; font-weight: 600; }
menubar > menuitem, menubar > menuitem label { color: #ffffff; }
menubar > menuitem:hover { background-color: #316ac5; }
menu { background-image: none; background-color: #ffffff; border: 1px solid #aca899; }
menu menuitem { background-image: none; background-color: transparent; }
menu menuitem, menu menuitem label { color: #000000; }
menu menuitem:hover { background-color: #316ac5; }
menu menuitem:hover, menu menuitem:hover label { color: #ffffff; }
#history-title { color: #003399; font-weight: 700; }
#history-panel list { background-image: none; background-color: #ffffff; border: 1px solid #7f9db9; }
#history-panel row, #history-panel row label { color: #000000; }
#history-panel row:selected, #history-panel row:hover { background-color: #316ac5; }
#history-panel row:selected label, #history-panel row:hover label { color: #ffffff; }
#tool-panel label { color: #000000; }
#tool-panel { background-image: none; background-color: #ece9d8; border: 1px solid #7f9db9; border-radius: 3px; padding: 6px; }
#tool-panel entry { background-image: none; background-color: #ffffff; color: #000000; border: 1px solid #7f9db9; caret-color: #000000; }
#tool-panel entry:focus { border-color: #e68b2c; }
#tool-panel combobox button.combo { background-image: none; background-color: #eef1f7; color: #003399; border: 1px solid #7f9db9; }
#tool-panel combobox button.combo cellview, #tool-panel combobox button.combo label { color: #003399; }
#tool-panel combobox button.combo:hover { border-color: #e68b2c; }
#preview-label { color: #003399; font-family: "DejaVu Sans", sans-serif; font-size: 13px; }
#notepad-view, #notepad-view text { background-image: none; background-color: #ffffff; color: #000000; font-family: monospace; font-size: 13px; }
)";
    case Theme::Win7:
    default:
        return R"(
window { background-image: linear-gradient(to bottom, #edf3fa, #d9e4f1); }
#base-readout { background-color: #f7faff; border: 1px solid #8e9cad; border-radius: 3px; padding: 4px 6px; }
#base-readout label.base-tag { color: #1e395b; }
#base-readout label.base-val { color: #111111; }
menubar { background-image: linear-gradient(to bottom, #fefefe, #e5eaf5); border-bottom: 1px solid #b6c2d4; }
#display-box { background-image: linear-gradient(to bottom, #e5eefb, #ffffff 65%); border: 1px solid #8e9cad; border-radius: 3px; padding: 6px 10px; }
#mem-label { color: #1e395b; font-family: "DejaVu Sans", sans-serif; font-size: 11px; font-weight: 700; }
#expr-label { color: #5b6878; font-family: "DejaVu Sans", sans-serif; font-size: 12px; }
#main-label { color: #111111; font-family: "DejaVu Sans", sans-serif; font-size: 26px; font-weight: 600; }
#angle-box { border: 1px solid #b5c4d6; border-radius: 3px; padding: 2px 6px; }
button.calc-key { min-width: 44px; min-height: 32px; padding: 2px 6px; border-radius: 3px; border: 1px solid #8797aa; color: #1e395b; background-image: linear-gradient(to bottom, #f0f6fb, #e2eaf3 49%, #d5e0ed 50%, #dce6f2); }
button.calc-key.digit { background-image: linear-gradient(to bottom, #ffffff, #f5f9fc 49%, #e8f0f7 50%, #f1f6fb); font-weight: 600; }
button.calc-key.active-inv { border-color: #3c7fb1; background-image: linear-gradient(to bottom, #dceeff, #b7dbff 49%, #99cbff 50%, #b5daff); }
button.calc-key:hover { border-color: #ffb700; background-image: linear-gradient(to bottom, #fff6df, #ffe8b0 49%, #ffd778 50%, #ffe6a8); }
radiobutton, radiobutton label { color: #1e395b; }
radiobutton:checked, radiobutton:checked > label { color: #0f2947; font-weight: 600; }
menubar > menuitem, menubar > menuitem label { color: #1e395b; }
menubar > menuitem:hover { background-color: #dcebff; }
menu { background-image: none; background-color: #f4f7fc; border: 1px solid #8e9cad; }
menu menuitem { background-image: none; background-color: transparent; }
menu menuitem, menu menuitem label { color: #1e395b; }
menu menuitem:hover { background-color: #cde3ff; }
menu menuitem:hover, menu menuitem:hover label { color: #0f2947; }
#history-title { color: #1e395b; font-weight: 700; }
#history-panel list { background-image: none; background-color: #f7faff; border: 1px solid #8e9cad; }
#history-panel row, #history-panel row label { color: #111111; }
#history-panel row:selected, #history-panel row:hover { background-color: #cde3ff; }
#tool-panel label { color: #1e395b; }
#tool-panel { background-image: none; background-color: #e6eff8; border: 1px solid #8e9cad; border-radius: 3px; padding: 6px; }
#tool-panel entry { background-image: none; background-color: #f7faff; color: #111111; border: 1px solid #8e9cad; caret-color: #111111; }
#tool-panel entry:focus { border-color: #3c7fb1; }
#tool-panel combobox button.combo { background-image: none; background-color: #eaf1f9; color: #1e395b; border: 1px solid #8e9cad; }
#tool-panel combobox button.combo cellview, #tool-panel combobox button.combo label { color: #1e395b; }
#tool-panel combobox button.combo:hover { border-color: #3c7fb1; }
#preview-label { color: #3c6998; font-family: "DejaVu Sans", sans-serif; font-size: 13px; }
#notepad-view, #notepad-view text { background-image: none; background-color: #f7faff; color: #111111; font-family: monospace; font-size: 13px; }
)";
    }
}

struct App {
    CalcEngine eng;
    GtkWindow* win = nullptr;
    GtkCssProvider* css = nullptr;
    Theme theme = Theme::Win7;
    GtkLabel* mem_lbl = nullptr;
    GtkLabel* expr_lbl = nullptr;
    GtkLabel* main_lbl = nullptr;
    GtkWidget* sci_panel = nullptr;
    GtkWidget* prog_panel = nullptr;
    GtkWidget* hex_rb = nullptr;
    GtkWidget* dec_rb = nullptr;
    GtkWidget* oct_rb = nullptr;
    GtkWidget* bin_rb = nullptr;
    GtkWidget* qw_rb = nullptr;
    GtkWidget* dw_rb = nullptr;
    GtkWidget* wd_rb = nullptr;
    GtkWidget* by_rb = nullptr;
    GtkWidget* grp_item = nullptr;
    GtkWidget* ind_item = nullptr;
    GtkWidget* hist_panel = nullptr;
    GtkWidget* hist_list = nullptr;
    GtkWidget* hist_item = nullptr;
    bool syncing_radios = false;
    bool instant_preview = false;
    GtkLabel* preview_lbl = nullptr;
    GtkWidget* instant_item = nullptr;
    GtkWidget* std_item = nullptr;
    GtkWidget* sci_item = nullptr;
    GtkWidget* prog_item = nullptr;
    GtkWidget* unit_item = nullptr;
    GtkWidget* date_item = nullptr;
    GtkWidget* bday_item = nullptr;
    GtkWidget* note_item = nullptr;
    GtkWidget* unit_panel = nullptr;
    GtkWidget* unit_cat = nullptr;
    GtkWidget* unit_from = nullptr;
    GtkWidget* unit_to = nullptr;
    GtkWidget* unit_in = nullptr;
    GtkWidget* unit_out = nullptr;
    GtkWidget* date_panel = nullptr;
    GtkWidget* date_from = nullptr;
    GtkWidget* date_to = nullptr;
    GtkWidget* date_diff_out = nullptr;
    GtkWidget* date_shift_days = nullptr;
    GtkWidget* date_shift_out = nullptr;
    GtkWidget* bday_panel = nullptr;
    GtkWidget* bday_in = nullptr;
    GtkWidget* bday_out = nullptr;
    GtkWidget* disp_box = nullptr;
    GtkWidget* note_panel = nullptr;
    GtkWidget* note_view = nullptr;
    bool note_active = false;
    std::vector<std::string> note_lines;
    std::string note_entry = "0";
    std::string note_pending_op;
    double note_acc = 0.0;
    bool note_fresh = true;
    bool note_done = false;
    bool note_error = false;
    GtkButton* inv_btn = nullptr;
    GtkButton* sin_btn = nullptr;
    GtkButton* cos_btn = nullptr;
    GtkButton* tan_btn = nullptr;
    GtkButton* ln_btn = nullptr;
    GtkButton* log_btn = nullptr;
    std::vector<std::pair<GtkWidget*, std::string>> keyed_btns;
    GtkLabel* hex_val_lbl = nullptr;
    GtkLabel* dec_val_lbl = nullptr;
    GtkLabel* oct_val_lbl = nullptr;
    GtkLabel* bin_val_lbl = nullptr;
};

static void refresh(App* app);
static void update_units(App* app);
static void update_date_calc(App* app);
static void update_bday_calc(App* app);

static std::string note_op_glyph(const std::string& op) {
    if (op == "*") return "x";
    return op;
}

static std::string note_fmt(double v) {
    if (std::abs(v) < 1e-15) v = 0.0;
    std::ostringstream oss;
    oss << std::setprecision(15) << v;
    return oss.str();
}

static std::string note_pad_line(const std::string& prefix, const std::string& num) {
    std::string body = prefix.empty() ? num : (prefix + " " + num);
    constexpr size_t kWidth = 18;
    if (body.size() >= kWidth) return body;
    return std::string(kWidth - body.size(), ' ') + body;
}

static void render_notepad(App* app) {
    if (!app->note_view) return;
    std::ostringstream oss;
    for (const std::string& line : app->note_lines) {
        oss << line << std::endl;
    }
    if (!app->note_done) {
        oss << note_pad_line(note_op_glyph(app->note_pending_op), app->note_entry);
        if (app->instant_preview && !app->note_pending_op.empty() && !app->note_fresh) {
            double v = 0.0;
            try { v = std::stod(app->note_entry); } catch (...) {}
            bool err = false;
            double r = apply_op(app->note_acc, v, app->note_pending_op, err);
            if (!err && std::isfinite(r)) {
                oss << std::endl << note_pad_line("=", note_fmt(r));
            }
        }
    }
    std::string text = oss.str();
    GtkTextBuffer* buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->note_view));
    gtk_text_buffer_set_text(buf, text.c_str(), static_cast<gint>(text.size()));
    GtkTextIter end_it;
    gtk_text_buffer_get_end_iter(buf, &end_it);
    gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(app->note_view), &end_it, 0.0, FALSE, 0.0, 1.0);
}

static void note_clear(App* app) {
    app->note_lines.clear();
    app->note_entry = "0";
    app->note_pending_op.clear();
    app->note_acc = 0.0;
    app->note_fresh = true;
    app->note_done = false;
    app->note_error = false;
    render_notepad(app);
}

static void note_dispatch(App* app, const std::string& tok) {
    if (tok == "C") {
        note_clear(app);
        return;
    }
    if (tok == "CE") {
        if (app->note_done) { note_clear(app); return; }
        app->note_entry = "0";
        app->note_fresh = true;
        render_notepad(app);
        return;
    }
    if (tok == "±") {
        if (app->note_error) return;
        double v = 0.0;
        try { v = std::stod(app->note_entry); } catch (...) { return; }
        app->note_entry = note_fmt(-v);
        render_notepad(app);
        return;
    }
    if (tok == "←") {
        if (app->note_done || app->note_fresh) return;
        if (app->note_entry.size() <= 1) {
            app->note_entry = "0";
            app->note_fresh = true;
        } else {
            app->note_entry.pop_back();
        }
        render_notepad(app);
        return;
    }
    if (tok.size() == 1 && tok[0] >= '0' && tok[0] <= '9') {
        if (app->note_done) {
            app->note_lines.clear();
            app->note_pending_op.clear();
            app->note_acc = 0.0;
            app->note_done = false;
            app->note_fresh = true;
        }
        app->note_error = false;
        if (app->note_fresh || app->note_entry == "0") {
            app->note_entry = tok;
            app->note_fresh = false;
        } else if (app->note_entry.size() < 15) {
            app->note_entry += tok;
        }
        render_notepad(app);
        return;
    }
    if (tok == ".") {
        if (app->note_done) {
            app->note_lines.clear();
            app->note_pending_op.clear();
            app->note_acc = 0.0;
            app->note_done = false;
            app->note_error = false;
            app->note_entry = "0.";
            app->note_fresh = false;
        } else if (app->note_fresh) {
            app->note_entry = "0.";
            app->note_fresh = false;
        } else if (app->note_entry.find('.') == std::string::npos) {
            app->note_entry.push_back('.');
        }
        render_notepad(app);
        return;
    }
    if (tok == "+" || tok == "-" || tok == "*" || tok == "/") {
        double v = 0.0;
        try { v = std::stod(app->note_entry); } catch (...) {}
        if (app->note_error) {
            note_clear(app);
            app->note_lines.push_back(note_pad_line("", "0"));
            app->note_acc = 0.0;
        } else if (app->note_done) {
            app->note_lines.push_back("");
            app->note_lines.push_back(note_pad_line("", app->note_entry));
            app->note_acc = v;
            app->note_done = false;
        } else if (app->note_pending_op.empty()) {
            app->note_lines.push_back(note_pad_line("", app->note_entry));
            app->note_acc = v;
        } else if (!app->note_fresh) {
            app->note_lines.push_back(note_pad_line(note_op_glyph(app->note_pending_op), app->note_entry));
            bool err = false;
            app->note_acc = apply_op(app->note_acc, v, app->note_pending_op, err);
            if (err || !std::isfinite(app->note_acc)) {
                app->note_lines.push_back("  Cannot divide by 0");
                app->note_acc = 0.0;
                app->note_pending_op.clear();
                app->note_entry = "0";
                app->note_fresh = true;
                app->note_done = true;
                app->note_error = true;
                render_notepad(app);
                return;
            }
        }
        app->note_pending_op = tok;
        app->note_entry = "0";
        app->note_fresh = true;
        render_notepad(app);
        return;
    }
    if (tok == "=") {
        if (app->note_done) return;
        double v = 0.0;
        try { v = std::stod(app->note_entry); } catch (...) {}
        if (app->note_pending_op.empty()) {
            app->note_lines.push_back(note_pad_line("", app->note_entry));
            app->note_acc = v;
        } else {
            app->note_lines.push_back(note_pad_line(note_op_glyph(app->note_pending_op), app->note_entry));
            bool err = false;
            app->note_acc = apply_op(app->note_acc, v, app->note_pending_op, err);
            if (err || !std::isfinite(app->note_acc)) {
                app->note_lines.push_back("      ------------");
                app->note_lines.push_back("  Cannot divide by 0");
                app->note_acc = 0.0;
                app->note_pending_op.clear();
                app->note_entry = "0";
                app->note_fresh = true;
                app->note_done = true;
                app->note_error = true;
                render_notepad(app);
                return;
            }
        }
        std::string res = note_fmt(app->note_acc);
        app->note_lines.push_back("      ------------");
        app->note_lines.push_back(note_pad_line("", res));
        app->note_pending_op.clear();
        app->note_entry = res;
        app->note_fresh = true;
        app->note_done = true;
        render_notepad(app);
    }
}

static void toggle_tool(App* app, GtkWidget* target) {
    bool show = !gtk_widget_get_visible(target);
    for (GtkWidget* p : {app->unit_panel, app->date_panel, app->bday_panel, app->note_panel}) {
        if (p) gtk_widget_set_visible(p, p == target && show);
    }
    app->note_active = (target == app->note_panel && show);
    if (app->disp_box) gtk_widget_set_visible(app->disp_box, !app->note_active);
    app->syncing_radios = true;
    if (app->unit_item) gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(app->unit_item), target == app->unit_panel && show);
    if (app->date_item) gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(app->date_item), target == app->date_panel && show);
    if (app->bday_item) gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(app->bday_item), target == app->bday_panel && show);
    if (app->note_item) gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(app->note_item), app->note_active);
    app->syncing_radios = false;
    if (show) {
        if (target == app->unit_panel) update_units(app);
        else if (target == app->date_panel) update_date_calc(app);
        else if (target == app->bday_panel) update_bday_calc(app);
    }
    gtk_window_resize(app->win, 1, 1);
}

static void update_units(App* app) {
    if (app->syncing_radios) return;
    int cat = gtk_combo_box_get_active(GTK_COMBO_BOX(app->unit_cat));
    int fi = gtk_combo_box_get_active(GTK_COMBO_BOX(app->unit_from));
    int ti = gtk_combo_box_get_active(GTK_COMBO_BOX(app->unit_to));
    std::string raw = gtk_entry_get_text(GTK_ENTRY(app->unit_in));
    try {
        size_t idx = 0;
        double v = std::stod(raw, &idx);
        while (idx < raw.size() && std::isspace(static_cast<unsigned char>(raw[idx]))) ++idx;
        if (idx != raw.size() || !std::isfinite(v)) {
            gtk_label_set_text(GTK_LABEL(app->unit_out), "Invalid number");
            return;
        }
        double r = convert_unit(cat, fi, ti, v);
        if (!std::isfinite(r)) {
            gtk_label_set_text(GTK_LABEL(app->unit_out), "Invalid value");
            return;
        }
        std::ostringstream oss;
        oss << std::setprecision(12) << r;
        gtk_label_set_text(GTK_LABEL(app->unit_out), oss.str().c_str());
    } catch (...) {
        gtk_label_set_text(GTK_LABEL(app->unit_out), "Invalid number");
    }
}

static void refill_unit_combos(App* app) {
    int cat = gtk_combo_box_get_active(GTK_COMBO_BOX(app->unit_cat));
    const UnitDef* arr = nullptr;
    int n = 0;
    unit_table(cat, arr, n);
    app->syncing_radios = true;
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(app->unit_from));
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(app->unit_to));
    for (int i = 0; i < n; ++i) {
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->unit_from), arr[i].name);
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->unit_to), arr[i].name);
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(app->unit_from), 0);
    gtk_combo_box_set_active(GTK_COMBO_BOX(app->unit_to), n > 1 ? 1 : 0);
    app->syncing_radios = false;
    update_units(app);
}

static void update_date_calc(App* app) {
    if (app->syncing_radios) return;
    GDate a, b;
    g_date_clear(&a, 1);
    g_date_clear(&b, 1);
    if (!parse_ymd(gtk_entry_get_text(GTK_ENTRY(app->date_from)), a) ||
        !parse_ymd(gtk_entry_get_text(GTK_ENTRY(app->date_to)), b)) {
        gtk_label_set_text(GTK_LABEL(app->date_diff_out), "Use YYYY-MM-DD or DD-MM-YYYY");
        gtk_label_set_text(GTK_LABEL(app->date_shift_out), "-");
        return;
    }
    int total = g_date_days_between(&a, &b);
    const GDate& lo = (total >= 0) ? a : b;
    const GDate& hi = (total >= 0) ? b : a;
    int yrs = 0, mos = 0, days = 0;
    ymd_diff(lo, hi, yrs, mos, days);
    int abs_days = total < 0 ? -total : total;

    std::ostringstream diff;
    diff << yrs << "y " << mos << "m " << days << "d" << std::endl
         << abs_days << " days (" << (abs_days / 7) << "w " << (abs_days % 7) << "d)";
    gtk_label_set_text(GTK_LABEL(app->date_diff_out), diff.str().c_str());

    try {
        std::string off = gtk_entry_get_text(GTK_ENTRY(app->date_shift_days));
        size_t idx = 0;
        long delta = std::stol(off, &idx);
        while (idx < off.size() && std::isspace(static_cast<unsigned char>(off[idx]))) ++idx;
        if (idx != off.size()) {
            gtk_label_set_text(GTK_LABEL(app->date_shift_out), "Invalid offset");
            return;
        }
        GDate max_d;
        g_date_clear(&max_d, 1);
        g_date_set_dmy(&max_d, 31, static_cast<GDateMonth>(12), 9999);
        guint32 jul = g_date_get_julian(&a);
        long target_jul = static_cast<long>(jul) + delta;
        if (target_jul < 1 || target_jul > static_cast<long>(g_date_get_julian(&max_d))) {
            gtk_label_set_text(GTK_LABEL(app->date_shift_out), "Out of range");
            return;
        }
        GDate shifted;
        g_date_clear(&shifted, 1);
        g_date_set_julian(&shifted, static_cast<guint32>(target_jul));
        std::ostringstream out;
        out << std::setfill('0') << std::setw(4) << g_date_get_year(&shifted) << "-"
            << std::setw(2) << g_date_get_month(&shifted) << "-"
            << std::setw(2) << g_date_get_day(&shifted);
        gtk_label_set_text(GTK_LABEL(app->date_shift_out), out.str().c_str());
    } catch (...) {
        gtk_label_set_text(GTK_LABEL(app->date_shift_out), "Invalid offset");
    }
}

static void update_bday_calc(App* app) {
    GDate dob, today;
    g_date_clear(&dob, 1);
    g_date_clear(&today, 1);
    if (!parse_ymd(gtk_entry_get_text(GTK_ENTRY(app->bday_in)), dob) ||
        !parse_ymd(today_ymd().c_str(), today)) {
        gtk_label_set_text(GTK_LABEL(app->bday_out), "Use YYYY-MM-DD or DD-MM-YYYY");
        return;
    }
    if (g_date_compare(&dob, &today) > 0) {
        gtk_label_set_text(GTK_LABEL(app->bday_out), "Birth date is in the future");
        return;
    }
    int yrs = 0, mos = 0, days = 0;
    ymd_diff(dob, today, yrs, mos, days);
    int lived = g_date_days_between(&dob, &today);

    static const char* kWday[] = {"", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
    int wd = static_cast<int>(g_date_get_weekday(&dob));

    int bm = g_date_get_month(&dob);
    int bd = g_date_get_day(&dob);
    int ny = g_date_get_year(&today);
    auto make_bday = [&](int y) {
        int day = (bm == 2 && bd == 29 && !g_date_is_leap_year(static_cast<GDateYear>(y))) ? 28 : bd;
        GDate g;
        g_date_clear(&g, 1);
        g_date_set_dmy(&g, static_cast<GDateDay>(day), static_cast<GDateMonth>(bm), static_cast<GDateYear>(y));
        return g;
    };
    GDate next_b = make_bday(ny);
    if (g_date_days_between(&today, &next_b) < 0) next_b = make_bday(ny + 1);
    int to_next = g_date_days_between(&today, &next_b);

    std::ostringstream oss;
    oss << yrs << "y " << mos << "m " << days << "d" << std::endl
        << "Lived: " << lived << " days" << std::endl
        << "Born: " << (wd >= 1 && wd <= 7 ? kWday[wd] : "?") << std::endl
        << "Next birthday: " << to_next << " days";
    gtk_label_set_text(GTK_LABEL(app->bday_out), oss.str().c_str());
}

static void apply_theme(App* app, Theme t);
static void switch_mode(App* app, Mode m);
static void sync_base_radios(App* app);
static void sync_word_radios(App* app);
static void push_history(App* app, const std::string& line);


static void refresh(App* app) {
    gtk_label_set_text(app->mem_lbl, app->eng.has_memory() ? "M" : "");
    gtk_label_set_text(app->expr_lbl, app->eng.expression_text().c_str());
    gtk_label_set_text(app->main_lbl, app->eng.display_text().c_str());
    if (app->preview_lbl) {
        std::string pv = app->instant_preview ? app->eng.preview_text() : "";
        gtk_label_set_text(app->preview_lbl, pv.empty() ? " " : pv.c_str());
    }
    if (app->note_active) render_notepad(app);

    bool inv = app->eng.inv();
    gtk_button_set_label(app->sin_btn, inv ? "sin⁻¹" : "sin");
    gtk_button_set_label(app->cos_btn, inv ? "cos⁻¹" : "cos");
    gtk_button_set_label(app->tan_btn, inv ? "tan⁻¹" : "tan");
    gtk_button_set_label(app->ln_btn,  inv ? "eˣ"    : "ln");
    gtk_button_set_label(app->log_btn, inv ? "10ˣ"   : "log");

    GtkStyleContext* sc = gtk_widget_get_style_context(GTK_WIDGET(app->inv_btn));
    if (inv) gtk_style_context_add_class(sc, "active-inv");
    else gtk_style_context_remove_class(sc, "active-inv");

    bool prog = (!app->note_active && app->eng.mode() == Mode::Programmer);
    int base = app->eng.base();
    for (auto& [w, tok] : app->keyed_btns) {
        bool sens = true;
        if (prog) {
            if (tok == "." || tok == "%" || tok == "sqrt" || tok == "recip") {
                sens = false;
            } else if (tok == "C") {
                sens = true;
            } else if (tok == "HEX_C") {
                sens = (base > 12);
            } else if (tok.size() == 1 && std::isxdigit(static_cast<unsigned char>(tok[0]))) {
                char u = static_cast<char>(std::toupper(static_cast<unsigned char>(tok[0])));
                int v = (u >= '0' && u <= '9') ? (u - '0') : (10 + (u - 'A'));
                sens = (v < base);
            }
        }
        gtk_widget_set_sensitive(w, sens);
    }

    std::string hline = app->eng.take_history_line();
    if (!hline.empty()) push_history(app, hline);

    if (prog && app->hex_val_lbl) {
        gtk_label_set_text(app->hex_val_lbl, app->eng.format_in_base(16).c_str());
        gtk_label_set_text(app->dec_val_lbl, app->eng.format_in_base(10).c_str());
        gtk_label_set_text(app->oct_val_lbl, app->eng.format_in_base(8).c_str());
        gtk_label_set_text(app->bin_val_lbl, app->eng.format_in_base(2).c_str());
    }
}

static const char* theme_name(Theme t) {
    switch (t) {
    case Theme::Dark: return "dark";
    case Theme::ClassicGray: return "classic_gray";
    case Theme::Mint: return "mint";
    case Theme::XP: return "xp";
    case Theme::Win98: return "win98";
    case Theme::System: return "system";
    case Theme::Win7:
    default: return "win7";
    }
}

static Theme parse_theme(const std::string& name) {
    if (name == "dark") return Theme::Dark;
    if (name == "classic_gray") return Theme::ClassicGray;
    if (name == "mint") return Theme::Mint;
    if (name == "xp") return Theme::XP;
    if (name == "win98") return Theme::Win98;
    if (name == "system") return Theme::System;
    return Theme::Win7;
}

static const char* mode_name(Mode m) {
    if (m == Mode::Scientific) return "scientific";
    if (m == Mode::Programmer) return "programmer";
    return "standard";
}

static Mode parse_mode(const std::string& name) {
    if (name == "scientific") return Mode::Scientific;
    if (name == "programmer") return Mode::Programmer;
    return Mode::Standard;
}

static std::string settings_path() {
    const char* cache = g_get_user_cache_dir();
    g_mkdir_with_parents(cache, 0700);
    return std::string(cache) + "/calculator_settings.ini";
}

static void save_settings(const App* app) {
    std::ofstream out(settings_path());
    if (!out) return;
    out << "[calculator]" << std::endl
        << "theme=" << theme_name(app->theme) << std::endl
        << "mode=" << mode_name(app->eng.mode()) << std::endl
        << "grouping=" << (app->eng.grouping() ? 1 : 0) << std::endl
        << "indian_grouping=" << (app->eng.indian_grouping() ? 1 : 0) << std::endl
        << "base=" << app->eng.base() << std::endl
        << "word_bits=" << app->eng.word_bits() << std::endl
        << "instant_preview=" << (app->instant_preview ? 1 : 0) << std::endl;
}

static void load_settings(Theme& theme, Mode& mode, bool& grouping, bool& indian_grouping, int& base, int& word_bits, bool& instant_preview) {
    std::ifstream in(settings_path());
    if (!in) {
        in.open(std::string(g_get_user_cache_dir()) + "/win7calc_settings.ini");
        if (!in) return;
    }
    std::string line;
    while (std::getline(in, line)) {
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = trim_ws(line.substr(0, eq));
        std::string v = trim_ws(line.substr(eq + 1));
        if (k == "theme") theme = parse_theme(v);
        else if (k == "mode") mode = parse_mode(v);
        else if (k == "grouping") grouping = (v != "0");
        else if (k == "indian_grouping") indian_grouping = (v != "0");
        else if (k == "base") {
            try { int b = std::stoi(v); if (b == 16 || b == 10 || b == 8 || b == 2) base = b; } catch (...) {}
        } else if (k == "word_bits") {
            try { int w = std::stoi(v); if (w == 64 || w == 32 || w == 16 || w == 8) word_bits = w; } catch (...) {}
        } else if (k == "instant_preview") {
            instant_preview = (v != "0");
        }
    }
}

static void install_desktop_launcher(App* app) {
    const char* data_dir = g_get_user_data_dir();
    std::string apps_dir = std::string(data_dir) + "/applications";
    std::string icon_dir = std::string(data_dir) + "/icons/hicolor/scalable/apps";
    g_mkdir_with_parents(apps_dir.c_str(), 0755);
    g_mkdir_with_parents(icon_dir.c_str(), 0755);

    std::string icon_path = icon_dir + "/calculator.svg";
    std::ofstream icon(icon_path);
    if (icon) {
        icon << "<svg xmlns='http://w3.org' viewBox='0 0 64 64'>" << std::endl
             << "<rect x='6' y='4' width='52' height='56' rx='7' fill='#3b6ea5' stroke='#1e395b' stroke-width='3'/>" << std::endl
             << "<rect x='13' y='11' width='38' height='14' rx='2' fill='#eef6ff'/>" << std::endl
             << "<rect x='13' y='30' width='10' height='9' rx='2' fill='#f5f9fc'/>" << std::endl
             << "<rect x='27' y='30' width='10' height='9' rx='2' fill='#f5f9fc'/>" << std::endl
             << "<rect x='41' y='30' width='10' height='22' rx='2' fill='#ffb700'/>" << std::endl
             << "<rect x='13' y='43' width='10' height='9' rx='2' fill='#f5f9fc'/>" << std::endl
             << "<rect x='27' y='43' width='10' height='9' rx='2' fill='#f5f9fc'/>" << std::endl
             << "</svg>" << std::endl;
    }

    gchar* exe = g_file_read_link("/proc/self/exe", nullptr);
    std::string exec_path = exe ? std::string(exe) : std::string("calculator");
    if (exe) g_free(exe);

    std::string desktop_path = apps_dir + "/calculator.desktop";
    std::ofstream desk(desktop_path);
    if (desk) {
        desk << "[Desktop Entry]" << std::endl
             << "Type=Application" << std::endl
             << "Name=Calculator" << std::endl
             << "Comment=Standard, Scientific, and Programmer calculator" << std::endl
             << "Exec=" << '"' << exec_path << '"' << std::endl
             << "Icon=calculator" << std::endl
             << "Categories=Utility;Calculator;" << std::endl
             << "Terminal=false" << std::endl;
    }

    GtkWidget* dlg = gtk_message_dialog_new(
        app->win, GTK_DIALOG_MODAL, GTK_MESSAGE_INFO, GTK_BUTTONS_OK,
        "Installed launcher:\n%s\n\nIcon:\n%s", desktop_path.c_str(), icon_path.c_str());
    gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
}

static void uninstall_desktop_launcher(App* app) {
    const char* data_dir = g_get_user_data_dir();
    std::string desktop_path = std::string(data_dir) + "/applications/calculator.desktop";
    std::string icon_path = std::string(data_dir) + "/icons/hicolor/scalable/apps/calculator.svg";

    bool rm_desk = (g_unlink(desktop_path.c_str()) == 0);
    bool rm_icon = (g_unlink(icon_path.c_str()) == 0);

    GtkWidget* dlg = gtk_message_dialog_new(
        app->win, GTK_DIALOG_MODAL, GTK_MESSAGE_INFO, GTK_BUTTONS_OK,
        "Launcher: %s\nIcon: %s",
        rm_desk ? "removed" : "not found",
        rm_icon ? "removed" : "not found");
    gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
}

static void reset_settings(App* app) {
    g_unlink(settings_path().c_str());
    apply_theme(app, Theme::Win7);
    app->eng.set_grouping(true);
    app->eng.set_indian_grouping(false);
    if (app->grp_item) gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(app->grp_item), TRUE);
    if (app->ind_item) gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(app->ind_item), FALSE);
    app->instant_preview = false;
    if (app->instant_item) gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(app->instant_item), FALSE);
    app->eng.memory("MC");
    switch_mode(app, Mode::Standard);
    app->eng.memory("MC");
    app->eng.set_word_bits(64);
    sync_word_radios(app);
    refresh(app);
}

static void apply_theme(App* app, Theme t) {
    app->theme = t;
    gtk_css_provider_load_from_data(app->css, theme_css(t), -1, nullptr);
}

static const char* kBitCss = R"(
#base-readout {
  border: 1px solid #9aa8ba;
  border-radius: 3px;
  padding: 4px 6px;
}
label.base-tag {
  font-family: monospace;
  font-size: 11px;
  font-weight: 700;
}
label.base-val {
  font-family: monospace;
  font-size: 11px;
}
)";

static void sync_base_radios(App* app) {
    int b = app->eng.base();
    GtkWidget* target = app->dec_rb;
    if (b == 16) target = app->hex_rb;
    else if (b == 8) target = app->oct_rb;
    else if (b == 2) target = app->bin_rb;
    app->syncing_radios = true;
    if (target) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(target), TRUE);
    app->syncing_radios = false;
}

static void sync_word_radios(App* app) {
    int w = app->eng.word_bits();
    GtkWidget* target = app->qw_rb;
    if (w == 32) target = app->dw_rb;
    else if (w == 16) target = app->wd_rb;
    else if (w == 8) target = app->by_rb;
    app->syncing_radios = true;
    if (target) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(target), TRUE);
    app->syncing_radios = false;
}

static void push_history(App* app, const std::string& line) {
    if (line.empty() || !app->hist_list) return;
    size_t eq = line.rfind('=');
    std::string val = (eq == std::string::npos) ? line : line.substr(eq + 1);
    GtkWidget* row = gtk_list_box_row_new();
    GtkWidget* lbl = gtk_label_new(line.c_str());
    gtk_label_set_xalign(GTK_LABEL(lbl), 1.0);
    gtk_widget_set_margin_start(lbl, 4);
    gtk_widget_set_margin_end(lbl, 4);
    gtk_container_add(GTK_CONTAINER(row), lbl);
    auto* payload = new std::string(val);
    g_object_set_data_full(G_OBJECT(row), "val", payload, [](gpointer p) {
        delete static_cast<std::string*>(p);
    });
    gtk_list_box_insert(GTK_LIST_BOX(app->hist_list), row, 0);
    gtk_widget_show_all(row);
}

static void clear_history(App* app) {
    if (!app->hist_list) return;
    GList* kids = gtk_container_get_children(GTK_CONTAINER(app->hist_list));
    for (GList* it = kids; it != nullptr; it = it->next)
        gtk_widget_destroy(GTK_WIDGET(it->data));
    g_list_free(kids);
}

static void switch_mode(App* app, Mode m) {
    if (app->note_active) {
        app->note_active = false;
        if (app->note_panel) gtk_widget_set_visible(app->note_panel, FALSE);
        if (app->disp_box) gtk_widget_set_visible(app->disp_box, TRUE);
    }
    app->eng.set_mode(m);
    sync_base_radios(app);
    app->syncing_radios = true;
    if (app->note_item) gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(app->note_item), FALSE);
    GtkWidget* mode_w = (m == Mode::Scientific) ? app->sci_item : (m == Mode::Programmer ? app->prog_item : app->std_item);
    if (mode_w) gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(mode_w), TRUE);
    app->syncing_radios = false;
    gtk_widget_set_visible(app->sci_panel, m == Mode::Scientific);
    gtk_widget_set_visible(app->prog_panel, m == Mode::Programmer);
    gtk_window_resize(app->win, 1, 1);
    refresh(app);
}

static void copy_display(App* app) {
    GtkClipboard* cb = gtk_clipboard_get(GDK_SELECTION_CLIPBOARD);
    std::string text = app->note_active ? app->note_entry : app->eng.raw_display_text();
    gtk_clipboard_set_text(cb, text.c_str(), static_cast<gint>(text.size()));
}

static void paste_display(App* app) {
    GtkClipboard* cb = gtk_clipboard_get(GDK_SELECTION_CLIPBOARD);
    gchar* text = gtk_clipboard_wait_for_text(cb);
    if (text) {
        if (app->note_active) {
            std::string cleaned = strip_commas_ws(text);
            try {
                size_t idx = 0;
                double v = std::stod(cleaned, &idx);
                if (idx == cleaned.size() && std::isfinite(v)) {
                    if (app->note_done) note_clear(app);
                    app->note_entry = note_fmt(v);
                    app->note_fresh = false;
                    app->note_error = false;
                    render_notepad(app);
                }
            } catch (...) {
            }
        } else {
            app->eng.set_from_paste(text);
            refresh(app);
        }
        g_free(text);
    }
}

static void dispatch(App* app, const std::string& tok) {
    if (app->note_active) {
        note_dispatch(app, tok);
        return;
    }
    if (tok == "C") app->eng.clear_all();
    else if (tok == "HEX_C") app->eng.input_digit('C');
    else if (tok.size() == 1 && std::isxdigit(static_cast<unsigned char>(tok[0]))) app->eng.input_digit(tok[0]);
    else if (tok == ".") app->eng.input_decimal();
    else if (tok == "pi") app->eng.input_pi();
    else if (tok == "←") app->eng.backspace();
    else if (tok == "CE") app->eng.clear_entry();
    else if (tok == "C") app->eng.clear_all();
    else if (tok == "±") app->eng.negate();
    else if (tok == "%") app->eng.percent();
    else if (tok == "=") app->eng.equals();
    else if (tok == "(") app->eng.open_paren();
    else if (tok == ")") app->eng.close_paren();
    else if (tok == "Inv") app->eng.toggle_inv();
    else if (tok == "+" || tok == "-" || tok == "*" || tok == "/" || tok == "^" || tok == "AND" || tok == "OR" || tok == "XOR" || tok == "LSH" || tok == "RSH" || tok == "MOD") app->eng.binary(tok);
    else if (tok == "MC" || tok == "MR" || tok == "MS" || tok == "M+" || tok == "M-") app->eng.memory(tok);
    else app->eng.unary(tok);
    refresh(app);
}

static GtkWidget* make_key(App* app, const char* label, const char* tok, bool digit = false) {
    GtkWidget* btn = gtk_button_new_with_label(label);
    GtkStyleContext* sc = gtk_widget_get_style_context(btn);
    gtk_style_context_add_class(sc, "calc-key");
    if (digit) gtk_style_context_add_class(sc, "digit");

    auto* payload = new std::string(tok);
    g_object_set_data_full(G_OBJECT(btn), "tok", payload, [](gpointer p) {
        delete static_cast<std::string*>(p);
    });
    app->keyed_btns.push_back({btn, tok});
    g_signal_connect(btn, "clicked", G_CALLBACK(+[](GtkButton* b, gpointer data) {
        auto* tok_ptr = static_cast<std::string*>(g_object_get_data(G_OBJECT(b), "tok"));
        dispatch(static_cast<App*>(data), *tok_ptr);
    }), app);
    return btn;
}

static gboolean on_key(GtkWidget*, GdkEventKey* ev, gpointer data) {
    auto* app = static_cast<App*>(data);
    guint k = ev->keyval;

    if (ev->state & GDK_CONTROL_MASK) {
        if (k == GDK_KEY_c || k == GDK_KEY_C) { copy_display(app); return TRUE; }
        if (k == GDK_KEY_v || k == GDK_KEY_V) { paste_display(app); return TRUE; }
        if (k == GDK_KEY_q || k == GDK_KEY_Q) { gtk_main_quit(); return TRUE; }
        if (k == GDK_KEY_h || k == GDK_KEY_H) {
            if (app->hist_item) {
                gboolean cur = gtk_check_menu_item_get_active(GTK_CHECK_MENU_ITEM(app->hist_item));
                gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(app->hist_item), !cur);
            }
            return TRUE;
        }
    }
    if (ev->state & GDK_MOD1_MASK) {
        if (k == GDK_KEY_1) { switch_mode(app, Mode::Standard); return TRUE; }
        if (k == GDK_KEY_2) { switch_mode(app, Mode::Scientific); return TRUE; }
        if (k == GDK_KEY_3) { switch_mode(app, Mode::Programmer); return TRUE; }
        if (k == GDK_KEY_4) { toggle_tool(app, app->unit_panel); return TRUE; }
        if (k == GDK_KEY_5) { toggle_tool(app, app->date_panel); return TRUE; }
        if (k == GDK_KEY_6) { toggle_tool(app, app->bday_panel); return TRUE; }
        if (k == GDK_KEY_7) { toggle_tool(app, app->note_panel); return TRUE; }
    }
    GtkWidget* focus = gtk_window_get_focus(app->win);
    if (focus && GTK_IS_ENTRY(focus)) return FALSE;

    if (k >= GDK_KEY_0 && k <= GDK_KEY_9) dispatch(app, std::string(1, char('0' + (k - GDK_KEY_0))));
    else if ((k == GDK_KEY_c || k == GDK_KEY_C) && !(app->eng.mode() == Mode::Programmer && app->eng.base() == 16)) dispatch(app, "C");
    else if ((k >= GDK_KEY_a && k <= GDK_KEY_f) || (k >= GDK_KEY_A && k <= GDK_KEY_F)) dispatch(app, std::string(1, static_cast<char>(std::toupper(static_cast<unsigned char>(k)))));
    else if (k >= GDK_KEY_KP_0 && k <= GDK_KEY_KP_9) dispatch(app, std::string(1, char('0' + (k - GDK_KEY_KP_0))));
    else if (k == GDK_KEY_period || k == GDK_KEY_KP_Decimal) dispatch(app, ".");
    else if (k == GDK_KEY_plus || k == GDK_KEY_KP_Add) dispatch(app, "+");
    else if (k == GDK_KEY_minus || k == GDK_KEY_KP_Subtract) dispatch(app, "-");
    else if (k == GDK_KEY_asterisk || k == GDK_KEY_KP_Multiply) dispatch(app, "*");
    else if (k == GDK_KEY_slash || k == GDK_KEY_KP_Divide) dispatch(app, "/");
    else if (k == GDK_KEY_percent) dispatch(app, "%");
    else if (k == GDK_KEY_parenleft) dispatch(app, "(");
    else if (k == GDK_KEY_parenright) dispatch(app, ")");
    else if (k == GDK_KEY_asciicircum) dispatch(app, "^");
    else if (k == GDK_KEY_Return || k == GDK_KEY_KP_Enter || k == GDK_KEY_equal) dispatch(app, "=");
    else if (k == GDK_KEY_BackSpace) dispatch(app, "←");
    else if (k == GDK_KEY_Escape) dispatch(app, "C");
    else return FALSE;
    return TRUE;
}

static GtkWidget* make_theme_item(App* app, const char* label, Theme theme) {
    GtkWidget* item = gtk_menu_item_new_with_label(label);
    g_object_set_data(G_OBJECT(item), "theme", GINT_TO_POINTER(static_cast<int>(theme)));
    g_signal_connect(item, "activate", G_CALLBACK(+[](GtkMenuItem* m, gpointer d) {
        int raw = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(m), "theme"));
        apply_theme(static_cast<App*>(d), static_cast<Theme>(raw));
    }), app);
    return item;
}

static void add_key(App* app, GtkWidget* grid, const char* label, const char* tok,
                    int col, int row, int w = 1, int h = 1, bool digit = false) {
    gtk_grid_attach(GTK_GRID(grid), make_key(app, label, tok, digit), col, row, w, h);
}

static int run_self_tests() {
    int fail = 0;
    auto check = [&](bool ok, const char* name) { if (!ok) { std::fprintf(stderr, "FAIL: %s\n", name); ++fail; } };
    CalcEngine e;
    e.set_grouping(false);
    e.input_digit('2'); e.binary("+"); e.input_digit('3'); e.binary("*"); e.input_digit('4'); e.equals();
    check(e.display_text() == "20", "Standard left-to-right");
    e.set_mode(Mode::Scientific);
    e.input_digit('2'); e.binary("+"); e.input_digit('3'); e.binary("*"); e.input_digit('4'); e.equals();
    check(e.display_text() == "14", "Scientific precedence");
    e.set_mode(Mode::Programmer);
    e.set_word_bits(8);
    e.input_digit('1'); e.negate(); e.input_digit('2'); e.input_digit('8');
    check(e.display_text() == "-128" && e.format_in_base(16) == "80", "Byte -128 -> 0x80");
    check(std::abs(convert_unit(3, 6, 1, 1.0) - 1024.0) < 1e-9, "1 KiB == 1024 B");
    check(std::abs(convert_unit(3, 2, 1, 1.0) - 1000.0) < 1e-9, "1 KB == 1000 B");
    check(!std::isfinite(convert_unit(9, 1, 0, 0.0)), "0 L/100 km invalid");
    if (fail == 0) std::puts("All tests passed");
    return fail ? 1 : 0;
}

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "--test") return run_self_tests();
    gtk_init(&argc, &argv);

    Theme init_theme = Theme::Win7;
    Mode init_mode = Mode::Standard;
    bool init_grouping = true;
    bool init_indian = false;
    int init_base = 10;
    int init_word = 64;
    bool init_instant = false;
    load_settings(init_theme, init_mode, init_grouping, init_indian, init_base, init_word, init_instant);

    App app;
    app.instant_preview = init_instant;
    app.eng.set_grouping(init_grouping);
    app.eng.set_indian_grouping(init_indian);
    app.css = gtk_css_provider_new();
    gtk_style_context_add_provider_for_screen(
        gdk_screen_get_default(), GTK_STYLE_PROVIDER(app.css), GTK_STYLE_PROVIDER_PRIORITY_USER);
    apply_theme(&app, init_theme);
    GtkCssProvider* bit_css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(bit_css, kBitCss, -1, nullptr);
    gtk_style_context_add_provider_for_screen(
        gdk_screen_get_default(), GTK_STYLE_PROVIDER(bit_css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION + 1);
    g_object_unref(bit_css);

    GtkWidget* window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    app.win = GTK_WINDOW(window);
    gtk_window_set_title(app.win, "Calculator");
    gtk_window_set_resizable(app.win, FALSE);
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), nullptr);
    g_signal_connect(window, "key-press-event", G_CALLBACK(on_key), &app);

    GtkWidget* root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_add(GTK_CONTAINER(window), root);

    GtkWidget* menubar = gtk_menu_bar_new();

    GtkWidget* view_item = gtk_menu_item_new_with_label("View");
    GtkWidget* view_menu = gtk_menu_new();
    GtkWidget* std_item = gtk_radio_menu_item_new_with_label(nullptr, "Standard (Alt+1)");
    GtkWidget* sci_item = gtk_radio_menu_item_new_with_label_from_widget(GTK_RADIO_MENU_ITEM(std_item), "Scientific (Alt+2)");
    GtkWidget* prog_item = gtk_radio_menu_item_new_with_label_from_widget(GTK_RADIO_MENU_ITEM(std_item), "Programmer (Alt+3)");
    GtkWidget* grp_item = gtk_check_menu_item_new_with_label("Digit grouping");
    GtkWidget* ind_item = gtk_check_menu_item_new_with_label("Indian grouping (12,34,567)");
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(grp_item), init_grouping ? TRUE : FALSE);
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(ind_item), init_indian ? TRUE : FALSE);
    GtkWidget* unit_item = gtk_check_menu_item_new_with_label("Unit conversion (Alt+4)");
    GtkWidget* date_item = gtk_check_menu_item_new_with_label("Date calculator (Alt+5)");
    GtkWidget* bday_item = gtk_check_menu_item_new_with_label("Birth date calculator (Alt+6)");
    GtkWidget* note_item = gtk_check_menu_item_new_with_label("Notepad (Alt+7)");
    GtkWidget* quit_item = gtk_menu_item_new_with_label("Quit (Ctrl+Q)");
    GtkWidget* hist_item = gtk_check_menu_item_new_with_label("History (Ctrl+H)");
    GtkWidget* instant_item = gtk_check_menu_item_new_with_label("Instant result");
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(instant_item), init_instant ? TRUE : FALSE);
    gtk_menu_shell_append(GTK_MENU_SHELL(view_menu), std_item);
    gtk_menu_shell_append(GTK_MENU_SHELL(view_menu), sci_item);
    gtk_menu_shell_append(GTK_MENU_SHELL(view_menu), prog_item);
    gtk_menu_shell_append(GTK_MENU_SHELL(view_menu), unit_item);
    gtk_menu_shell_append(GTK_MENU_SHELL(view_menu), date_item);
    gtk_menu_shell_append(GTK_MENU_SHELL(view_menu), bday_item);
    gtk_menu_shell_append(GTK_MENU_SHELL(view_menu), note_item);
    gtk_menu_shell_append(GTK_MENU_SHELL(view_menu), gtk_separator_menu_item_new());
    gtk_menu_shell_append(GTK_MENU_SHELL(view_menu), grp_item);
    gtk_menu_shell_append(GTK_MENU_SHELL(view_menu), ind_item);
    gtk_menu_shell_append(GTK_MENU_SHELL(view_menu), hist_item);
    gtk_menu_shell_append(GTK_MENU_SHELL(view_menu), instant_item);
    gtk_menu_shell_append(GTK_MENU_SHELL(view_menu), gtk_separator_menu_item_new());
    gtk_menu_shell_append(GTK_MENU_SHELL(view_menu), quit_item);
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(view_item), view_menu);
    g_signal_connect(quit_item, "activate", G_CALLBACK(+[](GtkMenuItem*, gpointer) {
        gtk_main_quit();
    }), nullptr);
    g_signal_connect(std_item, "toggled", G_CALLBACK(+[](GtkCheckMenuItem* c, gpointer d) {
        auto* a = static_cast<App*>(d);
        if (a->syncing_radios || !gtk_check_menu_item_get_active(c)) return;
        switch_mode(a, Mode::Standard);
    }), &app);
    g_signal_connect(sci_item, "toggled", G_CALLBACK(+[](GtkCheckMenuItem* c, gpointer d) {
        auto* a = static_cast<App*>(d);
        if (a->syncing_radios || !gtk_check_menu_item_get_active(c)) return;
        switch_mode(a, Mode::Scientific);
    }), &app);
    g_signal_connect(prog_item, "toggled", G_CALLBACK(+[](GtkCheckMenuItem* c, gpointer d) {
        auto* a = static_cast<App*>(d);
        if (a->syncing_radios || !gtk_check_menu_item_get_active(c)) return;
        switch_mode(a, Mode::Programmer);
    }), &app);
    g_signal_connect(unit_item, "toggled", G_CALLBACK(+[](GtkCheckMenuItem* c, gpointer d) {
        auto* a = static_cast<App*>(d);
        if (a->syncing_radios) return;
        bool want = gtk_check_menu_item_get_active(c);
        if (want != gtk_widget_get_visible(a->unit_panel)) toggle_tool(a, a->unit_panel);
    }), &app);
    g_signal_connect(date_item, "toggled", G_CALLBACK(+[](GtkCheckMenuItem* c, gpointer d) {
        auto* a = static_cast<App*>(d);
        if (a->syncing_radios) return;
        bool want = gtk_check_menu_item_get_active(c);
        if (want != gtk_widget_get_visible(a->date_panel)) toggle_tool(a, a->date_panel);
    }), &app);
    g_signal_connect(bday_item, "toggled", G_CALLBACK(+[](GtkCheckMenuItem* c, gpointer d) {
        auto* a = static_cast<App*>(d);
        if (a->syncing_radios) return;
        bool want = gtk_check_menu_item_get_active(c);
        if (want != gtk_widget_get_visible(a->bday_panel)) toggle_tool(a, a->bday_panel);
    }), &app);
    g_signal_connect(note_item, "toggled", G_CALLBACK(+[](GtkCheckMenuItem* c, gpointer d) {
        auto* a = static_cast<App*>(d);
        if (a->syncing_radios) return;
        bool want = gtk_check_menu_item_get_active(c);
        if (want != gtk_widget_get_visible(a->note_panel)) toggle_tool(a, a->note_panel);
    }), &app);
    g_signal_connect(hist_item, "toggled", G_CALLBACK(+[](GtkCheckMenuItem* c, gpointer d) {
        auto* a = static_cast<App*>(d);
        gtk_widget_set_visible(a->hist_panel, gtk_check_menu_item_get_active(c));
        gtk_window_resize(a->win, 1, 1);
    }), &app);
    g_signal_connect(instant_item, "toggled", G_CALLBACK(+[](GtkCheckMenuItem* c, gpointer d) {
        auto* a = static_cast<App*>(d);
        a->instant_preview = gtk_check_menu_item_get_active(c);
        refresh(a);
    }), &app);

    GtkWidget* edit_item = gtk_menu_item_new_with_label("Edit");
    GtkWidget* edit_menu = gtk_menu_new();
    GtkWidget* copy_item = gtk_menu_item_new_with_label("Copy (Ctrl+C)");
    GtkWidget* paste_item = gtk_menu_item_new_with_label("Paste (Ctrl+V)");
    gtk_menu_shell_append(GTK_MENU_SHELL(edit_menu), copy_item);
    gtk_menu_shell_append(GTK_MENU_SHELL(edit_menu), paste_item);
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(edit_item), edit_menu);

    GtkWidget* theme_item = gtk_menu_item_new_with_label("Theme");
    GtkWidget* theme_menu = gtk_menu_new();
    gtk_menu_shell_append(GTK_MENU_SHELL(theme_menu), make_theme_item(&app, "Windows 7", Theme::Win7));
    gtk_menu_shell_append(GTK_MENU_SHELL(theme_menu), make_theme_item(&app, "Dark", Theme::Dark));
    gtk_menu_shell_append(GTK_MENU_SHELL(theme_menu), make_theme_item(&app, "Classic Gray", Theme::ClassicGray));
    gtk_menu_shell_append(GTK_MENU_SHELL(theme_menu), make_theme_item(&app, "Mint", Theme::Mint));
    gtk_menu_shell_append(GTK_MENU_SHELL(theme_menu), make_theme_item(&app, "Windows XP", Theme::XP));
    gtk_menu_shell_append(GTK_MENU_SHELL(theme_menu), make_theme_item(&app, "Windows 98", Theme::Win98));
    gtk_menu_shell_append(GTK_MENU_SHELL(theme_menu), make_theme_item(&app, "System (XFCE4)", Theme::System));
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(theme_item), theme_menu);

    gtk_menu_shell_append(GTK_MENU_SHELL(menubar), view_item);
    gtk_menu_shell_append(GTK_MENU_SHELL(menubar), edit_item);
    GtkWidget* settings_item = gtk_menu_item_new_with_label("Settings");
    GtkWidget* settings_menu = gtk_menu_new();
    GtkWidget* save_item = gtk_menu_item_new_with_label("Save settings");
    GtkWidget* reset_item = gtk_menu_item_new_with_label("Reset settings");
    GtkWidget* desk_item = gtk_menu_item_new_with_label("Install launcher (.desktop)");
    gtk_menu_shell_append(GTK_MENU_SHELL(settings_menu), save_item);
    gtk_menu_shell_append(GTK_MENU_SHELL(settings_menu), reset_item);
    g_signal_connect(reset_item, "activate", G_CALLBACK(+[](GtkMenuItem*, gpointer d) {
        reset_settings(static_cast<App*>(d));
    }), &app);
    gtk_menu_shell_append(GTK_MENU_SHELL(settings_menu), desk_item);
    GtkWidget* undesk_item = gtk_menu_item_new_with_label("Uninstall launcher (.desktop)");
    gtk_menu_shell_append(GTK_MENU_SHELL(settings_menu), undesk_item);
    g_signal_connect(undesk_item, "activate", G_CALLBACK(+[](GtkMenuItem*, gpointer d) {
        uninstall_desktop_launcher(static_cast<App*>(d));
    }), &app);
    g_signal_connect(desk_item, "activate", G_CALLBACK(+[](GtkMenuItem*, gpointer d) {
        install_desktop_launcher(static_cast<App*>(d));
    }), &app);
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(settings_item), settings_menu);
    g_signal_connect(save_item, "activate", G_CALLBACK(+[](GtkMenuItem*, gpointer d) {
        save_settings(static_cast<App*>(d));
    }), &app);

    gtk_menu_shell_append(GTK_MENU_SHELL(menubar), theme_item);
    gtk_menu_shell_append(GTK_MENU_SHELL(menubar), settings_item);
    gtk_box_pack_start(GTK_BOX(root), menubar, FALSE, FALSE, 0);
    g_signal_connect(grp_item, "toggled", G_CALLBACK(+[](GtkCheckMenuItem* c, gpointer d) {
        auto* a = static_cast<App*>(d);
        a->eng.set_grouping(gtk_check_menu_item_get_active(c));
        refresh(a);
    }), &app);
    g_signal_connect(ind_item, "toggled", G_CALLBACK(+[](GtkCheckMenuItem* c, gpointer d) {
        auto* a = static_cast<App*>(d);
        a->eng.set_indian_grouping(gtk_check_menu_item_get_active(c));
        refresh(a);
    }), &app);
    g_signal_connect(copy_item, "activate", G_CALLBACK(+[](GtkMenuItem*, gpointer d) {
        copy_display(static_cast<App*>(d));
    }), &app);
    g_signal_connect(paste_item, "activate", G_CALLBACK(+[](GtkMenuItem*, gpointer d) {
        paste_display(static_cast<App*>(d));
    }), &app);

    GtkWidget* disp = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    app.disp_box = disp;
    gtk_widget_set_name(disp, "display-box");
    gtk_widget_set_margin_start(disp, 8);
    gtk_widget_set_margin_end(disp, 8);

    GtkWidget* top_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    app.mem_lbl = GTK_LABEL(gtk_label_new(""));
    gtk_widget_set_name(GTK_WIDGET(app.mem_lbl), "mem-label");
    gtk_label_set_xalign(app.mem_lbl, 0.0);

    app.expr_lbl = GTK_LABEL(gtk_label_new(""));
    gtk_widget_set_name(GTK_WIDGET(app.expr_lbl), "expr-label");
    gtk_label_set_xalign(app.expr_lbl, 1.0);

    gtk_box_pack_start(GTK_BOX(top_row), GTK_WIDGET(app.mem_lbl), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(top_row), GTK_WIDGET(app.expr_lbl), TRUE, TRUE, 0);

    app.main_lbl = GTK_LABEL(gtk_label_new("0"));
    gtk_widget_set_name(GTK_WIDGET(app.main_lbl), "main-label");
    gtk_label_set_xalign(app.main_lbl, 1.0);

    gtk_box_pack_start(GTK_BOX(disp), top_row, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(disp), GTK_WIDGET(app.main_lbl), FALSE, FALSE, 0);
    app.preview_lbl = GTK_LABEL(gtk_label_new(" "));
    gtk_widget_set_name(GTK_WIDGET(app.preview_lbl), "preview-label");
    gtk_label_set_xalign(app.preview_lbl, 1.0);
    gtk_box_pack_start(GTK_BOX(disp), GTK_WIDGET(app.preview_lbl), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), disp, FALSE, FALSE, 0);

    GtkWidget* pads = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_widget_set_margin_start(pads, 8);
    gtk_widget_set_margin_end(pads, 8);
    gtk_widget_set_margin_bottom(pads, 8);
    gtk_box_pack_start(GTK_BOX(root), pads, FALSE, FALSE, 0);

    app.sci_panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    GtkWidget* angle_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_widget_set_name(angle_box, "angle-box");
    GtkWidget* deg_rb = gtk_radio_button_new_with_label(nullptr, "Degrees");
    GtkWidget* rad_rb = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(deg_rb), "Radians");
    GtkWidget* grad_rb = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(deg_rb), "Grads");
    gtk_box_pack_start(GTK_BOX(angle_box), deg_rb, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(angle_box), rad_rb, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(angle_box), grad_rb, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app.sci_panel), angle_box, FALSE, FALSE, 0);

    g_signal_connect(deg_rb, "toggled", G_CALLBACK(+[](GtkToggleButton* b, gpointer d) {
        if (gtk_toggle_button_get_active(b)) static_cast<App*>(d)->eng.set_angle(AngleUnit::Deg);
    }), &app);
    g_signal_connect(rad_rb, "toggled", G_CALLBACK(+[](GtkToggleButton* b, gpointer d) {
        if (gtk_toggle_button_get_active(b)) static_cast<App*>(d)->eng.set_angle(AngleUnit::Rad);
    }), &app);
    g_signal_connect(grad_rb, "toggled", G_CALLBACK(+[](GtkToggleButton* b, gpointer d) {
        if (gtk_toggle_button_get_active(b)) static_cast<App*>(d)->eng.set_angle(AngleUnit::Grad);
    }), &app);

    GtkWidget* sci_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(sci_grid), 4);
    gtk_grid_set_column_spacing(GTK_GRID(sci_grid), 4);

    GtkWidget* w_inv = make_key(&app, "Inv", "Inv");
    GtkWidget* w_ln  = make_key(&app, "ln",  "ln");
    GtkWidget* w_sin = make_key(&app, "sin", "sin");
    GtkWidget* w_cos = make_key(&app, "cos", "cos");
    GtkWidget* w_tan = make_key(&app, "tan", "tan");
    GtkWidget* w_log = make_key(&app, "log", "log");
    app.inv_btn = GTK_BUTTON(w_inv);
    app.ln_btn  = GTK_BUTTON(w_ln);
    app.sin_btn = GTK_BUTTON(w_sin);
    app.cos_btn = GTK_BUTTON(w_cos);
    app.tan_btn = GTK_BUTTON(w_tan);
    app.log_btn = GTK_BUTTON(w_log);

    gtk_grid_attach(GTK_GRID(sci_grid), w_inv, 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(sci_grid), w_ln,  1, 0, 1, 1);
    add_key(&app, sci_grid, "(", "(", 2, 0);
    add_key(&app, sci_grid, ")", ")", 3, 0);
    gtk_grid_attach(GTK_GRID(sci_grid), w_sin, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(sci_grid), w_cos, 1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(sci_grid), w_tan, 2, 1, 1, 1);
    add_key(&app, sci_grid, "xʸ", "^",    3, 1);
    add_key(&app, sci_grid, "x²", "sq",   0, 2);
    add_key(&app, sci_grid, "n!", "fact", 1, 2);
    gtk_grid_attach(GTK_GRID(sci_grid), w_log, 2, 2, 1, 1);
    add_key(&app, sci_grid, "π",  "pi",   3, 2);

    gtk_box_pack_start(GTK_BOX(app.sci_panel), sci_grid, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(pads), app.sci_panel, FALSE, FALSE, 0);

    app.prog_panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    GtkWidget* base_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    GtkWidget* hex_rb = gtk_radio_button_new_with_label(nullptr, "Hex");
    GtkWidget* dec_rb = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(hex_rb), "Dec");
    GtkWidget* oct_rb = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(hex_rb), "Oct");
    GtkWidget* bin_rb = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(hex_rb), "Bin");
    app.hex_rb = hex_rb;
    app.dec_rb = dec_rb;
    app.oct_rb = oct_rb;
    app.bin_rb = bin_rb;
    app.grp_item = grp_item;
    app.ind_item = ind_item;
    app.hist_item = hist_item;
    app.instant_item = instant_item;
    app.std_item = std_item;
    app.sci_item = sci_item;
    app.prog_item = prog_item;
    app.unit_item = unit_item;
    app.date_item = date_item;
    app.bday_item = bday_item;
    app.note_item = note_item;
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(dec_rb), TRUE);
    for (GtkWidget* w : {hex_rb, dec_rb, oct_rb, bin_rb})
        gtk_box_pack_start(GTK_BOX(base_box), w, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app.prog_panel), base_box, FALSE, FALSE, 0);

    GtkWidget* word_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    GtkWidget* qw_rb = gtk_radio_button_new_with_label(nullptr, "Qword");
    GtkWidget* dw_rb = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(qw_rb), "Dword");
    GtkWidget* wd_rb = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(qw_rb), "Word");
    GtkWidget* by_rb = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(qw_rb), "Byte");
    app.qw_rb = qw_rb;
    app.dw_rb = dw_rb;
    app.wd_rb = wd_rb;
    app.by_rb = by_rb;
    for (GtkWidget* w : {qw_rb, dw_rb, wd_rb, by_rb})
        gtk_box_pack_start(GTK_BOX(word_box), w, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app.prog_panel), word_box, FALSE, FALSE, 0);

    for (auto [rb, b] : std::vector<std::pair<GtkWidget*, int>>{{hex_rb, 16}, {dec_rb, 10}, {oct_rb, 8}, {bin_rb, 2}}) {
        g_object_set_data(G_OBJECT(rb), "val", GINT_TO_POINTER(b));
        g_signal_connect(rb, "toggled", G_CALLBACK(+[](GtkToggleButton* t, gpointer d) {
            if (!gtk_toggle_button_get_active(t)) return;
            auto* a = static_cast<App*>(d);
            if (a->syncing_radios) return;
            a->eng.set_base(GPOINTER_TO_INT(g_object_get_data(G_OBJECT(t), "val")));
            refresh(a);
        }), &app);
    }
    for (auto [rb, w] : std::vector<std::pair<GtkWidget*, int>>{{qw_rb, 64}, {dw_rb, 32}, {wd_rb, 16}, {by_rb, 8}}) {
        g_object_set_data(G_OBJECT(rb), "val", GINT_TO_POINTER(w));
        g_signal_connect(rb, "toggled", G_CALLBACK(+[](GtkToggleButton* t, gpointer d) {
            if (!gtk_toggle_button_get_active(t)) return;
            auto* a = static_cast<App*>(d);
            if (a->syncing_radios) return;
            a->eng.set_word_bits(GPOINTER_TO_INT(g_object_get_data(G_OBJECT(t), "val")));
            refresh(a);
        }), &app);
    }

    GtkWidget* prog_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(prog_grid), 4);
    gtk_grid_set_column_spacing(GTK_GRID(prog_grid), 4);
    add_key(&app, prog_grid, "And", "AND",   0, 0);
    add_key(&app, prog_grid, "Or",  "OR",    1, 0);
    add_key(&app, prog_grid, "Xor", "XOR",   2, 0);
    add_key(&app, prog_grid, "Not", "NOT",   3, 0);
    add_key(&app, prog_grid, "Lsh", "LSH",   0, 1);
    add_key(&app, prog_grid, "Rsh", "RSH",   1, 1);
    add_key(&app, prog_grid, "Mod", "MOD",   2, 1);
    add_key(&app, prog_grid, "A",   "A",     0, 2, 1, 1, true);
    add_key(&app, prog_grid, "B",   "B",     1, 2, 1, 1, true);
    add_key(&app, prog_grid, "C",   "HEX_C", 2, 2, 1, 1, true);
    add_key(&app, prog_grid, "D",   "D",     0, 3, 1, 1, true);
    add_key(&app, prog_grid, "E",   "E",     1, 3, 1, 1, true);
    add_key(&app, prog_grid, "F",   "F",     2, 3, 1, 1, true);
    GtkWidget* base_grid = gtk_grid_new();
    gtk_widget_set_name(base_grid, "base-readout");
    gtk_grid_set_row_spacing(GTK_GRID(base_grid), 2);
    gtk_grid_set_column_spacing(GTK_GRID(base_grid), 8);

    auto add_readout = [&](const char* tag, int row, GtkLabel** target) {
        GtkWidget* t = gtk_label_new(tag);
        gtk_style_context_add_class(gtk_widget_get_style_context(t), "base-tag");
        gtk_label_set_xalign(GTK_LABEL(t), 0.0);

        GtkWidget* v = gtk_label_new("0");
        gtk_style_context_add_class(gtk_widget_get_style_context(v), "base-val");
        gtk_label_set_xalign(GTK_LABEL(v), 0.0);
        gtk_label_set_line_wrap(GTK_LABEL(v), TRUE);
        gtk_label_set_line_wrap_mode(GTK_LABEL(v), PANGO_WRAP_WORD_CHAR);
        gtk_label_set_max_width_chars(GTK_LABEL(v), 39);
        gtk_label_set_selectable(GTK_LABEL(v), TRUE);

        gtk_grid_attach(GTK_GRID(base_grid), t, 0, row, 1, 1);
        gtk_grid_attach(GTK_GRID(base_grid), v, 1, row, 1, 1);
        *target = GTK_LABEL(v);
    };

    add_readout("HEX", 0, &app.hex_val_lbl);
    add_readout("DEC", 1, &app.dec_val_lbl);
    add_readout("OCT", 2, &app.oct_val_lbl);
    add_readout("BIN", 3, &app.bin_val_lbl);
    gtk_box_pack_start(GTK_BOX(app.prog_panel), base_grid, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app.prog_panel), prog_grid, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(pads), app.prog_panel, FALSE, FALSE, 0);

    GtkWidget* std_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(std_grid), 4);
    gtk_grid_set_column_spacing(GTK_GRID(std_grid), 4);

    add_key(&app, std_grid, "MC", "MC", 0, 0);
    add_key(&app, std_grid, "MR", "MR", 1, 0);
    add_key(&app, std_grid, "MS", "MS", 2, 0);
    add_key(&app, std_grid, "M+", "M+", 3, 0);
    add_key(&app, std_grid, "M-", "M-", 4, 0);

    add_key(&app, std_grid, "←",  "←",    0, 1);
    add_key(&app, std_grid, "CE", "CE",   1, 1);
    add_key(&app, std_grid, "C",  "C",    2, 1);
    add_key(&app, std_grid, "±",  "±",    3, 1);
    add_key(&app, std_grid, "√",  "sqrt", 4, 1);

    add_key(&app, std_grid, "7", "7", 0, 2, 1, 1, true);
    add_key(&app, std_grid, "8", "8", 1, 2, 1, 1, true);
    add_key(&app, std_grid, "9", "9", 2, 2, 1, 1, true);
    add_key(&app, std_grid, "/", "/", 3, 2);
    add_key(&app, std_grid, "%", "%", 4, 2);

    add_key(&app, std_grid, "4",   "4",     0, 3, 1, 1, true);
    add_key(&app, std_grid, "5",   "5",     1, 3, 1, 1, true);
    add_key(&app, std_grid, "6",   "6",     2, 3, 1, 1, true);
    add_key(&app, std_grid, "*",   "*",     3, 3);
    add_key(&app, std_grid, "1/x", "recip", 4, 3);

    add_key(&app, std_grid, "1", "1", 0, 4, 1, 1, true);
    add_key(&app, std_grid, "2", "2", 1, 4, 1, 1, true);
    add_key(&app, std_grid, "3", "3", 2, 4, 1, 1, true);
    add_key(&app, std_grid, "-", "-", 3, 4);
    add_key(&app, std_grid, "=", "=", 4, 4, 1, 2);
    add_key(&app, std_grid, "0", "0", 0, 5, 2, 1, true);
    add_key(&app, std_grid, ".", ".", 2, 5);
    add_key(&app, std_grid, "+", "+", 3, 5);
    gtk_box_pack_start(GTK_BOX(pads), std_grid, FALSE, FALSE, 0);

    app.hist_panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_name(app.hist_panel, "history-panel");
    GtkWidget* hist_hdr = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    GtkWidget* hist_lbl = gtk_label_new("History");
    gtk_widget_set_name(hist_lbl, "history-title");
    gtk_label_set_xalign(GTK_LABEL(hist_lbl), 0.0);
    GtkWidget* hist_clr = gtk_button_new_with_label("Clear");
    gtk_style_context_add_class(gtk_widget_get_style_context(hist_clr), "calc-key");
    g_signal_connect(hist_clr, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        clear_history(static_cast<App*>(d));
    }), &app);
    gtk_box_pack_start(GTK_BOX(hist_hdr), hist_lbl, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hist_hdr), hist_clr, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app.hist_panel), hist_hdr, FALSE, FALSE, 0);

    GtkWidget* hist_scroll = gtk_scrolled_window_new(nullptr, nullptr);
    gtk_widget_set_size_request(hist_scroll, 185, -1);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(hist_scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    app.hist_list = gtk_list_box_new();
    g_signal_connect(app.hist_list, "row-activated", G_CALLBACK(+[](GtkListBox*, GtkListBoxRow* r, gpointer d) {
        auto* a = static_cast<App*>(d);
        auto* v = static_cast<std::string*>(g_object_get_data(G_OBJECT(r), "val"));
        if (v) {
            a->eng.set_from_decimal(*v);
            refresh(a);
        }
    }), &app);
    gtk_container_add(GTK_CONTAINER(hist_scroll), app.hist_list);
    gtk_box_pack_start(GTK_BOX(app.hist_panel), hist_scroll, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(pads), app.hist_panel, FALSE, TRUE, 0);

    std::string today_str = today_ymd();
    app.unit_panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_name(app.unit_panel, "tool-panel");
    app.unit_cat = gtk_combo_box_text_new();
    for (const char* c : {"Length", "Weight / Mass", "Temperature", "Data", "Area", "Volume", "Speed", "Pressure", "Energy", "Fuel economy", "Power", "Time", "Frequency", "Angle"})
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.unit_cat), c);
    gtk_combo_box_set_active(GTK_COMBO_BOX(app.unit_cat), 0);
    app.unit_from = gtk_combo_box_text_new();
    app.unit_to = gtk_combo_box_text_new();
    app.unit_in = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(app.unit_in), "1");
    app.unit_out = gtk_label_new("0.001");
    gtk_label_set_xalign(GTK_LABEL(app.unit_out), 0.0);
    gtk_label_set_selectable(GTK_LABEL(app.unit_out), TRUE);
    GtkWidget* use_disp = gtk_button_new_with_label("From display");
    gtk_style_context_add_class(gtk_widget_get_style_context(use_disp), "calc-key");
    g_signal_connect(use_disp, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        auto* a = static_cast<App*>(d);
        std::string val = (a->eng.mode() == Mode::Programmer)
            ? a->eng.format_in_base(10)
            : a->eng.raw_display_text();
        val.erase(std::remove(val.begin(), val.end(), ','), val.end());
        gtk_entry_set_text(GTK_ENTRY(a->unit_in), val.c_str());
        update_units(a);
    }), &app);
    g_signal_connect(app.unit_cat, "changed", G_CALLBACK(+[](GtkComboBox*, gpointer d) {
        refill_unit_combos(static_cast<App*>(d));
    }), &app);
    g_signal_connect(app.unit_from, "changed", G_CALLBACK(+[](GtkComboBox*, gpointer d) {
        update_units(static_cast<App*>(d));
    }), &app);
    g_signal_connect(app.unit_to, "changed", G_CALLBACK(+[](GtkComboBox*, gpointer d) {
        update_units(static_cast<App*>(d));
    }), &app);
    g_signal_connect(app.unit_in, "changed", G_CALLBACK(+[](GtkEditable*, gpointer d) {
        update_units(static_cast<App*>(d));
    }), &app);
    GtkWidget* swap_units = gtk_button_new_with_label("⇅ Swap");
    gtk_style_context_add_class(gtk_widget_get_style_context(swap_units), "calc-key");
    g_signal_connect(swap_units, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        auto* a = static_cast<App*>(d);
        int fi = gtk_combo_box_get_active(GTK_COMBO_BOX(a->unit_from));
        int ti = gtk_combo_box_get_active(GTK_COMBO_BOX(a->unit_to));
        if (fi < 0 || ti < 0 || fi == ti) return;
        a->syncing_radios = true;
        gtk_combo_box_set_active(GTK_COMBO_BOX(a->unit_from), ti);
        gtk_combo_box_set_active(GTK_COMBO_BOX(a->unit_to), fi);
        a->syncing_radios = false;
        update_units(a);
    }), &app);
    GtkWidget* to_disp = gtk_button_new_with_label("To display");
    gtk_style_context_add_class(gtk_widget_get_style_context(to_disp), "calc-key");
    g_signal_connect(to_disp, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        auto* a = static_cast<App*>(d);
        a->eng.set_from_decimal(gtk_label_get_text(GTK_LABEL(a->unit_out)));
        refresh(a);
    }), &app);
    for (GtkWidget* w : {app.unit_cat, app.unit_in, use_disp, app.unit_from, swap_units, app.unit_to, app.unit_out, to_disp})
        gtk_box_pack_start(GTK_BOX(app.unit_panel), w, FALSE, FALSE, 0);
    refill_unit_combos(&app);
    gtk_box_pack_start(GTK_BOX(pads), app.unit_panel, FALSE, FALSE, 0);

    app.date_panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_name(app.date_panel, "tool-panel");
    app.date_from = gtk_entry_new();
    app.date_to = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(app.date_from), today_str.c_str());
    gtk_entry_set_text(GTK_ENTRY(app.date_to), today_str.c_str());
    app.date_diff_out = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(app.date_diff_out), 0.0);
    app.date_shift_days = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(app.date_shift_days), "30");
    app.date_shift_out = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(app.date_shift_out), 0.0);
    for (GtkWidget* e : {app.date_from, app.date_to, app.date_shift_days}) {
        g_signal_connect(e, "changed", G_CALLBACK(+[](GtkEditable*, gpointer d) {
            update_date_calc(static_cast<App*>(d));
        }), &app);
    }
    GtkWidget* today_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    GtkWidget* from_today = gtk_button_new_with_label("From: Today");
    GtkWidget* to_today = gtk_button_new_with_label("To: Today");
    gtk_style_context_add_class(gtk_widget_get_style_context(from_today), "calc-key");
    gtk_style_context_add_class(gtk_widget_get_style_context(to_today), "calc-key");
    g_signal_connect(from_today, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        auto* a = static_cast<App*>(d);
        gtk_entry_set_text(GTK_ENTRY(a->date_from), today_ymd().c_str());
        update_date_calc(a);
    }), &app);
    g_signal_connect(to_today, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        auto* a = static_cast<App*>(d);
        gtk_entry_set_text(GTK_ENTRY(a->date_to), today_ymd().c_str());
        update_date_calc(a);
    }), &app);
    GtkWidget* swap_dates = gtk_button_new_with_label("⇅");
    gtk_style_context_add_class(gtk_widget_get_style_context(swap_dates), "calc-key");
    g_signal_connect(swap_dates, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        auto* a = static_cast<App*>(d);
        std::string f = gtk_entry_get_text(GTK_ENTRY(a->date_from));
        std::string t = gtk_entry_get_text(GTK_ENTRY(a->date_to));
        a->syncing_radios = true;
        gtk_entry_set_text(GTK_ENTRY(a->date_from), t.c_str());
        gtk_entry_set_text(GTK_ENTRY(a->date_to), f.c_str());
        a->syncing_radios = false;
        update_date_calc(a);
    }), &app);
    gtk_box_pack_start(GTK_BOX(today_row), from_today, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(today_row), swap_dates, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(today_row), to_today, TRUE, TRUE, 0);
    for (GtkWidget* w : {gtk_label_new("From (YYYY-MM-DD / DD-MM-YYYY)"), app.date_from,
                         gtk_label_new("To (YYYY-MM-DD / DD-MM-YYYY)"), app.date_to, today_row, app.date_diff_out,
                         gtk_label_new("Add/Sub days from From"), app.date_shift_days, app.date_shift_out})
        gtk_box_pack_start(GTK_BOX(app.date_panel), w, FALSE, FALSE, 0);
    update_date_calc(&app);
    gtk_box_pack_start(GTK_BOX(pads), app.date_panel, FALSE, FALSE, 0);

    app.bday_panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_name(app.bday_panel, "tool-panel");
    app.bday_in = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(app.bday_in), "2000-01-01");
    app.bday_out = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(app.bday_out), 0.0);
    g_signal_connect(app.bday_in, "changed", G_CALLBACK(+[](GtkEditable*, gpointer d) {
        update_bday_calc(static_cast<App*>(d));
    }), &app);
    for (GtkWidget* w : {gtk_label_new("Birth date (YYYY-MM-DD / DD-MM-YYYY)"), app.bday_in, app.bday_out})
        gtk_box_pack_start(GTK_BOX(app.bday_panel), w, FALSE, FALSE, 0);
    update_bday_calc(&app);
    gtk_box_pack_start(GTK_BOX(pads), app.bday_panel, FALSE, FALSE, 0);

    app.note_panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_name(app.note_panel, "tool-panel");
    GtkWidget* note_hdr = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    GtkWidget* note_lbl = gtk_label_new("Notepad");
    gtk_label_set_xalign(GTK_LABEL(note_lbl), 0.0);
    GtkWidget* note_clr = gtk_button_new_with_label("Clear");
    gtk_style_context_add_class(gtk_widget_get_style_context(note_clr), "calc-key");
    g_signal_connect(note_clr, "clicked", G_CALLBACK(+[](GtkButton*, gpointer d) {
        note_clear(static_cast<App*>(d));
    }), &app);
    gtk_box_pack_start(GTK_BOX(note_hdr), note_lbl, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(note_hdr), note_clr, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app.note_panel), note_hdr, FALSE, FALSE, 0);

    GtkWidget* note_scroll = gtk_scrolled_window_new(nullptr, nullptr);
    gtk_widget_set_size_request(note_scroll, -1, 175);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(note_scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    app.note_view = gtk_text_view_new();
    gtk_widget_set_name(app.note_view, "notepad-view");
    gtk_text_view_set_editable(GTK_TEXT_VIEW(app.note_view), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(app.note_view), FALSE);
    gtk_widget_set_can_focus(app.note_view, FALSE);
    gtk_container_add(GTK_CONTAINER(note_scroll), app.note_view);
    gtk_box_pack_start(GTK_BOX(app.note_panel), note_scroll, TRUE, TRUE, 0);
    render_notepad(&app);
    gtk_widget_set_margin_start(app.note_panel, 8);
    gtk_widget_set_margin_end(app.note_panel, 8);
    gtk_box_pack_start(GTK_BOX(root), app.note_panel, FALSE, FALSE, 0);
    gtk_box_reorder_child(GTK_BOX(root), app.note_panel, 2);
    gtk_widget_show_all(window);
    gtk_widget_set_visible(app.hist_panel, FALSE);
    gtk_widget_set_visible(app.unit_panel, FALSE);
    gtk_widget_set_visible(app.date_panel, FALSE);
    gtk_widget_set_visible(app.bday_panel, FALSE);
    gtk_widget_set_visible(app.note_panel, FALSE);
    switch_mode(&app, init_mode);
    if (init_mode == Mode::Programmer) {
        app.eng.set_word_bits(init_word);
        app.eng.set_base(init_base);
        sync_word_radios(&app);
        sync_base_radios(&app);
        refresh(&app);
    }
    g_object_unref(app.css);
    gtk_main();
    return 0;
}