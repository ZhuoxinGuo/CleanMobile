#include "lingappviewpage.h"


struct _LingAppViewPage{
  GtkBox parent;
  GtkWidget * grid;

  //GList * app_items;

  style_info style_info;
  share_info * share_info;
};

G_DEFINE_FINAL_TYPE(LingAppViewPage,ling_app_view_page,GTK_TYPE_BOX)

int get_str_now_pos_to(const char * src,GString ** str,int * p,char to);
int ling_app_view_set_apps(LingDesktop * self,const char * apps_dir);

void ling_app_view_page_class_init(LingAppViewPageClass * klass){
  GObjectClass * object_class = G_OBJECT_CLASS(klass);
}

void ling_app_view_page_init(LingAppViewPage * self){

}

void ling_app_view_page_set_style(LingAppViewPage * page,style_info style){
  page->style_info = style;
  gtk_widget_set_halign(GTK_WIDGET(page->grid), GTK_ALIGN_CENTER);
  gtk_widget_set_valign(GTK_WIDGET(page->grid), GTK_ALIGN_CENTER);
  gtk_grid_set_row_spacing(GTK_GRID(page->grid),page->style_info.row_space);
  gtk_grid_set_column_spacing(GTK_GRID(page->grid),page->style_info.column_space);
}

GtkWidget * ling_app_view_page_new(share_info * share_info,style_info style_info){
  LingAppViewPage * self = LING_APP_VIEW_PAGE(g_object_new(LING_TYPE_APP_VIEW_PAGE,NULL));
  self->share_info = share_info;
  self->style_info = style_info;

  self->grid = ling_grid_new(style_info.column_num,style_info.row_num,TRUE,
    self->share_info->controler,LING_GRID_DRAG_FACE(self->share_info->drag_face));
  gtk_box_append(GTK_BOX(self),self->grid);
  //gtk_widget_set_valign(self->grid,1);
  //gtk_widget_set_halign(self->grid,1);
  gtk_widget_set_overflow(GTK_WIDGET(self),GTK_OVERFLOW_HIDDEN);
  gtk_widget_set_overflow(self->grid,GTK_OVERFLOW_HIDDEN);
  gtk_widget_set_hexpand(self->grid,1);
  gtk_widget_set_vexpand(self->grid,1);
  //gtk_widget_set_visible(self->grid,FALSE);

  ling_app_view_page_set_style(self,self->style_info);
  return GTK_WIDGET(self);
}

gboolean ling_app_view_page_add_item(LingAppViewPage * self,app_info * info,
    int column,int row,int width,int height){
  LingAppItem * item = LING_APP_ITEM(ling_app_item_new(self->share_info));
  ling_app_item_set(item,info,self->style_info.icon_size,TRUE,column,row,width,height);
  ling_grid_add_item(LING_GRID(self->grid), GTK_WIDGET(item), column, row, width, height,TRUE);
  //self->app_items = g_list_append(self->app_items,item);
  return 1;
}


