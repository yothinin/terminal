#include <gtk/gtk.h>
#include <vte/vte.h>

typedef struct {
    GtkWidget *entry_host;
    GtkWidget *entry_user;
    GtkWidget *entry_port;
    VteTerminal *terminal;
} AppWidgets;

static void on_connect_clicked(GtkButton *button, AppWidgets *app) {
    const char *host = gtk_entry_get_text(GTK_ENTRY(app->entry_host));
    const char *user = gtk_entry_get_text(GTK_ENTRY(app->entry_user));
    const char *port = gtk_entry_get_text(GTK_ENTRY(app->entry_port));

    if (host == NULL || *host == '\0' || user == NULL || *user == '\0') {
        vte_terminal_feed(app->terminal, "กรุณากรอก Username และ Host ให้ครบ\n", -1);
        return;
    }

    if (port == NULL || *port == '\0') port = "22"; // ค่าเริ่มต้น

    char ssh_cmd[256];
    snprintf(ssh_cmd, sizeof(ssh_cmd), "%s@%s", user, host);

    char *argv[] = { "ssh", "-p", (char *)port, ssh_cmd, NULL };

    vte_terminal_feed(app->terminal, "Connecting...\n", -1);

    //vte_terminal_spawn_async(
        //app->terminal,
        //VTE_PTY_DEFAULT,
        //NULL,
        //argv,
        //NULL,
        //G_SPAWN_DEFAULT,
        //NULL, NULL,
        //NULL,
        //-1,
        //NULL,
        //NULL
    //);
    
    vte_terminal_spawn_async(
        app->terminal,
        VTE_PTY_DEFAULT,
        g_get_home_dir(),
        argv,
        NULL,
        0,
        NULL, NULL, NULL,
        -1,
        NULL,
        NULL,
        NULL
    );
}

static void activate(GtkApplication *app, gpointer user_data) {
    GtkWidget *window;
    GtkWidget *vbox;
    GtkWidget *hbox;
    GtkWidget *label_user, *label_host, *label_port;
    GtkWidget *button_connect;
    AppWidgets *widgets = g_new0(AppWidgets, 1);

    window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "Mini SSH Client");
    gtk_window_set_default_size(GTK_WINDOW(window), 950, 550);

    vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(window), vbox);

    hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    gtk_box_pack_start(GTK_BOX(vbox), hbox, FALSE, FALSE, 5);

    // --- ช่องกรอก User ---
    label_user = gtk_label_new("User:");
    gtk_box_pack_start(GTK_BOX(hbox), label_user, FALSE, FALSE, 5);
    widgets->entry_user = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(widgets->entry_user), "เช่น yothinin");
    gtk_box_pack_start(GTK_BOX(hbox), widgets->entry_user, FALSE, FALSE, 5);

    // --- ช่องกรอก Host ---
    label_host = gtk_label_new("Host:");
    gtk_box_pack_start(GTK_BOX(hbox), label_host, FALSE, FALSE, 5);
    widgets->entry_host = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(widgets->entry_host), "เช่น 10.10.0.100");
    gtk_box_pack_start(GTK_BOX(hbox), widgets->entry_host, FALSE, FALSE, 5);

    // --- ช่องกรอก Port ---
    label_port = gtk_label_new("Port:");
    gtk_box_pack_start(GTK_BOX(hbox), label_port, FALSE, FALSE, 5);
    widgets->entry_port = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(widgets->entry_port), "22"); // ค่าเริ่มต้น
    gtk_entry_set_width_chars(GTK_ENTRY(widgets->entry_port), 5);
    gtk_box_pack_start(GTK_BOX(hbox), widgets->entry_port, FALSE, FALSE, 5);

    // --- ปุ่ม Connect ---
    button_connect = gtk_button_new_with_label("Connect");
    gtk_box_pack_start(GTK_BOX(hbox), button_connect, FALSE, FALSE, 5);

    // --- สร้างเทอร์มินัล ---
    widgets->terminal = VTE_TERMINAL(vte_terminal_new());
    gtk_box_pack_start(GTK_BOX(vbox), GTK_WIDGET(widgets->terminal), TRUE, TRUE, 5);

    g_signal_connect(button_connect, "clicked", G_CALLBACK(on_connect_clicked), widgets);

    gtk_widget_show_all(window);
}

int main(int argc, char **argv) {
    GtkApplication *app;
    int status;

    app = gtk_application_new("com.example.vte_ssh_port", G_APPLICATION_FLAGS_NONE);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);

    return status;
}


