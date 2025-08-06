#include <gtk/gtk.h>
#include <gtk-4.0/gtk/gtkwindow.h>
#include <gtk-4.0/gtk/gtkbox.h>
#include <gtk/gtkbox.h>
#include <gobject/gsignal.h>
#include <gtk/gtkentry.h>
#include <gtk-4.0/gtk/gtkeditable.h>
#include <gtk-4.0/gtk/gtkentry.h>

static void on_button_clicked(GtkWidget *widget, gpointer data) {
    GtkEntry *entry = GTK_ENTRY(data);
    const char *text = gtk_editable_get_text(GTK_EDITABLE(entry));
    g_print("Text entered: %s\n", text);
}


static void on_activate(GtkApplication *app, gpointer user_data) {
    GtkWidget *window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "Hello, GTK!");
    gtk_window_set_default_size(GTK_WINDOW(window), 400, 200);

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_window_set_child(GTK_WINDOW(window), box);

    GtkWidget *label = gtk_label_new("chat");
    gtk_widget_set_size_request(label, 50, 30);
    gtk_box_append(GTK_BOX(box), label);  

    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_append(GTK_BOX(box), hbox);

    GtkWidget *entry = gtk_entry_new();
    gtk_widget_set_size_request(entry, 20, 30);
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "username");    
    gtk_box_append(GTK_BOX(hbox), entry);  

    GtkWidget *button = gtk_button_new_with_label("login");
    g_signal_connect(button, "clicked", G_CALLBACK(on_button_clicked), entry);
    gtk_box_append(GTK_BOX(hbox), button);

    gtk_window_present(GTK_WINDOW(window));
}

int main(int argc, char **argv) {
    GtkApplication *app = gtk_application_new("org.example.GtkApp", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(on_activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}

