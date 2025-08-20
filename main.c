#include <gtk/gtk.h>
#include <lingdesktop.h>
#include <linggrid.h>
#include <lingviewpager.h>

static void app_activate (GApplication *app) {
  GtkWidget * window=gtk_window_new();
  GtkWidget * appview = ling_desktop_new();
  gtk_window_set_child(GTK_WINDOW(window),appview);
  gtk_window_set_application(GTK_WINDOW(window),GTK_APPLICATION(app));
  gtk_window_set_default_size(GTK_WINDOW(window),500,1000);
  gtk_window_set_resizable(GTK_WINDOW(window),0);
  gtk_window_present(GTK_WINDOW(window));

  // GtkWidget * window=gtk_window_new();
  // LingOpControler * controler = ling_operate_controler_new(144);
  // GtkWidget * box = gtk_box_new(GTK_ORIENTATION_VERTICAL,0);
  // GtkWidget * view_pager = ling_view_pager_new(controler);
  // ling_view_pager_add_page(LING_VIEW_PAGER(view_pager),gtk_button_new_with_label("page1"));
  // ling_view_pager_add_page(LING_VIEW_PAGER(view_pager),gtk_button_new_with_label("page2"));
  // ling_view_pager_add_page(LING_VIEW_PAGER(view_pager),gtk_button_new_with_label("page3"));/*
  // ling_view_pager_add_page(LING_VIEW_PAGER(view_pager),gtk_button_new_with_label("page4"));
  // ling_view_pager_add_page(LING_VIEW_PAGER(view_pager),gtk_button_new_with_label("page5"));*/

  // //gtk_box_append(GTK_BOX(box),view_pager);
  // //gtk_box_append(GTK_BOX(box),gtk_button_new_with_label("ss"));

  // gtk_window_set_child(GTK_WINDOW(window),view_pager);
  // gtk_window_set_application(GTK_WINDOW(window),GTK_APPLICATION(app));
  // gtk_window_set_default_size(GTK_WINDOW(window),500,900);
  // gtk_window_set_resizable(GTK_WINDOW(window),0);
  // gtk_window_present(GTK_WINDOW(window));
}

static void app_open (GApplication *app, GFile ** files, gint n_files, gchar *hint) {

}

int main (int argc, char **argv) {
  g_print("\n\nversion %d\n",GTK_MAJOR_VERSION);
  GtkApplication *app;
  int stat;
  app = gtk_application_new ("org.ling.lib", G_APPLICATION_HANDLES_OPEN);
  g_signal_connect (app, "activate", G_CALLBACK (app_activate), NULL);
  g_signal_connect (app, "open", G_CALLBACK (app_open), NULL);
  stat =g_application_run (G_APPLICATION (app), argc, argv);
  g_object_unref (app);
  return stat;
}
