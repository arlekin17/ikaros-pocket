#include "wifi_connect.h"
#include "utils.h"

#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <algorithm>

std::vector<WifiAp> g_wifi_aps;
std::vector<std::string> g_wifi_known;
int g_wifi_ap_selected = 0;
int g_wifi_ap_scroll = 0;
std::string g_wifi_target_ssid;
std::string g_wifi_password;
std::string g_wifi_status;
std::string g_wifi_current;
int g_kb_row = 0, g_kb_col = 0, g_kb_shift = 0;
static std::string run_cmd(const std::string& cmd) {
    std::string out;
    FILE* p = popen(cmd.c_str(), "r");
    if (!p) return "";
    char buf[512];
    while (fgets(buf, sizeof(buf), p)) out += buf;
    pclose(p);
    return out;
}

static std::string unescape(const std::string& s) {
    std::string r;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) { ++i; }
        r += s[i];
    }
    return r;
}

static std::vector<std::string> split_t(const std::string& line) {
    std::vector<std::string> res;
    std::string cur;
    for (size_t i = 0; i < line.size(); ++i) {
        if (line[i] == '\\' && i + 1 < line.size()) {
            cur += line[i];
            cur += line[i + 1];
            ++i;
            continue;
        }
        if (line[i] == ':') { res.push_back(cur); cur.clear(); continue; }
        cur += line[i];
    }
    res.push_back(cur);
    return res;
}

std::vector<WifiAp> wifi_scan_aps() {
    run_cmd("nmcli device wifi rescan 2>/dev/null");
    std::string out = run_cmd("nmcli -t -f SSID,SECURITY,SIGNAL device wifi list 2>/dev/null");
    std::vector<WifiAp> aps;
    std::istringstream ss(out);
    std::string line;
    while (std::getline(ss, line)) {
        if (!line.empty() && line.back() == '\n') line.pop_back();
        if (line.empty()) continue;
        auto cols = split_t(line);
        if (cols.size() < 3) continue;
        std::string ssid = unescape(cols[0]);
        if (ssid.empty()) continue;
        WifiAp ap;
        ap.ssid = ssid;
        ap.security = unescape(cols[1]);
        ap.signal = atoi(cols[2].c_str());
        bool dup = false;
        for (auto& e : aps) {
            if (e.ssid == ssid) { dup = true; if (ap.signal > e.signal) e = ap; }
        }
        if (!dup) aps.push_back(ap);
    }
    std::sort(aps.begin(), aps.end(),
              [](const WifiAp& a, const WifiAp& b) { return a.signal > b.signal; });
    return aps;
}

std::vector<std::string> wifi_known_ssids() {
    std::vector<std::string> res;
    std::string out = run_cmd("nmcli -t -f NAME,TYPE connection show 2>/dev/null");
    std::istringstream ss(out);
    std::string line;
    while (std::getline(ss, line)) {
        auto cols = split_t(line);
        if (cols.size() >= 2 && cols[1].find("wireless") != std::string::npos)
            res.push_back(unescape(cols[0]));
    }
    return res;
}

std::string wifi_current_ssid() {
    std::string out = run_cmd("nmcli -t -f TYPE,NAME connection show --active 2>/dev/null");
    std::istringstream ss(out);
    std::string line;
    while (std::getline(ss, line)) {
        auto cols = split_t(line);
        if (cols.size() >= 2 && cols[0].find("wireless") != std::string::npos)
            return unescape(cols[1]);
    }
    return "";
}

bool wifi_is_known(const std::string& ssid) {
    for (const auto& k : g_wifi_known) if (k == ssid) return true;
    return false;
}

bool wifi_connect_open_or_known(const std::string& ssid) {
    std::string out;
    if (wifi_is_known(ssid))
        out = run_cmd("nmcli connection up id " + shellEscape(ssid) + " 2>&1");
    else
        out = run_cmd("nmcli device wifi connect " + shellEscape(ssid) + " 2>&1");
    return out.find("successfully") != std::string::npos;
}

bool wifi_connect_with_password(const std::string& ssid, const std::string& password) {
    std::string out = run_cmd("nmcli device wifi connect " + shellEscape(ssid) +
                              " password " + shellEscape(password) + " 2>&1");
    return out.find("successfully") != std::string::npos;
}

// В начале файла, где объявляются глобальные переменные:

// ... (твои старые функции wifi_scan_aps и т.д. остаются без изменений) ...

// ============================================================
//   НОВАЯ РАСКЛАДКА КЛАВИАТУРЫ
// ============================================================
const std::vector<std::vector<std::string>>& get_kb_layout() {
    static const std::vector<std::vector<std::string>> lower = {
        {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"},
        {"q", "w", "e", "r", "t", "y", "u", "i", "o", "p"},
        {"a", "s", "d", "f", "g", "h", "j", "k", "l"},
        {"z", "x", "c", "v", "b", "n", "m"},
        {"_", ".", "-", "@", "#", "!"},
        {"⇧", "⌫", "OK"}
    };
    
    static const std::vector<std::vector<std::string>> upper = {
        {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"},
        {"Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P"},
        {"A", "S", "D", "F", "G", "H", "J", "K", "L"},
        {"Z", "X", "C", "V", "B", "N", "M"},
        {"_", ".", "-", "@", "#", "!"},
        {"⇧", "⌫", "OK"}
    };
    
    return (g_kb_shift == 1) ? upper : lower;
}
