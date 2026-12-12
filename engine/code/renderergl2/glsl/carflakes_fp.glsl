// Q3Rally Paintshop: metallic and pearl flakes in the car paint, see
// RB_CarFlakesPass in tr_shade.c
//
// Drawn premultiplied (GL_ONE, GL_ONE_MINUS_SRC_ALPHA) over the paint after
// its clear coat, only where
// the flake mask says there is paint (no stickers, numbers or trim). The
// flakes sit in a grid in model space (0.2 units), about half of the cells
// hold one, each tilted its own way: it flashes when the sun (the light at
// the car) or the surroundings (the car reflection cube map) mirror in it.
// Far away a flake is smaller than a pixel, then their average shows as a
// soft sheen instead, so they do not flicker. Metallic flakes are tinted
// by the paint, pearl flakes shift their colour with the angle and the
// paint gets a faint pearl sheen at the edges.

uniform sampler2D   u_DiffuseMap;	// the paint
uniform sampler2D   u_LightMap;		// the flake mask
uniform sampler2D   u_ShadowMap;	// the sun shadow of the main view
uniform samplerCube u_CubeMap;

uniform vec3   u_ViewOrigin;
uniform vec4   u_Color;				// x = finish (1 metallic, 2 pearl), y = strength, z = 1 with the cube map, w = sun ambient (< 0: no sun shadow)
uniform vec3   u_AmbientLight;
uniform vec3   u_DirectedLight;

varying vec2   var_TexCoords;
varying vec3   var_ModelPos;
varying vec3   var_Position;
varying vec3   var_Normal;
varying vec3   var_LightDir;

float Hash(vec3 p)
{
	p = fract(p * vec3(0.1031, 0.1030, 0.0973));
	p += dot(p, p.yxz + 33.33);
	return fract((p.x + p.y) * p.z);
}

void main()
{
	float mask = texture2D(u_LightMap, var_TexCoords).r;
	if (mask < 0.02)
		discard;

	vec3  paint = texture2D(u_DiffuseMap, var_TexCoords).rgb;
	vec3  N = normalize(var_Normal);
	vec3  V = normalize(u_ViewOrigin - var_Position);
	vec3  L = normalize(var_LightDir);
	vec3  H = normalize(L + V);
	float NL = max(dot(N, L), 0.0);
	float facing = clamp(dot(N, V), 0.0, 1.0);
	bool  pearl = u_Color.x > 1.5;

	// the sun only where the main view's shadow map says it shines
	vec3 sunLight = u_DirectedLight;
	if (u_Color.w >= 0.0)
	{
		vec4 sh = texture2D(u_ShadowMap, gl_FragCoord.xy * r_FBufScale);
		sunLight *= sh.r * sh.g;
	}

	// the flake of this cell: where it sits, how big, how it is tilted
	vec3  q = var_ModelPos * 5.0;
	vec3  c = floor(q);
	vec3  centre = vec3(Hash(c), Hash(c + 3.1), Hash(c + 7.7)) * 0.6 + 0.2;
	float shape = (1.0 - smoothstep(0.16, 0.26, length(fract(q) - centre))) * step(Hash(c + 11.3), 0.8);
	vec3  tilt = vec3(Hash(c + 13.1), Hash(c + 17.3), Hash(c + 19.9)) * 2.0 - 1.0;
	vec3  Nf = normalize(N + tilt * 0.55);

	// the sun mirrored in it, the surroundings in some
	float sun = pow(max(dot(Nf, H), 0.0), 140.0) * NL;
	vec3  env = u_AmbientLight * 0.6;
	if (u_Color.z > 0.5)
	{
		vec3 R = reflect(-V, Nf);
#if __VERSION__ >= 130
		env = textureCubeLod(u_CubeMap, -R, 0.0).rgb;
#else
		env = textureCube(u_CubeMap, -R).rgb;
#endif
	}
	vec3 sparkle = sunLight * sun * 8.0 + env * 0.9 * step(0.4, Hash(c + 23.0)) * (0.4 + 0.6 * Hash(c + 31.0));

	// smaller than a pixel: their average, a soft sheen around the sun's highlight
	float cellsPerPixel = length(fwidth(q));
	float sharp = 1.0 - smoothstep(0.45, 1.3, cellsPerPixel);
	vec3  sheen = sunLight * pow(max(dot(N, H), 0.0), 18.0) * NL * 0.25;

	// the grain of the flakes and the flop: brighter seen straight on,
	// darker towards the edges (only brightening here, the pass adds)
	vec3  lit = u_AmbientLight + sunLight * NL;
	float grain = Hash(c + 37.0) * sharp + 0.5 * (1.0 - sharp);

	vec3 tint, color;
	if (pearl)
	{
		// the colour turns with the angle and from flake to flake
		vec3 shift = 0.5 + 0.5 * cos(6.2831 * (vec3(0.0, 0.33, 0.67) + facing * 1.3 + Hash(c + 29.0) * 0.25));
		tint = mix(vec3(1.0), shift, 0.65);
		color = (sparkle * shape * sharp + sheen * (1.6 - sharp)) * tint;
		color += lit * 0.12 * facing * grain;
	}
	else
	{
		tint = mix(paint * 1.8, vec3(1.0), 0.4);
		color = (sparkle * shape * sharp + sheen * (1.6 - sharp)) * tint;
		color += paint * lit * (0.3 * facing * facing + 0.5 * grain * shape * sharp);
	}

	// metallic paint darkens towards the edges (the flop); pearl turns into
	// its shifting pastel colour there
	float flop = 0.4 * pow(1.0 - facing, 1.5);
	if (pearl)
	{
		vec3 edge = 0.5 + 0.5 * cos(6.2831 * (vec3(0.0, 0.33, 0.67) + facing * 1.3 + 0.15));
		flop = 0.12 + 0.4 * (1.0 - facing) * (1.0 - facing);
		color += mix(paint, edge, 0.7) * lit * flop;
	}

	gl_FragColor = vec4(color, flop) * mask * min(u_Color.y, 1.0) + vec4(color * mask * max(u_Color.y - 1.0, 0.0), 0.0);
}
