#include "lingappitem.h"

struct _LingAppItem{
  GtkBox parent;
  GtkWidget * image;
  GIcon * gicon;
  GdkPaintable * paintable;
  GtkWidget * label;
  share_info * share_info;
  app_info * app_info;
  // int column;
  // int row;
  int width;
  int height;
  int icon_size;
  GtkEventController * drag;
  GtkEventController * click;

  uint timer_id;
};

G_DEFINE_FINAL_TYPE(LingAppItem,ling_app_item,GTK_TYPE_BOX)


void ling_app_item_set_drag(LingAppItem * self,uint x,uint y);



void ling_app_item_class_init(LingAppItemClass * klass){

}

void ling_app_item_init(LingAppItem * self){
  gtk_orientable_set_orientation(GTK_ORIENTABLE(self),GTK_ORIENTATION_VERTICAL);

}

GtkWidget * ling_app_item_new(share_info * share_info){
  LingAppItem * item = LING_APP_ITEM(g_object_new(LING_TYPE_APP_ITEM,NULL));
  item->share_info = share_info;
  return GTK_WIDGET(item);
}

void ling_app_item_run_app(LingAppItem * item){
  GString * cmd = g_string_new(item->app_info->exec);
  uint lenth=cmd->len;
  for(int i=0;i<cmd->len;i++){
    if(cmd->str[i]==' '){
      lenth=i;
      break;
    }
  }
  g_string_truncate(cmd,lenth);
  //g_string_printf(cmd,"%s &",info->exec);
  g_string_append_printf(cmd," &");
  g_print("exec:%s\n",cmd->str);
  system(cmd->str);
}


void ling_app_item_drag_finish(gpointer data){
  LingAppItem * self = LING_APP_ITEM(data);
  g_print("finish\n");
  gtk_overlay_remove_overlay(GTK_OVERLAY(self->share_info->overlay),self->share_info->drag_icon);
  g_source_remove(self->timer_id);
  self->share_info->drag_icon = NULL;
  self->timer_id =0;
}


static int ison;
static gdouble x,y;
static int timeout;
static gboolean long_press_timeout(gpointer user_data){
  timeout =1;
  LingAppItem * self = LING_APP_ITEM(user_data);
  LingOperate * op=ling_operate_get(self->share_info->controler,"app_drag");
  if(ling_operate_start_operating(op)){
    ling_app_item_set_drag(self,x,y);
  }
  return 0;
}
static void drag_begin (GtkGestureDrag* gesture,gdouble start_x,
     gdouble start_y,LingAppItem *self){
  ison=0;
  timeout=0;
  x=start_x;
  y=start_y;
  self->timer_id = g_timeout_add(500, long_press_timeout, self);
}

static void drag_update(GtkGestureDrag *gesture,
                         gdouble offset_x,
                         gdouble offset_y,
                         LingAppItem *self) {
  if(ison!=0);
  else if(timeout==1){
    ison=1;
  }
  if(ison==1){
    LingOperate * op=ling_operate_get(self->share_info->controler,"app_drag");
    if(ling_operate_start_operating(op)){
      //g_print("update\n");
      gtk_widget_set_margin_start(self->share_info->drag_icon,offset_x);
      gtk_widget_set_margin_top(self->share_info->drag_icon,offset_y);
    }
  }
}

static void drag_end(GtkGestureDrag *gesture,
                      gdouble offset_x,
                      gdouble offset_y,
                      LingAppItem *self) {

  //gtk_overlay_remove_overlay(GTK_OVERLAY(self->share_info->overlay),self->drag_image);
  ling_operate_run_finish(ling_operate_get(self->share_info->controler,"app_drag"));
}



gboolean ling_app_item_set(LingAppItem * self,app_info * app,guint icon_size,gboolean label,
    int column,int row,int width,int height){
  //app_item * item = malloc(sizeof(app_item));
  self->app_info = app;
  // self->column = column;
  // self->row = row;
  self->width = width;
  self->height = height;
  self->icon_size = icon_size;
  //gtk_grid_attach(GTK_GRID(grid), GTK_WIDGET(self), column, row, width, height);

  self->image = gtk_image_new();
  self->gicon = g_icon_new_for_string(app->icon,NULL);
  GtkIconTheme *icon_theme = gtk_icon_theme_get_for_display(gdk_display_get_default());
  self->paintable =  GDK_PAINTABLE(gtk_icon_theme_lookup_by_gicon(icon_theme,self->gicon,128,1,
      GTK_TEXT_DIR_NONE,0));
  gtk_image_set_pixel_size(GTK_IMAGE(self->image),icon_size);
  gtk_image_set_from_paintable(GTK_IMAGE(self->image), self->paintable);

  //填入body_box
  gtk_box_append(GTK_BOX(self),self->image);
  if(label){
    self->label = gtk_label_new(app->name);
    // 创建CSS提供器
    GtkCssProvider *provider = gtk_css_provider_new();
    gtk_css_provider_load_from_data(provider,
        "label { color: white; }", -1);

    // 应用样式
    gtk_style_context_add_provider(gtk_widget_get_style_context(self->label),
        GTK_STYLE_PROVIDER(provider),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    gtk_label_set_max_width_chars(GTK_LABEL(self->label),0);
    gtk_label_set_ellipsize(GTK_LABEL(self->label),PANGO_ELLIPSIZE_END);
    gtk_box_append(GTK_BOX(self),self->label);
  }

  // LingOperate * op_page=ling_operate_add(self->share_info->controler,"app_drag",
  //         NULL,self,
  //         NULL,NULL,
  //         ling_app_item_drag_finish,self);

  // self->drag = GTK_EVENT_CONTROLLER(gtk_gesture_drag_new());
  // gtk_widget_add_controller(GTK_WIDGET(self), GTK_EVENT_CONTROLLER(self->drag));
  // g_signal_connect(self->drag, "drag-begin", G_CALLBACK(drag_begin), self);
  // g_signal_connect(self->drag, "drag-update", G_CALLBACK(drag_update), self);
  // g_signal_connect(self->drag, "drag-end", G_CALLBACK(drag_end), self);

  return 1;
}

void ling_app_item_set_drag(LingAppItem * self,uint x,uint y){
  GtkWidget * overlay = self->share_info->overlay;
  if(self->share_info->drag_icon==NULL){
    self->share_info->drag_icon = gtk_image_new_from_gicon(self->gicon);
    gtk_image_set_pixel_size(GTK_IMAGE(self->share_info->drag_icon),self->icon_size);
    gtk_overlay_add_overlay(GTK_OVERLAY(overlay),self->share_info->drag_icon);
    gtk_overlay_set_clip_overlay(GTK_OVERLAY(overlay),self->share_info->drag_icon,1);
    gtk_widget_insert_before(self->share_info->drag_icon,overlay,self->share_info->appview);
    gtk_widget_set_vexpand(self->share_info->drag_icon,0);
    gtk_widget_set_hexpand(self->share_info->drag_icon,0);
    gtk_widget_set_valign(self->share_info->drag_icon,GTK_ALIGN_START);
    gtk_widget_set_halign(self->share_info->drag_icon,GTK_ALIGN_START);
  }
  //gtk_overlay_remove_overlay(GTK_OVERLAY(overlay),self->drag_image);
  gtk_widget_set_margin_start(self->share_info->drag_icon,x);
  gtk_widget_set_margin_top(self->share_info->drag_icon,y);
}


