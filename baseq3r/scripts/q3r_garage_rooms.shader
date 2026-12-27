// The rooms of the garage and the Paintshop: what lies on the floor of their
// 3D scenes (q3_ui/ui_players.c). The images come from
// tools/ui_webstyle/build_ui_art.py. None of them writes depth; the sort
// keeps them in order: grate, light, turntable, shadows and numbers.

menu/ui/room_grate
{
	nopicmip
	cull none
	sort 5
	{
		map menu/ui/web_grate.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

menu/ui/room_turntable
{
	nopicmip
	nomipmaps
	cull none
	sort 7
	{
		clampmap menu/ui/web_turntable.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

// The winter disc sits between the metal and the contact shadow.
menu/ui/winter_disc
{
	nopicmip
	cull none
	sort 7.5
	{
		clampmap menu/ui/winter_disc.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

menu/ui/winter_powder
{
	nopicmip
	polygonOffset
	sort 9
	// Illuminate the bulk beneath the granular surface. At full depth the
	// cap obscures the paint even along its curved edges.
	{
		clampmap menu/ui/web_ramp_h.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen lightingDiffuse
		alphaGen entity
	}
	{
		map menu/ui/winter_powder.png
		tcGen vector ( 0.016 0 0 ) ( 0 0.016 0 )
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen entity
		alphaGen snow
	}
}

menu/ui/winter_flake
{
	nopicmip
	entityMergable
	cull none
	sort 10
	{
		clampmap menu/ui/winter_flake.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

menu/ui/spring_disc
{
	nopicmip
	cull none
	sort 7.5
	{
		clampmap menu/ui/spring_disc.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

menu/ui/spring_petal
{
	nopicmip
	entityMergable
	cull none
	sort 10
	{
		clampmap menu/ui/spring_petal.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

menu/ui/summer_disc
{
	nopicmip
	cull none
	sort 7.5
	{
		clampmap menu/ui/summer_disc.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

menu/ui/summer_mote
{
	nopicmip
	entityMergable
	cull none
	sort 10
	{
		clampmap menu/ui/summer_mote.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

menu/ui/autumn_disc
{
	nopicmip
	cull none
	sort 7.5
	{
		clampmap menu/ui/autumn_disc.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

menu/ui/autumn_leaf
{
	nopicmip
	entityMergable
	cull none
	sort 10
	{
		clampmap menu/ui/autumn_leaf.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

menu/ui/showroom_clouds
{
	nopicmip
	nomipmaps
	{
		map menu/ui/showroom_clouds.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

menu/ui/showroom_lightning
{
	nopicmip
	nomipmaps
	{
		clampmap menu/ui/showroom_lightning.png
		blendFunc GL_SRC_ALPHA GL_ONE
		rgbGen vertex
		alphaGen vertex
	}
}

menu/ui/showroom_weather_sheen
{
	nopicmip
	cull none
	sort 7.7
	{
		clampmap menu/ui/web_glow.png
		blendFunc GL_SRC_ALPHA GL_ONE
		rgbGen vertex
		alphaGen vertex
	}
}

menu/ui/showroom_weather_mist
{
	nopicmip
	cull none
	sort 9.8
	{
		clampmap menu/ui/web_glow.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

menu/ui/room_shadow
{
	nopicmip
	nomipmaps
	cull none
	sort 8
	{
		clampmap menu/ui/web_softshadow.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

menu/ui/room_numbers
{
	nopicmip
	cull none
	sort 8
	{
		clampmap menu/ui/web_baynumbers.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

menu/ui/room_glow
{
	nopicmip
	nomipmaps
	cull none
	sort 6
	{
		clampmap menu/ui/web_glow.png
		blendFunc GL_SRC_ALPHA GL_ONE
		rgbGen vertex
		alphaGen vertex
	}
}

// flat color from the vertices, as bright on every display (rgbGen vertex
// follows the overbright setting, exactVertex doubles with it)
menu/ui/room_solid
{
	nopicmip
	cull none
	{
		map $whiteimage
		rgbGen vertex
	}
}

// the Paintshop's booth: walls, ceiling and light panels, seen from inside
// only (the default culling hides them from outside when the camera zooms
// out of the booth)
menu/ui/room_wall
{
	nopicmip
	{
		map $whiteimage
		rgbGen vertex
	}
}

// ---------------------------------------------------------------------------
// Showroom weather (q3_ui/ui_players.c): the view multiplied by the room's
// light after the car, the car's own lights, sun shafts, ripples and fog
// ---------------------------------------------------------------------------

menu/ui/showroom_shade
{
	nopicmip
	cull none
	sort 9.5
	{
		map $whiteimage
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen vertex
	}
}

menu/ui/showroom_flash
{
	nopicmip
	cull none
	sort 9.6
	{
		map $whiteimage
		blendFunc GL_SRC_ALPHA GL_ONE
		rgbGen vertex
		alphaGen vertex
	}
}

menu/ui/showroom_veil
{
	nopicmip
	cull none
	sort 9.85
	{
		map $whiteimage
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

menu/ui/showroom_lamp
{
	nopicmip
	nomipmaps
	cull none
	sort 9.7
	{
		clampmap menu/ui/web_glow.png
		blendFunc GL_SRC_ALPHA GL_ONE
		rgbGen vertex
		alphaGen vertex
	}
}

menu/ui/showroom_pool
{
	nopicmip
	nomipmaps
	cull none
	sort 9.7
	{
		clampmap menu/ui/showroom_pool.png
		blendFunc GL_SRC_ALPHA GL_ONE
		rgbGen vertex
		alphaGen vertex
	}
}

menu/ui/showroom_beam
{
	nopicmip
	nomipmaps
	cull none
	sort 9.7
	{
		clampmap menu/ui/showroom_beam.png
		blendFunc GL_SRC_ALPHA GL_ONE
		rgbGen vertex
		alphaGen vertex
	}
}

menu/ui/showroom_shaft
{
	nopicmip
	nomipmaps
	cull none
	sort 9.4
	{
		clampmap menu/ui/showroom_shaft.png
		blendFunc GL_SRC_ALPHA GL_ONE
		rgbGen vertex
		alphaGen vertex
	}
}

menu/ui/showroom_ripple
{
	nopicmip
	cull none
	sort 7.9
	{
		clampmap menu/ui/showroom_ripple.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

menu/ui/showroom_star
{
	nopicmip
	nomipmaps
	{
		clampmap menu/ui/winter_flake.png
		blendFunc GL_SRC_ALPHA GL_ONE
		rgbGen vertex
		alphaGen vertex
	}
}
