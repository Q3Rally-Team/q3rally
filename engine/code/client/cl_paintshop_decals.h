/*
 * Local Q3Rally Paintshop. Distributed under GPL-2.0-or-later.
 */
#ifndef CL_PAINTSHOP_DECALS_H
#define CL_PAINTSHOP_DECALS_H

unsigned CL_DecalsMeshChecksum( void );
qboolean CL_DecalsLoadMesh( const char *vehicle, const char *stockPaint, const char *const *textures, int layers );
qboolean CL_DecalsPick( const paintshopPick_t *pick, paintshopSticker_t *sticker );
int CL_DecalsCopyOpposite( paintshopSticker_t *sticker );
qboolean CL_DecalsPickTexel( const paintshopPick_t *pick, int *layer, int *x, int *y );
int CL_DecalsStickerAt( const paintshopPick_t *pick, const paintshopRecipe_t *recipe );
qboolean CL_DecalsStickerFrame( const paintshopSticker_t *sticker, paintshopStickerFrame_t *frame );
qboolean CL_DecalsValidate( const paintshopRecipe_t *recipe );
void CL_DecalsDraw( byte *rgba, int layer, const paintshopRecipe_t *recipe );
int CL_DecalsFindSticker( const char *id );
const char *CL_DecalsStickerId( int item );

#endif
