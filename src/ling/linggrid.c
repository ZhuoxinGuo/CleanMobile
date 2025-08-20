#include "linggrid.h"


//-------------------------------------LingGridPh(占位符)------------------------------------------//

struct _LingGridPh{
  GtkBox parent;
};

G_DEFINE_FINAL_TYPE(LingGridPh,ling_grid_ph,GTK_TYPE_BOX)

static void ling_grid_ph_class_init(LingGridPhClass * klass){

}

static void ling_grid_ph_init(LingGridPh * self){
  gtk_widget_set_opacity(GTK_WIDGET(self),0);
}


GtkWidget * ling_grid_ph_new(){
  return g_object_new(LING_TYPE_GRID_PH,NULL);
}

//-------------------------------------LingGrid-------------------------------------//
struct _LingGrid{
  GtkGrid parent;
  uint cloumn;
  uint row;
  gboolean ph;
  //GtkWidget * win;
  LingGridDragFace * face;

  //拖动
  //GtkWidget * overlay;
  LingOpControler * controler;
  GtkWidget * item;
  uint start_drag_tid;  //
  gint self_x;  //linggrid控件的坐标
  gint self_y;
  gdouble item_x;
  gdouble item_y;
  gdouble start_x;
  gdouble start_y;
  int ison;

  //连锁移动
  int move_dir;
  int start_c;
  int start_r;
  int ph_c;
  int ph_r;
  int chain_move_tid;
};

G_DEFINE_FINAL_TYPE(LingGrid,ling_grid,GTK_TYPE_GRID)

//-------------------------------------LingGridDragFace-------------------------------------//

struct _LingGridDragFace{
  GtkFixed fixed;
  GtkWidget * item;
  LingGrid * from_grid;
  double x;
  double y;

  GList * grids_info;
  ling_grid_info * isdrag;
};

G_DEFINE_FINAL_TYPE(LingGridDragFace,ling_grid_drag_face,GTK_TYPE_FIXED)

static void ling_grid_drag_face_class_init(LingGridDragFaceClass * klass){

}

static void ling_grid_drag_face_init(LingGridDragFace * self){

}

GtkWidget * ling_grid_drag_face_new(){
  return g_object_new(LING_TYPE_GRID_DRAG_FACE,NULL);
}

void ling_grid_drag_face_item_start_drag(LingGridDragFace * self,LingGrid * grid,GtkWidget * item,double x,double y){
  g_print("start drag\n");
  gtk_widget_set_visible(GTK_WIDGET(self),TRUE);
  ling_grid_info * info=NULL;
  for(GList * l = self->grids_info;l!=NULL;l=l->next){
    ling_grid_info *t = (ling_grid_info*)l->data;
    if(t->grid==grid)info=t;
  }
  if(info==NULL)return;
  if(info->start_drag!=NULL)info->start_drag(item);
  self->item = item;
  self->from_grid = grid;
  g_print("x y:%f %f\n",x,y);
  self->x = x;
  self->y = y;
  gtk_fixed_put(GTK_FIXED(self),self->item,x,y);
}

gboolean ling_grid_add_item_to_near(LingGrid * grid,GtkWidget * item){
  int distance=-1,new_c,new_r;
  for(int rr=1;rr<=grid->row;rr++){
    for(int cc=1;cc<=grid->cloumn;cc++){
      GtkWidget * now = ling_grid_get_item(grid,cc,rr);
      if(LING_IS_GRID_PH(now)){
        if(distance<0){
          new_c=cc;
          new_r=rr;
          distance=new_c*new_c+new_r*new_r;
        }
        else if(distance>cc*cc+rr*rr){
          new_c=cc;
          new_r=rr;
          distance=new_c*new_c+new_r*new_r;
        }
      }
    }
  }
  if(distance>=0){
    ling_grid_add_item(grid,item,new_c,new_r,1,1,FALSE);
    return TRUE;
  }
  else return FALSE;
}

gboolean ling_grid_drag_face_item_end_drag(LingGridDragFace * self){
  g_print("end drag\n");
  //gtk_fixed_remove(GTK_FIXED(self),self->item);
  ling_grid_info * info=NULL;
  int s_x,s_y,e_x,e_y,i=0;
  for(GList * l = self->grids_info;l!=NULL;l=l->next){
    i++;
    ling_grid_info *t = (ling_grid_info*)l->data;
    if(!gtk_widget_get_realized(GTK_WIDGET(t->grid))){
      continue;
    }
    graphene_rect_t rect;
    if(!gtk_widget_compute_bounds(GTK_WIDGET(t->grid),GTK_WIDGET(self), &rect))continue;
    s_x = rect.origin.x;
    s_y = rect.origin.y;
    if((e_x = gtk_widget_get_width(GTK_WIDGET(t->grid)))<=0){
      g_print("去掉隐藏的\n");
      continue;   //去掉隐藏的
    }if((e_y = gtk_widget_get_height(GTK_WIDGET(t->grid)))<=0){
      g_print("去掉隐藏的\n");
      continue;  //去掉隐藏的
    }
    e_x+=s_x;
    e_y+=s_y;
    //g_print("s:%d %d e:%d %d %f %f\n",s_x,s_y,e_x,e_y,self->x,self->y);
    if(self->x>=s_x&&self->x<=e_x&&self->y>=s_y&&self->y<=e_y){
      info=t;
      break;
    }
  }
  //g_print("i:%d\n",i);

  g_object_ref(self->item);
  gtk_fixed_remove(GTK_FIXED(self),self->item);

  if(info==NULL){
    //落点不在grid上在原grid里找空位
    ling_grid_add_item_to_near(self->from_grid,self->item);
    gtk_widget_set_visible(GTK_WIDGET(self),FALSE);
    self->from_grid=NULL;
    return TRUE;
  }


  //落点在grid上
  g_source_remove(info->grid->chain_move_tid); //防止在移动完成后图标的连锁移动

  int cloumn,row;
  ling_grid_get_point(info->grid,self->x-s_x,self->y-s_y,&cloumn,&row);
  GtkWidget * old_item = ling_grid_get_item(info->grid,cloumn,row);
  //g_print("c:%d r:%d\n",c,r);
  if(LING_IS_GRID_PH(old_item)){
    ling_grid_add_item(info->grid,self->item,cloumn,row,1,1,FALSE);
  }
  else{
    if(!ling_grid_add_item_to_near(info->grid,self->item)){
      //当前grid上没有空位，回到原grid
      ling_grid_add_item_to_near(self->from_grid,self->item);
    }
  }
  gtk_widget_set_visible(GTK_WIDGET(self),FALSE);
  self->from_grid = NULL;
  return 1;
}

void ling_grid_drag_face_set_item_pos(LingGridDragFace * self,int x,int y){
  gtk_fixed_move(GTK_FIXED(self),self->item,x,y);
  self->x = x;
  self->y = y;
}

void ling_grid_drag_face_add_grid(LingGridDragFace * self,LingGrid * grid,GRID_START_DRAG start,GRID_END_DRAG end){
  ling_grid_info * info = malloc(sizeof(ling_grid_info));
  info->grid = grid;
  info->start_drag = start;
  info->end_drag = end;
  self->grids_info = g_list_append(self->grids_info,info);
}

//-------------------------------------LingGrid---------------------------------------------//



typedef struct ling_grid_data{
  LingGrid * grid;
  GtkWidget * item;
}ling_grid_data;

static gboolean long_press_timeout(gpointer user_data){
  //时间到，抓取图标
  LingGrid * self = LING_GRID(user_data);

  graphene_rect_t rect;
  gtk_widget_compute_bounds(GTK_WIDGET(self),GTK_WIDGET(self->face), &rect);
  self->self_x = rect.origin.x;
  self->self_y = rect.origin.y;

  g_object_ref(self->item);
  ling_grid_remove_item(self,self->item);
  double x=self->self_x+self->start_x-self->item_x;
  double y=self->self_y+self->start_y-self->item_y;
  ling_grid_drag_face_item_start_drag(self->face,self,self->item,x,y);
  self->ison=1;
  self->start_drag_tid=0;
  ling_operate_start_operating(ling_operate_get(self->controler,"app_move"));
  return G_SOURCE_REMOVE;
}


static void item_drag_begin (GtkGestureDrag* gedture,gdouble start_x,
      gdouble start_y,ling_grid_data * data){
  data->grid->item = data->item;
  data->grid->item_x = start_x;
  data->grid->item_y = start_y;
}

static void on_drag_begin (GtkGestureDrag* gedture,gdouble start_x,
      gdouble start_y,LingGrid * self){
  self->start_x = start_x;
  self->start_y = start_y;
  self->ison =0;
  self->start_drag_tid = g_timeout_add(500, long_press_timeout, self);
}

static void on_drag_update(GtkGestureDrag *gesture,
      gdouble offset_x,gdouble offset_y,LingGrid * self){
  if(self->start_drag_tid!=0){
    g_source_remove(self->start_drag_tid);
    self->start_drag_tid=0;
  }
  if(self->ison==1){
    //gtk_widget_set_margin_start(self->item,self->self_x+offset_x+self->start_x-self->item_x);
    //gtk_widget_set_margin_top(self->item,self->self_y+offset_y+self->start_y-self->item_y);
    double x=self->self_x+self->start_x-self->item_x+offset_x;
    double y=self->self_y+self->start_y-self->item_y+offset_y;
    ling_grid_drag_face_set_item_pos(self->face,x,y);
    //获取正在拖动的图标中心
    ling_grid_change_by_pos(self,offset_x+self->start_x,offset_y+self->start_y);
  }
}

static void on_drag_end(GtkGestureDrag *gesture,
      gdouble offset_x,gdouble offset_y,LingGrid * self) {
  if(self->ison==1){
    // self->ison=0;
    // int c,r;
    // gtk_overlay_remove_overlay(GTK_OVERLAY(self->overlay),self->item);
    // int x,y;
    // x=self->self_x+offset_x+self->start_x;  //相对于控件的坐标
    // y=self->self_y+offset_y+self->start_y;
    // ling_grid_get_point(LING_GRID(self),x,y,&c,&r);
    // GtkWidget * old = ling_grid_get_item(self,c,r);

    // gtk_widget_set_margin_start(self->item,0);
    // gtk_widget_set_margin_top(self->item,0);
    // if(LING_IS_GRID_PH(old))ling_grid_add_item(LING_GRID(self),self->item,c,r,1,1,FALSE);
    // else{
    //   //如果目标位置已经有非占位的item,找到距离最近的空位填入
    //   int distance=-1,new_c,new_r;
    //   for(int rr=1;rr<=self->row;rr++){
    //     for(int cc=1;cc<=self->cloumn;cc++){
    //       GtkWidget * now = ling_grid_get_item(self,cc,rr);
    //       if(LING_IS_GRID_PH(now)){
    //         if(distance<0){
    //           new_c=cc;
    //           new_r=rr;
    //           distance=new_c*new_c+new_r*new_r;
    //         }
    //         else if(distance>cc*cc+rr*rr){
    //           new_c=cc;
    //           new_r=rr;
    //           distance=new_c*new_c+new_r*new_r;
    //         }
    //       }
    //     }
    //   }
    //   if(distance>=0)ling_grid_add_item(LING_GRID(self),self->item,new_c,new_r,1,1,FALSE);
    // }
    // self->item = NULL;
    ling_grid_drag_face_item_end_drag(self->face);
  }
  ling_operate_run_finish(ling_operate_get(self->controler,"app_move"));
 }





static void ling_grid_class_init(LingGridClass * klass){

}

static void ling_grid_init(LingGrid * self){

}



GtkWidget * ling_grid_new(uint cloumn,uint row,gboolean ph,/*GtkWidget * win,GtkWidget * overlay,*/LingOpControler * controler,LingGridDragFace * face){
  LingGrid * self = LING_GRID(g_object_new(LING_TYPE_GRID,NULL));
  self->cloumn = cloumn;
  self->row = row;
  self->ph = ph;
  //self->overlay = overlay;
  self->controler = controler;
  //self->win = win;
  self->face = face;
  ling_grid_drag_face_add_grid(self->face,self,NULL,NULL);

  gtk_grid_set_column_homogeneous(GTK_GRID(self),1);
  gtk_grid_set_row_homogeneous(GTK_GRID(self),1);
  if(self->ph){
    for(int c=1;c<=self->cloumn;c++){
      for(int r=1;r<=self->row;r++){
        GtkWidget * t = ling_grid_ph_new();
        gtk_grid_attach(GTK_GRID(self),t,c,r,1,1);
      }
    }
  }

  LingOperate * op_app_move=ling_operate_add(self->controler,"app_move",
          NULL,self,
          NULL,NULL,
          NULL,self);

  GtkGesture * drag = gtk_gesture_drag_new();
  gtk_widget_add_controller(GTK_WIDGET(self),GTK_EVENT_CONTROLLER(drag));
  g_signal_connect(drag, "drag-begin", G_CALLBACK(on_drag_begin), self);
  g_signal_connect(drag, "drag-update", G_CALLBACK(on_drag_update), self);
  g_signal_connect(drag, "drag-end", G_CALLBACK(on_drag_end), self);
  return GTK_WIDGET(self);
}


int ling_grid_add_item(LingGrid * self,GtkWidget * item,uint cloumn,uint row,uint width,uint height,gboolean drag){
  //限制宽高
  if(cloumn>self->cloumn||row>self->row)return 0;
  if(cloumn+width-1>self->cloumn||row+height-1>self->row)return 0;
  for(int r=row;r<row+height;r++){
    for(int c=cloumn;c<cloumn+width;c++){
      GtkWidget * old = gtk_grid_get_child_at(GTK_GRID(self),c,r);
      if(LING_IS_GRID_PH(old)){
        gtk_grid_remove(GTK_GRID(self),old);
      }else return 0;
    }
  }

  //gtk_widget_set_overflow(item,GTK_OVERFLOW_VISIBLE);

  gtk_grid_attach(GTK_GRID(self),item,cloumn,row,width,height);

  if(drag){
    GtkGesture * drag = gtk_gesture_drag_new();
    gtk_widget_add_controller(item,GTK_EVENT_CONTROLLER(drag));
    ling_grid_data * data = malloc(sizeof(ling_grid_data));
    data->grid = self;
    data->item = item;
    g_signal_connect(drag, "drag-begin", G_CALLBACK(item_drag_begin), data);
  }
  return 1;
}


int ling_grid_remove_item(LingGrid * self,GtkWidget * item){
  int c,r,w,h;
  gtk_grid_query_child(GTK_GRID(self),item,&c,&r,&w,&h);
  gtk_grid_remove(GTK_GRID(self),item);

  //用占位填充
  if(self->ph){
    for(int rr=r;rr<r+h;rr++){
      for(int cc=c;cc<c+w;cc++){
        GtkWidget *t = ling_grid_ph_new();
        gtk_grid_attach(GTK_GRID(self),t,cc,rr,1,1);
      }
    }
  }
  return 1;
}

GtkWidget * ling_grid_get_item(LingGrid * self,uint cloumn,uint row){
  return gtk_grid_get_child_at(GTK_GRID(self),cloumn,row);
}

int ling_grid_item_replace(LingGrid * from,LingGrid * to,GtkWidget * item,uint cloumn,uint row){
  int c,r,w,h;
  gtk_grid_query_child(GTK_GRID(from),item,&c,&r,&w,&h);
  //限制宽高
  if(cloumn>to->cloumn||row>to->row)return -1;
  if(cloumn+w-1>to->cloumn||row+h-1>to->row)return -1;
  g_object_ref(item);
  ling_grid_remove_item(from,item);
  return ling_grid_add_item(to,item,cloumn,row,w,h,FALSE);
}

gboolean ling_grid_get_point(LingGrid * self,int x,int y,int * cloumn,int * row){
  int w,h;
  w=gtk_widget_get_width(GTK_WIDGET(self));
  h=gtk_widget_get_height(GTK_WIDGET(self));
  w/=self->cloumn;
  h/=self->row;
  *cloumn=x/w+1;
  *row=y/h+1;
  if(*cloumn>self->cloumn)*cloumn=self->cloumn;
  //if(*row>self->row)*row=self->row;
  //g_print("%d %dcloumn:%d row:%d h:%d\n",w,h,*cloumn,*row,h);
  if(*cloumn>self->cloumn||*cloumn<1||*row>self->row||*row<1)return 0;
  else return 1;
}

static gboolean move_timeout(gpointer user_data){
  LingGrid * self = LING_GRID(user_data);
  self->chain_move_tid = 0;
  if(self->move_dir==CHAIN_MOVE_DOWN){
    for(int row=self->ph_r-1;row>=self->start_r;row--){
      GtkWidget * t = ling_grid_get_item(self,self->ph_c,row);
      ling_grid_item_replace(self,self,t,self->ph_c,row+1);
    }
  }
  if(self->move_dir==CHAIN_MOVE_UP){
    for(int row=self->ph_r+1;row<=self->start_r;row++){
      GtkWidget * t = ling_grid_get_item(self,self->ph_c,row);
      ling_grid_item_replace(self,self,t,self->ph_c,row-1);
    }
  }
  if(self->move_dir==CHAIN_MOVE_LEFT){
    int r,c=self->ph_c;
    for(r=self->ph_r;r<=self->start_r;r++){
      for(;c<=self->cloumn;c++){
        GtkWidget * t = ling_grid_get_item(self,c,r);
        if(c==1){
          ling_grid_item_replace(self,self,t,self->cloumn,r-1);
        }
        else {
          ling_grid_item_replace(self,self,t,c-1,r);
        }
        if(r==self->start_r&&c==self->start_c)return G_SOURCE_REMOVE;
      }
      c=1;
    }
  }
  if(self->move_dir==CHAIN_MOVE_RIGHT){
    int r,c=self->ph_c;
    for(r=self->ph_r;r>=self->start_r;r--){
      for(;c>=1;c--){
        GtkWidget * t = ling_grid_get_item(self,c,r);
        if(c==self->cloumn){
          ling_grid_item_replace(self,self,t,1,r+1);
        }
        else {
          ling_grid_item_replace(self,self,t,c+1,r);
        }
        if(r==self->start_r&&c==self->start_c)return G_SOURCE_REMOVE;
      }
      c=self->cloumn;
    }
  }

  return G_SOURCE_REMOVE;
}

int ling_grid_item_chain_move(LingGrid * self,GtkWidget * item,uint dir){
  if(LING_IS_GRID_PH(item)){
    //g_print("no need\n");
    return -1;
  }

  int c,r,w,h;
  gtk_grid_query_child(GTK_GRID(self),item,&c,&r,&w,&h);
  //int ph_num=0;
  int ph_c,ph_r;
  if(dir==CHAIN_MOVE_DOWN){
    for(int rr=r;rr<=self->row;rr++){
      GtkWidget * it=ling_grid_get_item(self,c,rr);
      if(LING_IS_GRID_PH(it)){
        ph_c=c;
        ph_r=rr;
        goto a;
      }
    }
  }
  if(dir==CHAIN_MOVE_UP){
    for(int rr=r;rr>=1;rr--){
      GtkWidget * it=ling_grid_get_item(self,c,rr);
      if(LING_IS_GRID_PH(it)){
        ph_c=c;
        ph_r=rr;

        goto a;
      }
    }
  }
  if(dir==CHAIN_MOVE_RIGHT){
    int cc=c;
    for(int rr=r;rr<=self->row;rr++){
      for(;cc<=self->cloumn;cc++){
        GtkWidget * it=ling_grid_get_item(self,cc,rr);
        if(LING_IS_GRID_PH(it)){
          ph_c=cc;
          ph_r=rr;
          goto a;
        }
      }
      cc=1;
    }
  }
  if(dir==CHAIN_MOVE_LEFT){
    int cc=c;
    for(int rr=r;rr>=1;rr--){
      for(;cc>=1;cc--){
        GtkWidget * it=ling_grid_get_item(self,cc,rr);
        if(LING_IS_GRID_PH(it)){
          ph_c=cc;
          ph_r=rr;

          goto a;
        }
      }
      cc=self->cloumn;
    }
  }

  if(self->chain_move_tid!=0){
    g_source_remove(self->chain_move_tid);
    self->chain_move_tid = 0;
  }

  return 0;
  a:


  if(self->chain_move_tid==0){
    self->chain_move_tid = g_timeout_add(500, move_timeout, self);
    self->ph_c = ph_c;
    self->ph_r = ph_r;
    self->start_c = c;
    self->start_r = r;

    self->move_dir = dir;
  }
  else if(self->start_c!=c||self->start_r!=r||self->move_dir!=dir){
    g_source_remove(self->chain_move_tid);
    self->chain_move_tid = g_timeout_add(500, move_timeout, self);
    self->ph_c = ph_c;
    self->ph_r = ph_r;
    self->start_c = c;
    self->start_r = r;
    self->move_dir = dir;
  }

  return 1;
}

void ling_grid_change_by_pos(LingGrid * self,int x,int y){
  int w,h;
  w=gtk_widget_get_width(GTK_WIDGET(self));
  h=gtk_widget_get_height(GTK_WIDGET(self));
  w/=self->cloumn;
  h/=self->row;
  int cloumn=x/w+1;
  int row=y/h+1;
  int xb=x%w;
  int yb=y%h;
  if(xb<0)xb+=w;
  if(yb<0)yb+=h;
  GtkWidget * item =  ling_grid_get_item(self,cloumn,row);

  //超过范围退出
  if(cloumn<=0||cloumn>self->cloumn||row<=0||row>self->row)return;

  if(yb>h/3&&yb<(h/3)*2){
    if(xb<=w/3){
      ling_grid_item_chain_move(self,item,CHAIN_MOVE_RIGHT);
    }else if(xb>=(w/3)*2){
      ling_grid_item_chain_move(self,item,CHAIN_MOVE_LEFT);
    }
  }
  if(yb<=h/3){
    ling_grid_item_chain_move(self,item,CHAIN_MOVE_DOWN);
  }
  else if(yb>=(h/3)*2){
    ling_grid_item_chain_move(self,item,CHAIN_MOVE_UP);
  }
}

//-------------------------------------LingGridDragFace------------------------------------------//


