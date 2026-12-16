#include "security.h"

#include <array>
#include <cctype>
#include <cstdint>
#include <iomanip>
#include <random>
#include <sstream>

namespace Security {

namespace {

inline uint32_t rotr(uint32_t x, uint32_t n) {
    return (x >> n) | (x << (32 - n));
}

constexpr std::array<uint32_t, 64> K256 = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
};

} // namespace

std::string sha256Hex(const std::string& input) {
    std::vector<uint8_t> msg(input.begin(), input.end());
    uint64_t bit_len = static_cast<uint64_t>(msg.size()) * 8ULL;

    msg.push_back(0x80u);
    while ((msg.size() % 64u) != 56u) {
        msg.push_back(0x00u);
    }
    for (int shift = 56; shift >= 0; shift -= 8) {
        msg.push_back(static_cast<uint8_t>((bit_len >> shift) & 0xFFu));
    }

    uint32_t h[8] = {
        0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
        0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u
    };

    for (size_t offset = 0; offset < msg.size(); offset += 64) {
        uint32_t w[64];
        for (int i = 0; i < 16; ++i) {
            size_t j = offset + static_cast<size_t>(i) * 4;
            w[i] = (static_cast<uint32_t>(msg[j]) << 24) |
                   (static_cast<uint32_t>(msg[j + 1]) << 16) |
                   (static_cast<uint32_t>(msg[j + 2]) << 8) |
                   (static_cast<uint32_t>(msg[j + 3]));
        }
        for (int i = 16; i < 64; ++i) {
            uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }

        uint32_t a = h[0], b = h[1], c = h[2], d = h[3];
        uint32_t e = h[4], f = h[5], g = h[6], hh = h[7];

        for (int i = 0; i < 64; ++i) {
            uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            uint32_t ch = (e & f) ^ ((~e) & g);
            uint32_t temp1 = hh + S1 + ch + K256[i] + w[i];
            uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            uint32_t temp2 = S0 + maj;

            hh = g;
            g = f;
            f = e;
            e = d + temp1;
            d = c;
            c = b;
            b = a;
            a = temp1 + temp2;
        }

        h[0] += a; h[1] += b; h[2] += c; h[3] += d;
        h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }

    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (int i = 0; i < 8; ++i) {
        oss << std::setw(8) << h[i];
    }
    return oss.str();
}

std::string generateRandomHex(size_t byte_length) {
    std::random_device rd;
    std::mt19937_64 gen(rd());
    std::uniform_int_distribution<unsigned int> dist(0, 255);

    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (size_t i = 0; i < byte_length; ++i) {
        oss << std::setw(2) << dist(gen);
    }
    return oss.str();
}

std::string hashPasswordSalted(const std::string& plain_password) {
    std::string salt = generateRandomHex(16);
    std::string digest = sha256Hex(salt + ":" + plain_password);
    return "sha256$" + salt + "$" + digest;
}

bool verifyPassword(const std::string& plain_password, const std::string& stored_hash) {
    const std::string prefix = "sha256$";
    if (stored_hash.rfind(prefix, 0) == 0) {
        size_t second_dollar = stored_hash.find('$', prefix.size());
        if (second_dollar == std::string::npos) return false;
        std::string salt = stored_hash.substr(prefix.size(), second_dollar - prefix.size());
        std::string expected = stored_hash.substr(second_dollar + 1);
        return sha256Hex(salt + ":" + plain_password) == expected;
    }
    // Fallback for unsalted SHA-256 sample seed rows
    return sha256Hex(plain_password) == stored_hash;
}

std::string trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) ++start;
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) --end;
    return s.substr(start, end - start);
}

bool isValidEmail(const std::string& email) {
    std::string e = trim(email);
    if (e.size() < 5 || e.size() > 150) return false;
    size_t at_pos = e.find('@');
    if (at_pos == std::string::npos || at_pos == 0) return false;
    if (e.find('@', at_pos + 1) != std::string::npos) return false;
    size_t dot_pos = e.find('.', at_pos + 2);
    if (dot_pos == std::string::npos || dot_pos + 1 >= e.size()) return false;
    for (unsigned char ch : e) {
        if (std::isspace(ch)) return false;
    }
    return true;
}

bool isValidDateYYYYMMDD(const std::string& date_str) {
    if (date_str.size() != 10) return false;
    if (date_str[4] != '-' || date_str[7] != '-') return false;
    for (size_t i = 0; i < 10; ++i) {
        if (i == 4 || i == 7) continue;
        if (!std::isdigit(static_cast<unsigned char>(date_str[i]))) return false;
    }
    int year = std::stoi(date_str.substr(0, 4));
    int month = std::stoi(date_str.substr(5, 2));
    int day = std::stoi(date_str.substr(8, 2));
    if (year < 2020 || year > 2100 || month < 1 || month > 12 || day < 1 || day > 31) {
        return false;
    }
    static const int days_in_month[12] = {31,29,31,30,31,30,31,31,30,31,30,31};
    if (day > days_in_month[month - 1]) return false;
    if (month == 2 && day == 29) {
        bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
        if (!leap) return false;
    }
    return true;
}

std::string extractSessionToken(const crow::request& req) {
    std::string auth = req.get_header_value("Authorization");
    const std::string bearer = "Bearer ";
    if (auth.rfind(bearer, 0) == 0 && auth.size() > bearer.size()) {
        return trim(auth.substr(bearer.size()));
    }

    std::string cookie_hdr = req.get_header_value("Cookie");
    if (!cookie_hdr.empty()) {
        const std::string key = "stp_session=";
        size_t pos = cookie_hdr.find(key);
        if (pos != std::string::npos) {
            size_t start = pos + key.size();
            size_t end = cookie_hdr.find(';', start);
            return trim(cookie_hdr.substr(start, end == std::string::npos ? std::string::npos : end - start));
        }
    }
    return "";
}

} // namespace Security

// ----------------------------------------------------------------------------
// SessionManager
// ----------------------------------------------------------------------------
std::string SessionManager::createSession(const SessionUser& user) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::string token = Security::generateRandomHex(24);
    sessions_[token] = user;
    return token;
}

std::optional<SessionUser> SessionManager::getSession(const std::string& token) const {
    if (token.empty()) return std::nullopt;
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = sessions_.find(token);
    if (it == sessions_.end()) return std::nullopt;
    return it->second;
}

void SessionManager::removeSession(const std::string& token) {
    if (token.empty()) return;
    std::lock_guard<std::mutex> lock(mutex_);
    sessions_.erase(token);
}

void SessionManager::updateSessionUser(int user_id, const std::string& new_name) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto& kv : sessions_) {
        if (kv.second.user_id == user_id) {
            kv.second.full_name = new_name;
        }
    }
}
