/*
 * Local Q3Rally Paintshop. Distributed under GPL-2.0-or-later.
 */

#ifndef UI_RALLY_PAINTSHOP_H
#define UI_RALLY_PAINTSHOP_H

typedef qboolean (*paintshopSave_t)( const profile_favorite_car_t *setup );

qboolean UI_PaintshopRecipe( const char *paint, paintshopRecipe_t *recipe );
void UI_RallyPaintshopMenu( int bay, const char *vehicleName, const profile_favorite_car_t *setup, paintshopSave_t save );

/* the names players give their designs (paintshop/names.txt), by vehicle
 * and paint key; NULL or "" when it has none */
const char *UI_PaintshopDesignName( const char *vehicle, const char *paint );
void UI_PaintshopSetDesignName( const char *vehicle, const char *paint, const char *name );
qboolean UI_PaintshopCustomPaint( const char *paint );

#endif
