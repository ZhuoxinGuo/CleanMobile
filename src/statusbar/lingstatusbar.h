#pragma once

#include <gtk/gtk.h>
#include <lingoperate.h>
#include <lingdesktop.h>
#include <lingstatusbar.h>

G_BEGIN_DECLS

#define LING_TYPE_STATUS_BAR (ling_status_bar_get_type())
G_DECLARE_FINAL_TYPE(LingStatusBar,ling_status_bar,LING,STATUS_BAR,GtkBox)


#define CENTER_MODE_NONE 0
#define CENTER_MODE_NOTICE 1
#define CENTER_MODE_CONTROL 2

#define CENTER_BLUR_PX 50

GtkWidget * ling_status_bar_new(share_info * info);

void ling_status_bar_set_drop_degree(LingStatusBar *self,gdouble opacity);

void ling_status_bar_set_center_mode(LingStatusBar * self,uint center_mode);

gboolean drop_up_animation(gpointer data);
gboolean drop_down_animation(gpointer data);
void drop_down_finish(gpointer data);
void drop_up_finish(gpointer data);

G_END_DECLS
