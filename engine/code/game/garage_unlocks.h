#ifndef Q3R_GARAGE_UNLOCKS_H
#define Q3R_GARAGE_UNLOCKS_H

#define GARAGE_SKIN_UNLOCKS( ENTRY ) \
	ENTRY( "retro", "Retro", 2 ) \
	ENTRY( "camo", "Camo", 4 ) \
	ENTRY( "carbon", "Carbon", 6 ) \
	ENTRY( "chrome", "Chrome", 8 ) \
	ENTRY( "neon", "Neon", 10 ) \
	ENTRY( "hotrod", "Hot Rod", 12 ) \
	ENTRY( "gold", "Gold", 14 )

#define GARAGE_CAR_UNLOCKS( ENTRY ) \
	ENTRY( "bountyhunter", "Bountyhunter", 1 ) \
	ENTRY( "cutlass", "Cutlass", 3 ) \
	ENTRY( "ridgeback", "Ridgeback", 5 ) \
	ENTRY( "mustang", "Mustang", 7 ) \
	ENTRY( "gt500", "GT500", 9 ) \
	ENTRY( "skyline", "Skyline", 11 ) \
	ENTRY( "gtr", "GT-R", 13 )

/*
The Paintshop and the rims: what needs which profile rank. Everything not
listed here is open from the start (solid paint, gloss rims, all tyres, the
car's own wheel size and the other rim designs). Like the cars and paints,
the locks live in the UI only.
*/
#define GARAGE_RANK_RIM_MATTE		1
#define GARAGE_RANK_PAINT_METALLIC	2
#define GARAGE_RANK_CALIPER_COLOR	3
#define GARAGE_RANK_RIM_BRUSHED		4
#define GARAGE_RANK_LIP_COLOR		5
#define GARAGE_RANK_PAINT_PEARL		6
#define GARAGE_RANK_WHEEL_SIZE		7	/* sizes other than the car's own */
#define GARAGE_RANK_RIM_CHROME		8

#define GARAGE_RIM_UNLOCKS( ENTRY ) \
	ENTRY( "deep5", 10 ) \
	ENTRY( "deepmesh", 10 ) \
	ENTRY( "megadish", 10 ) \
	ENTRY( "f421", 12 ) \
	ENTRY( "signature", 14 )

#endif
