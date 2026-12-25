#include "chat.hpp"
#include <glib.h>

static void send() {
    auto inbox = samples();
    auto& other = inbox.chats.front();
    auto count = other.messages.size();
    auto& chat = inbox.chats.back();
    inbox.select(chat);
    chat.drafts = {"  Xin chào! ", "Được rồi"};
    g_assert_true(inbox.send(0, "12:01"));
    g_assert_true(&inbox.chats.front() == &chat);
    g_assert_true(chat.messages.back().mine);
    g_assert_true(chat.messages.back().text == "Xin chào!");
    g_assert_true(chat.drafts[0].empty());
    g_assert_true(inbox.send(1, "12:02"));
    g_assert_false(chat.messages.back().mine);
    g_assert_true(chat.messages.back().text == "Được rồi");
    g_assert_cmpuint(other.messages.size(), ==, count);
    g_assert_false(samples().chats.back().matches("Được rồi"));
}

static void empty() {
    auto inbox = samples();
    auto& chat = inbox.chats.back();
    auto count = chat.messages.size();
    inbox.select(chat);
    chat.drafts[0] = " \t\n　";
    g_assert_false(inbox.send(0, "12:00"));
    g_assert_true(&inbox.chats.back() == &chat);
    g_assert_cmpuint(chat.messages.size(), ==, count);
}

static void recall() {
    for (bool mine : {false, true}) {
        Chat chat{"Bạn", "B", {{"Đà Nẵng", "09:18", mine}}};
        auto& message = chat.messages.back();
        g_assert_true(chat.matches(" đa\u0300 nẵng "));
        message.act();
        g_assert_true(message.display() == "Tin nhắn đã thu hồi");
        g_assert_false(chat.matches("Nẵng"));
        message.act();
        g_assert_true(message.display() == "Đà Nẵng");
        g_assert_true(message.preview() == "Tin nhắn đã thu hồi");
        g_assert_false(chat.matches("Nẵng"));
        message.act();
        g_assert_true(message.display() == message.preview());
    }
}

static void switch_chat() {
    auto inbox = samples();
    auto& chat = *inbox.current;
    auto& sample = chat.messages.back();
    g_assert_true(sample.state == State::recalled);
    sample.act();
    g_assert_true(sample.state == State::revealed);
    inbox.select(inbox.chats.back());
    inbox.select(chat);
    g_assert_true(sample.state == State::recalled);
}

int main(int argc, char** argv) {
    g_test_init(&argc, &argv, nullptr);
    g_test_set_nonfatal_assertions();
    g_test_add_func("/chat/send", send);
    g_test_add_func("/chat/empty", empty);
    g_test_add_func("/chat/recall", recall);
    g_test_add_func("/chat/switch", switch_chat);
    return g_test_run();
}
