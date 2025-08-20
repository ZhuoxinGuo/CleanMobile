#include "lingcontrolcenter.h"

struct _LingControlCenter{
  GtkBox parent;
  GtkCssProvider * provider;
  GtkWidget * body_box;
  share_info * share_info;

  GtkWidget * grid;
  GtkWidget * wlan_button;
  GtkWidget * ble_button;
};

G_DEFINE_FINAL_TYPE(LingControlCenter,ling_control_center,GTK_TYPE_BOX);

static int ison;
static gdouble x;
static void on_drag_begin (GtkGestureDrag* gedture,gdouble start_x,
     gdouble start_y,LingControlCenter * self){
  ison=0;
}

static void on_drag_update(GtkGestureDrag *gesture,
        gdouble offset_x,gdouble offset_y,LingControlCenter * self) {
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
        gdouble offset_x,gdouble offset_y,LingControlCenter * self) {
  ling_operate_run_animation(ling_operate_get(self->share_info->controler,"status_bar_drop"));
}



static void ling_control_center_class_init(LingControlCenterClass * klass){

}

static void ling_control_center_init(LingControlCenter * self){
  GtkBuilder * builder = gtk_builder_new_from_file("../../ui/control center.ui");
  self->body_box = GTK_WIDGET(gtk_builder_get_object(builder,"body_box"));
  gtk_box_append(GTK_BOX(self),self->body_box);
  self->grid = GTK_WIDGET(gtk_builder_get_object(builder,"main_grid"));
  self->wlan_button = GTK_WIDGET(gtk_builder_get_object(builder,"wlan_button"));
  self->ble_button = GTK_WIDGET(gtk_builder_get_object(builder,"ble_button"));
  gtk_grid_attach(GTK_GRID(self->grid),self->wlan_button,1,1,1,1);
  gtk_grid_attach(GTK_GRID(self->grid),self->ble_button,2,1,1,1);

  GtkGesture * drag = gtk_gesture_drag_new();
  gtk_widget_add_controller(self->body_box,GTK_EVENT_CONTROLLER(drag));
  g_signal_connect(drag, "drag-begin", G_CALLBACK(on_drag_begin), self);
  g_signal_connect(drag, "drag-update", G_CALLBACK(on_drag_update), self);
  g_signal_connect(drag, "drag-end", G_CALLBACK(on_drag_end), self);
}

GtkWidget * ling_control_center_new(share_info * share_info){
  LingControlCenter * self = LING_CONTROL_CENTER(g_object_new(LING_TYPE_CONTROL_CENTER,NULL));
  self->share_info = share_info;
  return GTK_WIDGET(self);
}
