#include "lingnotifyitem.h"

struct _LingNotifyItem{
  GtkBox parent;

  GtkCssProvider * provider;
  GtkWidget * box;
  GtkWidget * image;
  GtkWidget * text;
  GtkWidget * time;


};


G_DEFINE_FINAL_TYPE(LingNotifyItem,ling_notify_item,GTK_TYPE_BOX);

static void ling_notify_item_class_init(LingNotifyItemClass * klass){

}

static void ling_notify_item_init(LingNotifyItem * self){
  GtkBuilder * builder = gtk_builder_new_from_file("../../ui/notification center.ui");
  self->box  =  GTK_WIDGET(gtk_builder_get_object(builder,"notification_item"));
  gtk_box_append(GTK_BOX(self),self->box);
  self->image =  GTK_WIDGET(gtk_builder_get_object(builder,"item_image"));
  self->text =  GTK_WIDGET(gtk_builder_get_object(builder,"item_text"));
  self->time =  GTK_WIDGET(gtk_builder_get_object(builder,"item_time"));

  self->provider = gtk_css_provider_new();
  gtk_css_provider_load_from_path(self->provider,"../../ui/notification.css");
  gtk_style_context_add_provider(gtk_widget_get_style_context(self->box),
      GTK_STYLE_PROVIDER(self->provider),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

}

GtkWidget * ling_notify_item_new(){
  return g_object_new(LING_TYPE_NOTIFY_ITEM,NULL);
}

void ling_notify_item_set_image(LingNotifyItem * self,const char * icon_name){
  gtk_image_set_from_icon_name(GTK_IMAGE(self->image),icon_name);
}

void ling_notify_item_set_text(LingNotifyItem * self,const char * text){
  gtk_label_set_label(GTK_LABEL(self->text),text);
}

