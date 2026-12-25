#include "chat.hpp"
#include <gtk/gtk.h>
#include <functional>

using Action = std::function<void()>;

static void on(GtkWidget* widget, const char* signal, Action action) {
    g_signal_connect_data(widget, signal, G_CALLBACK(+[](GtkWidget*, gpointer data) {
        // A callback can rebuild the list containing its own button.
        auto run = *static_cast<Action*>(data);
        run();
    }), new Action(std::move(action)), [](gpointer data, GClosure*) {
        delete static_cast<Action*>(data);
    }, GConnectFlags{});
}

static GtkWidget* add(GtkWidget* parent, GtkWidget* child, const char* style, bool expand = false) {
    gtk_style_context_add_class(gtk_widget_get_style_context(child), style);
    gtk_box_pack_start(GTK_BOX(parent), child, expand, TRUE, 0);
    return child;
}

static GtkWidget* box(GtkWidget* parent, const char* style, GtkOrientation axis,
                      int spacing, bool expand = false) {
    return add(parent, gtk_box_new(axis, spacing), style, expand);
}

static GtkWidget* label(GtkWidget* parent, const std::string& text, const char* style) {
    auto widget = add(parent, gtk_label_new(text.c_str()), style);
    gtk_label_set_xalign(GTK_LABEL(widget), 0);
    return widget;
}

static void clear(GtkWidget* container) {
    gtk_container_foreach(GTK_CONTAINER(container), [](GtkWidget* child, gpointer) {
        gtk_widget_destroy(child);
    }, nullptr);
}

struct Window {
    Inbox inbox = samples();
    int sender = 0;
    GtkWidget *contacts, *search, *title, *history, *composer, *role;
    bool scroll = true;

    void list() {
        clear(contacts);
        int count = 0;
        for (auto& chat : inbox.chats) {
            if (!chat.matches(gtk_entry_get_text(GTK_ENTRY(search)))) continue;
            auto button = add(contacts, gtk_button_new(), &chat == inbox.current ? "selected" : "contact");
            auto row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
            gtk_container_add(GTK_CONTAINER(button), row);
            auto avatar = label(row, chat.initials, "avatar");
            gtk_widget_set_valign(avatar, GTK_ALIGN_CENTER);
            auto details = box(row, "details", GTK_ORIENTATION_VERTICAL, 3, true);
            label(details, chat.name, "name");
            auto last = label(details, chat.messages.back().preview(), "sub");
            gtk_label_set_ellipsize(GTK_LABEL(last), PANGO_ELLIPSIZE_END);
            gtk_label_set_max_width_chars(GTK_LABEL(last), 19);
            on(button, "clicked", [this, &chat] {
                inbox.select(chat);
                sender = 0;
                refresh();
            });
            ++count;
        }
        if (!count) label(contacts, "Không tìm thấy hội thoại", "sub");
        gtk_widget_show_all(contacts);
    }

    void messages() {
        clear(history);
        for (auto& message : inbox.current->messages) {
            auto group = box(history, "group", GTK_ORIENTATION_VERTICAL, 2);
            gtk_widget_set_halign(group, message.mine ? GTK_ALIGN_END : GTK_ALIGN_START);
            auto body = label(group, message.display(), message.mine ? "outgoing" : "incoming");
            gtk_label_set_line_wrap(GTK_LABEL(body), TRUE);
            gtk_label_set_line_wrap_mode(GTK_LABEL(body), PANGO_WRAP_WORD_CHAR);
            gtk_label_set_max_width_chars(GTK_LABEL(body), 42);
            gtk_label_set_selectable(GTK_LABEL(body), TRUE);
            auto meta = box(group, "meta", GTK_ORIENTATION_HORIZONTAL, 8);
            gtk_widget_set_halign(meta, message.mine ? GTK_ALIGN_END : GTK_ALIGN_START);
            label(meta, message.time, "sub");
            auto caption = [&message] {
                return message.state == State::visible ? "Thu hồi" :
                       message.state == State::recalled ? "Xem lại" : "Ẩn đi";
            };
            auto action = add(meta, gtk_button_new_with_label(caption()), "action");
            on(action, "clicked", [this, &message, body, action, caption] {
                message.act();
                gtk_label_set_text(GTK_LABEL(body), message.display().c_str());
                gtk_button_set_label(GTK_BUTTON(action), caption());
                list();
            });
        }
        gtk_widget_show_all(history);
    }

    void draft() {
        auto& chat = *inbox.current;
        gtk_button_set_label(GTK_BUTTON(role), sender ? chat.name.c_str() : "Bạn");
        auto text = chat.drafts[sender];
        gtk_entry_set_text(GTK_ENTRY(composer), text.c_str());
        gtk_widget_grab_focus(composer);
        gtk_editable_set_position(GTK_EDITABLE(composer), -1);
    }

    void refresh() {
        gtk_label_set_text(GTK_LABEL(title), inbox.current->name.c_str());
        list();
        scroll = true;
        messages();
        draft();
    }

    void send() {
        g_autoptr(GDateTime) now = g_date_time_new_now_local();
        g_autofree char* time = g_date_time_format(now, "%H:%M");
        if (!inbox.send(sender, time)) return;
        gtk_entry_set_text(GTK_ENTRY(search), "");
        refresh();
    }

    void open() {
        auto window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
        gtk_window_set_title(GTK_WINDOW(window), "Olaz · Ngoại tuyến");
        gtk_window_set_default_size(GTK_WINDOW(window), 940, 690);
        on(window, "destroy", [] { gtk_main_quit(); });
        auto root = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
        gtk_container_add(GTK_CONTAINER(window), root);
        auto side = box(root, "side", GTK_ORIENTATION_VERTICAL, 14);
        gtk_widget_set_size_request(side, 264, -1);
        label(side, "Olaz", "brand");
        search = add(side, gtk_search_entry_new(), "search");
        gtk_entry_set_placeholder_text(GTK_ENTRY(search), "Tìm tên hoặc tin nhắn");
        on(search, "changed", [this] { list(); });
        contacts = box(side, "contacts", GTK_ORIENTATION_VERTICAL, 5, true);
        label(side, "Ngoại tuyến  •  Dữ liệu mẫu", "sub");

        auto pane = box(root, "pane", GTK_ORIENTATION_VERTICAL, 0, true);
        auto header = box(pane, "bar", GTK_ORIENTATION_VERTICAL, 4);
        title = label(header, "", "title");
        label(header, "Tin nhắn chỉ lưu trong bộ nhớ đến khi đóng ứng dụng.", "sub");
        auto view = add(pane, gtk_scrolled_window_new(nullptr, nullptr), "view", true);
        gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(view), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
        history = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
        gtk_container_set_border_width(GTK_CONTAINER(history), 20);
        gtk_container_add(GTK_CONTAINER(view), history);
        g_signal_connect(history, "size-allocate", G_CALLBACK(+[](GtkWidget*, GtkAllocation*, gpointer data) {
            auto self = static_cast<Window*>(data);
            if (!self->scroll) return;
            auto viewport = GTK_SCROLLABLE(gtk_widget_get_parent(self->history));
            auto adjustment = gtk_scrollable_get_vadjustment(viewport);
            gtk_adjustment_set_value(adjustment, gtk_adjustment_get_upper(adjustment));
            self->scroll = false;
        }), this);

        auto footer = box(pane, "bar", GTK_ORIENTATION_VERTICAL, 7);
        label(footer, "Bấm tên người gửi để đổi vai", "sub");
        auto row = box(footer, "row", GTK_ORIENTATION_HORIZONTAL, 8);
        role = add(row, gtk_button_new(), "role");
        on(role, "clicked", [this] { sender = 1 - sender; draft(); });
        composer = add(row, gtk_entry_new(), "entry", true);
        gtk_entry_set_placeholder_text(GTK_ENTRY(composer), "Nhập tin nhắn…");
        on(composer, "changed", [this] {
            inbox.current->drafts[sender] = gtk_entry_get_text(GTK_ENTRY(composer));
        });
        on(composer, "activate", [this] { send(); });
        auto submit = add(row, gtk_button_new_with_label("Gửi"), "send");
        on(submit, "clicked", [this] { send(); });
        refresh();
        gtk_widget_show_all(window);
    }
};

int main(int argc, char** argv) {
    gtk_init(&argc, &argv);
    g_autoptr(GtkCssProvider) css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css, R"(
        * { font-family: sans-serif; font-size: 14px; color: #172b43; }
        .side, .bar { padding: 16px; background: white; }
        .side { border-right: 1px solid #dae2ed; }
        .pane { background: #f0f4fa; }
        .brand { font-size: 26px; color: #2056c7; font-weight: bold; }
        .title { font-size: 19px; font-weight: bold; }
        .name { font-weight: bold; }
        .sub { color: #54657c; font-size: 12px; }
        button, entry { background: white; border: 1px solid #ccd8ea; border-radius: 10px;
                        box-shadow: none; text-shadow: none; padding: 7px 12px; }
        entry:focus { border-color: #2963dc; }
        button.contact, button.selected { border: none; padding: 12px 8px; }
        button.selected, button:hover, .outgoing { background: #dceaff; }
        .avatar { background: #275ac1; color: white; border-radius: 20px; padding: 10px; }
        .incoming { background: white; }
        .outgoing, .incoming { padding: 11px 15px; border-radius: 15px; }
        button.action { padding: 1px 5px; min-height: 18px; border: none; background: transparent; }
        .action label { font-size: 12px; color: #2056b2; }
        .action:hover label { text-decoration: underline; }
        button.send { background: #235bd2; border: none; padding: 8px 24px; }
        .send label { color: white; font-weight: bold; }
        button.send:hover { background: #1847aa; }
    )", -1, nullptr);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css),
                                               GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    Window app;
    app.open();
    gtk_main();
}
