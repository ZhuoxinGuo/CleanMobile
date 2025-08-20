#include "lingnotifycenter.h"
#include <lingsysinfo.h>


struct _LingNotifyCenter{
  GtkBox parent;
  GtkWidget * body_box;
  GtkWidget * ntf_clear;
  GtkWidget * ntf_enable;
  GtkCssProvider * provider;

  GtkWidget * time_label;
  GtkWidget * date_label;
  GtkWidget * time_box;
  GtkWidget * list_box;

  GList * ntf_list;

  share_info * share_info;
};


G_DEFINE_FINAL_TYPE(LingNotifyCenter,ling_notify_center,GTK_TYPE_BOX);


static int ison;
static gdouble x;
static void on_drag_begin (GtkGestureDrag* gedture,gdouble start_x,
     gdouble start_y,LingNotifyCenter * self){
  ison=0;
}

static void on_drag_update(GtkGestureDrag *gesture,
        gdouble offset_x,gdouble offset_y,LingNotifyCenter * self) {
  if(fabs(offset_x)>fabs(offset_y)){
    ison=1;
  }else if(offset_y<0){
    ison=2;
  }
  else ison=3;

  if(ison==2){
    LingOperate * op=ling_operate_get(self->share_info->controler,"status_bar_drop");
    if(ling_operate_start_operating(op))
    {
      gdouble a= 1.0-(-offset_y)/300;
      ling_status_bar_set_drop_degree(LING_STATUS_BAR(self->share_info->statusbar),a);
      if(offset_y>-100){
        ling_operate_set_animation_cb(op,drop_down_animation,op->animation_data);
        ling_operate_set_finish_cb(op,drop_down_finish,op->finish_data);
      }else{
        ling_operate_set_animation_cb(op,drop_up_animation,op->animation_data);
        ling_operate_set_finish_cb(op,drop_up_finish,op->finish_data);
      }
    }
  }
}

static void on_drag_end(GtkGestureDrag *gesture,
        gdouble offset_x,gdouble offset_y,LingNotifyCenter * self) {
  ling_operate_run_animation(ling_operate_get(self->share_info->controler,"status_bar_drop"));
}


static gboolean update_status(gpointer user_data){
  LingNotifyCenter * self = LING_NOTIFY_CENTER(user_data);
  gtk_label_set_label(GTK_LABEL(self->time_label),ling_sys_info_get_time_label());
  GString * str = g_string_new("");
  g_string_printf(str,"%s\n %s",ling_sys_info_get_date_label(0,1,1,0),ling_sys_info_get_date_label(0,0,0,1));
  gtk_label_set_label(GTK_LABEL(self->date_label),str->str);
  g_free(str);
  return 1;
}

void ling_notify_view_notify_update(LingNotifyCenter * self){
  gtk_list_box_remove_all(GTK_LIST_BOX(self->list_box));
  for(int i=0;i<10;i++){
  //for(GList * l=self->ntf_list;l!=NULL;l=l->next){
  //  sys_info_notify * notify =(sys_info_notify *) l->data;
    GtkWidget * item = ling_notify_item_new();
    ling_notify_item_set_image(LING_NOTIFY_ITEM(item),"firefox");
    ling_notify_item_set_text(LING_NOTIFY_ITEM(item),"66666666");
    gtk_list_box_append(GTK_LIST_BOX(self->list_box),item);
  //}
  }
}


static void ling_notify_center_class_init(LingNotifyCenterClass * klass){

}

static void ling_notify_center_init(LingNotifyCenter * self){
  GtkBuilder * builder = gtk_builder_new_from_file("../../ui/notification center.ui");
  self->body_box = GTK_WIDGET(gtk_builder_get_object(builder,"notification"));
  gtk_box_append(GTK_BOX(self),self->body_box);
  GtkWidget * separator = GTK_WIDGET(gtk_builder_get_object(builder,"main_separator"));
  gtk_widget_set_opacity(separator,0);
  self->ntf_clear = GTK_WIDGET(gtk_builder_get_object(builder,"main_button_clear"));
  gtk_widget_set_size_request(self->ntf_clear,60,60);
  self->ntf_enable = GTK_WIDGET(gtk_builder_get_object(builder,"main_button_able_notification"));
  self->time_label = GTK_WIDGET(gtk_builder_get_object(builder,"main_time"));
  self->date_label = GTK_WIDGET(gtk_builder_get_object(builder,"main_date"));
  self->time_box = GTK_WIDGET(gtk_builder_get_object(builder,"main_time_box"));
  self->list_box = GTK_WIDGET(gtk_builder_get_object(builder,"main_list_box"));
  self->provider = gtk_css_provider_new();
  gtk_css_provider_load_from_path(self->provider,"../../ui/notification.css");
  gtk_style_context_add_provider(gtk_widget_get_style_context(self->ntf_enable),
      GTK_STYLE_PROVIDER(self->provider),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
  gtk_style_context_add_provider(gtk_widget_get_style_context(self->ntf_clear),
      GTK_STYLE_PROVIDER(self->provider),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
  gtk_style_context_add_provider(gtk_widget_get_style_context(self->time_label),
      GTK_STYLE_PROVIDER(self->provider),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
  gtk_style_context_add_provider(gtk_widget_get_style_context(self->date_label),
      GTK_STYLE_PROVIDER(self->provider),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
  gtk_style_context_add_provider(gtk_widget_get_style_context(self->list_box),
      GTK_STYLE_PROVIDER(self->provider),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
  guint timer_id = g_timeout_add(500, update_status, self);

  //gtk_list_box_set_selection_mode(GTK_LIST_BOX(self->list_box),GTK_SELECTION_NONE);
  ling_notify_view_notify_update(self);

  GtkGesture * drag = gtk_gesture_drag_new();
  gtk_widget_add_controller(self->body_box,GTK_EVENT_CONTROLLER(drag));
  g_signal_connect(drag, "drag-begin", G_CALLBACK(on_drag_begin), self);
  g_signal_connect(drag, "drag-update", G_CALLBACK(on_drag_update), self);
  g_signal_connect(drag, "drag-end", G_CALLBACK(on_drag_end), self);
}

GtkWidget * ling_notify_center_new(share_info * share_info){
  LingNotifyCenter * self = LING_NOTIFY_CENTER(g_object_new(LING_TYPE_NOTIFY_CENTER,NULL));
  self->share_info = share_info;
  return GTK_WIDGET(self);
}


