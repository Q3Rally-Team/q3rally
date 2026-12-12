// Q3Rally: dirt, wet paint and snow on a car, see RB_CarDirtPass in tr_shade.c
//
// Drawn over the opaque surfaces of a car body or wheel after their stages
// (depth equal), premultiplied: blendFunc GL_ONE GL_ONE_MINUS_SRC_ALPHA.
// The layers, from the paint up:
//
// - wet paint: a little darker, a stronger reflection and drops (streaks
//   on the sides) that catch the light;
// - rubber: tyre rubber, tar and brake dust from the road, a dark film low
//   on the body with tar spots, all over the wheels;
// - dirt: from the bottom up, more at the rear and the sides, in blotches
//   and splatter; it covers more of the car the dirtier it is. Dry dust is
//   light and matt, mud dark, wet and shiny;
// - snow: on the parts facing up (roof, bonnet, boot), in drifts.
//
// Windows and lamp glass (u_CarDirtPart 2) are heated: no snow, no rubber,
// only a thin film of dust and the drops.
//
// Everything is placed in model space (x forward, z up), so it sticks to
// the car and works with every car model and paint without textures. The
// colours are lit like rgbGen lightingdiffuse (the light grid at the car)
// and darkened by the sun shadow.

uniform sampler2D   u_ShadowMap;
uniform samplerCube u_CubeMap;

uniform vec3   u_ViewOrigin;
uniform vec4   u_CarDirt;			// x = dirt, y = wet, z = snow, w = rubber
uniform float  u_CarDirtPart;		// 0 body, 1 wheel, 2 glass
uniform vec4   u_CarDirtColor;		// rgb = colour of the dirt, a = mud
uniform vec4   u_CarBoundsMin;		// xyz = model bounds, w = sun ambient (< 0: no sun shadow)
uniform vec4   u_CarBoundsMax;		// xyz = model bounds, w = 1 with the car reflection cube map
uniform vec3   u_AmbientLight;
uniform vec3   u_DirectedLight;
uniform vec3   u_ModelLightDir;

varying vec3   var_ModelPos;
varying vec3   var_ModelNormal;
varying vec3   var_Position;
varying vec3   var_Normal;

float Hash(vec3 p)
{
	p = fract(p * vec3(0.1031, 0.1030, 0.0973));
	p += dot(p, p.yxz + 33.33);
	return fract((p.x + p.y) * p.z);
}

float Noise(vec3 p)
{
	vec3 i = floor(p);
	vec3 f = fract(p);
	vec3 u = f * f * (3.0 - 2.0 * f);

	return mix(mix(mix(Hash(i),                   Hash(i + vec3(1.0, 0.0, 0.0)), u.x),
	               mix(Hash(i + vec3(0.0, 1.0, 0.0)), Hash(i + vec3(1.0, 1.0, 0.0)), u.x), u.y),
	           mix(mix(Hash(i + vec3(0.0, 0.0, 1.0)), Hash(i + vec3(1.0, 0.0, 1.0)), u.x),
	               mix(Hash(i + vec3(0.0, 1.0, 1.0)), Hash(i + vec3(1.0, 1.0, 1.0)), u.x), u.y), u.z);
}

// the octaves turned against each other, so the lattice of the value noise
// does not show as straight edges
const mat3 Turn = mat3( 0.00,  0.80,  0.60,
                       -0.80,  0.36, -0.48,
                       -0.60, -0.48,  0.64);

float Fbm(vec3 p)
{
	float n = Noise(p) * 0.5;
	p = Turn * p * 2.03;
	n += Noise(p) * 0.3;
	p = Turn * p * 2.01;
	return n + Noise(p) * 0.2;
}

// drops: a few cells of a grid hold one round drop each
float Drops(vec3 q, float density)
{
	vec3  c = floor(q);
	vec3  f = fract(q);
	vec3  o = vec3(Hash(c + 1.3), Hash(c + 2.7), Hash(c + 5.1)) * 0.5 + 0.25;
	float r = 0.12 + 0.1 * Hash(c + 7.9);

	return step(Hash(c), density) * (1.0 - smoothstep(r * 0.5, r, length(f - o)));
}

// what the surface reflects: the car reflection cube map, or the light
vec3 Environment(vec3 N, vec3 V, vec3 light)
{
	if (u_CarBoundsMax.w > 0.5)
	{
		vec3 R = reflect(-V, N);
#if __VERSION__ >= 130
		return textureCubeLod(u_CubeMap, -R, 1.0).rgb;
#else
		return textureCube(u_CubeMap, -R, 1.0).rgb;
#endif
	}
	return light * 0.6;
}

void main()
{
	vec3  p = var_ModelPos;
	vec3  Nm = normalize(var_ModelNormal);
	vec3  N = normalize(var_Normal);
	vec3  V = normalize(u_ViewOrigin - var_Position);
	vec3  size = max(u_CarBoundsMax.xyz - u_CarBoundsMin.xyz, vec3(1.0));
	vec3  rel = clamp((p - u_CarBoundsMin.xyz) / size, 0.0, 1.0);
	bool  wheel = u_CarDirtPart > 0.5 && u_CarDirtPart < 1.5;
	bool  glass = u_CarDirtPart > 1.5;

	float dirt = u_CarDirt.x;
	float wet  = u_CarDirt.y;
	float snow = u_CarDirt.z;
	float mud  = u_CarDirtColor.a;
	float rubber = glass ? 0.0 : u_CarDirt.w;

	// lit like the paint, darkened by the sun shadow
	vec3 light = u_AmbientLight + u_DirectedLight * max(dot(Nm, u_ModelLightDir), 0.0);
	if (u_CarBoundsMin.w >= 0.0)
	{
		vec4 sh = texture2D(u_ShadowMap, gl_FragCoord.xy * r_FBufScale);
		light *= (sh.r * (1.0 - u_CarBoundsMin.w) + u_CarBoundsMin.w) * sh.g;
	}

	float facing = 1.0 - clamp(dot(N, V), 0.0, 1.0);
	float fresnel = 0.04 + 0.96 * facing * facing * facing * facing * facing;

	vec3  color = vec3(0.0);
	float alpha = 0.0;

	// wet paint: darker, a stronger reflection, drops
	if (wet > 0.01)
	{
		vec3  env = Environment(N, V, light);
		float vertical = 1.0 - abs(Nm.z);
		// drops, drawn out into runs where the surface is steep
		vec3  q = Turn * vec3(p.xy, p.z * mix(1.0, 0.3, vertical));
		float density = 0.5 * smoothstep(0.2, 0.8, wet);
		float drop = max(Drops(q * 0.8, density), Drops(q * 1.7 + 11.0, density));
		vec3  glint = (env * 0.9 + light * 0.35) * drop;

		alpha = glass ? 0.0 : 0.16 * wet;
		color = env * fresnel * 0.6 * wet + glint;
	}

	// rubber, tar and brake dust from the road
	if (rubber > 0.002)
	{
		float film = Fbm(p / 4.0 + 7.0);
		float cover;
		vec3  albedo;

		if (wheel)
		{
			// brake dust all over the wheel, thicker in patches
			cover = rubber * (0.55 + 0.45 * film);
			albedo = vec3(0.13, 0.11, 0.09);
		}
		else
		{
			// a dark film low on the body, higher the more there is, and tar spots
			float field = (1.0 - rel.z) * 1.1 + (1.0 - rel.x) * 0.15 - max(Nm.z, 0.0) * 0.3 + (film - 0.5) * 0.45;
			float threshold = 1.2 - 0.6 * rubber;
			float spots = Drops(Turn * p * 1.4 + 23.0, 0.25 * rubber) * smoothstep(0.75, 0.35, rel.z);

			cover = smoothstep(threshold, threshold + 0.3, field) * (0.45 + 0.25 * film);
			cover = max(cover, spots * 0.85);
			albedo = vec3(0.07, 0.065, 0.06);
		}

		cover = clamp(cover, 0.0, 0.9);
		color = color * (1.0 - cover) + albedo * light * cover;
		alpha = alpha * (1.0 - cover) + cover;
	}

	// dirt
	if (dirt > 0.002)
	{
		float blotch = Fbm(p / 6.0);
		float splatter = Noise(Turn * p / 1.1);
		float cover;

		if (glass)
		{
			// the windows: a thin film of dust
			cover = smoothstep(0.3, 1.0, dirt) * 0.25 * (0.4 + blotch);
		}
		else if (wheel)
		{
			// the wheel: all over, thicker in blotches
			cover = smoothstep(0.0, 0.35, dirt + (blotch - 0.5) * 0.6) * (0.55 + 0.45 * smoothstep(0.3, 0.7, splatter));
		}
		else
		{
			// from the bottom up, more at the rear and on the sides, less on
			// the parts facing up; the dirtier, the higher it reaches
			float field = (1.0 - rel.z) * 1.05 + (1.0 - rel.x) * 0.2 + abs(Nm.y) * 0.1
				- max(Nm.z, 0.0) * 0.3 + (blotch - 0.5) * 0.6 + (splatter - 0.5) * 0.18;
			float threshold = 1.15 - 1.1 * dirt;
			cover = smoothstep(threshold, threshold + 0.25, field);

			// and a film of dust all over, thicker the dirtier
			cover = max(cover, smoothstep(0.15, 1.0, dirt) * 0.4 * (0.4 + blotch));
		}

		// dry dust is light, thin and matt, mud dark, thick and shiny
		vec3  albedo = u_CarDirtColor.rgb * (0.85 + 0.35 * (blotch - 0.5));
		albedo *= mix(1.0, 0.6, mud) * mix(1.0, 0.8, wet);
		float opacity = cover * mix(0.78, 0.97, mud);
		vec3  dirtColor = albedo * light;

		if (mud > 0.05)
		{
			dirtColor += Environment(N, V, light) * fresnel * 0.5 * mud;
		}

		color = color * (1.0 - opacity) + dirtColor * opacity;
		alpha = alpha * (1.0 - opacity) + opacity;
	}

	// snow on the parts facing up
	if (snow > 0.002 && !wheel && !glass)
	{
		float up = smoothstep(0.35, 0.8, Nm.z);
		float drift = Fbm(p / 9.0 + 3.0);
		float s = snow * 1.25 - 0.05;
		float cover = up * smoothstep(drift * 0.8, drift * 0.8 + 0.25, s);

		// powder on the first flakes, also a little on the steeper parts
		cover = max(cover, smoothstep(0.0, 0.3, snow) * 0.45 * smoothstep(0.1, 0.5, Nm.z) * (0.5 + 0.5 * Noise(p * 1.3)));

		vec3 snowColor = vec3(0.80, 0.82, 0.87) * (0.9 + 0.15 * drift) * light;

		color = color * (1.0 - cover) + snowColor * cover;
		alpha = alpha * (1.0 - cover) + cover;
	}

	gl_FragColor = vec4(color, alpha);
}
