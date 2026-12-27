// Hot Potato: the bomb cgame floats over the carrier (cg_hotpotato.c).
// Model and textures: tools/hotpotato/make_hotpotato_assets.py.

models/hotpotato/bomb_body
{
	qer_editorimage models/hotpotato/bomb_body.tga
	{
		map models/hotpotato/bomb_body.tga
		rgbGen lightingDiffuse
	}
	{
		map models/mapobjects/koth/crown_env.tga
		tcGen environment
		blendFunc GL_ONE GL_ONE
		rgbGen const ( 0.22 0.22 0.24 )
	}
}

models/hotpotato/bomb_cap
{
	qer_editorimage models/hotpotato/bomb_cap.tga
	{
		map models/hotpotato/bomb_cap.tga
		rgbGen lightingDiffuse
	}
	{
		map models/mapobjects/koth/crown_env.tga
		tcGen environment
		blendFunc GL_ONE GL_ONE
		rgbGen const ( 0.5 0.38 0.16 )
	}
}

models/hotpotato/bomb_fuse
{
	qer_editorimage models/hotpotato/bomb_fuse.tga
	cull none
	{
		map models/hotpotato/bomb_fuse.tga
		rgbGen lightingDiffuse
	}
}

// The bomb shield pickup (models/hotpotato/shield.md3, g_hotpotato.c).
models/hotpotato/shield_bubble
{
	qer_editorimage models/hotpotato/shield_shell.tga
	cull none
	deformVertexes wave 100 sin 0 0.6 0 0.8
	{
		map models/hotpotato/shield_shell.tga
		blendFunc GL_ONE GL_ONE
		tcGen environment
		tcMod scroll 0.3 0.1
		rgbGen const ( 0.5 0.5 0.5 )
	}
}

models/hotpotato/shield_sign
{
	qer_editorimage models/hotpotato/shield_sign.tga
	{
		map models/hotpotato/shield_sign.tga
		rgbGen identity
	}
}

// The shell round a car the bomb can't reach (cg_hotpotato.c): cyan, so it
// reads apart from the NOS shell's light blue and the red of the bomb.
hotpotato/shieldshell
{
	deformVertexes wave 100 sin 2 0 0 0
	{
		map models/hotpotato/shield_shell.tga
		blendFunc GL_ONE GL_ONE
		tcGen environment
		tcMod rotate 30
		tcMod scroll 1 0.1
		rgbGen wave sin 0.55 0.15 0 1.2
	}
}
