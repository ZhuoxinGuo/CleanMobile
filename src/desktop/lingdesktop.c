#include "lingdesktop.h"
#include <lingappviewpage.h>
#include <lingappitem.h>
#include <lingappdrawer.h>
#include <wordexp.h>
#include <lingstatusbar.h>
#include <linggrid.h>

struct _LingDesktop{
  GtkBox parent;

  GtkWidget * overlay;
  //状态栏
  GtkWidget * status_bar;
  //主体
  GtkWidget * bodybox;

  //页面
  GtkWidget * view_pager;

  //底栏
  GtkWidget * dock; //gtkgrid
  //GList * dock_app_items;


  GtkWidget * drawer; //抽屉



  uint app_num;   //只在ling_desktop_page_load_test使用(抛弃)

  style_info style_info;

  share_info share_info; //共享信息

  GtkWidget * wallpaper;  //GtkPicture
  uint blur;
};

G_DEFINE_FINAL_TYPE(LingDesktop,ling_desktop,GTK_TYPE_BOX)


int ling_desktop_set_apps(LingDesktop * self,const char * apps_dir);
void ling_desktop_set_wallpaper(LingDesktop * self,const char * path);
void ling_desktop_set_opacity(GtkWidget * body,GtkWidget * up,uint win_height);
GtkWidget * ling_desktop_set_page(LingDesktop * self,uint pos);

#define PAGE_DIRECTION_LEFT 0
#define PAGE_DIRECTION_RIGHT 1

GtkWidget * ling_desktop_get_beside_page(LingDesktop * self,gboolean dir,uint * pos);

gboolean ling_desktop_page_load_test(LingDesktop * self,LingAppViewPage * page){
  GList * app = self->share_info.app_info;
  for(int i=0;i<self->app_num;i++)app=app->next;

  for(int r=1;r<=self->style_info.row_num;r++){
    for(int c=1;c<=self->style_info.column_num;c++){
      app_info * info = (app_info*)app->data;
      ling_app_view_page_add_item(page,info,c,r,1,1);
      app=app->next;
      if(app==NULL)return 0;
      self->app_num++;
    }
  }

  return 1;
}

gboolean ling_desktop_dock_add_item(LingDesktop * self,app_info * info,uint column){
  LingAppItem * item = LING_APP_ITEM(ling_app_item_new(&self->share_info));
  ling_app_item_set(item,info,self->style_info.icon_size,FALSE,column,1,1,1);
  //gtk_grid_attach(GTK_GRID(self->dock), GTK_WIDGET(item), column, 1, 1, 1);
  ling_grid_add_item(LING_GRID(self->dock),GTK_WIDGET(item),column,1,1,1,TRUE);
  //self->dock_app_items = g_list_append(self->dock_app_items,item);
  return 1;
}

void ling_desktop_add_page(LingDesktop * self);

void ling_desktop_class_init(LingDesktopClass * klass){

}


gboolean drawerup_animation(gpointer data){
  share_info * info=(share_info *) data;
  int top = gtk_widget_get_margin_top(info->drawer);
  int h = gtk_widget_get_height(info->appview);

  if(top>0){
    gdouble min = top/10;
    min+=5;
    gtk_widget_set_margin_top(info->drawer,top-min);
    ling_desktop_set_opacity(info->bodybox,info->drawer,h);
  }else{
    return LING_OPERATE_ANIMATION_REMOVE;
  }
  return LING_OPERATE_ANIMATION_CONTINUE;
}

void drawerup_finish(gpointer data){
  share_info * info=(share_info *)(data);
  gtk_widget_set_opacity(info->drawer,1.0);
  gtk_widget_set_opacity(info->bodybox,1.0);
  gtk_widget_set_margin_top(info->drawer,0);
  gtk_widget_set_visible(info->drawer,TRUE);
  gtk_widget_set_visible(info->bodybox,FALSE);
}

gboolean drawerdown_animation(gpointer user_data){
  share_info * info = (share_info *)user_data;
  int top = gtk_widget_get_margin_top(info->drawer);
  int h = gtk_widget_get_height(info->appview);

  if(top<h){
    gdouble plus = (h-top)/10;
    plus+=5;
    gtk_widget_set_margin_top(info->drawer,top+plus);
    ling_desktop_set_opacity(info->bodybox,info->drawer,h);
  }else{
    return LING_OPERATE_ANIMATION_REMOVE;
  }
  return LING_OPERATE_ANIMATION_CONTINUE;
}

void drawerdown_finish(gpointer data){
  share_info * info=(share_info *)data;
  gtk_widget_set_opacity(info->drawer,1.0);
  gtk_widget_set_opacity(info->bodybox,1.0);
  gtk_widget_set_margin_top(info->drawer,gtk_widget_get_height(info->appview));
  gtk_widget_set_visible(info->drawer,FALSE);
  gtk_widget_set_visible(info->bodybox,TRUE);
}


static gdouble x,y,ison;
static void on_drag_begin (GtkGestureDrag* gedture,gdouble start_x,
     gdouble start_y,LingDesktop * self){
  x=start_x;
  y=start_y;
  ison=0;
}

static void on_drag_update(GtkGestureDrag *gesture,
                         gdouble offset_x,
                         gdouble offset_y,
                         LingDesktop * self) {
  if(ison!=0);
  else if((fabs(offset_x)>=fabs(offset_y))&&fabs(offset_x)>10&&y<gtk_widget_get_height(self->view_pager)){
    ison=1;
  }
  else if(offset_y<0){
    ison=2;
  }else if(offset_y>10){   //
    ison=3;
    if(x<gtk_widget_get_width(GTK_WIDGET(self))/2){
      ling_status_bar_set_center_mode(LING_STATUS_BAR(self->share_info.statusbar),CENTER_MODE_NOTICE);
    }else ling_status_bar_set_center_mode(LING_STATUS_BAR(self->share_info.statusbar),CENTER_MODE_CONTROL);
  }

  /*if(ison==1){
    LingOperate * op=ling_operate_get(self->share_info.controler,"page");
    if(ling_operate_start_operating(op)){
      GtkWidget * visible = gtk_stack_get_visible_child(GTK_STACK(self->stack));
      uint pos;
      int w = gtk_widget_get_width(self->share_info.appview);
      if(offset_x<0){
        ling_operate_set_animation_cb(op,page_left_animation,op->animation_data);
        ling_operate_set_finish_cb(op,page_left_finish,op->finish_data);
      }
      if(offset_x>0){
        ling_operate_set_animation_cb(op,page_right_animation,op->animation_data);
        ling_operate_set_finish_cb(op,page_right_finish,op->finish_data);
      }

      //gtk_widget_set_margin_start(visible,offset_x);
    }
  }*/
  if(ison==2){
    LingOperate * op=ling_operate_get(self->share_info.controler,"drawer");
    if(ling_operate_start_operating(op)){
      gtk_widget_set_visible(self->share_info.drawer,1);
      int h = gtk_widget_get_height(self->share_info.appview);
      int top = gtk_widget_get_margin_top(self->share_info.drawer);
      int up = h+offset_y;
      if(up<0)up=0;
      if(up>h)up=h;
      if((h-up)>h/6){
        ling_operate_set_animation_cb(op,drawerup_animation,op->animation_data);
        ling_operate_set_finish_cb(op,drawerup_finish,op->finish_data);
      }
      else{
        ling_operate_set_animation_cb(op,drawerdown_animation,op->animation_data);
        ling_operate_set_finish_cb(op,drawerdown_finish,op->finish_data);
      }
      ling_desktop_set_opacity(self->share_info.bodybox,self->share_info.drawer,h);
      gtk_widget_set_margin_top(self->share_info.drawer,up);
    }
  }
  if(ison==3){
    LingOperate * op=ling_operate_get(self->share_info.controler,"status_bar_drop");
    if(ling_operate_start_operating(op))
    {
      gdouble a= offset_y/300;
      ling_status_bar_set_drop_degree(LING_STATUS_BAR(self->share_info.statusbar),a);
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



static void on_drag_end(GtkGestureDrag *gesture,
                      gdouble offset_x,
                      gdouble offset_y,
                      LingDesktop * self) {
  ling_operate_run_animation(ling_operate_get(self->share_info.controler,"drawer"));
  ling_operate_run_animation(ling_operate_get(self->share_info.controler,"page"));
  ling_operate_run_animation(ling_operate_get(self->share_info.controler,"status_bar_drop"));
}






void ling_desktop_init(LingDesktop * self){
  gtk_orientable_set_orientation(GTK_ORIENTABLE(self),GTK_ORIENTATION_VERTICAL);

  //加载所有应用
  ling_desktop_set_apps(self,"/usr/share/applications/");
  ling_desktop_set_apps(self,"~/.local/share/applications/");


  //操作控制器
  self->share_info.controler = ling_operate_controler_new(144);
  //初始化
  self->share_info.appview = GTK_WIDGET(self);
  self->overlay = gtk_overlay_new();
  self->share_info.overlay = self->overlay;
  gtk_widget_set_hexpand(self->overlay,1);
  gtk_widget_set_vexpand(self->overlay,1);
  //gtk_fixed_add
  gtk_box_append(GTK_BOX(self),self->overlay);

  //桌面(bodybox)
  self->bodybox = gtk_box_new(GTK_ORIENTATION_VERTICAL,0);
  gtk_overlay_add_overlay(GTK_OVERLAY(self->overlay),self->bodybox);
  self->bodybox = GTK_WIDGET(self->bodybox);
  self->share_info.bodybox = self->bodybox;

  //图标拖动面
  self->share_info.drag_face = ling_grid_drag_face_new();
  gtk_overlay_add_overlay(GTK_OVERLAY(self->overlay),self->share_info.drag_face);
  gtk_widget_set_visible(self->share_info.drag_face,FALSE);
  gtk_widget_set_halign(self->share_info.drag_face,GTK_ALIGN_START);
  gtk_widget_set_valign(self->share_info.drag_face,GTK_ALIGN_START);
  //设置页面style
  self->style_info.column_num= 4;
  self->style_info.row_num = 6;
  self->style_info.column_space = 50;
  self->style_info.row_space = 50;
  self->style_info.icon_size = 64;

  //新建页面
  self->view_pager = ling_view_pager_new(self->share_info.controler);
  ling_view_pager_set_page_cycle(LING_VIEW_PAGER(self->view_pager),FALSE);
  ling_desktop_add_page(self);
  ling_desktop_add_page(self);
  ling_desktop_add_page(self);
  ling_desktop_add_page(self);

  //底部dock创建
  GtkWidget * dock_box = gtk_box_new(GTK_ORIENTATION_VERTICAL,0);
  //gtk_widget_set_vexpand(dock_box,1);
  gtk_widget_set_hexpand(dock_box,1);
  self->dock = ling_grid_new(4,1,TRUE,self->share_info.controler,LING_GRID_DRAG_FACE(self->share_info.drag_face));
  gtk_widget_set_halign(self->dock, GTK_ALIGN_CENTER);
  gtk_widget_set_valign(self->dock, GTK_ALIGN_CENTER);

  gtk_grid_set_column_spacing(GTK_GRID(self->dock),self->style_info.column_space);
  gtk_grid_set_row_spacing(GTK_GRID(self->dock),self->style_info.row_space);
  //gtk_widget_set_valign(self->dock,GTK_ALIGN_END);
  //gtk_widget_set_vexpand(self->dock,1);
  gtk_widget_set_margin_top(self->dock,20);
  gtk_widget_set_margin_bottom(self->dock,20);
  gtk_widget_set_margin_bottom(dock_box,10);
  gtk_widget_set_hexpand(self->dock,1);

  gtk_box_append(GTK_BOX(dock_box),self->dock);

    //创建CSS提供器
  GtkCssProvider *provider = gtk_css_provider_new();
  gtk_css_provider_load_from_data(provider,
      "box,grid { background-color: rgba(200, 200, 200, 0.3); /*backdrop_filter: blur(10px);*/  border-radius: 30px; margin :10px 10px 10px 10px;}", -1);
  gtk_style_context_add_provider(gtk_widget_get_style_context(dock_box),
      GTK_STYLE_PROVIDER(provider),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

  GList * app_now = self->share_info.app_info;
  for(int i=1;i<=24*1;i++)app_now=app_now->next;
  for(int i=1;i<=4;i++){
    app_info * info=app_now->data;
    ling_desktop_dock_add_item(self,info,i);
    app_now=app_now->next;
  }



  //添加控件进box
  gtk_box_append(GTK_BOX(self->bodybox),self->view_pager);
  //gtk_box_append(GTK_BOX(self->bodybox),dots_box);
  gtk_box_append(GTK_BOX(self->bodybox),dock_box);


  //抽屉
  self->drawer = ling_app_drawer_new(&self->share_info);
  gtk_box_set_homogeneous(GTK_BOX(self->drawer),1);
  gtk_widget_set_vexpand(self->drawer, FALSE);
  self->share_info.drawer = self->drawer;

  app_now = self->share_info.app_info;
  for(int r=1;r<=10;r++){
    for(int c=1;c<=5;c++){
      app_info * info = (app_info*)app_now->data;
      ling_app_drawer_add_item(LING_APP_DRAWER(self->drawer),info,c,r,1,1);
      app_now=app_now->next;
      if(app_now==NULL)break;
    }
  }

  gtk_overlay_add_overlay(GTK_OVERLAY(self->overlay),self->share_info.drawer);
  gtk_widget_set_margin_top(self->share_info.drawer,900);
  gtk_widget_set_visible(self->share_info.drawer,0);

  //状态栏
  self->status_bar = ling_status_bar_new(&self->share_info);
  gtk_overlay_add_overlay(GTK_OVERLAY(self->overlay),self->status_bar);
  //gtk_widget_insert_after(self->status_bar,self->share_info.overlay,self->share_info.bodybox);
  gtk_widget_set_valign(self->status_bar,GTK_ALIGN_START);

  //壁纸
  ling_desktop_set_wallpaper(self,"/home/gzx/图片/elania.png");

  //页面拖拽手势
  LingOperate * op_drawerup=ling_operate_add(self->share_info.controler,"drawer",
          drawerdown_animation,&self->share_info,
          NULL,NULL,
          drawerdown_finish,&self->share_info);

  GtkGesture * drag = gtk_gesture_drag_new();
  gtk_widget_add_controller(GTK_WIDGET(self->bodybox), GTK_EVENT_CONTROLLER(drag));
  g_signal_connect(drag, "drag-begin", G_CALLBACK(on_drag_begin), self);
  g_signal_connect(drag, "drag-update", G_CALLBACK(on_drag_update), self);
  g_signal_connect(drag, "drag-end", G_CALLBACK(on_drag_end), self);
}


GtkWidget * ling_desktop_new(void){
  return g_object_new(LING_TYPE_DESKTOP,NULL);
}


int desktop_file_get_app_info(LingDesktop * self,const char * filepath){
  app_info * info = malloc(sizeof(app_info));
  GKeyFile *keyfile = g_key_file_new();
  g_key_file_load_from_file(keyfile, filepath, G_KEY_FILE_NONE, NULL);
  info->no_display=0;

  //排除不显示的应用
  char * str = g_key_file_get_string(keyfile, "Desktop Entry", "NoDisplay", NULL);
  if(str!=NULL){
    if(strcmp(str,"true")==0){
      info->no_display=1;
      free(info);
      return 0;
    }
  }

  //添加基本信息
  info->name = g_key_file_get_string(keyfile, "Desktop Entry", "Name[zh_CN]", NULL);
  if(info->name==NULL)info->name =g_key_file_get_string(keyfile, "Desktop Entry", "Name", NULL);
  info->icon = g_key_file_get_string(keyfile, "Desktop Entry", "Icon", NULL);
  info->exec = g_key_file_get_string(keyfile, "Desktop Entry", "Exec", NULL);

  self->share_info.app_info = g_list_append(self->share_info.app_info,info);
  return 1;
}

int ling_desktop_set_apps(LingDesktop * self,const char * apps_dir){
//添加的应用来源 /usr/share/application  ~/.local/share/applications/
  //补全路径
  GString * path = g_string_new("");
  wordexp_t exp;
  wordexp(apps_dir,&exp,0);
  g_string_printf(path,"%s",exp.we_wordv[0]);

  if(!g_file_test(path->str, G_FILE_TEST_EXISTS))return -1;

  //遍历所有文件
  GFile * file = g_file_new_for_path(path->str);
  GFileInfo* info = g_file_query_info(file,G_FILE_ATTRIBUTE_STANDARD_TYPE,
      G_FILE_QUERY_INFO_NONE,NULL,NULL);
  GFileEnumerator *enumerator;
  GError *error = NULL;

  enumerator = g_file_enumerate_children(file,
      "standard::*",
      G_FILE_QUERY_INFO_NONE,
      NULL, &error);

  if (error) {
    g_printerr("Error: %s\n", error->message);
    g_error_free(error);
    return -1;
  }

  GString * fullpath = g_string_new("");
  while ((info = g_file_enumerator_next_file(enumerator, NULL, &error)) != NULL) {
    const char * filename = g_file_info_get_name(info);
    const char * typename=NULL;
    for(int c=strlen(filename);c>0;c--){
      //文件名第一个字符为'.',为隐藏文件
      if(filename[c-1]=='.'&&c-1!=0){
        typename=filename+c;
        break;
      }
    }
    if(!g_file_info_get_is_hidden(info)&&strcmp(typename,"desktop")==0){
      g_string_printf(fullpath,"%s%s",path->str,g_file_info_get_name(info));
      desktop_file_get_app_info(self,fullpath->str);
    }
  }
  g_object_unref(enumerator);
  g_object_unref(file);
  return 1;
}

void ling_desktop_add_page(LingDesktop * self){
  GtkWidget * app_page = ling_app_view_page_new(&self->share_info,self->style_info);
  ling_desktop_page_load_test(self,LING_APP_VIEW_PAGE(app_page));
  ling_view_pager_add_page(LING_VIEW_PAGER(self->view_pager),app_page);
}


void ling_desktop_set_wallpaper(LingDesktop * self,const char * path){
  self->wallpaper = gtk_picture_new_for_filename(path);
  gtk_picture_set_can_shrink(GTK_PICTURE(self->wallpaper),1);
  gtk_widget_set_vexpand(self->wallpaper,1);
  gtk_widget_set_hexpand(self->wallpaper,1);
  gtk_overlay_add_overlay(GTK_OVERLAY(self->overlay),self->wallpaper);
  gtk_widget_insert_before(self->wallpaper,self->overlay,self->share_info.bodybox);

}


void ling_desktop_set_opacity(GtkWidget * body,GtkWidget * up,uint win_height){
  //全程渐变
  gdouble up_h = (gdouble)gtk_widget_get_margin_top(up);
  gdouble body_op = up_h/win_height;
  gdouble up_op = 1.0 - body_op;
  gtk_widget_set_opacity(body,body_op);
  gtk_widget_set_opacity(up,up_op);
}

void ling_desktop_set_wallpaper_blur(LingDesktop *self,uint blur){
  GString * str=g_string_new("");
  g_string_printf(str,"picture,box { filter: blur(%dpx); }",blur);
  GtkCssProvider *provider = gtk_css_provider_new();
  gtk_css_provider_load_from_data(provider,
      str->str, -1);
  gtk_style_context_add_provider(gtk_widget_get_style_context(self->wallpaper),
      GTK_STYLE_PROVIDER(provider),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
  gtk_style_context_add_provider(gtk_widget_get_style_context(self->bodybox),
      GTK_STYLE_PROVIDER(provider),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
  g_free(str);
  g_object_unref(provider);
  self->blur = blur;
}

uint ling_desktop_get_wallpaper_blur(LingDesktop *self){
  return self->blur;
}
