/*
 * Q3Rally 3D wheels: shared by cgame and q3_ui. Distributed under GPL-2.0-or-later.
 *
 * Every car draws the same tyre (models/rims/tyre.md3) and the rim the player
 * picked (models/rims/<design>.md3). Both are built for a wheel of radius 64
 * and width 64 (x -32..32) around the axle, in the wheel model space of the
 * cars (+x out of the car). They are scaled to the bounds of the car's own
 * wheel.md3, which only gives the size now. Generator:
 * tools/carbuild/rims/make_wheels.py.
 *
 * The rim string (cvar "rim", userinfo, favourites) is
 *   <design>[:<paint>[:<lip>[:<caliper>[:<finish>[<tyre>[<size>]]]]]]
 * paint, lip, caliper: rrggbb ("-" or missing: the lip keeps its own polish,
 * the caliper is dark grey); finish: g gloss, m matte, b brushed, c chrome;
 * tyre: r road, g gravel, s slick, w whitewall; size: 17 to 20 inches
 * (missing: the car's own size, Rally_FactoryRimSize). Fields at their
 * default are left off, so "star5:c0c2c6" is still a whole rim string.
 *
 * Wheel sizes: the tyre keeps its outside diameter. A bigger rim (and its
 * brake disc and caliper) is the 18" model scaled round the axle, its tyre a
 * lower one (models/rims/tyre<kind><size>.md3; 18" is plain tyre.md3).
 *
 * A rim is drawn in parts (make_wheels.py): <design>.md3 keeps its own
 * finishes; in models/rims/parts, <design>_paint.md3 takes the finish shader
 * and the paint colour, <design>_lip.md3 is the polished lip (painted when a
 * lip colour is set), <design>_cal.md3 the brake caliper (on the wheel's axes
 * without the spin) and <design>_blur.md3 the face blurred round the axle,
 * faded in with the wheel's speed.
 *
 * One file per module (cg_players.c, ui_players.c) defines
 * RALLY_WHEELS_IMPLEMENTATION before including this header (q3asm does not
 * allow the same static function in several files of one QVM).
 */
#ifndef RALLY_WHEELS_H
#define RALLY_WHEELS_H

#define RALLY_TYRE_MODEL		"models/rims/tyre.md3"
#define RALLY_RIM_MODEL			"models/rims/%s.md3"
#define RALLY_RIM_FOLDER		"models/rims"
#define RALLY_RIM_ICON			"models/rims/icon_%s"
#define RALLY_DEFAULT_RIM3D		"star5"
#define RALLY_DEFAULT_RIM_COLOR	0xc0c2c6
#define RALLY_WHEEL_CANON		64.0f
#define RALLY_DEFAULT_CALIPER	0x2c2d30
#define RALLY_RIM_SIZE_MIN		17
#define RALLY_RIM_SIZE_MAX		20
#define RALLY_RIM_SIZE_BASE		18		/* the size the rim and tyre models are built at */
#define RALLY_RIM_SIZE_COUNT	( RALLY_RIM_SIZE_MAX - RALLY_RIM_SIZE_MIN + 1 )

typedef enum { RALLY_FINISH_GLOSS, RALLY_FINISH_MATTE, RALLY_FINISH_BRUSHED, RALLY_FINISH_CHROME, RALLY_FINISH_COUNT } rallyFinish_t;
typedef enum { RALLY_TYRE_ROAD, RALLY_TYRE_GRAVEL, RALLY_TYRE_SLICK, RALLY_TYRE_WHITE, RALLY_TYRE_COUNT } rallyTyre_t;

/* a rim string taken apart */
typedef struct {
	char	design[MAX_QPATH];
	int		color;		/* 0xRRGGBB, the rim paint */
	int		lip;		/* 0xRRGGBB, -1: the design's own polished lip */
	int		caliper;	/* 0xRRGGBB, -1: RALLY_DEFAULT_CALIPER */
	int		finish;		/* rallyFinish_t */
	int		tyre;		/* rallyTyre_t */
	int		size;		/* inches, 0: the car's own (Rally_FactoryRimSize) */
} rallyRim_t;

/* the models and shaders of one player's wheels */
typedef struct {
	qhandle_t	tyre, base, paint, lip, caliper, blur;
	qhandle_t	finish;		/* customShader of the paint, 0: its own (gloss) */
	qhandle_t	lipShader;	/* customShader of a painted lip */
	byte		color[4], lipColor[4], caliperColor[4];
	qboolean	lipPainted;
	int			size;		/* inches */
	float		rimScale;	/* the rim's radius against the 18" model */
} rallyWheel_t;

#define RALLY_WHEEL_PARTS	6	/* refEntities one wheel can need */

/* where the caliper sits on the disc: at the top (menus, no car), behind the
 * hub on the front axle, in front of it on the rear axle */
#define RALLY_CALIPER_TOP	0
#define RALLY_CALIPER_FRONT	1
#define RALLY_CALIPER_REAR	2

void Rally_ParseRimEx( const char *rim, rallyRim_t *out );
void Rally_ComposeRimEx( const rallyRim_t *rim, char *out, int size );
void Rally_RimWithDesign( const char *rim, const char *design, char *out, int size );
qboolean Rally_SameRimEx( const rallyRim_t *a, const rallyRim_t *b );
const char *Rally_FinishName( int finish );
const char *Rally_TyreName( int tyre );
qboolean Rally_RegisterWheel( const char *rim, const char *car, rallyWheel_t *wheel );
int Rally_FactoryRimSize( const char *car );
int Rally_WheelEntities( const rallyWheel_t *wheel, const refEntity_t *ent, const vec3_t mins, const vec3_t maxs,
                         float spin, float spinSpeed, const vec3_t carForward, int caliper,
                         refEntity_t out[RALLY_WHEEL_PARTS] );
void Rally_ParseRim( const char *rim, char *design, int designSize, byte color[4] );
const char *Rally_RimDesign( const char *rim );
int Rally_RimColor( const char *rim );
void Rally_ComposeRim( const char *design, int rgb, char *out, int size );
qboolean Rally_SameRim( const char *a, const char *b );
qboolean Rally_IsRimDesign( const char *name );
void Rally_ScaleWheelEntity( refEntity_t *ent, const vec3_t mins, const vec3_t maxs );

#endif /* RALLY_WHEELS_H */

#if defined( RALLY_WHEELS_IMPLEMENTATION ) && !defined( RALLY_WHEELS_IMPLEMENTED )
#define RALLY_WHEELS_IMPLEMENTED

/* the 124 old flat rims (models/players/wheels, until 2026) and the 3D design
 * closest to each, with a colour where the old one was not silver */
static const char *const rallyOldRims[][2] = {
	{ "amg_163", "tear5" },
	{ "amg_170", "tear5" },
	{ "amg_215", "tear5" },
	{ "amg_220", "tear5" },
	{ "amg_aero", "aero5" },
	{ "amg_aero2pc", "aero5" },
	{ "amg_aero3pc", "aero5" },
	{ "amg_aero_ii", "aero5" },
	{ "amg_sl2pc", "tear5" },
	{ "atp_5_razze", "star5" },
	{ "atp_7190", "ring10" },
	{ "atp_7200", "ring10" },
	{ "atp_8026", "mesh10" },
	{ "atp_riva", "curve5" },
	{ "atp_s5", "star5" },
	{ "atp_spa", "ring10" },
	{ "atp_spa2pc", "ring10" },
	{ "atp_twist", "twist5" },
	{ "atp_type5", "star5" },
	{ "bbs_delta", "curve5" },
	{ "bbs_lm", "mesh10" },
	{ "bbs_rc", "mesh10:b8862a" },
	{ "bbs_rk", "spoke10" },
	{ "bbs_rk_ii", "mesh10" },
	{ "bbs_rs_ii", "mesh10" },
	{ "bbs_rv", "y5" },
	{ "bbs_rw_ii", "split8" },
	{ "bbs_rx", "mesh10" },
	{ "bbs_rz_ii", "deepmesh" },
	{ "bor_cw3", "curve5" },
	{ "bor_cw4", "star5" },
	{ "bor_tr", "curve5" },
	{ "bor_type_b", "split5" },
	{ "bor_type_c", "star5" },
	{ "bor_type_e", "curve5" },
	{ "bor_type_h", "star5" },
	{ "bor_type_m", "split5" },
	{ "bor_type_s", "y5" },
	{ "bor_type_t", "star5" },
	{ "bor_type_td", "curve5" },
	{ "brey_comp", "web" },
	{ "brey_inspiration", "split5" },
	{ "brey_magic", "spoke15" },
	{ "brey_softline", "curve5" },
	{ "carlsson_116", "spoke15" },
	{ "carlsson_16", "aero5" },
	{ "carlsson_16_evo", "aero5" },
	{ "carlsson_1_5", "tear5" },
	{ "carlsson_26", "holes7" },
	{ "carlsson_2_5", "star5" },
	{ "carlsson_36", "deep5" },
	{ "fi_500_modular", "deep5:4a4d52" },
	{ "fi_argus", "curve5" },
	{ "fi_av3", "split6" },
	{ "fi_formula", "y5" },
	{ "fi_polaris", "star5" },
	{ "fi_tubolare", "split5" },
	{ "fi_tubotruck", "split5" },
	{ "fi_vela", "star5" },
	{ "ko_k1_racing", "star5" },
	{ "ko_s6c", "six" },
	{ "ko_seneca_racing", "y6" },
	{ "ko_seneca_rg", "star5:4a4d52" },
	{ "mm_cup_1", "star5" },
	{ "mm_daisy", "daisy8" },
	{ "mm_emotion", "y5" },
	{ "mm_evo", "curve5" },
	{ "mm_glide", "split6" },
	{ "mm_m11_2", "star5" },
	{ "mm_m11_2_sport", "star5:4a4d52" },
	{ "mm_r5", "star5" },
	{ "mm_sfera", "curve5" },
	{ "mm_spider", "blade5" },
	{ "murcielago", "dial5" },
	{ "oz_altair_plus", "aero5" },
	{ "oz_ceres", "aero5" },
	{ "oz_competition", "split5" },
	{ "oz_f1_cup", "split8:4a4d52" },
	{ "oz_f1_cup_corsa", "spoke15:e9e7e1" },
	{ "oz_f1_plus", "y6" },
	{ "oz_futura", "deep5" },
	{ "oz_mito_mod", "deep5" },
	{ "oz_monte_carlo", "blade5" },
	{ "oz_navajo", "tear5" },
	{ "oz_nova", "ring10" },
	{ "oz_nova_1pc", "ring10" },
	{ "oz_nova_st", "spoke15" },
	{ "oz_opera", "aero5" },
	{ "oz_racing_f1", "spoke10" },
	{ "oz_superturismo", "spoke15" },
	{ "oz_vela", "star5" },
	{ "q3r_bastion", "cap10:1c1d20" },
	{ "q3r_crown", "turbine:e9e7e1" },
	{ "q3r_rally13", "split6:e9e7e1" },
	{ "q3r_rally13_dark", "split6:1c1d20" },
	{ "q3r_stage6", "concave6:1c1d20" },
	{ "q3r_talon", "y6:8a5a32" },
	{ "sport_282", "star5" },
	{ "sport_298", "y5" },
	{ "sport_5055", "star5" },
	{ "sport_6516", "star5" },
	{ "sport_6521", "split5" },
	{ "ssr_gt1", "split5" },
	{ "ssr_integral", "twist5" },
	{ "svt_cobra", "star5" },
	{ "svt_cobra_99", "star5" },
	{ "svt_cobra_contour", "star5" },
	{ "svt_cobra_r", "blade5" },
	{ "svt_lightning", "star5" },
	{ "svt_tbird", "star5" },
	{ "teamloco_134", "spoke10" },
	{ "teamloco_142", "six" },
	{ "teamloco_142_anth", "star7" },
	{ "teamloco_143", "star5" },
	{ "teamloco_144", "fan20" },
	{ "teamloco_150", "spoke10" },
	{ "tgf_ax", "tear5" },
	{ "tgf_mx", "tear5" },
	{ "trm_sniper", "spoke10" },
	{ "trm_typhoon", "split5" },
	{ "viper_gts", "curve5" },
	{ "zagato_gtz_99", "wire" },
	{ "zagato_rz_12", "spoke15" },
	{ "zagato_sz_551536", "rally8" },
};

static const char rallyFinishLetters[RALLY_FINISH_COUNT + 1] = "gmbc";
static const char rallyTyreLetters[RALLY_TYRE_COUNT + 1] = "rgsw";
static const char *const rallyFinishNames[RALLY_FINISH_COUNT] = { "Gloss", "Matte", "Brushed", "Chrome" };
static const char *const rallyTyreNames[RALLY_TYRE_COUNT] = { "Road", "Gravel", "Slick", "Whitewall" };
static const char *const rallyFinishShaders[RALLY_FINISH_COUNT] = {
	"models/rims/paint", "models/rims/paint_matte", "models/rims/paint_brushed", "models/rims/paint_chrome"
};
static const char *const rallyTyreModels[RALLY_TYRE_COUNT] = {
	"models/rims/tyre", "models/rims/tyre_gravel", "models/rims/tyre_slick", "models/rims/tyre_white"
};

/* the wheel size each car comes with (the rest: RALLY_RIM_SIZE_BASE): classic
 * and off-road cars 17", modern sports cars 19" and 20" */
static const struct { const char *car; int size; } rallyFactorySizes[] = {
	{ "alpine", 17 }, { "bountyhunter", 17 }, { "cobra", 17 }, { "cutlass", 17 }, { "gravelord", 17 },
	{ "gremlin", 17 }, { "macdaddy", 17 }, { "mini", 17 }, { "mustang", 17 }, { "raptor", 17 },
	{ "ridgeback", 17 }, { "sidepipe", 17 },
	{ "camaro", 19 }, { "murcielago", 19 }, { "roadster", 19 }, { "slingshot", 19 },
	{ "db12", 20 }, { "gt500", 20 }, { "gtr", 20 },
};

/* the wheel size a car comes with; car: its model name ("alpine", or
 * "alpine/red"), NULL or unknown: RALLY_RIM_SIZE_BASE */
int Rally_FactoryRimSize( const char *car ) {
	int i, len;
	const char *slash;

	if ( !car ) {
		return RALLY_RIM_SIZE_BASE;
	}
	slash = strchr( car, '/' );
	len = slash ? (int)( slash - car ) : (int)strlen( car );
	for ( i = 0; i < (int)( sizeof( rallyFactorySizes ) / sizeof( rallyFactorySizes[0] ) ); i++ ) {
		if ( (int)strlen( rallyFactorySizes[i].car ) == len && !Q_stricmpn( car, rallyFactorySizes[i].car, len ) ) {
			return rallyFactorySizes[i].size;
		}
	}
	return RALLY_RIM_SIZE_BASE;
}

const char *Rally_FinishName( int finish ) {
	return finish >= 0 && finish < RALLY_FINISH_COUNT ? rallyFinishNames[finish] : rallyFinishNames[0];
}

const char *Rally_TyreName( int tyre ) {
	return tyre >= 0 && tyre < RALLY_TYRE_COUNT ? rallyTyreNames[tyre] : rallyTyreNames[0];
}

/* one colour field: rrggbb, or def when missing, empty or "-" */
static int Rally_RimField( const char *s, int len, int def ) {
	char buf[8];
	char *end;
	long v;

	if ( len <= 0 || len > 6 || s[0] == '-' ) {
		return def;
	}
	memcpy( buf, s, len );
	buf[len] = 0;
	v = strtol( buf, &end, 16 );
	return ( end != buf && !*end && v >= 0 && v <= 0xffffff ) ? (int)v : def;
}

/* takes a rim string apart (see the top of this file); an old rim name
 * becomes its 3D design (rallyOldRims) */
void Rally_ParseRimEx( const char *rim, rallyRim_t *out ) {
	const char *f[6];
	int lens[6], count = 0, i;
	const char *p;

	if ( !rim ) {
		rim = "";
	}
	memset( out, 0, sizeof( *out ) );
	out->color = RALLY_DEFAULT_RIM_COLOR;
	out->lip = out->caliper = -1;
	for ( p = rim; count < 6; ) {
		const char *c = strchr( p, ':' );
		f[count] = p;
		lens[count] = c ? (int)( c - p ) : (int)strlen( p );
		count++;
		if ( !c ) break;
		p = c + 1;
	}
	i = lens[0] < (int)sizeof( out->design ) ? lens[0] : (int)sizeof( out->design ) - 1;
	memcpy( out->design, f[0], i );
	out->design[i] = 0;
	if ( count > 1 ) out->color = Rally_RimField( f[1], lens[1], RALLY_DEFAULT_RIM_COLOR );
	if ( count > 2 ) out->lip = Rally_RimField( f[2], lens[2], -1 );
	if ( count > 3 ) out->caliper = Rally_RimField( f[3], lens[3], -1 );
	if ( count > 4 && lens[4] > 0 ) {
		const char *l = strchr( rallyFinishLetters, f[4][0] );
		if ( l && f[4][0] ) out->finish = l - rallyFinishLetters;
		if ( lens[4] > 1 && ( l = strchr( rallyTyreLetters, f[4][1] ) ) != NULL && f[4][1] ) {
			out->tyre = l - rallyTyreLetters;
		}
		if ( lens[4] == 4 && f[4][2] >= '0' && f[4][2] <= '9' && f[4][3] >= '0' && f[4][3] <= '9' ) {
			int inches = ( f[4][2] - '0' ) * 10 + ( f[4][3] - '0' );
			if ( inches >= RALLY_RIM_SIZE_MIN && inches <= RALLY_RIM_SIZE_MAX ) out->size = inches;
		}
	}
	for ( i = 0; i < (int)( sizeof( rallyOldRims ) / sizeof( rallyOldRims[0] ) ); i++ ) {
		const char *to, *c;
		int len;
		if ( Q_stricmp( out->design, rallyOldRims[i][0] ) ) {
			continue;
		}
		to = rallyOldRims[i][1];
		c = strchr( to, ':' );
		len = c ? (int)( c - to ) : (int)strlen( to );
		if ( len >= (int)sizeof( out->design ) ) {
			len = sizeof( out->design ) - 1;
		}
		memcpy( out->design, to, len );
		out->design[len] = 0;
		if ( c && count < 2 ) {
			out->color = (int)strtol( c + 1, NULL, 16 );
		}
		break;
	}
}

/* the rim string; fields at their default are left off */
void Rally_ComposeRimEx( const rallyRim_t *rim, char *out, int size ) {
	char lip[8], caliper[8], style[6];
	int fields = 2;
	qboolean sized = rim->size >= RALLY_RIM_SIZE_MIN && rim->size <= RALLY_RIM_SIZE_MAX;

	if ( rim->lip >= 0 ) fields = 3;
	if ( rim->caliper >= 0 ) fields = 4;
	if ( rim->finish > 0 || rim->tyre > 0 || sized ) fields = 5;
	Com_sprintf( lip, sizeof( lip ), rim->lip >= 0 ? "%06x" : "-", rim->lip & 0xffffff );
	Com_sprintf( caliper, sizeof( caliper ), rim->caliper >= 0 ? "%06x" : "-", rim->caliper & 0xffffff );
	style[0] = rallyFinishLetters[rim->finish >= 0 && rim->finish < RALLY_FINISH_COUNT ? rim->finish : 0];
	style[1] = rallyTyreLetters[rim->tyre >= 0 && rim->tyre < RALLY_TYRE_COUNT ? rim->tyre : 0];
	style[2] = 0;
	if ( sized ) {
		/* the size needs the tyre letter before it, even a road tyre's */
		style[2] = '0' + rim->size / 10;
		style[3] = '0' + rim->size % 10;
		style[4] = 0;
	} else if ( rim->tyre <= 0 ) {
		style[1] = 0;
	}
	switch ( fields ) {
	case 2: Com_sprintf( out, size, "%s:%06x", rim->design, rim->color & 0xffffff ); break;
	case 3: Com_sprintf( out, size, "%s:%06x:%s", rim->design, rim->color & 0xffffff, lip ); break;
	case 4: Com_sprintf( out, size, "%s:%06x:%s:%s", rim->design, rim->color & 0xffffff, lip, caliper ); break;
	default: Com_sprintf( out, size, "%s:%06x:%s:%s:%s", rim->design, rim->color & 0xffffff, lip, caliper, style ); break;
	}
}

/* the same rim with another design: colours, finish and tyres stay */
void Rally_RimWithDesign( const char *rim, const char *design, char *out, int size ) {
	rallyRim_t r;
	Rally_ParseRimEx( rim, &r );
	Q_strncpyz( r.design, design, sizeof( r.design ) );
	Rally_ComposeRimEx( &r, out, size );
}

qboolean Rally_SameRimEx( const rallyRim_t *a, const rallyRim_t *b ) {
	return !Q_stricmp( a->design, b->design ) && a->color == b->color && a->lip == b->lip &&
	       a->caliper == b->caliper && a->finish == b->finish && a->tyre == b->tyre && a->size == b->size;
}

/* splits a rim string into the design name and the paint colour (RGBA bytes) */
void Rally_ParseRim( const char *rim, char *design, int designSize, byte color[4] ) {
	rallyRim_t r;
	Rally_ParseRimEx( rim, &r );
	Q_strncpyz( design, r.design, designSize );
	color[0] = ( r.color >> 16 ) & 255;
	color[1] = ( r.color >> 8 ) & 255;
	color[2] = r.color & 255;
	color[3] = 255;
}

/* the design name of a rim string, for menus */
const char *Rally_RimDesign( const char *rim ) {
	static char design[MAX_QPATH];
	byte color[4];
	Rally_ParseRim( rim, design, sizeof( design ), color );
	return design;
}

/* the paint colour of a rim string as 0xRRGGBB */
int Rally_RimColor( const char *rim ) {
	rallyRim_t r;
	Rally_ParseRimEx( rim, &r );
	return r.color;
}

/* "<design>:<rrggbb>" */
void Rally_ComposeRim( const char *design, int rgb, char *out, int size ) {
	Com_sprintf( out, size, "%s:%06x", design, rgb & 0xffffff );
}

/* the same rim: design, colours, finish and tyres ("star5" is "star5" in the default colour) */
qboolean Rally_SameRim( const char *a, const char *b ) {
	rallyRim_t ra, rb;
	Rally_ParseRimEx( a, &ra );
	Rally_ParseRimEx( b, &rb );
	return Rally_SameRimEx( &ra, &rb );
}

/* a file name in models/rims (without .md3) that is a rim the player can pick:
 * not a tyre, not a part of a rim (_paint, _lip, _cal, _blur) and not a level
 * of detail (name_1, name_2) */
qboolean Rally_IsRimDesign( const char *name ) {
	static const char *const parts[] = { "_paint", "_lip", "_cal", "_blur" };
	int len = name ? strlen( name ) : 0;
	int i;
	if ( !len || !Q_stricmpn( name, "tyre", 4 ) ) {
		return qfalse;
	}
	if ( len > 2 && name[len - 2] == '_' && name[len - 1] >= '0' && name[len - 1] <= '9' ) {
		return qfalse;
	}
	for ( i = 0; i < (int)( sizeof( parts ) / sizeof( parts[0] ) ); i++ ) {
		int pl = strlen( parts[i] );
		if ( len > pl && !Q_stricmp( name + len - pl, parts[i] ) ) {
			return qfalse;
		}
	}
	return qtrue;
}

static void Rally_Bytes( int rgb, byte out[4] ) {
	out[0] = ( rgb >> 16 ) & 255;
	out[1] = ( rgb >> 8 ) & 255;
	out[2] = rgb & 255;
	out[3] = 255;
}

/* a part model only when it is there (no warning for rims without that part) */
static qhandle_t Rally_PartModel( const char *design, const char *part ) {
	char name[MAX_QPATH];
	fileHandle_t f;
	int len;

	Com_sprintf( name, sizeof( name ), part[0] ? "models/rims/parts/%s%s.md3" : "models/rims/%s.md3", design, part );
	len = trap_FS_FOpenFile( name, &f, FS_READ );
	if ( len <= 0 ) {
		return 0;
	}
	trap_FS_FCloseFile( f );
	return trap_R_RegisterModel( name );
}

/* registers the models and shaders of a rim string on a car (its model name,
 * for the size it comes with); qfalse: no 3D rim (the default design is tried
 * when the named one is missing) */
qboolean Rally_RegisterWheel( const char *rim, const char *car, rallyWheel_t *wheel ) {
	rallyRim_t r;
	char name[MAX_QPATH];

	memset( wheel, 0, sizeof( *wheel ) );
	Rally_ParseRimEx( rim, &r );
	wheel->size = r.size ? r.size : Rally_FactoryRimSize( car );
	if ( wheel->size != RALLY_RIM_SIZE_BASE ) {
		Com_sprintf( name, sizeof( name ), "%s%d.md3", rallyTyreModels[r.tyre], wheel->size );
		wheel->tyre = trap_R_RegisterModel( name );
	}
	if ( !wheel->tyre ) {
		wheel->size = RALLY_RIM_SIZE_BASE;	/* no tyre for that size: the 18" wheel */
		Com_sprintf( name, sizeof( name ), "%s.md3", rallyTyreModels[r.tyre] );
		wheel->tyre = trap_R_RegisterModel( name );
	}
	if ( !wheel->tyre ) {
		Com_sprintf( name, sizeof( name ), "%s.md3", rallyTyreModels[0] );
		wheel->tyre = trap_R_RegisterModel( name );
	}
	wheel->rimScale = (float)wheel->size / RALLY_RIM_SIZE_BASE;
	if ( !wheel->tyre ) {
		return qfalse;
	}
	wheel->base = Rally_PartModel( r.design, "" );
	if ( !wheel->base ) {
		Q_strncpyz( r.design, RALLY_DEFAULT_RIM3D, sizeof( r.design ) );
		wheel->base = Rally_PartModel( r.design, "" );
	}
	if ( !wheel->base ) {
		return qfalse;
	}
	wheel->paint = Rally_PartModel( r.design, "_paint" );
	wheel->lip = Rally_PartModel( r.design, "_lip" );
	wheel->caliper = Rally_PartModel( r.design, "_cal" );
	wheel->blur = Rally_PartModel( r.design, "_blur" );
	wheel->finish = r.finish > 0 ? trap_R_RegisterShader( rallyFinishShaders[r.finish] ) : 0;
	Rally_Bytes( r.color, wheel->color );
	wheel->lipPainted = r.lip >= 0;
	if ( wheel->lipPainted ) {
		wheel->lipShader = wheel->finish ? wheel->finish : trap_R_RegisterShader( rallyFinishShaders[0] );
	}
	Rally_Bytes( r.lip >= 0 ? r.lip : r.color, wheel->lipColor );
	Rally_Bytes( r.caliper >= 0 ? r.caliper : RALLY_DEFAULT_CALIPER, wheel->caliperColor );
	return qtrue;
}

/*
 * Turns a positioned wheel entity (axis of the car's wheel.md3, unit length)
 * into the tyre or rim of the 3D wheel: moves it onto the middle of the
 * wheel and scales the canonical model to the wheel's bounds.
 */
void Rally_ScaleWheelEntity( refEntity_t *ent, const vec3_t mins, const vec3_t maxs ) {
	float radius, width, centre;

	radius = maxs[1];
	if ( -mins[1] > radius ) radius = -mins[1];
	if ( maxs[2] > radius ) radius = maxs[2];
	if ( -mins[2] > radius ) radius = -mins[2];
	width = maxs[0] - mins[0];
	centre = 0.5f * ( maxs[0] + mins[0] );
	if ( radius <= 0.0f || width <= 0.0f ) {
		return;
	}
	VectorMA( ent->origin, centre, ent->axis[0], ent->origin );
	VectorScale( ent->axis[0], width / RALLY_WHEEL_CANON, ent->axis[0] );
	VectorScale( ent->axis[1], radius / RALLY_WHEEL_CANON, ent->axis[1] );
	VectorScale( ent->axis[2], radius / RALLY_WHEEL_CANON, ent->axis[2] );
	ent->nonNormalizedAxes = qtrue;
}

/* a rim part (rim, disc, caliper, blur) at the wheel's size: the 18" model
 * scaled round the axle, the width stays */
static void Rally_ScaleRim( refEntity_t *ent, const rallyWheel_t *wheel ) {
	if ( wheel->rimScale > 0.0f && wheel->rimScale != 1.0f ) {
		VectorScale( ent->axis[1], wheel->rimScale, ent->axis[1] );
		VectorScale( ent->axis[2], wheel->rimScale, ent->axis[2] );
		ent->nonNormalizedAxes = qtrue;
	}
}

/* how far the blur disc is faded in at a spin speed (radians per second):
 * from a slow roll up to where the spokes start to strobe */
#define RALLY_BLUR_START	14.0f
#define RALLY_BLUR_FULL		36.0f
#define RALLY_BLUR_MAX		0.9f

/*
 * The refEntities of one wheel from its positioned wheel entity (unit axes,
 * the spin already turned in as the ROLL of AnglesToAxis): tyre, rim, paint,
 * lip, caliper (with the spin taken out again, so it stays put on the disc)
 * and, at speed, the blur disc. spin: that ROLL in degrees; spinSpeed:
 * radians per second (0: no blur); carForward and caliper: where the caliper
 * goes (RALLY_CALIPER_*; carForward may be NULL for the top). Returns how
 * many were written.
 */
int Rally_WheelEntities( const rallyWheel_t *wheel, const refEntity_t *ent, const vec3_t mins, const vec3_t maxs,
                         float spin, float spinSpeed, const vec3_t carForward, int caliper,
                         refEntity_t out[RALLY_WHEEL_PARTS] ) {
	refEntity_t base;
	int n = 0;
	float f;

	if ( !wheel->tyre || !wheel->base ) {
		return 0;
	}
	base = *ent;
	base.customSkin = 0;
	base.customShader = 0;
	base.shaderRGBA[0] = wheel->color[0];
	base.shaderRGBA[1] = wheel->color[1];
	base.shaderRGBA[2] = wheel->color[2];
	base.shaderRGBA[3] = 255;

	if ( wheel->caliper ) {
		/* roll r turned the wheel's y and z axes: y' = cos r y + sin r z, z' = -sin r y + cos r z */
		float a = DEG2RAD( spin ), c = cos( a ), s = sin( a );
		refEntity_t *cal = &out[n++];
		int i;
		*cal = base;
		for ( i = 0; i < 3; i++ ) {
			cal->axis[1][i] = c * ent->axis[1][i] - s * ent->axis[2][i];
			cal->axis[2][i] = s * ent->axis[1][i] + c * ent->axis[2][i];
		}
		if ( caliper != RALLY_CALIPER_TOP && carForward ) {
			/* the model has the caliper at the top (-z). Turned a quarter round the
			 * axle it sits at +y or -y of the steered wheel: pick the side that is
			 * behind the hub (front axle) or in front of it (rear axle) */
			vec3_t y, z;
			qboolean ahead = DotProduct( cal->axis[1], carForward ) >= 0.0f;
			qboolean wantAhead = caliper == RALLY_CALIPER_REAR;
			VectorCopy( cal->axis[1], y );
			VectorCopy( cal->axis[2], z );
			if ( ahead == wantAhead ) {
				/* top -> +y: y' = z, z' = -y */
				VectorCopy( z, cal->axis[1] );
				VectorNegate( y, cal->axis[2] );
			} else {
				/* top -> -y: y' = -z, z' = y */
				VectorNegate( z, cal->axis[1] );
				VectorCopy( y, cal->axis[2] );
			}
		}
		cal->hModel = wheel->caliper;
		cal->shaderRGBA[0] = wheel->caliperColor[0];
		cal->shaderRGBA[1] = wheel->caliperColor[1];
		cal->shaderRGBA[2] = wheel->caliperColor[2];
		Rally_ScaleWheelEntity( cal, mins, maxs );
		Rally_ScaleRim( cal, wheel );
	}

	Rally_ScaleWheelEntity( &base, mins, maxs );
	out[n] = base;
	out[n++].hModel = wheel->tyre;
	Rally_ScaleRim( &base, wheel );		/* the rest is the rim: its size */
	out[n] = base;
	out[n++].hModel = wheel->base;
	if ( wheel->paint ) {
		out[n] = base;
		out[n].hModel = wheel->paint;
		out[n++].customShader = wheel->finish;
	}
	if ( wheel->lip ) {
		out[n] = base;
		out[n].hModel = wheel->lip;
		if ( wheel->lipPainted ) {
			out[n].customShader = wheel->lipShader;
			out[n].shaderRGBA[0] = wheel->lipColor[0];
			out[n].shaderRGBA[1] = wheel->lipColor[1];
			out[n].shaderRGBA[2] = wheel->lipColor[2];
		}
		n++;
	}
	f = ( Q_fabs( spinSpeed ) - RALLY_BLUR_START ) / ( RALLY_BLUR_FULL - RALLY_BLUR_START );
	if ( wheel->blur && f > 0.02f ) {
		if ( f > 1.0f ) f = 1.0f;
		out[n] = base;
		out[n].hModel = wheel->blur;
		out[n].renderfx &= ~( RF_CARDIRT | RF_CARDIRT_WHEEL );
		out[n++].shaderRGBA[3] = (byte)( f * RALLY_BLUR_MAX * 255.0f );
	}
	return n;
}

#endif /* RALLY_WHEELS_IMPLEMENTATION */
