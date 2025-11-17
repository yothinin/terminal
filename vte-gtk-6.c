#include <gtk/gtk.h>
#include <vte/vte.h>

static GtkWidget *notebook;

// ฟังก์ชันว่างสำหรับ callback ของ spawn_async
static void dummy_callback(VteTerminal *terminal, int status, GError *error, gpointer user_data) {}

// ฟังก์ชันเรียกเมื่อ idle
static gboolean set_focus_tab_idle(gpointer data) {
    gint index = GPOINTER_TO_INT(data);
    gtk_notebook_set_current_page(GTK_NOTEBOOK(notebook), index);
    return FALSE; // เรียกครั้งเดียว
}

// callback เมื่อ process (bash) exit
static void on_child_exited(VteTerminal *terminal, gint status, gpointer user_data) {
    GtkNotebook *nb = GTK_NOTEBOOK(notebook);
    gint page_num = gtk_notebook_page_num(nb, GTK_WIDGET(terminal));
    if (page_num == -1) return;

    // เก็บ current page ก่อนลบ
    gint current_page = gtk_notebook_get_current_page(nb);

    // ลบ tab
    gtk_notebook_remove_page(nb, page_num);

    // ถ้าเหลือแต่ tab + ให้ปิดโปรแกรม
    if (gtk_notebook_get_n_pages(nb) == 1) {
        gtk_main_quit();
        return;
    }

    // focus ไป tab ก่อนหน้า (current_page - 1) หรือ tab 0 ถ้า page_num == 0
    gint new_page = (current_page > 0) ? current_page - 1 : 0;
    gtk_notebook_set_current_page(nb, new_page);
}


// ปิด tab ด้วยปุ่ม ×
static void on_tab_close_clicked(GtkButton *button, gpointer user_data) {
    GtkWidget *terminal = GTK_WIDGET(user_data);
    gint page_num = gtk_notebook_page_num(GTK_NOTEBOOK(notebook), terminal);
    if (page_num != -1) {
        gtk_notebook_remove_page(GTK_NOTEBOOK(notebook), page_num);
        if (gtk_notebook_get_n_pages(GTK_NOTEBOOK(notebook)) == 1)  // เหลือแต่ tab + ให้ปิดโปรแกรม
            gtk_main_quit();
    }
    gtk_notebook_set_current_page (GTK_NOTEBOOK (notebook), page_num - 1);
}

// สร้าง tab ใหม่
static void add_new_tab(GtkWidget *widget, gpointer user_data) {
    // สร้าง terminal widget
    VteTerminal *terminal = VTE_TERMINAL(vte_terminal_new());
    vte_terminal_set_scrollback_lines(terminal, 500);

    // spawn bash แบบ async
    char *argv[] = { "/bin/bash", NULL };
    vte_terminal_spawn_async(
        terminal,
        VTE_PTY_DEFAULT,
        g_get_home_dir(),
        argv,
        NULL,
        0,
        NULL, NULL, NULL,
        -1,
        NULL,
        dummy_callback,
        NULL
    );

    // เชื่อม signal เมื่อ child process exit
    g_signal_connect(terminal, "child-exited", G_CALLBACK(on_child_exited), NULL);

    // สร้าง label + ปุ่ม ×
    GtkWidget *label_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 2);

    // หา index tab + สุดท้าย
    gint plus_index = gtk_notebook_get_n_pages(GTK_NOTEBOOK(notebook)) - 1;
    if (plus_index < 0) plus_index = 0;  

    // สร้าง label ตาม index+1
    char label_text[32];
    sprintf(label_text, "Terminal%d", plus_index + 1);
    GtkWidget *label = gtk_label_new(label_text);

    GtkWidget *close_button = gtk_button_new_with_label("×");
    gtk_button_set_relief(GTK_BUTTON(close_button), GTK_RELIEF_NONE);
    gtk_widget_set_size_request(close_button, 20, 20);
    g_signal_connect(close_button, "clicked", G_CALLBACK(on_tab_close_clicked), terminal);

    gtk_box_pack_start(GTK_BOX(label_box), label, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(label_box), close_button, FALSE, FALSE, 0);
    gtk_widget_show_all(label_box);

    // แทรก tab ใหม่ก่อน tab + สุดท้าย
    g_print("Inserting tab at index: %d\n", plus_index);
    gtk_notebook_insert_page(GTK_NOTEBOOK(notebook), GTK_WIDGET(terminal), label_box, plus_index);
    
    gtk_widget_show_all(GTK_WIDGET(notebook));

    // focus ไปที่ tab ใหม่
    g_idle_add(set_focus_tab_idle, GINT_TO_POINTER(plus_index));
}

// ฟังก์ชัน callback เมื่อเปลี่ยน tab
static void on_notebook_switch_page(GtkNotebook *nb, GtkWidget *page, guint page_num, gpointer user_data) {
    // สมมติ page คือ terminal widget หรือภายใน box ที่มี terminal
    VteTerminal *terminal = VTE_TERMINAL(page); // ถ้า page เป็น terminal ตรง ๆ
    gtk_widget_grab_focus(GTK_WIDGET(terminal)); // สั่ง focus terminal
}


// สร้าง tab + (อยู่ข้างขวาสุด)
static void create_plus_tab() {
    GtkWidget *plus_page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_size_request(plus_page, 1, 1); 

    // ใช้ event box ครอบ label
    GtkWidget *event_box = gtk_event_box_new();
    GtkWidget *plus_label = gtk_label_new("+");
    gtk_container_add(GTK_CONTAINER(event_box), plus_label);

    gint page_index = gtk_notebook_append_page(GTK_NOTEBOOK(notebook), plus_page, event_box);
    //g_signal_connect(notebook, "switch-page", G_CALLBACK(on_notebook_switch_page), NULL);
    
    gtk_widget_show_all(plus_page);
    gtk_widget_show_all(event_box);

    // เมื่อ click tab + ให้ add_new_tab() และกลับไป tab ใหม่ล่าสุด
    g_signal_connect(event_box, "button-press-event", G_CALLBACK(add_new_tab), NULL);
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);

    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "Mini VTE Terminal");
    gtk_window_set_default_size(GTK_WINDOW(window), 800, 600);
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(window), vbox);

    notebook = gtk_notebook_new();
    gtk_box_pack_start(GTK_BOX(vbox), notebook, TRUE, TRUE, 0);

    gtk_widget_show_all(window);

    add_new_tab(NULL, NULL);   // เปิด tab แรก
    create_plus_tab();          // เพิ่ม tab +
    gint curPage = gtk_notebook_get_current_page(GTK_NOTEBOOK(notebook));
    //gtk_notebook_set_current_page (GTK_NOTEBOOK(notebook), curPage - 1);
    g_idle_add((GSourceFunc)set_focus_tab_idle, GINT_TO_POINTER(0));  // โฟกัสไปที่ Tab แรก

    gtk_main();
    return 0;
}
