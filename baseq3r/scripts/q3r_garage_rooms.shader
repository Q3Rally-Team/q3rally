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
