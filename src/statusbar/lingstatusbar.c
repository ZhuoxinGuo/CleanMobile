#include "lingstatusbar.h"
#include <stdio.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <linux/wireless.h>
#include <lingnotifycenter.h>
#include <lingcontrolcenter.h>
#include <lingsysinfo.h>

struct _LingStatusBar{
  GtkBox parent;

  GtkWidget * overlay;
  GtkWidget * statusbar;
  GtkWidget * background;

  GtkWidget * notification;
  GtkWidget * control;


  GtkWidget * camera_space;
  GtkWidget * center_space;
  GtkWidget * wlan;
  GtkWidget * sim1;
  GtkWidget * sim2;
  GtkWidget * battery;
  GtkWidget * battery_label;
  GtkWidget * time;

  GtkCssProvider *provider;

  LingOpControler * controler;

  uint center_mode;

  share_info * share_info;
};



G_DEFINE_FINAL_TYPE(LingStatusBar,ling_status_bar,GTK_TYPE_BOX);

void ling_status_bar_set_time(LingStatusBar * self);
gboolean ling_status_bar_get_battery_capacity(LingStatusBar * self);
gboolean ling_status_bar_get_wlan_quality(LingStatusBar * self,const char * interface);
int ling_status_bar_set_css_color(LingStatusBar * self);


static gboolean update_status(gpointer user_data){
  LingStatusBar * self = (LingStatusBar*)user_data;

  gtk_label_set_label(GTK_LABEL(self->time),ling_sys_info_get_time_label());

  //更改电池图标

  uint persent;
  gboolean is_charging = ling_sys_get_battery_capacity(&persent);
  GString * str = g_string_new("");
  g_string_printf(str,"%d%%",persent);
  gtk_label_set_label(GTK_LABEL(self->battery_label),str->str);
  GString * icon_name = g_string_new("");
  if(persent==100)g_string_printf(icon_name,"battery-100");
  else if(persent>90)g_string_printf(icon_name,"battery-090");
  else if(persent>80)g_string_printf(icon_name,"battery-080");
  else if(persent>70)g_string_printf(icon_name,"battery-070");
  else if(persent>60)g_string_printf(icon_name,"battery-060");
  else if(persent>50)g_string_printf(icon_name,"battery-050");
  else if(persent>40)g_string_printf(icon_name,"battery-040");
  else if(persent>30)g_string_printf(icon_name,"battery-030");
  else if(persent>20)g_string_printf(icon_name,"battery-020");
  else if(persent>10)g_string_printf(icon_name,"battery-010");
  else g_string_printf(icon_name,"battery-000");
  if(is_charging)g_string_append_printf(icon_name,"-charging");

  gtk_image_set_from_icon_name(GTK_IMAGE(self->battery),icon_name->str);
  g_free(icon_name);
  g_free(str);

  //更新信号图标
  uint wlan_quality = ling_sys_info_get_wlan_quality("wlan0");
  double signal = (double)wlan_quality/70;
  if(signal>0.8)gtk_image_set_from_icon_name(GTK_IMAGE(self->wlan),"network-wireless-100");
  else if(signal>0.6&&signal<=0.8)gtk_image_set_from_icon_name(GTK_IMAGE(self->wlan),"network-wireless-80");
  else if(signal>0.4&&signal<=0.6)gtk_image_set_from_icon_name(GTK_IMAGE(self->wlan),"network-wireless-60");
  else if(signal>0.2&&signal<=0.4)gtk_image_set_from_icon_name(GTK_IMAGE(self->wlan),"network-wireless-40");
  else if(signal>=0.0&&signal<=0.2)gtk_image_set_from_icon_name(GTK_IMAGE(self->wlan),"network-wireless-20");
  return 1;
}

gboolean drop_up_animation(gpointer data){
  LingStatusBar * self = LING_STATUS_BAR(data);
  GtkWidget * show,*hide;

  if(self->center_mode==CENTER_MODE_NOTICE){
    show=self->notification;
    hide=self->control;
  }
  else{
    show=self->control;
    hide=self->notification;
  }
  double opacity = gtk_widget_get_opacity(show);

  if(opacity<=0)return LING_OPERATE_ANIMATION_REMOVE;
  opacity-=0.01;
  ling_status_bar_set_drop_degree(self,opacity);
  return LING_OPERATE_ANIMATION_CONTINUE;
}

gboolean drop_down_animation(gpointer data){
  LingStatusBar * self = LING_STATUS_BAR(data);
  GtkWidget * show,*hide;

  if(self->center_mode==CENTER_MODE_NOTICE){
    show=self->notification;
    hide=self->control;
  }
  else{
    show=self->control;
    hide=self->notification;
  }
  double opacity = gtk_widget_get_opacity(show);

  if(opacity>=1.0)return LING_OPERATE_ANIMATION_REMOVE;
  opacity+=0.01;
  ling_status_bar_set_drop_degree(self,opacity);
  return LING_OPERATE_ANIMATION_CONTINUE;
}

void drop_down_finish(gpointer data){

}

void drop_up_finish(gpointer data){
  LingStatusBar * self = LING_STATUS_BAR(data);
  gtk_widget_set_visible(self->control,0);
  gtk_widget_set_visible(self->notification,0);
  gtk_widget_set_visible(self->share_info->bodybox,1);
  gtk_widget_set_opacity(self->statusbar,1);
  self->center_mode=CENTER_MODE_NONE;
}

static int ison,x,y;
static void ling_status_bar_drag_begin (GtkGestureDrag* drag,gdouble start_x,
  gdouble start_y,LingStatusBar * self){
  ison=0;
  x=start_x;
  if(self->center_mode!=CENTER_MODE_NONE)return;
}

static void ling_status_bar_drag_update (GtkGestureDrag* drag,
  gdouble offset_x,gdouble offset_y,LingStatusBar * self){

  if(ison==0&&self->center_mode!=CENTER_MODE_NONE)return;
  if(ison!=0);
  else if(offset_y>0){
    ison=1;
    if(x<gtk_widget_get_width(GTK_WIDGET(self))/2){
      self->center_mode = CENTER_MODE_NOTICE;
    }else self->center_mode = CENTER_MODE_CONTROL;
  }else{
    ison=2;
  }


  if(ison==1){
    LingOperate * op=ling_operate_get(self->controler,"status_bar_drop");
    if(ling_operate_start_operating(op))
    {
      gdouble a= offset_y/300;
      ling_status_bar_set_drop_degree(self,a);
      if(offset_y>100){
        ling_operate_set_animation_cb(op,drop_down_animation,op->animation_data);
        ling_operate_set_finish_cb(op,drop_down_finish,op->finish_data);
      }else{
        ling_operate_set_animation_cb(op,drop_up_animation,op->animation_data);
        ling_operate_set_finish_cb(op,drop_up_finish,op->finish_data);
      }
    }
  }
}



static void ling_status_bar_drag_end (GtkGestureDrag* drag,gdouble offset_x,
  gdouble offset_y,LingStatusBar * self){
  ling_operate_run_animation(ling_operate_get(self->controler,"status_bar_drop"));
}

static void ling_status_bar_class_init(LingStatusBarClass * kalss){

}

static void ling_status_bar_init(LingStatusBar * self){
  gtk_orientable_set_orientation(GTK_ORIENTABLE(self),GTK_ORIENTATION_HORIZONTAL);

  //布局
  self->overlay = gtk_overlay_new();
  gtk_widget_set_vexpand(GTK_WIDGET(self->overlay),1);
  gtk_widget_set_hexpand(GTK_WIDGET(self->overlay),1);
  self->statusbar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL,3);
  gtk_widget_set_margin_top(self->statusbar,3);
  gtk_overlay_add_overlay(GTK_OVERLAY(self->overlay),self->statusbar);
  gtk_box_append(GTK_BOX(self),self->overlay);

  //添加控件
  int icon_size =20;
  self->wlan = gtk_image_new_from_icon_name("network-wireless-100");
  gtk_image_set_pixel_size(GTK_IMAGE(self->wlan),icon_size);
  self->sim1 = gtk_image_new_from_icon_name("network-mobile-80-5g");
  gtk_image_set_pixel_size(GTK_IMAGE(self->sim1),icon_size);
  self->sim2 = gtk_image_new_from_icon_name("network-mobile-40-5g");
  gtk_image_set_pixel_size(GTK_IMAGE(self->sim2),icon_size);
  self->battery = gtk_image_new_from_icon_name("battery-100");
  gtk_image_set_pixel_size(GTK_IMAGE(self->battery),icon_size);
  self->battery_label = gtk_label_new("100%");
  self->time = gtk_label_new("00:00");
  self->center_space = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
  gtk_widget_set_hexpand(self->center_space,1);
  gtk_widget_set_opacity(self->center_space,0);

  ling_status_bar_set_css_color(self);

  gtk_box_append(GTK_BOX(self->statusbar),self->sim1);
  gtk_widget_set_margin_start(self->sim1,5);
  gtk_box_append(GTK_BOX(self->statusbar),self->sim2);
  gtk_box_append(GTK_BOX(self->statusbar),self->time);
  gtk_box_append(GTK_BOX(self->statusbar),self->center_space);
  gtk_box_append(GTK_BOX(self->statusbar),self->wlan);
  gtk_box_append(GTK_BOX(self->statusbar),self->battery_label);
  gtk_box_append(GTK_BOX(self->statusbar),self->battery);
  gtk_widget_set_margin_end(self->battery,5);

  gtk_widget_set_hexpand(GTK_WIDGET(self),1);
  gtk_widget_set_vexpand(GTK_WIDGET(self),1);
  gtk_widget_set_hexpand(self->overlay,1);
  gtk_widget_set_vexpand(self->overlay,1);





  //状态刷新
  guint timer_id = g_timeout_add(500, update_status, self);

}

static void ling_status_bar_set_operate(LingStatusBar * self,LingOpControler * controler){
  self->controler = controler;
  //拖拽
  LingOperate * op_notice=ling_operate_add(self->controler,"status_bar_drop",
          drop_down_animation,self,
          NULL,NULL,
          drop_down_finish,self);
  GtkGesture * drag = gtk_gesture_drag_new();
  gtk_widget_add_controller(GTK_WIDGET(self->statusbar),GTK_EVENT_CONTROLLER(drag));
  g_signal_connect(drag, "drag-begin", G_CALLBACK(ling_status_bar_drag_begin), self);
  g_signal_connect(drag, "drag-update", G_CALLBACK(ling_status_bar_drag_update), self);
  g_signal_connect(drag, "drag-end", G_CALLBACK(ling_status_bar_drag_end), self);

  self->notification = ling_notify_center_new(self->share_info);
  gtk_widget_set_hexpand(self->notification,1);
  gtk_widget_set_vexpand(self->notification,1);
  gtk_widget_set_visible(self->notification,0);
  gtk_overlay_add_overlay(GTK_OVERLAY(self->overlay),self->notification);
  //gtk_widget_insert_before(self->notification,self->overlay,self->statusbar);

  self->control = ling_control_center_new(self->share_info);
  gtk_widget_set_hexpand(self->control,1);
  gtk_widget_set_vexpand(self->control,1);
  gtk_widget_set_visible(self->control,0);
  gtk_overlay_add_overlay(GTK_OVERLAY(self->overlay),self->control);
}

GtkWidget * ling_status_bar_new(share_info * info){
  LingStatusBar * self = LING_STATUS_BAR(g_object_new(LING_TYPE_STATUS_BAR,NULL));
  self->share_info = info;
  self->share_info->statusbar = GTK_WIDGET(self);
  ling_status_bar_set_operate(self,info->controler);
  return GTK_WIDGET(self);
}


void ling_status_bar_widget_set_color(GtkCssProvider * provider,GtkWidget * widget){
  GtkStyleContext *context = gtk_widget_get_style_context(widget);
  gtk_style_context_add_provider(context,
      GTK_STYLE_PROVIDER(provider),
      GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
}

int ling_status_bar_set_css_color(LingStatusBar * self){
  if(self->provider==NULL){
    // 创建CSS提供器
    self->provider = gtk_css_provider_new();
    gtk_css_provider_load_from_data(self->provider,
        "label { color: white; }"
        "icon { color: #ffffff;}"
        "image {-gtk-icon-style: regular;"
        "-gtk-icon-palette: white;}"
        "window { background-color: #333; }", -1);
  }
  ling_status_bar_widget_set_color(self->provider,self->battery_label);
  ling_status_bar_widget_set_color(self->provider,self->time);
  ling_status_bar_widget_set_color(self->provider,self->sim1);
  ling_status_bar_widget_set_color(self->provider,self->wlan);
  ling_status_bar_widget_set_color(self->provider,self->battery);

  return 1;
}

void ling_status_bar_set_drop_degree(LingStatusBar *self,gdouble opacity){
  if(opacity<=0)opacity=0;
  if(opacity>1.0)opacity=1.0;
  //self->center_mode = center_mode;
  GtkWidget * show,*hide;
  if(self->center_mode==CENTER_MODE_NOTICE){
    show=self->notification;
    hide=self->control;
  }
  else{
    show=self->control;
    hide=self->notification;
  }
  if(opacity==0){
    gtk_widget_set_opacity(self->statusbar,1);
  }
  else{
    gtk_widget_set_opacity(self->statusbar,0);
  }
  gtk_widget_set_size_request(show,gtk_widget_get_width(self->share_info->appview),
              gtk_widget_get_height(self->share_info->appview));
  gtk_widget_set_visible(show,TRUE);
  gtk_widget_set_visible(hide,FALSE);
  //gtk_widget_set_visible(self->share_info->bodybox,0);

  gtk_widget_set_opacity(show,opacity);
  uint blur = (uint)(opacity*CENTER_BLUR_PX);
  ling_desktop_set_wallpaper_blur(LING_DESKTOP(self->share_info->appview),blur);
}

void ling_status_bar_set_center_mode(LingStatusBar * self,uint center_mode){
  self->center_mode = center_mode;
}
