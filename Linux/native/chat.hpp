#pragma once

#include <glib.h>
#include <algorithm>
#include <array>
#include <list>
#include <string>
#include <vector>

inline std::string trim(const std::string& value) {
    auto first = value.c_str();
    auto last = first + value.size();
    while (first < last && g_unichar_isspace(g_utf8_get_char(first)))
        first = g_utf8_next_char(first);
    while (first < last && g_unichar_isspace(g_utf8_get_char(g_utf8_prev_char(last))))
        last = g_utf8_prev_char(last);
    return {first, last};
}

inline std::string folded(const std::string& value) {
    g_autofree char* lower = g_utf8_casefold(value.c_str(), -1);
    g_autofree char* normalized = g_utf8_normalize(lower, -1, G_NORMALIZE_NFC);
    return normalized;
}

enum class State { visible, recalled, revealed };

struct Message {
    std::string text, time;
    bool mine = false;
    State state = State::visible;

    void act() {
        state = state == State::recalled ? State::revealed : State::recalled;
    }

    std::string display() const {
        return state == State::recalled ? preview() : text;
    }

    std::string preview() const {
        return state == State::visible ? text : "Tin nhắn đã thu hồi";
    }
};

struct Chat {
    std::string name, initials;
    std::vector<Message> messages;
    std::array<std::string, 2> drafts{};

    bool matches(const std::string& query) const {
        auto term = folded(trim(query));
        if (folded(name).find(term) != std::string::npos) return true;
        for (const auto& message : messages)
            if (message.state == State::visible && folded(message.text).find(term) != std::string::npos)
                return true;
        return false;
    }
};

struct Inbox {
    std::list<Chat> chats;
    Chat* current = &chats.front();

    Inbox(const Inbox&) = delete;
    Inbox(Inbox&&) = default;
    explicit Inbox(std::list<Chat> data) : chats(std::move(data)) {}

    void select(Chat& chat) {
        for (auto& message : current->messages)
            if (message.state == State::revealed) message.state = State::recalled;
        current = &chat;
    }

    bool send(int sender, const std::string& time) {
        auto& draft = current->drafts.at(sender);
        auto text = trim(draft);
        if (text.empty()) return false;
        current->messages.push_back({text, time, sender == 0});
        draft.clear();
        auto it = std::find_if(chats.begin(), chats.end(), [&](Chat& chat) { return &chat == current; });
        chats.splice(chats.begin(), chats, it);
        return true;
    }
};

inline Inbox samples() {
    return Inbox({
        {"Minh Anh", "MA", {
            {"Cuối tuần mình đi Đà Lạt nhé?", "09:10"},
            {"Đi chứ! Cậu có chỗ nào muốn ghé chưa?", "09:12", true},
            {"Đồi Đa Phú lúc bình minh đẹp lắm!", "09:14"},
            {"Vậy 5 giờ mình xuất phát nha.", "09:16", true},
            {"Chốt luôn! Nhớ mang máy ảnh nhé 📷", "09:18", false, State::recalled}
        }},
        {"Quang Huy", "QH", {
            {"Chiều nay chạy bộ không?", "08:55", true},
            {"Hẹn ở công viên lúc 5 giờ nhé!", "09:05"}
        }},
        {"Thu Hà", "TH", {
            {"Mình vừa gửi bản phác thảo.", "08:45"},
            {"Màu này đẹp quá!", "08:50", true}
        }},
        {"Hoàng Nam", "HN", {{"Trưa nay ăn cơm tấm nhé?", "08:32"}}},
        {"Linh Chi", "LC", {{"Cảm ơn cậu về cuốn sách!", "08:15"}}}
    });
}
