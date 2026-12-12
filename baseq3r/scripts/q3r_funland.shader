// Funland - deathmatch in an abandoned amusement park at sunset.
// Written by tools/maptools/make_funland.py. Compile with -custinfoparms.

textures/q3r_funland/sky
{
	qer_editorimage env/ely_sunset/sunset_ft.tga
	surfaceparm noimpact
	surfaceparm nolightmap
	surfaceparm sky
	q3map_globaltexture
	q3map_sun 1 0.66 0.44 260 200 22
	q3map_skylight 130 4
	q3gl2_sun 1 0.64 0.40 115 200 22 0.6
	skyparms env/ely_sunset/sunset - -
	q3r_haze 0.62 0.46 0.40 6500	// Q3Rally: warm evening haze over the park
	q3r_colorLut gfx/luts/dusk
}

textures/q3r_funland/paving
{
	qer_editorimage textures/q3r_funland/paving.jpg
	q3map_nonplanar
	surfaceparm SURF_ASPHALT
	{
		map textures/q3r_funland/paving.jpg
		tcGen vector ( 0.003906 0 0 ) ( 0 0.003906 0 )
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/asphalt
{
	qer_editorimage textures/q3r_road/asph02.jpg
	q3map_nonplanar
	surfaceparm SURF_ASPHALT
	{
		map textures/q3r_road/asph02.jpg
		tcGen vector ( 0.003906 0 0 ) ( 0 0.003906 0 )
		rgbGen const ( 0.92 0.90 0.92 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/cobbles
{
	qer_editorimage textures/q3r_road/cobbles01.jpg
	q3map_nonplanar
	surfaceparm SURF_ASPHALT
	{
		map textures/q3r_road/cobbles01.jpg
		tcGen vector ( 0.005208 0 0 ) ( 0 0.005208 0 )
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/grass
{
	qer_editorimage textures/q3r_dirt_grass/grass07.tga
	q3map_nonplanar
	surfaceparm SURF_GRASS
	{
		map textures/q3r_dirt_grass/grass07.tga
		tcGen vector ( 0.003906 0 0 ) ( 0 0.003906 0 )
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/flume
{
	qer_editorimage textures/q3r_funland/flume.jpg
	q3map_nonplanar
	surfaceparm SURF_ASPHALT
	{
		map textures/q3r_funland/flume.jpg
		tcGen vector ( 0.005208 0 0 ) ( 0 0.005208 0 )
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/flume_wall
{
	qer_editorimage textures/q3r_building/concrete02.jpg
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

textures/q3r_funland/outside
{
	qer_editorimage textures/q3r_dirt_grass/grass07.tga
	q3map_nonplanar
	{
		map textures/q3r_dirt_grass/grass07.tga
		tcGen vector ( 0.002604 0 0 ) ( 0 0.002604 0 )
		rgbGen const ( 0.50 0.48 0.36 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/pool
{
	qer_editorimage textures/q3r_funland/pool.jpg
	q3map_nonplanar
	surfaceparm SURF_ASPHALT
	{
		map textures/q3r_funland/pool.jpg
		tcGen vector ( 0.006250 0 0 ) ( 0 0.006250 0 )
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/pool_floor
{
	qer_editorimage textures/q3r_funland/pool.jpg
	q3map_nonplanar
	surfaceparm SURF_ASPHALT
	{
		map textures/q3r_funland/pool.jpg
		tcGen vector ( 0.006250 0 0 ) ( 0 0.006250 0 )
		rgbGen const ( 0.85 0.85 0.88 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/coping
{
	qer_editorimage textures/q3r_funland/paving.jpg
	q3map_nonplanar
	surfaceparm SURF_ASPHALT
	{
		map textures/q3r_funland/paving.jpg
		tcGen vector ( 0.007812 0 0 ) ( 0 0.007812 0 )
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/kerb
{
	qer_editorimage textures/q3r_signage/white.jpg
	q3map_nonplanar
	{
		map textures/q3r_signage/white.jpg
		tcGen vector ( 0.015625 0 0 ) ( 0 0.015625 0 )
		rgbGen const ( 0.90 0.72 0.16 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/kerbstone
{
	qer_editorimage textures/q3r_road/concrete2.jpg
	{
		map textures/q3r_road/concrete2.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/parkwall
{
	qer_editorimage textures/q3r_building/brick4.jpg
	{
		map textures/q3r_building/brick4.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/wallcap
{
	qer_editorimage textures/q3r_road/concrete2.jpg
	{
		map textures/q3r_road/concrete2.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/stripes_rw
{
	qer_editorimage textures/q3r_funland/stripes_rw.jpg
	{
		map textures/q3r_funland/stripes_rw.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/stripes_by
{
	qer_editorimage textures/q3r_funland/stripes_by.jpg
	{
		map textures/q3r_funland/stripes_by.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/targets
{
	qer_editorimage textures/q3r_funland/targets.jpg
	{
		map textures/q3r_funland/targets.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/wood
{
	qer_editorimage textures/q3r_wood/Holz.jpg
	{
		map textures/q3r_wood/Holz.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/counter
{
	qer_editorimage textures/q3r_wood/Holz.jpg
	{
		map textures/q3r_wood/Holz.jpg
		rgbGen const ( 0.70 0.52 0.40 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/boards
{
	qer_editorimage textures/q3r_wood/Holz.jpg
	q3map_nonplanar
	{
		map textures/q3r_wood/Holz.jpg
		tcGen vector ( 0.007812 0 0 ) ( 0 0.007812 0 )
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/carousel_skirt
{
	qer_editorimage textures/q3r_building/stucco01.jpg
	{
		map textures/q3r_building/stucco01.jpg
		rgbGen const ( 0.86 0.30 0.30 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/carousel_under
{
	qer_editorimage textures/q3r_building/stucco01.jpg
	{
		map textures/q3r_building/stucco01.jpg
		rgbGen const ( 0.95 0.85 0.60 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/brass
{
	qer_editorimage textures/q3r_metals/plate01.tga
	surfaceparm SURF_METAL
	{
		map textures/q3r_metals/plate01.tga
		rgbGen const ( 1.00 0.80 0.42 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/horse
{
	qer_editorimage textures/q3r_building/stucco01.jpg
	{
		map textures/q3r_building/stucco01.jpg
		rgbGen const ( 0.96 0.94 0.90 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/gatepost
{
	qer_editorimage textures/q3r_building/stucco01.jpg
	{
		map textures/q3r_building/stucco01.jpg
		rgbGen const ( 0.92 0.82 0.60 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/gate_sign
{
	qer_editorimage textures/q3r_metals/plate01.tga
	surfaceparm SURF_METAL
	{
		map textures/q3r_metals/plate01.tga
		rgbGen const ( 0.86 0.22 0.20 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/lamppost
{
	qer_editorimage textures/q3r_metals/plate01.tga
	surfaceparm SURF_METAL
	{
		map textures/q3r_metals/plate01.tga
		rgbGen const ( 0.20 0.28 0.24 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/steel_white
{
	qer_editorimage textures/q3r_metals/plate01.tga
	surfaceparm SURF_METAL
	{
		map textures/q3r_metals/plate01.tga
		rgbGen const ( 0.90 0.90 0.88 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/steel_red
{
	qer_editorimage textures/q3r_metals/cormetal03.tga
	surfaceparm SURF_METAL
	{
		map textures/q3r_metals/cormetal03.tga
		rgbGen const ( 0.95 0.30 0.24 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/wheel_rim
{
	qer_editorimage textures/q3r_metals/plate01.tga
	surfaceparm SURF_METAL
	{
		map textures/q3r_metals/plate01.tga
		rgbGen const ( 0.95 0.92 0.85 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/hub
{
	qer_editorimage textures/q3r_metals/plate01.tga
	surfaceparm SURF_METAL
	{
		map textures/q3r_metals/plate01.tga
		rgbGen const ( 0.40 0.40 0.42 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/gondola_r
{
	qer_editorimage textures/q3r_building/wellblech.jpg
	surfaceparm SURF_METAL
	{
		map textures/q3r_building/wellblech.jpg
		rgbGen const ( 0.85 0.22 0.18 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/gondola_g
{
	qer_editorimage textures/q3r_building/wellblech.jpg
	surfaceparm SURF_METAL
	{
		map textures/q3r_building/wellblech.jpg
		rgbGen const ( 0.22 0.62 0.30 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/gondola_b
{
	qer_editorimage textures/q3r_building/wellblech.jpg
	surfaceparm SURF_METAL
	{
		map textures/q3r_building/wellblech.jpg
		rgbGen const ( 0.20 0.40 0.82 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/gondola_y
{
	qer_editorimage textures/q3r_building/wellblech.jpg
	surfaceparm SURF_METAL
	{
		map textures/q3r_building/wellblech.jpg
		rgbGen const ( 0.92 0.74 0.16 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/deck
{
	qer_editorimage textures/base_floor/diamond2.jpg
	surfaceparm SURF_METAL
	{
		map textures/base_floor/diamond2.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/ramp_side
{
	qer_editorimage textures/q3r_building/concrete02.jpg
	{
		map textures/q3r_building/concrete02.jpg
		rgbGen const ( 0.80 0.78 0.74 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/rink
{
	qer_editorimage textures/q3r_road/asph02.jpg
	q3map_nonplanar
	surfaceparm SURF_METAL
	{
		map textures/q3r_road/asph02.jpg
		tcGen vector ( 0.010417 0 0 ) ( 0 0.010417 0 )
		rgbGen const ( 0.55 0.62 0.78 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/post_red
{
	qer_editorimage textures/q3r_metals/plate01.tga
	surfaceparm SURF_METAL
	{
		map textures/q3r_metals/plate01.tga
		rgbGen const ( 0.80 0.20 0.18 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/hall_ceiling
{
	qer_editorimage textures/q3r_building/wellblech.jpg
	surfaceparm SURF_METAL
	{
		map textures/q3r_building/wellblech.jpg
		rgbGen const ( 0.30 0.30 0.34 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/rail_rubber
{
	qer_editorimage textures/q3r_metals/plate01.tga
	{
		map textures/q3r_metals/plate01.tga
		rgbGen const ( 0.16 0.16 0.18 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/booth
{
	qer_editorimage textures/q3r_building/stucco01.jpg
	{
		map textures/q3r_building/stucco01.jpg
		rgbGen const ( 0.95 0.88 0.70 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/booth_top
{
	qer_editorimage textures/q3r_road/concrete2.jpg
	{
		map textures/q3r_road/concrete2.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/ghost_facade
{
	qer_editorimage textures/q3r_building/bricks06.jpg
	{
		map textures/q3r_building/bricks06.jpg
		rgbGen const ( 0.42 0.30 0.50 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/ghost_wall
{
	qer_editorimage textures/q3r_building/concrete02.jpg
	{
		map textures/q3r_building/concrete02.jpg
		rgbGen const ( 0.22 0.20 0.26 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/ghost_floor
{
	qer_editorimage textures/base_floor/clang_floor.jpg
	q3map_nonplanar
	surfaceparm SURF_METAL
	{
		map textures/base_floor/clang_floor.jpg
		tcGen vector ( 0.007812 0 0 ) ( 0 0.007812 0 )
		rgbGen const ( 0.30 0.28 0.34 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/ghost_roof
{
	qer_editorimage textures/q3r_metals/metrust01.tga
	surfaceparm SURF_METAL
	{
		map textures/q3r_metals/metrust01.tga
		rgbGen const ( 0.40 0.34 0.46 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/bulb_warm
{
	qer_editorimage textures/q3r_signage/white.jpg
	surfaceparm nomarks
	surfaceparm nonsolid
	surfaceparm trans
	surfaceparm nolightmap
	q3map_surfacelight 1200
	q3map_lightRGB 1.0 0.82 0.52
	{
		map textures/q3r_signage/white.jpg
		rgbGen const ( 1.0 0.82 0.52 )
	}
}

textures/q3r_funland/bulb_cold
{
	qer_editorimage textures/q3r_signage/white.jpg
	surfaceparm nomarks
	surfaceparm nonsolid
	surfaceparm trans
	surfaceparm nolightmap
	q3map_surfacelight 900
	q3map_lightRGB 0.88 0.92 1.0
	{
		map textures/q3r_signage/white.jpg
		rgbGen const ( 0.88 0.92 1.0 )
	}
}

textures/q3r_funland/bulb_red
{
	qer_editorimage textures/q3r_signage/white.jpg
	surfaceparm nomarks
	surfaceparm nonsolid
	surfaceparm trans
	surfaceparm nolightmap
	q3map_surfacelight 600
	q3map_lightRGB 1.0 0.12 0.1
	{
		map textures/q3r_signage/white.jpg
		rgbGen const ( 1.0 0.12 0.1 )
	}
}

textures/q3r_funland/bulb_green
{
	qer_editorimage textures/q3r_signage/white.jpg
	surfaceparm nomarks
	surfaceparm nonsolid
	surfaceparm trans
	surfaceparm nolightmap
	q3map_surfacelight 600
	q3map_lightRGB 0.15 1.0 0.35
	{
		map textures/q3r_signage/white.jpg
		rgbGen const ( 0.15 1.0 0.35 )
	}
}

textures/q3r_funland/bulb_purple
{
	qer_editorimage textures/q3r_signage/white.jpg
	surfaceparm nomarks
	surfaceparm nonsolid
	surfaceparm trans
	surfaceparm nolightmap
	q3map_surfacelight 600
	q3map_lightRGB 0.65 0.2 1.0
	{
		map textures/q3r_signage/white.jpg
		rgbGen const ( 0.65 0.2 1.0 )
	}
}

textures/q3r_funland/bulb_blue
{
	qer_editorimage textures/q3r_signage/white.jpg
	surfaceparm nomarks
	surfaceparm nonsolid
	surfaceparm trans
	surfaceparm nolightmap
	q3map_surfacelight 600
	q3map_lightRGB 0.25 0.45 1.0
	{
		map textures/q3r_signage/white.jpg
		rgbGen const ( 0.25 0.45 1.0 )
	}
}

textures/q3r_funland/sign_funland
{
	qer_editorimage textures/q3r_funland/sign_funland.jpg
	surfaceparm nomarks
	q3map_surfacelight 180
	q3map_lightImage textures/q3r_funland/sign_funland_glow.jpg
	{
		map textures/q3r_funland/sign_funland.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
	{
		map textures/q3r_funland/sign_funland_glow.jpg
		blendFunc GL_ONE GL_ONE
		rgbGen wave sin 0.9 0.1 0 0.6
	}
}

textures/q3r_funland/sign_autoscooter
{
	qer_editorimage textures/q3r_funland/sign_autoscooter.jpg
	surfaceparm nomarks
	q3map_surfacelight 180
	q3map_lightImage textures/q3r_funland/sign_autoscooter_glow.jpg
	{
		map textures/q3r_funland/sign_autoscooter.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
	{
		map textures/q3r_funland/sign_autoscooter_glow.jpg
		blendFunc GL_ONE GL_ONE
		rgbGen wave sin 0.9 0.1 0 0.6
	}
}

textures/q3r_funland/sign_geisterbahn
{
	qer_editorimage textures/q3r_funland/sign_geisterbahn.jpg
	surfaceparm nomarks
	q3map_surfacelight 180
	q3map_lightImage textures/q3r_funland/sign_geisterbahn_glow.jpg
	{
		map textures/q3r_funland/sign_geisterbahn.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
	{
		map textures/q3r_funland/sign_geisterbahn_glow.jpg
		blendFunc GL_ONE GL_ONE
		rgbGen wave sin 0.9 0.1 0 0.6
	}
}

textures/q3r_funland/sign_schiessbude
{
	qer_editorimage textures/q3r_funland/sign_schiessbude.jpg
	surfaceparm nomarks
	q3map_surfacelight 180
	q3map_lightImage textures/q3r_funland/sign_schiessbude_glow.jpg
	{
		map textures/q3r_funland/sign_schiessbude.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
	{
		map textures/q3r_funland/sign_schiessbude_glow.jpg
		blendFunc GL_ONE GL_ONE
		rgbGen wave sin 0.9 0.1 0 0.6
	}
}

textures/q3r_funland/sign_imbiss
{
	qer_editorimage textures/q3r_funland/sign_imbiss.jpg
	surfaceparm nomarks
	q3map_surfacelight 180
	q3map_lightImage textures/q3r_funland/sign_imbiss_glow.jpg
	{
		map textures/q3r_funland/sign_imbiss.jpg
		rgbGen identity
	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
	{
		map textures/q3r_funland/sign_imbiss_glow.jpg
		blendFunc GL_ONE GL_ONE
		rgbGen wave sin 0.9 0.1 0 0.6
	}
}

textures/q3r_funland/sign_frame
{
	qer_editorimage textures/q3r_metals/plate01.tga
	surfaceparm SURF_METAL
	{
		map textures/q3r_metals/plate01.tga
		rgbGen const ( 0.22 0.18 0.16 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/wire
{
	qer_editorimage textures/q3r_signage/white.jpg
	surfaceparm nonsolid
	surfaceparm trans
	surfaceparm nomarks
	surfaceparm nolightmap
	{
		map textures/q3r_signage/white.jpg
		rgbGen const ( 0.06 0.06 0.06 )
	}
}

textures/q3r_funland/horse_mane
{
	qer_editorimage textures/q3r_building/stucco01.jpg
	{
		map textures/q3r_building/stucco01.jpg
		rgbGen const ( 0.55 0.36 0.20 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

textures/q3r_funland/horse_saddle
{
	qer_editorimage textures/q3r_building/stucco01.jpg
	{
		map textures/q3r_building/stucco01.jpg
		rgbGen const ( 0.80 0.16 0.14 )

	}
	{
		map $lightmap
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen identity
	}
}

models/mapobjects/q3r_funland/ferris_bulb
{
	qer_editorimage models/mapobjects/q3r_funland/ferris_bulb.jpg
	surfaceparm nomarks
	{
		map models/mapobjects/q3r_funland/ferris_bulb.jpg
		rgbGen wave sin 0.92 0.08 0 0.4
	}
}

textures/q3r_funland/boundary
{
	qer_trans 0.15
	// invisible but SOLID (Bullet only takes solid brushes); keeps cars in the park
	surfaceparm nodraw
	surfaceparm nolightmap
	surfaceparm trans
	surfaceparm nomarks
	surfaceparm noimpact
	surfaceparm detail
}
