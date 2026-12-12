/*
 * Native Q3Rally Paintshop gallery. Distributed under GPL-2.0-or-later.
 */
#ifndef UI_RALLY_PAINTSHOP_GALLERY_H
#define UI_RALLY_PAINTSHOP_GALLERY_H

#include "../qcommon/paintshop.h"

void UI_RallyGalleryMenu( void );
void UI_RallyGalleryPublish( const char *vehicle, const paintshopRecipe_t *recipe, const char *title );

#endif
