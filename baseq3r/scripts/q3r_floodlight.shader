// Floodlight Speedway - speedway under floodlights at night.
// Written by tools/maptools/make_floodlight.py. Compile with -custinfoparms.

textures/q3r_floodlight/sky
{
	qer_editorimage env/ely_darkcity/darkcity_ft.tga
	surfaceparm noimpact
	surfaceparm nolightmap
	surfaceparm sky
	q3map_globaltexture
	q3map_sun 0.55 0.6 0.9 14 230 40
	q3map_skylight 14 3
	skyparms env/ely_darkcity/darkcity - -
	q3r_haze 0.05 0.06 0.11 12000	// Q3Rally: night over the speedway
	q3r_colorLut gfx/luts/night
}

textures/q3r_floodlight/invisible
{
	qer_trans 0.15
	// invisible but solid: the shafts of the masts in reach of cars
	surfaceparm nodraw
	surfaceparm nolightmap
	surfaceparm trans
	surfaceparm nomarks
	surfaceparm detail
}

textures/q3r_floodlight/asphalt
{
	qer_editorimage textures/q3r_road/asph02.jpg
	surfaceparm SURF_ASPHALT
	q3map_lightmapSampleSize 64
	{
		map textures/q3r_road/asph02.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/concrete
{
	qer_editorimage textures/q3r_road/concrete.jpg
	q3map_lightmapSampleSize 64
	{
		map textures/q3r_road/concrete.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/grass
{
	qer_editorimage textures/q3r_dirt_grass/grass07.tga
	surfaceparm SURF_GRASS
	q3map_lightmapSampleSize 128
	{
		map textures/q3r_dirt_grass/grass07.tga
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/hallwall
{
	qer_editorimage textures/q3r_building/concrete02.jpg
	q3map_lightmapSampleSize 64
	{
		map textures/q3r_building/concrete02.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/hallmetal
{
	qer_editorimage textures/q3r_building/wellblech.jpg
	surfaceparm SURF_METAL
	q3map_lightmapSampleSize 64
	{
		map textures/q3r_building/wellblech.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/roof
{
	qer_editorimage textures/base_trim/tin.jpg
	surfaceparm SURF_METAL
	q3map_lightmapSampleSize 128
	{
		map textures/base_trim/tin.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/steel
{
	qer_editorimage textures/base_trim/tin.jpg
	surfaceparm SURF_METAL
	{
		map textures/base_trim/tin.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/crane
{
	qer_editorimage textures/base_trim/tin.jpg
	surfaceparm SURF_METAL
	{
		map textures/base_trim/tin.jpg
		rgbGen const ( 0.95 0.75 0.15 )
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/lawn
{
	qer_editorimage textures/q3r_dirt_grass/lawn01.tga
	surfaceparm nonsolid
	surfaceparm nomarks
	polygonOffset
	q3map_lightmapSampleSize 128
	{
		map textures/q3r_dirt_grass/lawn01.tga
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/wall
{
	qer_editorimage textures/q3r_floodlight/wall.jpg
	q3map_lightmapSampleSize 32
	{
		map textures/q3r_floodlight/wall.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/curbred
{
	qer_editorimage textures/q3r_floodlight/wall.jpg
	surfaceparm nonsolid
	surfaceparm nomarks
	polygonOffset
	{
		map textures/q3r_floodlight/wall.jpg
		rgbGen const ( 0.82 0.12 0.1 )
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/curbwhite
{
	qer_editorimage textures/q3r_floodlight/wall.jpg
	surfaceparm nonsolid
	surfaceparm nomarks
	polygonOffset
	{
		map textures/q3r_floodlight/wall.jpg
		rgbGen const ( 0.92 0.92 0.92 )
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/wallband
{
	qer_editorimage textures/q3r_floodlight/wall.jpg
	surfaceparm nonsolid
	surfaceparm nomarks
	polygonOffset
	{
		map textures/q3r_floodlight/wall.jpg
		rgbGen const ( 0.8 0.12 0.1 )
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/container
{
	qer_editorimage textures/q3r_layout/white.jpg
	surfaceparm SURF_METAL
	{
		map textures/q3r_layout/white.jpg
		rgbGen const ( 0.72 0.36 0.14 )
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/barrier
{
	qer_editorimage textures/q3r_road/cement_redwhite.tga
	{
		map textures/q3r_road/cement_redwhite.tga
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/garage
{
	qer_editorimage textures/q3r_building/garage_np.jpg
	{
		map textures/q3r_building/garage_np.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/armco
{
	qer_editorimage models/mapobjects/q3r_figure8/armco.jpg
	surfaceparm nolightmap
	surfaceparm SURF_METAL
	{
		map models/mapobjects/q3r_figure8/armco.jpg
		rgbGen vertex
	}
}

textures/q3r_floodlight/armcopost
{
	qer_editorimage models/mapobjects/q3r_figure8/armco_post.jpg
	surfaceparm nolightmap
	surfaceparm SURF_METAL
	{
		map models/mapobjects/q3r_figure8/armco_post.jpg
		rgbGen vertex
	}
}

textures/q3r_floodlight/fencesteel
{
	qer_editorimage textures/base_trim/tin.jpg
	surfaceparm nolightmap
	surfaceparm SURF_METAL
	{
		map textures/base_trim/tin.jpg
		rgbGen vertex
	}
}

textures/q3r_floodlight/glass
{
	qer_editorimage textures/q3r_building/windows21A.jpg
	surfaceparm SURF_METAL
	{
		map textures/q3r_building/windows21A.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/crowd
{
	qer_editorimage textures/q3r_people/crowd01.jpg
	q3map_lightmapSampleSize 64
	{
		map textures/q3r_people/crowd01.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/startbanner
{
	qer_editorimage textures/q3r_signage/q3rstart.jpg
	{
		map textures/q3r_signage/q3rstart.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/lot
{
	qer_editorimage textures/q3r_road/asph02.jpg
	surfaceparm SURF_ASPHALT
	q3map_lightmapSampleSize 64
	{
		map textures/q3r_road/asph02.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/truckcab
{
	qer_editorimage textures/q3r_layout/white.jpg
	surfaceparm SURF_METAL
	{
		map textures/q3r_layout/white.jpg
		rgbGen const ( 0.85 0.85 0.88 )
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/awning
{
	qer_editorimage textures/q3r_layout/white.jpg
	{
		map textures/q3r_layout/white.jpg
		rgbGen const ( 0.75 0.12 0.10 )
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/canopy
{
	qer_editorimage textures/q3r_layout/white.jpg
	surfaceparm SURF_METAL
	{
		map textures/q3r_layout/white.jpg
		rgbGen const ( 0.92 0.92 0.94 )
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/canopylight
{
	qer_editorimage textures/q3r_signage/white.jpg
	surfaceparm nomarks
	surfaceparm nolightmap
	surfaceparm nonsolid
	q3map_surfacelight 600
	q3map_lightRGB 1.0 1.0 0.95
	{
		map textures/q3r_signage/white.jpg
		rgbGen const ( 1.0 1.0 0.95 )
	}
}

textures/q3r_floodlight/line
{
	qer_editorimage textures/q3r_layout/white.jpg
	surfaceparm nonsolid
	surfaceparm nomarks
	surfaceparm trans
	polygonOffset
	{
		map textures/q3r_layout/white.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/crowdrow
{
	qer_editorimage textures/q3r_people/peeprow01.tga
	surfaceparm nonsolid
	surfaceparm trans
	surfaceparm nomarks
	surfaceparm alphashadow
	cull none
	{
		map textures/q3r_people/peeprow01.tga
		alphaFunc GE128
		depthWrite
		rgbGen vertex
	}
}

textures/q3r_floodlight/fence
{
	qer_editorimage textures/base_trim/proto_fence.tga
	surfaceparm nonsolid
	surfaceparm trans
	surfaceparm nomarks
	surfaceparm alphashadow
	surfaceparm nolightmap
	cull none
	{
		map textures/base_trim/proto_fence.tga
		alphaFunc GE128
		depthWrite
		rgbGen identityLighting
	}
}

textures/q3r_floodlight/checker
{
	qer_editorimage textures/q3r_dirt_grass/checker01.tga
	surfaceparm nonsolid
	surfaceparm nomarks
	polygonOffset
	{
		map textures/q3r_dirt_grass/checker01.tga
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/red
{
	qer_editorimage textures/q3r_layout/white.jpg
	{
		map textures/q3r_layout/white.jpg
		rgbGen const ( 0.80 0.18 0.14 )
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/blue
{
	qer_editorimage textures/q3r_layout/white.jpg
	{
		map textures/q3r_layout/white.jpg
		rgbGen const ( 0.16 0.34 0.82 )
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/green
{
	qer_editorimage textures/q3r_layout/white.jpg
	{
		map textures/q3r_layout/white.jpg
		rgbGen const ( 0.20 0.60 0.24 )
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/yellow
{
	qer_editorimage textures/q3r_layout/white.jpg
	{
		map textures/q3r_layout/white.jpg
		rgbGen const ( 0.94 0.74 0.10 )
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_floodlight/scoreboard
{
	qer_editorimage textures/q3r_floodlight/scoreboard.jpg
	cull none
	{
		map textures/q3r_floodlight/scoreboard.jpg
		rgbGen const ( 0.5 0.5 0.5 )
	}
	{
		map textures/q3r_floodlight/scoreboard_glow.jpg
		blendFunc GL_ONE GL_ONE
		rgbGen identity
	}
}

textures/q3r_floodlight/ad_canyon_cruise
{
	qer_editorimage textures/q3r_floodlight/ad_canyon_cruise.jpg
	surfaceparm nonsolid
	surfaceparm nomarks
	polygonOffset
	q3map_lightmapSampleSize 32
	{
		map textures/q3r_floodlight/ad_canyon_cruise.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
	{
		map textures/q3r_floodlight/ad_canyon_cruise.jpg
		blendFunc GL_ONE GL_ONE
		rgbGen const ( 0.42 0.42 0.42 )
	}
}

textures/q3r_floodlight/ad_desert_dragway
{
	qer_editorimage textures/q3r_floodlight/ad_desert_dragway.jpg
	surfaceparm nonsolid
	surfaceparm nomarks
	polygonOffset
	q3map_lightmapSampleSize 32
	{
		map textures/q3r_floodlight/ad_desert_dragway.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
	{
		map textures/q3r_floodlight/ad_desert_dragway.jpg
		blendFunc GL_ONE GL_ONE
		rgbGen const ( 0.42 0.42 0.42 )
	}
}

textures/q3r_floodlight/ad_dustbowl
{
	qer_editorimage textures/q3r_floodlight/ad_dustbowl.jpg
	surfaceparm nonsolid
	surfaceparm nomarks
	polygonOffset
	q3map_lightmapSampleSize 32
	{
		map textures/q3r_floodlight/ad_dustbowl.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
	{
		map textures/q3r_floodlight/ad_dustbowl.jpg
		blendFunc GL_ONE GL_ONE
		rgbGen const ( 0.42 0.42 0.42 )
	}
}

textures/q3r_floodlight/ad_gravel_king
{
	qer_editorimage textures/q3r_floodlight/ad_gravel_king.jpg
	surfaceparm nonsolid
	surfaceparm nomarks
	polygonOffset
	q3map_lightmapSampleSize 32
	{
		map textures/q3r_floodlight/ad_gravel_king.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
	{
		map textures/q3r_floodlight/ad_gravel_king.jpg
		blendFunc GL_ONE GL_ONE
		rgbGen const ( 0.42 0.42 0.42 )
	}
}

textures/q3r_floodlight/ad_ladder
{
	qer_editorimage textures/q3r_floodlight/ad_ladder.jpg
	surfaceparm nonsolid
	surfaceparm nomarks
	polygonOffset
	q3map_lightmapSampleSize 32
	{
		map textures/q3r_floodlight/ad_ladder.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
	{
		map textures/q3r_floodlight/ad_ladder.jpg
		blendFunc GL_ONE GL_ONE
		rgbGen const ( 0.42 0.42 0.42 )
	}
}

textures/q3r_floodlight/ad_ladder_season
{
	qer_editorimage textures/q3r_floodlight/ad_ladder_season.jpg
	surfaceparm nonsolid
	surfaceparm nomarks
	polygonOffset
	q3map_lightmapSampleSize 32
	{
		map textures/q3r_floodlight/ad_ladder_season.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
	{
		map textures/q3r_floodlight/ad_ladder_season.jpg
		blendFunc GL_ONE GL_ONE
		rgbGen const ( 0.42 0.42 0.42 )
	}
}

textures/q3r_floodlight/ad_mesa_radio
{
	qer_editorimage textures/q3r_floodlight/ad_mesa_radio.jpg
	surfaceparm nonsolid
	surfaceparm nomarks
	polygonOffset
	q3map_lightmapSampleSize 32
	{
		map textures/q3r_floodlight/ad_mesa_radio.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
	{
		map textures/q3r_floodlight/ad_mesa_radio.jpg
		blendFunc GL_ONE GL_ONE
		rgbGen const ( 0.42 0.42 0.42 )
	}
}

textures/q3r_floodlight/ad_midnight_diner
{
	qer_editorimage textures/q3r_floodlight/ad_midnight_diner.jpg
	surfaceparm nonsolid
	surfaceparm nomarks
	polygonOffset
	q3map_lightmapSampleSize 32
	{
		map textures/q3r_floodlight/ad_midnight_diner.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
	{
		map textures/q3r_floodlight/ad_midnight_diner.jpg
		blendFunc GL_ONE GL_ONE
		rgbGen const ( 0.42 0.42 0.42 )
	}
}

textures/q3r_floodlight/ad_night_city
{
	qer_editorimage textures/q3r_floodlight/ad_night_city.jpg
	surfaceparm nonsolid
	surfaceparm nomarks
	polygonOffset
	q3map_lightmapSampleSize 32
	{
		map textures/q3r_floodlight/ad_night_city.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
	{
		map textures/q3r_floodlight/ad_night_city.jpg
		blendFunc GL_ONE GL_ONE
		rgbGen const ( 0.42 0.42 0.42 )
	}
}

textures/q3r_floodlight/ad_nitro
{
	qer_editorimage textures/q3r_floodlight/ad_nitro.jpg
	surfaceparm nonsolid
	surfaceparm nomarks
	polygonOffset
	q3map_lightmapSampleSize 32
	{
		map textures/q3r_floodlight/ad_nitro.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
	{
		map textures/q3r_floodlight/ad_nitro.jpg
		blendFunc GL_ONE GL_ONE
		rgbGen const ( 0.42 0.42 0.42 )
	}
}

textures/q3r_floodlight/ad_q3rally
{
	qer_editorimage textures/q3r_floodlight/ad_q3rally.jpg
	surfaceparm nonsolid
	surfaceparm nomarks
	polygonOffset
	q3map_lightmapSampleSize 32
	{
		map textures/q3r_floodlight/ad_q3rally.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
	{
		map textures/q3r_floodlight/ad_q3rally.jpg
		blendFunc GL_ONE GL_ONE
		rgbGen const ( 0.42 0.42 0.42 )
	}
}

textures/q3r_floodlight/ad_q3rally_v09
{
	qer_editorimage textures/q3r_floodlight/ad_q3rally_v09.jpg
	surfaceparm nonsolid
	surfaceparm nomarks
	polygonOffset
	q3map_lightmapSampleSize 32
	{
		map textures/q3r_floodlight/ad_q3rally_v09.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
	{
		map textures/q3r_floodlight/ad_q3rally_v09.jpg
		blendFunc GL_ONE GL_ONE
		rgbGen const ( 0.42 0.42 0.42 )
	}
}

textures/q3r_floodlight/paint_blue
{
	qer_editorimage textures/q3r_floodlight/paint_blue.png
	surfaceparm nonsolid
	surfaceparm nomarks
	surfaceparm trans
	polygonOffset
	{
		map textures/q3r_floodlight/paint_blue.png
		alphaFunc GE128
		depthWrite
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
		depthFunc equal
	}
}

textures/q3r_floodlight/paint_green
{
	qer_editorimage textures/q3r_floodlight/paint_green.png
	surfaceparm nonsolid
	surfaceparm nomarks
	surfaceparm trans
	polygonOffset
	{
		map textures/q3r_floodlight/paint_green.png
		alphaFunc GE128
		depthWrite
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
		depthFunc equal
	}
}

textures/q3r_floodlight/paint_pit_0
{
	qer_editorimage textures/q3r_floodlight/paint_pit_0.png
	surfaceparm nonsolid
	surfaceparm nomarks
	surfaceparm trans
	polygonOffset
	{
		map textures/q3r_floodlight/paint_pit_0.png
		alphaFunc GE128
		depthWrite
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
		depthFunc equal
	}
}

textures/q3r_floodlight/paint_pit_1
{
	qer_editorimage textures/q3r_floodlight/paint_pit_1.png
	surfaceparm nonsolid
	surfaceparm nomarks
	surfaceparm trans
	polygonOffset
	{
		map textures/q3r_floodlight/paint_pit_1.png
		alphaFunc GE128
		depthWrite
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
		depthFunc equal
	}
}

textures/q3r_floodlight/paint_pit_2
{
	qer_editorimage textures/q3r_floodlight/paint_pit_2.png
	surfaceparm nonsolid
	surfaceparm nomarks
	surfaceparm trans
	polygonOffset
	{
		map textures/q3r_floodlight/paint_pit_2.png
		alphaFunc GE128
		depthWrite
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
		depthFunc equal
	}
}

textures/q3r_floodlight/paint_pit_3
{
	qer_editorimage textures/q3r_floodlight/paint_pit_3.png
	surfaceparm nonsolid
	surfaceparm nomarks
	surfaceparm trans
	polygonOffset
	{
		map textures/q3r_floodlight/paint_pit_3.png
		alphaFunc GE128
		depthWrite
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
		depthFunc equal
	}
}

textures/q3r_floodlight/paint_red
{
	qer_editorimage textures/q3r_floodlight/paint_red.png
	surfaceparm nonsolid
	surfaceparm nomarks
	surfaceparm trans
	polygonOffset
	{
		map textures/q3r_floodlight/paint_red.png
		alphaFunc GE128
		depthWrite
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
		depthFunc equal
	}
}

textures/q3r_floodlight/paint_yellow
{
	qer_editorimage textures/q3r_floodlight/paint_yellow.png
	surfaceparm nonsolid
	surfaceparm nomarks
	surfaceparm trans
	polygonOffset
	{
		map textures/q3r_floodlight/paint_yellow.png
		alphaFunc GE128
		depthWrite
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
		depthFunc equal
	}
}

