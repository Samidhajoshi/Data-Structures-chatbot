#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "userauth.h"
#include "loadkb.h"
#include "hashing.h"
#include "autocomplete.h"
#include "memory_recall.h"
#include "searching.h"
#include "suggestions.h"
#include "unanswerd_query.h"
#include "history_retreival.h"
#include "study_path.h"
#include "adminmanagement.h"
#include "compiler.h"

#define MAX_SUGGESTIONS 10

typedef struct {
    GtkWidget *window;
    GtkWidget *chat_view;
    GtkWidget *input_entry;
    GtkWidget *send_button;
    GtkWidget *mode_stack;
    GtkWidget *notebook;
    GtkWidget *autocomplete_listbox;
    GtkWidget *autocomplete_window;
    GtkTextBuffer *chat_buffer;
    GtkTextBuffer *compiler_code_buffer;
    GtkTextBuffer *compiler_output_buffer;

    KnowledgeBase *kb;
    HashTable ht;
    TrieNode *trie_root;
    
    gboolean is_admin_mode;
    gboolean autocomplete_visible;
} ChatbotApp;

ChatbotApp app;

// Forward declarations
void on_back_button_clicked(GtkWidget *widget, gpointer data);
void show_autocomplete_suggestions(const char *text);
void hide_autocomplete();
void on_refresh_history_tab(GtkWidget *button, gpointer data); 


gboolean on_entry_key_press(GtkWidget *widget, GdkEventKey *event, gpointer data) {
    if (!app.autocomplete_visible) {
        return FALSE;
    }
    
    // Handle Down arrow - move to first suggestion
    if (event->keyval == GDK_KEY_Down) {
        GtkListBoxRow *row = gtk_list_box_get_row_at_index(GTK_LIST_BOX(app.autocomplete_listbox), 0);
        if (row) {
            gtk_list_box_select_row(GTK_LIST_BOX(app.autocomplete_listbox), row);
            gtk_widget_grab_focus(GTK_WIDGET(app.autocomplete_listbox));
        }
        return TRUE;
    }
    
    // Handle Escape - hide autocomplete
    if (event->keyval == GDK_KEY_Escape) {
        hide_autocomplete();
        return TRUE;
    }
    
    return FALSE;
}
// Append message to chat
void append_to_chat(const char *sender, const char *message) {
    GtkTextIter end_iter;
    char formatted[8192];
    gtk_text_buffer_get_end_iter(app.chat_buffer, &end_iter);

    snprintf(formatted, sizeof(formatted), "%s: %s\n\n", sender, message);
    gtk_text_buffer_insert(app.chat_buffer, &end_iter, formatted, -1);

    // Scroll to bottom
    gtk_text_buffer_get_end_iter(app.chat_buffer, &end_iter);
    GtkTextMark *end_mark = gtk_text_buffer_create_mark(app.chat_buffer, NULL, &end_iter, FALSE);
    gtk_text_view_scroll_mark_onscreen(GTK_TEXT_VIEW(app.chat_view), end_mark);
    gtk_text_buffer_delete_mark(app.chat_buffer, end_mark);
}

// Autocomplete selection callback
void on_autocomplete_row_activated(GtkListBox *box, GtkListBoxRow *row, gpointer data) {
    if (!row) return;
    
    GtkWidget *label = gtk_bin_get_child(GTK_BIN(row));
    const char *text = gtk_label_get_text(GTK_LABEL(label));
    
    gtk_entry_set_text(GTK_ENTRY(app.input_entry), text);
    gtk_editable_set_position(GTK_EDITABLE(app.input_entry), -1);
    hide_autocomplete();
}

void hide_autocomplete() {
    if (app.autocomplete_window && app.autocomplete_visible) {
        gtk_widget_hide(app.autocomplete_window);
        app.autocomplete_visible = FALSE;
    }
}

void show_autocomplete_suggestions(const char *text) {
    printf("DEBUG: show_autocomplete_suggestions called with text: '%s'\n", text);
    printf("DEBUG: text length: %zu\n", strlen(text));
    
    if (strlen(text) < 2) {
        printf("DEBUG: Text too short, hiding autocomplete\n");
        hide_autocomplete();
        return;
    }

    printf("DEBUG: Calling autocomplete function...\n");
    char suggestions[MAX_SUGGESTIONS][MAX_WORD_LEN];
    int count = autocomplete(app.trie_root, (char *)text, suggestions);
    printf("DEBUG: Got %d suggestions\n", count);
    
    if (count == 0) {
        printf("DEBUG: No suggestions found, hiding autocomplete\n");
        hide_autocomplete();
        return;
    }

    printf("DEBUG: Suggestions found:\n");
    for (int i = 0; i < count; i++) {
        printf("  %d: %s\n", i + 1, suggestions[i]);
    }

    // Clear existing items
    GList *children = gtk_container_get_children(GTK_CONTAINER(app.autocomplete_listbox));
    for (GList *iter = children; iter != NULL; iter = g_list_next(iter)) {
        gtk_widget_destroy(GTK_WIDGET(iter->data));
    }
    g_list_free(children);

    // Add suggestions
    for (int i = 0; i < count; i++) {
        GtkWidget *label = gtk_label_new(suggestions[i]);
        gtk_label_set_xalign(GTK_LABEL(label), 0.0);
        gtk_widget_set_margin_start(label, 5);
        gtk_widget_set_margin_end(label, 5);
        gtk_widget_set_margin_top(label, 3);
        gtk_widget_set_margin_bottom(label, 3);
        gtk_list_box_insert(GTK_LIST_BOX(app.autocomplete_listbox), label, -1);
    }

    gtk_widget_show_all(app.autocomplete_listbox);
    printf("DEBUG: Listbox shown\n");
    
    // Position window below entry
    gint x, y, entry_width, entry_height;
    GdkWindow *window = gtk_widget_get_window(app.input_entry);
    
    if (!window) {
        printf("DEBUG: ERROR - Could not get GdkWindow from input_entry!\n");
        return;
    }
    
    printf("DEBUG: Got GdkWindow, positioning...\n");
    gdk_window_get_origin(window, &x, &y);
    entry_width = gtk_widget_get_allocated_width(app.input_entry);
    entry_height = gtk_widget_get_allocated_height(app.input_entry);
    
    printf("DEBUG: Position: x=%d, y=%d, width=%d, height=%d\n", x, y, entry_width, entry_height);
    
    gtk_window_move(GTK_WINDOW(app.autocomplete_window), x, y + entry_height);
    gtk_widget_set_size_request(app.autocomplete_window, entry_width, -1);
    
    if (!app.autocomplete_visible) {
        printf("DEBUG: Showing autocomplete window\n");
        gtk_widget_show(app.autocomplete_window);
        app.autocomplete_visible = TRUE;
    } else {
        printf("DEBUG: Autocomplete already visible\n");
    }
}

// Entry changed callback for autocomplete
void on_entry_changed(GtkEditable *editable, gpointer data) {
    const char *text = gtk_entry_get_text(GTK_ENTRY(editable));
    printf("DEBUG: on_entry_changed called, text: '%s'\n", text);
    show_autocomplete_suggestions(text);
}

gboolean on_entry_focus_out(GtkWidget *widget, GdkEvent *event, gpointer data) {
    // Delay hiding to allow clicking on suggestions
    g_timeout_add(300, (GSourceFunc)hide_autocomplete, NULL);
    return FALSE;
}

// Compiler compile button callback
void on_compile_button_clicked(GtkWidget *widget, gpointer data) {
    GtkTextIter start, end;
    gtk_text_buffer_get_bounds(app.compiler_code_buffer, &start, &end);
    char *code = gtk_text_buffer_get_text(app.compiler_code_buffer, &start, &end, FALSE);
    
    // Save code to file
    FILE *fp = fopen("temp_code.c", "w");
    if (fp) {
        fprintf(fp, "%s", code);
        fclose(fp);

#ifdef _WIN32
        system("gcc temp_code.c -o temp_program.exe 2> compile_error.txt");
#else
        system("gcc temp_code.c -o temp_program 2> compile_error.txt");
#endif

        // Check for compilation errors
        fp = fopen("compile_error.txt", "r");
        char output[4096] = "";
        if (fp) {
            char line[256];
            while (fgets(line, sizeof(line), fp)) {
                strcat(output, line);
            }
            fclose(fp);
        }

        if (strlen(output) > 0) {
            char msg[4096] = "Compilation Errors:\n";
            strcat(msg, output);
            gtk_text_buffer_set_text(app.compiler_output_buffer, msg, -1);
        } else {
#ifdef _WIN32
            fp = popen(".\\temp_program.exe", "r");
#else
            fp = popen("./temp_program", "r");
#endif
            if (fp) {
                output[0] = '\0';
                char line[256];
                while (fgets(line, sizeof(line), fp)) {
                    strcat(output, line);
                }
                pclose(fp);
                gtk_text_buffer_set_text(app.compiler_output_buffer, output, -1);
            }
        }
    }
    g_free(code);
}
// Study path view
char* get_study_path_output(const char *topic) {
    freopen("study_output.txt", "w", stdout);
    showPrerequisites("topics.txt", topic);
    fflush(stdout);
    freopen("/dev/tty", "w", stdout);

    FILE *fp = fopen("study_output.txt", "r");
    static char output[4096];
    output[0] = '\0';
    if (fp) {
        char line[256];
        while (fgets(line, sizeof(line), fp)) {
            strcat(output, line);
        }
        fclose(fp);
    }
    return output;
}

// Recent memory output
char* get_recent_memory_output() {
    freopen("recent_output.txt", "w", stdout);
    print_recent_memory(5);
    fflush(stdout);
    freopen("/dev/tty", "w", stdout);

    FILE *fp = fopen("recent_output.txt", "r");
    static char output[2048];
    output[0] = '\0';
    if (fp) {
        char line[256];
        while (fgets(line, sizeof(line), fp)) {
            strcat(output, line);
        }
        fclose(fp);
    }
    return output;
}
char* get_related_topics_output(int topic_index) {
    freopen("topics_output.txt", "w", stdout);
    show_related_topics(topic_index);
    fflush(stdout);
    freopen("/dev/tty", "w", stdout);

    FILE *fp = fopen("topics_output.txt", "r");
    static char output[1024];
    output[0] = '\0';
    if (fp) {
        char line[256];
        while (fgets(line, sizeof(line), fp)) {
            strcat(output, line);
        }
        fclose(fp);
    }
    return output;
}
// Handle Send button

void on_send_button_clicked(GtkWidget *widget, gpointer data) {
    GtkWidget *entry = (GtkWidget *)data;
    const char *input_text = gtk_entry_get_text(GTK_ENTRY(entry));
    
    if (strlen(input_text) == 0) return;
    
    hide_autocomplete();
    
    char input[256];
    strncpy(input, input_text, sizeof(input) - 1);
    input[sizeof(input) - 1] = '\0';

    append_to_chat("You", input);
    gtk_entry_set_text(GTK_ENTRY(entry), "");

    if (strcmp(input, "exit") == 0) {
        append_to_chat("Bot", "Goodbye!");
        g_timeout_add(1000, (GSourceFunc)gtk_main_quit, NULL);
        return;
    }

    // Check if topic was asked before
    if (has_been_asked(input)) {
        append_to_chat("Bot", "I see you're revisiting this topic! Great way to reinforce your learning. Here's the answer again:");
    }

    // Search knowledge base
    KnowledgeEntry *result = search_knowledge_base(&app.ht, app.kb, input);
    
    if (result) {
        append_to_chat("Bot", result->answer);
        if (strlen(result->code) > 0) {
            char code_msg[3500] = "Code Example:\n";
            strcat(code_msg, result->code);
            append_to_chat("Bot", code_msg);
        }
        // Add to memory AFTER successfully answering
        add_to_memory(input);
        saveHistory(input, result->answer);
    } else {
        char suggestions[MAX_SUGGESTIONS][MAX_WORD_LEN];
        int count = autocomplete(app.trie_root, input, suggestions);
        if (count > 0) {
            char suggest_msg[1024] = "Did you mean:\n";
            for (int i = 0; i < count; i++) {
                char line[128];
                snprintf(line, sizeof(line), "  %d. %s\n", i + 1, suggestions[i]);
                strcat(suggest_msg, line);
            }
            append_to_chat("Bot", suggest_msg);
        }
        
        append_to_chat("Bot", "Sorry, I don't know that yet.");
        storeUnansweredQuery(input);
    }
    
    int topic_index = find_topic_from_query(input);
    if (topic_index != -1) {
        char *topics_output = get_related_topics_output(topic_index);
        if (strlen(topics_output) > 0) {
            append_to_chat("Bot", topics_output);
        }
    } else {
        append_to_chat("Bot", "Try asking about: arrays, stack, queue, tree, graph, etc.");
    }
}

// Create chat tab content
GtkWidget* create_chat_tab() {
    GtkWidget *chat_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_top(chat_box, 10);
    gtk_widget_set_margin_bottom(chat_box, 10);
    gtk_widget_set_margin_start(chat_box, 10);
    gtk_widget_set_margin_end(chat_box, 10);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_vexpand(scroll, TRUE);
    
    app.chat_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(app.chat_view), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(app.chat_view), GTK_WRAP_WORD);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(app.chat_view), 10);
    gtk_text_view_set_right_margin(GTK_TEXT_VIEW(app.chat_view), 10);
    app.chat_buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app.chat_view));
    gtk_container_add(GTK_CONTAINER(scroll), app.chat_view);
    gtk_box_pack_start(GTK_BOX(chat_box), scroll, TRUE, TRUE, 0);

    GtkWidget *input_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    app.input_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app.input_entry), "Type your question here...");
    
    // IMPORTANT: Add all three signal connections here:
    g_signal_connect(app.input_entry, "changed", G_CALLBACK(on_entry_changed), NULL);
    g_signal_connect(app.input_entry, "key-press-event", G_CALLBACK(on_entry_key_press), NULL);
    g_signal_connect(app.input_entry, "focus-out-event", G_CALLBACK(on_entry_focus_out), NULL);
    
    gtk_box_pack_start(GTK_BOX(input_box), app.input_entry, TRUE, TRUE, 0);

    app.send_button = gtk_button_new_with_label("Send");
    g_signal_connect(app.send_button, "clicked", G_CALLBACK(on_send_button_clicked), app.input_entry);
    g_signal_connect(app.input_entry, "activate", G_CALLBACK(on_send_button_clicked), app.input_entry);
    gtk_box_pack_start(GTK_BOX(input_box), app.send_button, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(chat_box), input_box, FALSE, FALSE, 0);

    return chat_box;
}

void on_refresh_recent_tab(GtkWidget *button, gpointer data) {
    GtkTextView *text_view = GTK_TEXT_VIEW(data);
    char *recent_output = get_recent_memory_output();
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(text_view);
    gtk_text_buffer_set_text(buffer, recent_output, -1);
}
// Create Recent tab content
GtkWidget* create_recent_tab() {
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_top(vbox, 10);
    gtk_widget_set_margin_bottom(vbox, 10);
    gtk_widget_set_margin_start(vbox, 10);
    gtk_widget_set_margin_end(vbox, 10);

    GtkWidget *label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(label), "<b>Recent Topics</b>");
    gtk_box_pack_start(GTK_BOX(vbox), label, FALSE, FALSE, 0);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_vexpand(scroll, TRUE);
    GtkWidget *text_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(text_view), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(text_view), GTK_WRAP_WORD);
    gtk_container_add(GTK_CONTAINER(scroll), text_view);
    gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 0);

    GtkWidget *refresh_btn = gtk_button_new_with_label("Refresh");
    gtk_box_pack_start(GTK_BOX(vbox), refresh_btn, FALSE, FALSE, 0);

    // Load recent topics
    char *recent_output = get_recent_memory_output();
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));
    gtk_text_buffer_set_text(buffer, recent_output, -1);

   // g_signal_connect_swapped(refresh_btn, "clicked", G_CALLBACK(gtk_widget_queue_draw), vbox);
   g_signal_connect(refresh_btn, "clicked", G_CALLBACK(on_refresh_recent_tab), text_view);

    return vbox;
}

// Create Compiler tab content
GtkWidget* create_compiler_tab() {
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_top(vbox, 10);
    gtk_widget_set_margin_bottom(vbox, 10);
    gtk_widget_set_margin_start(vbox, 10);
    gtk_widget_set_margin_end(vbox, 10);

    GtkWidget *label = gtk_label_new("Enter your C code:");
    gtk_box_pack_start(GTK_BOX(vbox), label, FALSE, FALSE, 0);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_vexpand(scroll, TRUE);
    GtkWidget *code_view = gtk_text_view_new();
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(code_view), TRUE);
    app.compiler_code_buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(code_view));
    gtk_container_add(GTK_CONTAINER(scroll), code_view);
    gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 0);

    GtkWidget *output_label = gtk_label_new("Program Output:");
    gtk_box_pack_start(GTK_BOX(vbox), output_label, FALSE, FALSE, 0);

    GtkWidget *output_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_size_request(output_scroll, -1, 150);
    GtkWidget *output_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(output_view), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(output_view), TRUE);
    app.compiler_output_buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(output_view));
    gtk_container_add(GTK_CONTAINER(output_scroll), output_view);
    gtk_box_pack_start(GTK_BOX(vbox), output_scroll, FALSE, TRUE, 0);

    GtkWidget *compile_btn = gtk_button_new_with_label("Compile & Run");
    g_signal_connect(compile_btn, "clicked", G_CALLBACK(on_compile_button_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(vbox), compile_btn, FALSE, FALSE, 0);

    return vbox;
}

// Study path show callback
void on_show_study_path_clicked(GtkWidget *widget, gpointer data) {
    GtkWidget *entry = GTK_WIDGET(g_object_get_data(G_OBJECT(widget), "entry"));
    GtkWidget *text_view = GTK_WIDGET(g_object_get_data(G_OBJECT(widget), "textview"));
    
    const char *topic = gtk_entry_get_text(GTK_ENTRY(entry));
    if (strlen(topic) == 0) return;

    char *output = get_study_path_output(topic);
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));
    gtk_text_buffer_set_text(buffer, output, -1);
}

// Create Study Path tab content
GtkWidget* create_study_path_tab() {
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_top(vbox, 10);
    gtk_widget_set_margin_bottom(vbox, 10);
    gtk_widget_set_margin_start(vbox, 10);
    gtk_widget_set_margin_end(vbox, 10);

    GtkWidget *label = gtk_label_new("Enter Topic Name:");
    gtk_box_pack_start(GTK_BOX(vbox), label, FALSE, FALSE, 0);

    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    GtkWidget *topic_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(topic_entry), "e.g., Binary Search Tree");
    gtk_box_pack_start(GTK_BOX(hbox), topic_entry, TRUE, TRUE, 0);

    GtkWidget *show_btn = gtk_button_new_with_label("Show Prerequisites");
    gtk_box_pack_start(GTK_BOX(hbox), show_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), hbox, FALSE, FALSE, 0);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_vexpand(scroll, TRUE);
    GtkWidget *text_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(text_view), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(text_view), GTK_WRAP_WORD);
    gtk_container_add(GTK_CONTAINER(scroll), text_view);
    gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 0);

    g_object_set_data(G_OBJECT(show_btn), "entry", topic_entry);
    g_object_set_data(G_OBJECT(show_btn), "textview", text_view);
    g_signal_connect(show_btn, "clicked", G_CALLBACK(on_show_study_path_clicked), NULL);

    return vbox;
}
// Get history output
char* get_history_output() {
    FILE *fp = fopen("history.txt", "r");
    if (!fp) {
        static char empty_msg[] = "No chat history found.";
        return empty_msg;
    }
    
    // Get file size
    fseek(fp, 0, SEEK_END);
    long file_size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    
    if (file_size == 0) {
        fclose(fp);
        static char empty_msg[] = "No chat history found.";
        return empty_msg;
    }
    
    // Allocate buffer dynamically
    static char *content = NULL;
    if (content) {
        free(content);
    }
    content = malloc(file_size + 1);
    if (!content) {
        fclose(fp);
        static char error_msg[] = "Error: Memory allocation failed";
        return error_msg;
    }
    
    // Read entire file
    size_t bytes_read = fread(content, 1, file_size, fp);
    content[bytes_read] = '\0';
    fclose(fp);
    
    return content;
}

// Refresh history tab callback
void on_refresh_history_tab(GtkWidget *button, gpointer data) {
    GtkTextView *text_view = GTK_TEXT_VIEW(data);
    char *history_output = get_history_output();
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(text_view);
    gtk_text_buffer_set_text(buffer, history_output, -1);
}

// Create History tab content
GtkWidget* create_history_tab() {
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_top(vbox, 10);
    gtk_widget_set_margin_bottom(vbox, 10);
    gtk_widget_set_margin_start(vbox, 10);
    gtk_widget_set_margin_end(vbox, 10);

    GtkWidget *label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(label), "<b>Chat History</b>");
    gtk_box_pack_start(GTK_BOX(vbox), label, FALSE, FALSE, 0);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_vexpand(scroll, TRUE);
    GtkWidget *text_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(text_view), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(text_view), GTK_WRAP_WORD);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(text_view), 10);
    gtk_text_view_set_right_margin(GTK_TEXT_VIEW(text_view), 10);
    gtk_container_add(GTK_CONTAINER(scroll), text_view);
    gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 0);

    // Button box for refresh and clear
    GtkWidget *button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    
    GtkWidget *refresh_btn = gtk_button_new_with_label("Refresh History");
    g_signal_connect(refresh_btn, "clicked", G_CALLBACK(on_refresh_history_tab), text_view);
    gtk_box_pack_start(GTK_BOX(button_box), refresh_btn, TRUE, TRUE, 0);
    
    gtk_box_pack_start(GTK_BOX(vbox), button_box, FALSE, FALSE, 0);

    // Load history initially
    char *history_output = get_history_output();
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));
    gtk_text_buffer_set_text(buffer, history_output, -1);

    return vbox;
}
void on_admin_add_qa_clicked(GtkWidget *widget, gpointer data) {
    GtkWidget **entries = (GtkWidget **)data;
    
    const char *question = gtk_entry_get_text(GTK_ENTRY(entries[0]));
    const char *answer = gtk_entry_get_text(GTK_ENTRY(entries[1]));
    const char *keywords = gtk_entry_get_text(GTK_ENTRY(entries[2]));
    
    GtkTextBuffer *code_buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(entries[3]));
    GtkTextIter start, end;
    gtk_text_buffer_get_bounds(code_buffer, &start, &end);
    char *code = gtk_text_buffer_get_text(code_buffer, &start, &end, FALSE);
    
    if (strlen(question) == 0 || strlen(answer) == 0) {
        GtkWidget *dialog = gtk_message_dialog_new(GTK_WINDOW(app.window),
                                                   GTK_DIALOG_MODAL,
                                                   GTK_MESSAGE_WARNING,
                                                   GTK_BUTTONS_OK,
                                                   "Question and Answer are required!");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        g_free(code);
        return;
    }
    
    FILE *fp = fopen("knowledge_base.txt", "a");
    if (fp) {
        fprintf(fp, "Q: %s\n", question);
        fprintf(fp, "A: %s\n", answer);
        
        // Only add CODE field if there's actual code
        if (strlen(code) > 0) {
            fprintf(fp, "CODE: %s\n", code);
        }
        fprintf(fp, "K: %s\n", keywords);
        
        fprintf(fp, "---\n");  // Separator between entries
        fclose(fp);
        
        GtkWidget *dialog = gtk_message_dialog_new(GTK_WINDOW(app.window),
                                                   GTK_DIALOG_MODAL,
                                                   GTK_MESSAGE_INFO,
                                                   GTK_BUTTONS_OK,
                                                   "Q/A added successfully!");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        
        // Clear fields
        gtk_entry_set_text(GTK_ENTRY(entries[0]), "");
        gtk_entry_set_text(GTK_ENTRY(entries[1]), "");
        gtk_entry_set_text(GTK_ENTRY(entries[2]), "");
        gtk_text_buffer_set_text(code_buffer, "", -1);
    }
    
    g_free(code);
}

void on_admin_view_qa_clicked(GtkWidget *widget, gpointer data) {
    GtkWidget *text_view = GTK_WIDGET(data);
    
    FILE *fp = fopen("knowledge_base.txt", "r");
    if (!fp) {
        GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));
        gtk_text_buffer_set_text(buffer, "Error: Could not open knowledge_base.txt", -1);
        return;
    }
    
    // Get file size
    fseek(fp, 0, SEEK_END);
    long file_size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    
    // Allocate buffer dynamically
    char *content = g_malloc(file_size + 1);
    if (!content) {
        fclose(fp);
        GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));
        gtk_text_buffer_set_text(buffer, "Error: Memory allocation failed", -1);
        return;
    }
    
    // Read entire file
    size_t bytes_read = fread(content, 1, file_size, fp);
    content[bytes_read] = '\0';
    fclose(fp);
    
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));
    gtk_text_buffer_set_text(buffer, content, -1);
    
    g_free(content);  // Free allocated memory
}

// Admin: View Unanswered Queries callback
void on_admin_view_unanswered_clicked(GtkWidget *widget, gpointer data) {
    GtkWidget *text_view = GTK_WIDGET(data);
    
    FILE *fp = fopen("unanswered_queries.txt", "r");
    if (!fp) {
        GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));
        gtk_text_buffer_set_text(buffer, "No unanswered queries found.", -1);
        return;
    }
    
    // Get file size
    fseek(fp, 0, SEEK_END);
    long file_size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    
    if (file_size == 0) {
        fclose(fp);
        GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));
        gtk_text_buffer_set_text(buffer, "No unanswered queries found.", -1);
        return;
    }
    
    // Allocate buffer dynamically
    char *content = g_malloc(file_size + 1);
    if (!content) {
        fclose(fp);
        GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));
        gtk_text_buffer_set_text(buffer, "Error: Memory allocation failed", -1);
        return;
    }
    
    // Read entire file
    size_t bytes_read = fread(content, 1, file_size, fp);
    content[bytes_read] = '\0';
    fclose(fp);
    
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));
    gtk_text_buffer_set_text(buffer, content, -1);
    
    g_free(content);
}

// Create Admin interface with tabs
GtkWidget* create_admin_interface() {
    GtkWidget *admin_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_top(admin_box, 10);
    gtk_widget_set_margin_bottom(admin_box, 10);
    gtk_widget_set_margin_start(admin_box, 10);
    gtk_widget_set_margin_end(admin_box, 10);

    GtkWidget *title_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title_label), "<span font='18' weight='bold'>Admin Panel</span>");
    gtk_box_pack_start(GTK_BOX(admin_box), title_label, FALSE, FALSE, 10);

    GtkWidget *admin_notebook = gtk_notebook_new();
    gtk_notebook_set_tab_pos(GTK_NOTEBOOK(admin_notebook), GTK_POS_TOP);

    // Tab 1: Add Q/A
    GtkWidget *add_qa_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_top(add_qa_box, 10);
    gtk_widget_set_margin_bottom(add_qa_box, 10);
    gtk_widget_set_margin_start(add_qa_box, 10);
    gtk_widget_set_margin_end(add_qa_box, 10);
    
    GtkWidget *q_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(q_entry), "Question");
    gtk_box_pack_start(GTK_BOX(add_qa_box), q_entry, FALSE, FALSE, 0);
    
    GtkWidget *a_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(a_entry), "Answer");
    gtk_box_pack_start(GTK_BOX(add_qa_box), a_entry, FALSE, FALSE, 0);
    
    GtkWidget *k_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(k_entry), "Keywords (comma separated)");
    gtk_box_pack_start(GTK_BOX(add_qa_box), k_entry, FALSE, FALSE, 0);
    
    GtkWidget *code_label = gtk_label_new("Code Snippet (optional):");
    gtk_box_pack_start(GTK_BOX(add_qa_box), code_label, FALSE, FALSE, 0);
    
    GtkWidget *code_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_size_request(code_scroll, -1, 150);
    GtkWidget *code_view = gtk_text_view_new();
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(code_view), TRUE);
    gtk_container_add(GTK_CONTAINER(code_scroll), code_view);
    gtk_box_pack_start(GTK_BOX(add_qa_box), code_scroll, TRUE, TRUE, 0);
    
    GtkWidget **entries = g_malloc(4 * sizeof(GtkWidget *));
    entries[0] = q_entry;
    entries[1] = a_entry;
    entries[2] = k_entry;
    entries[3] = code_view;
    
    GtkWidget *add_btn = gtk_button_new_with_label("Add Q/A");
    g_signal_connect(add_btn, "clicked", G_CALLBACK(on_admin_add_qa_clicked), entries);
    gtk_box_pack_start(GTK_BOX(add_qa_box), add_btn, FALSE, FALSE, 0);
    
    gtk_notebook_append_page(GTK_NOTEBOOK(admin_notebook), add_qa_box, gtk_label_new("Add Q/A"));

    // Tab 2: View Q/A
    GtkWidget *view_qa_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_top(view_qa_box, 10);
    gtk_widget_set_margin_bottom(view_qa_box, 10);
    gtk_widget_set_margin_start(view_qa_box, 10);
    gtk_widget_set_margin_end(view_qa_box, 10);
    
    GtkWidget *view_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_vexpand(view_scroll, TRUE);
    GtkWidget *view_text = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(view_text), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(view_text), TRUE);
    gtk_container_add(GTK_CONTAINER(view_scroll), view_text);
    gtk_box_pack_start(GTK_BOX(view_qa_box), view_scroll, TRUE, TRUE, 0);
    
    GtkWidget *refresh_btn = gtk_button_new_with_label("Refresh Knowledge Base");
    g_signal_connect(refresh_btn, "clicked", G_CALLBACK(on_admin_view_qa_clicked), view_text);
    gtk_box_pack_start(GTK_BOX(view_qa_box), refresh_btn, FALSE, FALSE, 0);
    
    gtk_notebook_append_page(GTK_NOTEBOOK(admin_notebook), view_qa_box, gtk_label_new("View Q/A"));

    // Tab 3: Unanswered Queries
    GtkWidget *unanswered_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_top(unanswered_box, 10);
    gtk_widget_set_margin_bottom(unanswered_box, 10);
    gtk_widget_set_margin_start(unanswered_box, 10);
    gtk_widget_set_margin_end(unanswered_box, 10);
    
    GtkWidget *unans_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_vexpand(unans_scroll, TRUE);
    GtkWidget *unans_text = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(unans_text), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(unans_text), TRUE);
    gtk_container_add(GTK_CONTAINER(unans_scroll), unans_text);
    gtk_box_pack_start(GTK_BOX(unanswered_box), unans_scroll, TRUE, TRUE, 0);
    
    GtkWidget *view_unans_btn = gtk_button_new_with_label("View Unanswered Queries");
    g_signal_connect(view_unans_btn, "clicked", G_CALLBACK(on_admin_view_unanswered_clicked), unans_text);
    gtk_box_pack_start(GTK_BOX(unanswered_box), view_unans_btn, FALSE, FALSE, 0);
    
    gtk_notebook_append_page(GTK_NOTEBOOK(admin_notebook), unanswered_box, gtk_label_new("Unanswered"));

    gtk_box_pack_start(GTK_BOX(admin_box), admin_notebook, TRUE, TRUE, 0);

    return admin_box;
}

// User registration callback
void on_user_register_button_clicked(GtkWidget *widget, gpointer data) {
    GtkWidget **entries = (GtkWidget **)data;
    const char *username = gtk_entry_get_text(GTK_ENTRY(entries[0]));
    const char *password = gtk_entry_get_text(GTK_ENTRY(entries[1]));

    if (strlen(username) == 0 || strlen(password) == 0) {
        GtkWidget *dialog = gtk_message_dialog_new(GTK_WINDOW(app.window),
                                                   GTK_DIALOG_MODAL,
                                                   GTK_MESSAGE_WARNING,
                                                   GTK_BUTTONS_OK,
                                                   "Please enter both username and password!");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }

    if (registeruser_gui(username, password)) {
        GtkWidget *dialog = gtk_message_dialog_new(GTK_WINDOW(app.window),
                                                   GTK_DIALOG_MODAL,
                                                   GTK_MESSAGE_INFO,
                                                   GTK_BUTTONS_OK,
                                                   "Registration successful! You can now log in.");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        
        gtk_entry_set_text(GTK_ENTRY(entries[0]), "");
        gtk_entry_set_text(GTK_ENTRY(entries[1]), "");
    } else {
        GtkWidget *dialog = gtk_message_dialog_new(GTK_WINDOW(app.window),
                                                   GTK_DIALOG_MODAL,
                                                   GTK_MESSAGE_ERROR,
                                                   GTK_BUTTONS_OK,
                                                   "Registration failed!");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
    }
}

// User login callback
void on_user_login_button_clicked(GtkWidget *widget, gpointer data) {
    GtkWidget **entries = (GtkWidget **)data;
    const char *username = gtk_entry_get_text(GTK_ENTRY(entries[0]));
    const char *password = gtk_entry_get_text(GTK_ENTRY(entries[1]));

    if (strlen(username) == 0 || strlen(password) == 0) {
        GtkWidget *dialog = gtk_message_dialog_new(GTK_WINDOW(app.window),
                                                   GTK_DIALOG_MODAL,
                                                   GTK_MESSAGE_WARNING,
                                                   GTK_BUTTONS_OK,
                                                   "Please enter both username and password!");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }

    if (loginuser_gui(username, password)) {
        // Create tabbed interface for user
        GtkWidget *user_container = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
        
        app.notebook = gtk_notebook_new();
        gtk_notebook_set_tab_pos(GTK_NOTEBOOK(app.notebook), GTK_POS_TOP);
        
        // Create tabs
        GtkWidget *chat_tab = create_chat_tab();
        GtkWidget *recent_tab = create_recent_tab();
        GtkWidget *history_tab = create_history_tab();
        GtkWidget *compiler_tab = create_compiler_tab();
        GtkWidget *study_tab = create_study_path_tab();
        
        gtk_notebook_append_page(GTK_NOTEBOOK(app.notebook), chat_tab, gtk_label_new("Chat"));
        gtk_notebook_append_page(GTK_NOTEBOOK(app.notebook), recent_tab, gtk_label_new("Recent Topics"));
         gtk_notebook_append_page(GTK_NOTEBOOK(app.notebook), history_tab, gtk_label_new("History"));
        gtk_notebook_append_page(GTK_NOTEBOOK(app.notebook), compiler_tab, gtk_label_new("Compiler"));
        gtk_notebook_append_page(GTK_NOTEBOOK(app.notebook), study_tab, gtk_label_new("Study Path"));
        
        gtk_box_pack_start(GTK_BOX(user_container), app.notebook, TRUE, TRUE, 0);
        
        gtk_stack_add_named(GTK_STACK(app.mode_stack), user_container, "user_chat");
        gtk_widget_show_all(user_container);
        gtk_stack_set_visible_child_name(GTK_STACK(app.mode_stack), "user_chat");
        
        // Create autocomplete window
app.autocomplete_window = gtk_window_new(GTK_WINDOW_POPUP);
        gtk_window_set_type_hint(GTK_WINDOW(app.autocomplete_window), GDK_WINDOW_TYPE_HINT_COMBO);
        gtk_window_set_resizable(GTK_WINDOW(app.autocomplete_window), FALSE);
        gtk_window_set_decorated(GTK_WINDOW(app.autocomplete_window), FALSE);
        gtk_window_set_skip_taskbar_hint(GTK_WINDOW(app.autocomplete_window), TRUE);
        gtk_window_set_skip_pager_hint(GTK_WINDOW(app.autocomplete_window), TRUE);
        
        GtkWidget *ac_frame = gtk_frame_new(NULL);
        gtk_frame_set_shadow_type(GTK_FRAME(ac_frame), GTK_SHADOW_OUT);
        
        GtkWidget *ac_scroll = gtk_scrolled_window_new(NULL, NULL);
        gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(ac_scroll), 
                                      GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
        gtk_widget_set_size_request(ac_scroll, -1, 150);
        
        app.autocomplete_listbox = gtk_list_box_new();
        gtk_list_box_set_selection_mode(GTK_LIST_BOX(app.autocomplete_listbox), GTK_SELECTION_SINGLE);
        
        g_signal_connect(app.autocomplete_listbox, "row-activated", 
                        G_CALLBACK(on_autocomplete_row_activated), NULL);
        
        gtk_container_add(GTK_CONTAINER(ac_scroll), app.autocomplete_listbox);
        gtk_container_add(GTK_CONTAINER(ac_frame), ac_scroll);
        gtk_container_add(GTK_CONTAINER(app.autocomplete_window), ac_frame);
        
        app.autocomplete_visible = FALSE;
        
        // Add CSS styling for autocomplete
        GtkCssProvider *ac_css = gtk_css_provider_new();
        gtk_css_provider_load_from_data(ac_css,
            "window { border: 1px solid #999; }"
            "list { background-color: white; }"
            "list row { padding: 5px; }"
            "list row:hover { background-color: #e0e0ff; }",
            -1, NULL);
        gtk_style_context_add_provider(gtk_widget_get_style_context(app.autocomplete_window),
                                      GTK_STYLE_PROVIDER(ac_css),
                                      GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);


        
        // Welcome message
        append_to_chat("Bot", "Login successful! Welcome to DS Chatbot!");
        append_to_chat("Bot", "Instructions:\n"
                             "• Chat Tab: Ask questions and get answers\n"
                             "• Recent Topics Tab: View your recent queries\n"
                             "• Compiler Tab: Write and run C code\n"
                             "• Study Path Tab: View prerequisites for topics\n"
                             "• Autocomplete will appear as you type in the chat");
    } else {
        GtkWidget *dialog = gtk_message_dialog_new(GTK_WINDOW(app.window),
                                                   GTK_DIALOG_MODAL,
                                                   GTK_MESSAGE_ERROR,
                                                   GTK_BUTTONS_OK,
                                                   "Invalid username or password!");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
    }
}

// Admin login callback
void on_admin_login_button_clicked(GtkWidget *widget, gpointer data) {
    GtkWidget **entries = (GtkWidget **)data;
    const char *username = gtk_entry_get_text(GTK_ENTRY(entries[0]));
    const char *password = gtk_entry_get_text(GTK_ENTRY(entries[1]));

    if (strlen(username) == 0 || strlen(password) == 0) {
        GtkWidget *dialog = gtk_message_dialog_new(GTK_WINDOW(app.window),
                                                   GTK_DIALOG_MODAL,
                                                   GTK_MESSAGE_WARNING,
                                                   GTK_BUTTONS_OK,
                                                   "Please enter both username and password!");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }

    if (strcmp(username, "admin") == 0 && strcmp(password, "admin123") == 0) {
        GtkWidget *admin_interface = create_admin_interface();
        gtk_stack_add_named(GTK_STACK(app.mode_stack), admin_interface, "admin_panel");
        gtk_widget_show_all(admin_interface);
        gtk_stack_set_visible_child_name(GTK_STACK(app.mode_stack), "admin_panel");
    } else {
        GtkWidget *dialog = gtk_message_dialog_new(GTK_WINDOW(app.window),
                                                   GTK_DIALOG_MODAL,
                                                   GTK_MESSAGE_ERROR,
                                                   GTK_BUTTONS_OK,
                                                   "Invalid admin credentials!");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
    }
}

// Show user login window
void show_user_login_window() {
    GtkWidget *login_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_top(login_box, 50);
    gtk_widget_set_margin_bottom(login_box, 50);
    gtk_widget_set_margin_start(login_box, 50);
    gtk_widget_set_margin_end(login_box, 50);

    GtkWidget *title_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title_label), "<span font='16' weight='bold'>User Login</span>");
    gtk_box_pack_start(GTK_BOX(login_box), title_label, FALSE, FALSE, 10);

    GtkWidget *user_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(user_entry), "Username");
    gtk_box_pack_start(GTK_BOX(login_box), user_entry, FALSE, FALSE, 0);

    GtkWidget *pass_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(pass_entry), "Password");
    gtk_entry_set_visibility(GTK_ENTRY(pass_entry), FALSE);
    gtk_box_pack_start(GTK_BOX(login_box), pass_entry, FALSE, FALSE, 0);

    GtkWidget **entries = g_malloc(2 * sizeof(GtkWidget *));
    entries[0] = user_entry;
    entries[1] = pass_entry;

    GtkWidget *button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    
    GtkWidget *login_btn = gtk_button_new_with_label("Login");
    g_signal_connect(login_btn, "clicked", G_CALLBACK(on_user_login_button_clicked), entries);
    gtk_box_pack_start(GTK_BOX(button_box), login_btn, TRUE, TRUE, 0);

    GtkWidget *register_btn = gtk_button_new_with_label("Register");
    g_signal_connect(register_btn, "clicked", G_CALLBACK(on_user_register_button_clicked), entries);
    gtk_box_pack_start(GTK_BOX(button_box), register_btn, TRUE, TRUE, 0);

    gtk_box_pack_start(GTK_BOX(login_box), button_box, FALSE, FALSE, 5);

    GtkWidget *back_btn = gtk_button_new_with_label("Back");
    g_signal_connect(back_btn, "clicked", G_CALLBACK(on_back_button_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(login_box), back_btn, FALSE, FALSE, 0);

    gtk_stack_add_named(GTK_STACK(app.mode_stack), login_box, "user_login");
}

// Show admin login window
void show_admin_login_window() {
    GtkWidget *login_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_top(login_box, 50);
    gtk_widget_set_margin_bottom(login_box, 50);
    gtk_widget_set_margin_start(login_box, 50);
    gtk_widget_set_margin_end(login_box, 50);

    GtkWidget *title_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title_label), "<span font='16' weight='bold'>Admin Login</span>");
    gtk_box_pack_start(GTK_BOX(login_box), title_label, FALSE, FALSE, 10);

    GtkWidget *info_label = gtk_label_new("Default credentials: admin / admin123");
    gtk_box_pack_start(GTK_BOX(login_box), info_label, FALSE, FALSE, 5);

    GtkWidget *user_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(user_entry), "Admin Username");
    gtk_box_pack_start(GTK_BOX(login_box), user_entry, FALSE, FALSE, 0);

    GtkWidget *pass_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(pass_entry), "Admin Password");
    gtk_entry_set_visibility(GTK_ENTRY(pass_entry), FALSE);
    gtk_box_pack_start(GTK_BOX(login_box), pass_entry, FALSE, FALSE, 0);

    GtkWidget **entries = g_malloc(2 * sizeof(GtkWidget *));
    entries[0] = user_entry;
    entries[1] = pass_entry;

    GtkWidget *login_btn = gtk_button_new_with_label("Login");
    g_signal_connect(login_btn, "clicked", G_CALLBACK(on_admin_login_button_clicked), entries);
    gtk_box_pack_start(GTK_BOX(login_box), login_btn, FALSE, FALSE, 0);

    GtkWidget *back_btn = gtk_button_new_with_label("Back");
    g_signal_connect(back_btn, "clicked", G_CALLBACK(on_back_button_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(login_box), back_btn, FALSE, FALSE, 0);

    gtk_stack_add_named(GTK_STACK(app.mode_stack), login_box, "admin_login");
}

// Callback for back button
void on_back_button_clicked(GtkWidget *widget, gpointer data) {
    hide_autocomplete();
    gtk_stack_set_visible_child_name(GTK_STACK(app.mode_stack), "mode_selection");
}

// Callback for User Mode button
void on_user_mode_clicked(GtkWidget *widget, gpointer data) {
    app.is_admin_mode = FALSE;
    gtk_stack_set_visible_child_name(GTK_STACK(app.mode_stack), "user_login");
}

// Callback for Admin Mode button
void on_admin_mode_clicked(GtkWidget *widget, gpointer data) {
    app.is_admin_mode = TRUE;
    gtk_stack_set_visible_child_name(GTK_STACK(app.mode_stack), "admin_login");
}

// Show mode selection window
void show_mode_selection_window() {
    GtkWidget *mode_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20);
    gtk_widget_set_valign(mode_box, GTK_ALIGN_CENTER);
    gtk_widget_set_halign(mode_box, GTK_ALIGN_CENTER);
    gtk_widget_set_margin_top(mode_box, 100);
    gtk_widget_set_margin_bottom(mode_box, 100);
    gtk_widget_set_margin_start(mode_box, 100);
    gtk_widget_set_margin_end(mode_box, 100);

    GtkWidget *title_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title_label), 
                        "<span font='24' weight='bold'>DS Chatbot</span>");
    gtk_box_pack_start(GTK_BOX(mode_box), title_label, FALSE, FALSE, 10);

    GtkWidget *subtitle_label = gtk_label_new("Select Mode:");
    gtk_box_pack_start(GTK_BOX(mode_box), subtitle_label, FALSE, FALSE, 5);

    GtkWidget *user_btn = gtk_button_new_with_label("User Mode");
    gtk_widget_set_size_request(user_btn, 200, 50);
    g_signal_connect(user_btn, "clicked", G_CALLBACK(on_user_mode_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(mode_box), user_btn, FALSE, FALSE, 10);

    GtkWidget *admin_btn = gtk_button_new_with_label("Admin Mode");
    gtk_widget_set_size_request(admin_btn, 200, 50);
    g_signal_connect(admin_btn, "clicked", G_CALLBACK(on_admin_mode_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(mode_box), admin_btn, FALSE, FALSE, 10);

    gtk_stack_add_named(GTK_STACK(app.mode_stack), mode_box, "mode_selection");
    gtk_stack_set_visible_child_name(GTK_STACK(app.mode_stack), "mode_selection");
}

// Create main window
void create_main_window(GtkApplication *gtkapp, gpointer user_data) {
    app.window = gtk_application_window_new(gtkapp);
    gtk_window_set_title(GTK_WINDOW(app.window), "DS Chatbot");
    gtk_window_set_default_size(GTK_WINDOW(app.window), 800, 600);

    app.mode_stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(app.mode_stack), GTK_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT);
    gtk_container_add(GTK_CONTAINER(app.window), app.mode_stack);

    // Apply CSS
    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css,
        "window, box { background-color: #FFB6C1; }"
        "textview { background-color: #FFFFFF; }"
        "textview text { color: #000000; font-size: 14px; }"
        "entry { background-color: #89d9ecff; color: #000000; padding: 8px; border-radius: 5px; }"
        "button { background-color: #de6ef1ff; color: white; border-radius: 5px; padding: 10px; font-weight: bold; }"
        "label { color: #000000; }"
        "notebook { background-color: #FFB6C1; }"
        "notebook tab { background-color: #de6ef1ff; color: white; padding: 8px; border-radius: 5px 5px 0 0; margin: 2px; }"
        "notebook tab:checked { background-color: #c94ee8ff; }",
        -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
                                              GTK_STYLE_PROVIDER(css),
                                              GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    show_mode_selection_window();
    show_user_login_window();
    show_admin_login_window();

    gtk_widget_show_all(app.window);
}

// Application activation
static void activate(GtkApplication *gtkapp, gpointer user_data) {
    create_main_window(gtkapp, user_data);
}

int main(int argc, char *argv[]) {
    app.kb = load_knowledge_base("knowledge_base.txt");
    if (!app.kb) {
        fprintf(stderr, "Failed to load knowledge base.\n");
        return 1;
    }
    
    printf("Loaded knowledge base successfully.\n");

    init_hash_table(&app.ht);
    build_hash_from_kb(&app.ht, app.kb);
    printf("Built hash table.\n");
    
    app.trie_root = buildTrieFromKB("knowledge_base.txt");
    if (!app.trie_root) {
        fprintf(stderr, "Failed to build trie.\n");
        return 1;
    }
    printf("Built trie from knowledge base.\n");
    
        build_graph();
    printf("Built topic graph.\n");

    GtkApplication *gtkapp = gtk_application_new("com.dschatbot.app", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(gtkapp, "activate", G_CALLBACK(activate), NULL);

    int status = g_application_run(G_APPLICATION(gtkapp), argc, argv);

    // Cleanup
    freeTrie(app.trie_root);
    free_hash_table(&app.ht);
    free_knowledge_base(app.kb);
    free_memory();
    g_object_unref(gtkapp);
    
    return status;
}