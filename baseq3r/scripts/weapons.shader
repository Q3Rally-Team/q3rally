// ------------------------------------------------------------
// Shaders for Q3Rally Weapons - rewritten by P3rlE
// based on all weapons_xxx.shader files
// ------------------------------------------------------------

// ------------------------------------------------------------
// 1.BigFuckingGun
// ------------------------------------------------------------

BFGNexus
{
	deformVertexes autoSprite
	{
		clampmap models/weaphits/bfg.tga
		blendfunc add
		tcMod rotate 999
	}
	{
		clampmap models/weaphits/bfg3.tga
		blendfunc add
		rgbGen const ( 0.188235 0.247059 0.180392 )
		tcMod rotate 700
		tcMod stretch sin 1.3 0.3 0 4 
	}
	{
		clampmap models/weaphits/bfg2.tga
		blendfunc add
		rgbGen const ( 0.254902 0.352941 0.227451 )
		tcMod rotate 244
		tcMod stretch sin 1.3 0.3 0 4 
	}
}

BFGTrail
{
	cull disable
	{
		clampmap models/weaphits/bfg2.tga
		blendfunc add
		rgbGen const ( 0.694118 0.694118 0.694118 )
		tcMod rotate 1522
	}
	{
		clampmap models/weaphits/bfg2.tga
		blendfunc add
		rgbGen const ( 0.286275 0.54902 0.25098 )
		tcMod rotate -1222
		tcMod stretch sin 1.3 0.3 0 4 
	}
}

// ------------------------------------------------------------
// 2.Lightning Gun
// ------------------------------------------------------------

lightningBoltnew
{
	cull disable
	{
		animmap 30 textures/oafx/lbeam3.tga textures/oafx/lbeam4.tga textures/oafx/lbeam5.tga textures/oafx/lbeam6.tga textures/oafx/lbeam7.tga textures/oafx/lbeam8.tga textures/oafx/lbeam5.tga textures/oafx/lbeam7.tga 
		blendfunc add
		tcMod scroll -1 0
	}
}

models/weaphits/electric
{
	cull none
	
	{
		clampmap models/weaphits/electric.jpg
		blendFunc GL_ONE GL_ONE
                rgbgen wave triangle .8 2 0 9
                tcMod rotate 360
	}	
        {
		clampmap models/weaphits/electric.jpg
		blendFunc GL_ONE GL_ONE
                rgbgen wave triangle 1 1.4 0 9.5
                tcMod rotate -202
	}	
	
}

// ------------------------------------------------------------
// 3.Flamethrower
// ------------------------------------------------------------

textures/sfx/xflame2
{

	//	*************************************************
	//	*      	Yellow Flame Surface Light 5500		*
	//	*      	April 30 1999				*	
	//	*	Please Comment Changes			*
	//	*************************************************
	
	surfaceparm nomarks
	surfaceparm nolightmap
	cull none
	q3map_surfacelight 5500
	qer_editorimage textures/sfx/flame1.tga

	{
		animMap 10 textures/sfx/flame1.tga textures/sfx/flame2.tga textures/sfx/flame3.tga textures/sfx/flame4.tga textures/sfx/flame5.tga textures/sfx/flame6.tga textures/sfx/flame7.tga textures/sfx/flame8.tga
		blendFunc GL_ONE GL_ONE
		rgbGen wave inverseSawtooth 0 1 0 10
		
	}	
	{
		animMap 10 textures/sfx/flame2.tga textures/sfx/flame3.tga textures/sfx/flame4.tga textures/sfx/flame5.tga textures/sfx/flame6.tga textures/sfx/flame7.tga textures/sfx/flame8.tga textures/sfx/flame1.tga
		blendFunc GL_ONE GL_ONE
		rgbGen wave sawtooth 0 1 0 10
	}	

	{
		map textures/sfx/flameball.tga
		blendFunc GL_ONE GL_ONE
		rgbGen wave sin .6 .2 0 .6	
	}

}

// ------------------------------------------------------------
// 4.Chainsaw
// ------------------------------------------------------------

// ------------------------------------------------------------
// 5.Grenadelauncher
// ------------------------------------------------------------

models/weapons2/grenadel/grenadel
{
	{
		map models/weapons2/grenadel/grenadel.tga
		rgbGen lightingDiffuse

	}
	{
		map models/weapons2/grenadel/chromey.tga
		rgbGen lightingDiffuse
		tcGen environment 
		blendfunc add
	}
	{
		map models/weapons2/grenadel/grenadel.tga
		rgbGen lightingDiffuse
		blendfunc blend
	}
}

 
// ------------------------------------------------------------
// 6.Machinegun
// ------------------------------------------------------------

models/weapons2/shells/mgunshell
{
	cull disable
	{
		map models/weapons2/shells/mgunshell.tga
		rgbGen lightingDiffuse
		
	}
}

models/weapons2/shells/mgunshell_2
{
	deformVertexes autosprite
    {
        clampmap models/weapons2/shells/mgunshell_2
        rgbGen lightingDiffuse
	blendFunc blend
	tcMod scale 1.4 1.4
    }

}

shellCase
{
	cull disable
	{
		map models/weapons2/shells/sgunshell.tga
		rgbGen lightingDiffuse
	}
	{
		map models/weapons2/shells/mgunshell.tga
		blendfunc add
		rgbGen lightingDiffuse
		tcGen environment 
	}
	{
		map models/weapons2/shells/sgunshell.tga
		blendfunc blend
		rgbGen lightingDiffuse
	}
}

// ------------------------------------------------------------
// 7.Plasmagun
// ------------------------------------------------------------

 
// ------------------------------------------------------------
// 8.Railgun
// ------------------------------------------------------------

// ------------------------------------------------------------
// 9.Rocketlauncher
// ------------------------------------------------------------

rocketThrust
{
	// draws nothing: the rocket has no flame (no stage, no "stage with no image")
	surfaceparm nodraw
}
rocketFlare
{
	deformVertexes autosprite
	{
		map textures/oafx/rocketflare.jpg
		blendfunc add
		
	}
	
}

// ------------------------------------------------------------
// 10.Shotgun
// ------------------------------------------------------------

models/weapons2/shells/sgunshell_2
{
	deformVertexes autosprite
    {
        map models/weapons2/shells/sgunshell_2
        rgbGen lightingDiffuse
	blendFunc blend
    }

}

//The "fuzz" cone, used only for the _1 LOD mesh in subsitution
//Only seen in highest LOD mesh for some more soft detail
//Muzzfuzzes for highest detail muzzleflash, four of them for maximum variance
// ------------------------------------------------------------
// 11.Rearfire Flametrail
// ------------------------------------------------------------

models/rearfire/flametrail03
{
//	deformVertexes autoSprite	
        {
		clampmap models/mapobjects/barrel/barrel2fx.jpg
		blendFunc GL_ONE GL_ONE
                rgbGen const ( 1 0.75 0 )
                // rgbgen wave triangle 1 1.4 0 9.5
                tcMod rotate 200
	}	
        {
		clampmap models/mapobjects/barrel/barrel2fx.jpg
		blendFunc GL_ONE GL_ONE
                rgbGen const ( 1 0.75 0 )
                // rgbgen wave triangle 1 1 0 8.7
                tcMod rotate -100
	}	
	
}

models/rearfire/flametrail02
{
	
	surfaceparm nomarks
	surfaceparm nolightmap
	cull none

	{
		animMap 10 textures/sfx/flame1.tga textures/sfx/flame2.tga textures/sfx/flame3.tga textures/sfx/flame4.tga textures/sfx/flame5.tga textures/sfx/flame6.tga textures/sfx/flame7.tga textures/sfx/flame8.tga
		blendFunc GL_ONE GL_ONE
		rgbGen wave inverseSawtooth 0 1 0 10
		
	}	
	{
		animMap 10 textures/sfx/flame2.tga textures/sfx/flame3.tga textures/sfx/flame4.tga textures/sfx/flame5.tga textures/sfx/flame6.tga textures/sfx/flame7.tga textures/sfx/flame8.tga textures/sfx/flame1.tga
		blendFunc GL_ONE GL_ONE
		rgbGen wave sawtooth 0 1 0 10
	}	

	{
		map textures/sfx/flameball.tga
		blendFunc GL_ONE GL_ONE
                rgbGen const ( 1 0.75 0 )
	}

}

models/rearfire/flametrail01
{
	
	surfaceparm nomarks
	surfaceparm nolightmap
	cull none

	{
		animMap 10 textures/sfx/flame1.tga textures/sfx/flame2.tga textures/sfx/flame3.tga textures/sfx/flame4.tga textures/sfx/flame5.tga textures/sfx/flame6.tga textures/sfx/flame7.tga textures/sfx/flame8.tga
		blendFunc GL_ONE GL_ONE
		rgbGen wave inverseSawtooth 0 1 0 10
		
	}	
	{
		animMap 10 textures/sfx/flame2.tga textures/sfx/flame3.tga textures/sfx/flame4.tga textures/sfx/flame5.tga textures/sfx/flame6.tga textures/sfx/flame7.tga textures/sfx/flame8.tga textures/sfx/flame1.tga
		blendFunc GL_ONE GL_ONE
		rgbGen wave sawtooth 0 1 0 10
	}	

	{
		map textures/sfx/flameball.tga
		blendFunc GL_ONE GL_ONE
                rgbGen const ( 1 0.75 0 )
	}

}

// ------------------------------------------------------------
// 12.Rearfire Bioweapon
// ------------------------------------------------------------

gfx/damage/bio_mark
{
	polygonOffset
	{
		map gfx/damage/bio_mark.tga
		blendFunc GL_ZERO GL_ONE_MINUS_SRC_COLOR
//          tcmod rotate 011
//          tcmod turb .999 .02 1 .1
		rgbGen exactVertex
	}
	{
		map gfx/damage/biomark_glow.tga
		blendFunc add
//          tcmod rotate 011
//          tcmod turb .999 .02 1 .1
		rgbGen exactVertex
//		rgbGen wave sin 1 .5 1 1
	}

}

// ------------------------------------------------------------
// 13.Rearfire Oilmarks
// ------------------------------------------------------------
// Definition moved to gfx.shader

// ------------------------------------------------------------
// 14.Rearfire Flameballs
// ------------------------------------------------------------

sprites/flameball
{
	cull disable
	{
		clampmap sprites/flameball.tga
		blendfunc GL_ONE GL_ONE
                tcMod rotate 931
	}
}

