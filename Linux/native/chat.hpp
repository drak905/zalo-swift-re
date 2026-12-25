#pragma once

#include <array>
#include <list>
#include <string>
#include <vector>

enum class State { visible, recalled, revealed };

struct Message {
    std::string text, time;
    bool mine = false;
    State state = State::visible;

    void act() {}
    std::string display() const { return text; }
    std::string preview() const { return text; }
};

struct Chat {
    std::string name, initials;
    std::vector<Message> messages;
    std::array<std::string, 2> drafts{};
    bool matches(const std::string&) const { return false; }
};

struct Inbox {
    std::list<Chat> chats;
    Chat* current = &chats.front();

    void select(Chat&) {}
    bool send(int, const std::string&) { return false; }
};

Inbox samples() { return {{{"Minh Anh", "MA", {{"sample", "09:10"}}}, {"Thu Hà", "TH", {}}}}; }
