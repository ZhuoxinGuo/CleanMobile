#pragma once

#include <gtk/gtk.h>
#include <lingoperate.h>

G_BEGIN_DECLS

#define LING_TYPE_GRID (ling_grid_get_type())
G_DECLARE_FINAL_TYPE(LingGrid,ling_grid,LING,GRID,GtkBox)


#define LING_TYPE_GRID_PH (ling_grid_ph_get_type())
G_DECLARE_FINAL_TYPE(LingGridPh,ling_grid_ph,LING,GRID_PH,GtkBox)

#define LING_TYPE_GRID_DRAG_FACE (ling_grid_drag_face_get_type())
G_DECLARE_FINAL_TYPE(LingGridDragFace,ling_grid_drag_face,LING,GRID_DRAG_FACE,GtkFixed)

typedef void (*GRID_START_DRAG)(GtkWidget * item);  //开始拖动时操作(如隐藏图标下文字)

typedef void (*GRID_END_DRAG)(GtkWidget * item);    //开始拖动时操作(如显示图标下文字)

typedef struct ling_grid_info{
    LingGrid * grid;
    GRID_START_DRAG start_drag;
    GRID_END_DRAG end_drag;
}ling_grid_info;


enum chain_move{
    CHAIN_MOVE_LEFT =0,
    CHAIN_MOVE_RIGHT ,
    CHAIN_MOVE_UP ,
    CHAIN_MOVE_DOWN,
};

GtkWidget * ling_grid_new(uint cloumn,uint row,gboolean ph,LingOpControler * controler,LingGridDragFace * face);

int ling_grid_add_item(LingGrid * self,GtkWidget * item,uint cloumn,uint row,uint width,uint height,gboolean drag);

void ling_grid_item_add_drag(LingGrid * self,GtkWidget * item);

int ling_grid_remove_item(LingGrid * self,GtkWidget * item);

GtkWidget * ling_grid_get_item(LingGrid * self,uint cloumn,uint row);

int ling_grid_item_replace(LingGrid * from,LingGrid * to,GtkWidget * item,uint cloumn,uint row);

gboolean ling_grid_get_point(LingGrid * self,int x,int y,int * cloumn,int * row);

GtkWidget * ling_grid_drag_face_new();

void ling_grid_change_by_pos(LingGrid * self,int x,int y);
int ling_grid_item_chain_move(LingGrid * self,GtkWidget * item,uint dir);

G_END_DECLS
