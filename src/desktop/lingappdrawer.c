#include "lingappdrawer.h"
#include <lingdesktop.h>

struct _LingAppDrawer{
  GtkBox parent;
  GtkWidget * sw; //scrolledwindow
  GtkWidget * drawer;
  //GtkWidget * overlay;
  share_info * share_info;
  style_info style_info;
  GList * app_items;
};

G_DEFINE_FINAL_TYPE(LingAppDrawer,ling_app_drawer,GTK_TYPE_BOX)


static int x,y;
void ling_app_drawer_drag_begin (GtkGestureDrag* gedture,gdouble start_x,
     gdouble start_y,LingAppDrawer *self){

}

static void ling_app_drawer_drag_update(GtkGestureDrag *gesture,
        gdouble offset_x,gdouble offset_y,LingAppDrawer *self) {
  int top =gtk_widget_get_margin_top(self->share_info->drawer);
  int h = gtk_widget_get_height(self->share_info->appview);
  gdouble up = top+offset_y;
  if(up>0){
    LingOperate * op = ling_operate_get(self->share_info->controler,"drawer");
    if(ling_operate_start_operating(op)){
      if(up<0)up=0;
      if(up>h/9){
        ling_operate_set_animation_cb(op,drawerdown_animation,op->animation_data);
        ling_operate_set_finish_cb(op,drawerdown_finish,op->finish_data);
      }
      else{
        ling_operate_set_animation_cb(op,drawerup_animation,op->animation_data);
        ling_operate_set_finish_cb(op,drawerup_finish,op->finish_data);
      }
      gtk_widget_set_visible(self->share_info->bodybox,1);
      ling_desktop_set_opacity(self->share_info->bodybox,self->share_info->drawer,h);
      gtk_widget_set_margin_top(self->share_info->drawer,up);
    }
  }
}

static void ling_app_drawer_drag_end(GtkGestureDrag *gesture,
                      gdouble offset_x,
                      gdouble offset_y,
                      LingAppDrawer *self) {
  ling_operate_run_animation(ling_operate_get(self->share_info->controler,"drawer"));
}

void ling_app_drawer_class_init(LingAppDrawerClass * klass){

}



void ling_app_drawer_init(LingAppDrawer * self){
  gtk_orientable_set_orientation(GTK_ORIENTABLE(self),GTK_ORIENTATION_VERTICAL);
  self->sw = gtk_scrolled_window_new();
  self->drawer = gtk_grid_new();
  self->style_info.column_num=6;
  self->style_info.icon_size=64;
  self->style_info.column_space=30;
  self->style_info.row_space=30;
  self->style_info.row_num=20;
  gtk_widget_set_margin_top(self->drawer,self->style_info.row_space);
  gtk_widget_set_margin_bottom(self->drawer,self->style_info.row_space);
  gtk_widget_set_margin_start(self->drawer,self->style_info.column_space);
  gtk_widget_set_margin_end(self->drawer,self->style_info.column_space);
  gtk_grid_set_column_spacing(GTK_GRID(self->drawer),self->style_info.column_space);
  gtk_grid_set_row_spacing(GTK_GRID(self->drawer),self->style_info.row_space);


  //gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(self->sw),self->drawer);
  //gtk_box_append(GTK_BOX(self),self->sw);
  gtk_box_append(GTK_BOX(self),self->drawer);


  GtkGesture * drag = gtk_gesture_drag_new();
  gtk_widget_add_controller(GTK_WIDGET(self), GTK_EVENT_CONTROLLER(drag));
  g_signal_connect(drag, "drag-begin", G_CALLBACK(ling_app_drawer_drag_begin), self);
  g_signal_connect(drag, "drag-update", G_CALLBACK(ling_app_drawer_drag_update), self);
  g_signal_connect(drag, "drag-end", G_CALLBACK(ling_app_drawer_drag_end), self);

  GtkCssProvider *provider = gtk_css_provider_new();
  gtk_css_provider_load_from_data(provider,
      "box { background-color: rgba(128, 128, 128, 0.5);  }", -1);
  gtk_style_context_add_provider(gtk_widget_get_style_context(GTK_WIDGET(self)),
      GTK_STYLE_PROVIDER(provider),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
}


gboolean ling_app_drawer_add_item(LingAppDrawer *self,app_info * info,
    int column,int row,int width,int height){
  LingAppItem * item = LING_APP_ITEM(ling_app_item_new(self->share_info));
  ling_app_item_set(item,info,self->style_info.icon_size,TRUE,column,row,width,height);
  gtk_grid_attach(GTK_GRID(self->drawer), GTK_WIDGET(item), column, row, width, height);
  self->app_items = g_list_append(self->app_items,item);
  return 1;
}

GtkWidget * ling_app_drawer_new(share_info * share_info){
  LingAppDrawer * drawer = LING_APP_DRAWER(g_object_new(LING_TYPE_APP_DRAWER,NULL));
  drawer->share_info = share_info;
  //share_info->drawer = GTK_WIDGET(drawer);
  return GTK_WIDGET(drawer);
}

