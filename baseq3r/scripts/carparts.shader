// Q3Rally: parts added to low-poly car bodies (tools/carbuild/remaster/parts.py)

// exhaust tips
models/carparts/chrome
{
	{
		map $dynamicreflection
		tcGen environment
		rgbGen lightingDiffuse
	}
	{
		map models/rims/machined.tga
		blendFunc GL_ONE GL_ONE
		rgbGen const ( 0.08 0.08 0.08 )
	}
}

// inside an exhaust tip
models/carparts/soot
{
	{
		map $whiteimage
		rgbGen const ( 0.035 0.032 0.03 )
	}
}

// door mirror glass
models/carparts/mirror
{
	{
		map $dynamicreflection
		tcGen environment
		rgbGen const ( 0.75 0.78 0.82 )
	}
}

// round wheel arch liners (remaster.py)
models/carparts/liner
{
	{
		map $whiteimage
		rgbGen lightingDiffuse
	}
	{
		map $whiteimage
		blendFunc GL_DST_COLOR GL_ZERO
		rgbGen const ( 0.09 0.09 0.09 )
	}
}
