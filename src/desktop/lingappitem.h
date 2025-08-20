#pragma once

#include <gtk/gtk.h>
#include <lingdesktop.h>

G_BEGIN_DECLS

#define LING_TYPE_APP_ITEM (ling_app_item_get_type())
G_DECLARE_FINAL_TYPE(LingAppItem,ling_app_item,LING,APP_ITEM,GtkBox)


GtkWidget * ling_app_item_new(share_info * share_info);

gboolean ling_app_item_set(LingAppItem * self,app_info * app,guint icon_size,gboolean label,
                           int column,int row,int width,int height);

G_END_DECLS
