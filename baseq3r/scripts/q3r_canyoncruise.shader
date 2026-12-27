// q3r_sk1 "Canyon Cruise": sandstone. Written by tools/maptools/make_canyoncruise.py.
// The rock is OBJ models (models/mapobjects/q3r_canyoncruise), baked into the BSP as lightmapped meta surfaces.

textures/q3r_canyoncruise/sandstone
{
	qer_editorimage textures/q3r_canyoncruise/sandstone.jpg
	q3map_forceMeta
	q3map_lightmapMergable
	q3map_lightmapSampleSize 16
	q3map_shadeAngle 65
	surfaceparm nonsolid
	surfaceparm nomarks
	{
		map $lightmap
		rgbGen identity
	}
	{
		map textures/q3r_canyoncruise/sandstone.jpg
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
	{
		map textures/q3r_canyoncruise/strata.jpg
		blendFunc GL_DST_COLOR GL_SRC_COLOR
		tcMod scale 0.1875 0.3
		rgbGen identity
	}
}

textures/q3r_canyoncruise/ledge
{
	qer_editorimage textures/q3r_canyoncruise/ledge.jpg
	q3map_forceMeta
	q3map_lightmapSampleSize 16
	q3map_shadeAngle 65
	surfaceparm nonsolid
	{
		map $lightmap
		rgbGen identity
	}
	{
		map textures/q3r_canyoncruise/ledge.jpg
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_canyoncruise/plateau
{
	qer_editorimage textures/q3r_canyoncruise/plateau.jpg
	q3map_forceMeta
	q3map_lightmapSampleSize 64
	q3map_shadeAngle 80
	surfaceparm nonsolid
	{
		map $lightmap
		rgbGen identity
	}
	{
		map textures/q3r_canyoncruise/plateau.jpg
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_canyoncruise/block
{
	qer_editorimage textures/q3r_canyoncruise/sandstone.jpg
	q3map_lightmapSampleSize 16
	{
		map $lightmap
		rgbGen identity
	}
	{
		map textures/q3r_canyoncruise/sandstone.jpg
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_canyoncruise/riverbed
{
	qer_editorimage textures/q3r_canyoncruise/riverbed.jpg
	q3map_nonplanar
	q3map_shadeAngle 60
	q3map_lightmapSampleSize 16
	{
		map $lightmap
		rgbGen identity
	}
	{
		map textures/q3r_canyoncruise/riverbed.jpg
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_canyoncruise/shore
{
	qer_editorimage textures/q3r_canyoncruise/shore.jpg
	q3map_nonplanar
	q3map_shadeAngle 60
	q3map_lightmapSampleSize 16
	{
		map $lightmap
		rgbGen identity
	}
	{
		map textures/q3r_canyoncruise/shore.jpg
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_canyoncruise/river
{
	// the river: q3r_liquids/q3r_water_pool, muddy and darker, no surface light
	qer_editorimage textures/liquids/pool3d_4b.tga
	q3map_globaltexture
	qer_trans .8
	surfaceparm trans
	surfaceparm nonsolid
	surfaceparm SURF_WET
	surfaceparm nolightmap
	cull disable
	q3r_water textures/q3r_liquids/water_normal.tga 256 0.03 0.04
	q3r_waterColor 0.34 0.26 0.16 0.7
	q3r_waterFresnel 0.1 4
	q3r_waterSpecular 0.4
	{
		map textures/liquids/pool3d_5c2.tga
		blendFunc GL_dst_color GL_zero
		rgbgen const ( 0.7 0.6 0.45 )
		tcmod scale .5 .5
		tcmod scroll -.06 .002
	}
	{
		map textures/liquids/pool3d_3c2.tga
		blendFunc GL_dst_color GL_zero
		rgbgen identity
		tcmod scale .25 .5
		tcmod scroll .001 .03
	}
}

textures/q3r_canyoncruise/falls
{
	// q3r_liquids/q3r_waterfall, dimmed for the storm light in the canyon
	qer_editorimage textures/q3r_liquids/waterfall_body.jpg
	qer_trans 0.7
	surfaceparm nonsolid
	surfaceparm trans
	surfaceparm nomarks
	surfaceparm nolightmap
	cull disable
	{
		map textures/q3r_liquids/waterfall_body.jpg
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen const ( 0.62 0.6 0.55 )
		alphaGen const 0.68
		tcMod turb 0 0.012 0 0.6
		tcMod scroll 0 -1.1
	}
	{
		map textures/q3r_liquids/waterfall_streaks.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		rgbGen const ( 0.4 0.4 0.38 )
		tcMod scroll 0 -2.4
	}
	{
		map textures/q3r_liquids/waterfall_streaks.tga
		blendFunc GL_SRC_ALPHA GL_ONE
		rgbGen const ( 0.3 0.33 0.36 )
		tcMod scale 1.3 0.8
		tcMod scroll 0.06 -1.7
	}
}

textures/q3r_canyoncruise/rust
{
	qer_editorimage textures/q3r_canyoncruise/rust.jpg
	q3map_forceMeta
	q3map_lightmapSampleSize 8
	surfaceparm nonsolid
	{
		map $lightmap
		rgbGen identity
	}
	{
		map textures/q3r_canyoncruise/rust.jpg
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_canyoncruise/planks
{
	qer_editorimage textures/q3r_canyoncruise/planks.jpg
	q3map_forceMeta
	q3map_lightmapSampleSize 8
	surfaceparm nonsolid
	{
		map $lightmap
		rgbGen identity
	}
	{
		map textures/q3r_canyoncruise/planks.jpg
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_canyoncruise/timber
{
	qer_editorimage textures/q3r_canyoncruise/timber.jpg
	q3map_forceMeta
	q3map_lightmapSampleSize 8
	surfaceparm nonsolid
	{
		map $lightmap
		rgbGen identity
	}
	{
		map textures/q3r_canyoncruise/timber.jpg
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_canyoncruise/wash
{
	qer_editorimage textures/q3r_canyoncruise/wash.jpg
	surfaceparm SURF_DIRT
	surfaceparm dust
	q3map_lightmapSampleSize 16
	{
		map $lightmap
		rgbGen identity
	}
	{
		map textures/q3r_canyoncruise/wash.jpg
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_canyoncruise/sandstone_far
{
	qer_editorimage textures/q3r_canyoncruise/sandstone.jpg
	q3map_forceMeta
	q3map_lightmapSampleSize 64
	q3map_shadeAngle 70
	surfaceparm nonsolid
	{
		map $lightmap
		rgbGen identity
	}
	{
		map textures/q3r_canyoncruise/sandstone.jpg
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
	{
		map textures/q3r_canyoncruise/strata.jpg
		blendFunc GL_DST_COLOR GL_SRC_COLOR
		tcMod scale 0.75 0.3
		rgbGen identity
	}
}
