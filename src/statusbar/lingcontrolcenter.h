#pragma once

#include <gtk/gtk.h>
#include <lingoperate.h>
#include <lingnotifyitem.h>
#include <lingdesktop.h>
#include <lingstatusbar.h>

G_BEGIN_DECLS

#define LING_TYPE_CONTROL_CENTER (ling_control_center_get_type())
G_DECLARE_FINAL_TYPE(LingControlCenter,ling_control_center,LING,CONTROL_CENTER,GtkBox)

GtkWidget * ling_control_center_new(share_info * share_info);

G_END_DECLS
