import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import test from "node:test";
import { runInNewContext } from "node:vm";

// Exercise the embedded model without requiring a server or a browser.
const html = readFileSync(new URL("./Olaz.html", import.meta.url), "utf8");
const model = html.match(/<script>([\s\S]*?)<\/script>/)[1];
const { sampleChats, matches, send, preview } = runInNewContext(model + "\n({ sampleChats, matches, send, preview })");

test("recalled messages keep the original locally but not in search or previews", () => {
  const chats = sampleChats();
  const chat = chats[0];
  const sample = chat.messages.find(item => item.recalled);
  assert.ok(!matches(chat, sample.text));
  for (const sender of [0, 1]) {
    const text = "Tin thử " + sender;
    chat.drafts[sender] = text;
    send(chats, chat, sender, "12:00");
    const last = chat.messages.at(-1);
    assert.ok(matches(chat, text));
    assert.ok(preview(last).includes(text));
    last.recalled = true;
    assert.equal(preview(last), "Tin nhắn đã thu hồi");
    assert.ok(!matches(chat, text));
    assert.equal(last.text, text);
    assert.ok(!sampleChats()[0].messages.some(item => item.text === text));
  }
});

test("Vietnamese search matches combining accents in queries and messages", () => {
  const chat = sampleChats().find(chat => chat.name === "Thu Hà");
  assert.ok(matches(chat, "Thu Hà".normalize("NFD")));
  chat.messages.push({ text: "Đà Nẵng".normalize("NFD") });
  assert.ok(matches(chat, "đà nẵng"));
});

test("empty messages do not change history or order", () => {
  const chats = sampleChats();
  const target = chats[1];
  const count = target.messages.length;
  target.drafts[0] = "  \n ";
  assert.equal(send(chats, target, 0, "12:00"), false);
  assert.equal(target.messages.length, count);
  assert.equal(chats[1], target);
});

test("both sides can send independently without changing another chat", () => {
  const chats = sampleChats();
  const [other, target] = chats;
  const before = JSON.stringify(other);
  target.drafts[0] = " Xin chào\nHuy! ";
  target.drafts[1] = "Chào bạn!";
  send(chats, target, 0, "12:00");
  assert.equal(chats[0], target);
  assert.equal(target.messages.at(-1).text, "Xin chào\nHuy!");
  assert.equal(target.messages.at(-1).mine, true);
  assert.equal(target.drafts[0], "");
  send(chats, target, 1, "12:01");
  assert.equal(target.messages.at(-1).text, "Chào bạn!");
  assert.equal(target.messages.at(-1).mine, false);
  assert.equal(JSON.stringify(other), before);
  assert.ok(matches(target, " QUANG "));
  assert.ok(matches(target, "CHÀO BẠN!"));
  assert.ok(!sampleChats().some(chat => matches(chat, "Chào bạn!")));
});
