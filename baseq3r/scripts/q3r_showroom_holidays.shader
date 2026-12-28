models/showroom/holiday_prop
{
	nopicmip
	{
		map models/showroom/holiday_palette.png
		rgbGen lightingDiffuse
	}
}

models/showroom/holiday_lights
{
	nopicmip
	{
		map models/showroom/holiday_palette.png
		rgbGen wave sin 0.87 0.13 0 0.9
	}
}

models/showroom/holiday_lights_alt
{
	nopicmip
	{
		map models/showroom/holiday_palette.png
		rgbGen wave sin 0.84 0.16 0.45 0.9
	}
}

models/showroom/holiday_fire
{
	nopicmip
	{
		map models/showroom/holiday_palette.png
		rgbGen wave noise 0.91 0.09 0 3
	}
}

models/showroom/pumpkin_skin
{
	nopicmip
	{
		clampmap models/showroom/pumpkin.png
		alphaFunc GE128
		rgbGen lightingDiffuse
	}
}

menu/ui/christmas_drift
{
	nopicmip
	cull none
	sort 7.3
	{
		clampmap menu/ui/web_softshadow.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}

models/showroom/confetti
{
	nopicmip
	cull none
	sort 7.3
	{
		clampmap models/showroom/confetti.png
		blendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA
		rgbGen vertex
		alphaGen vertex
	}
}
