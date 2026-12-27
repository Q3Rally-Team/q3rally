#include "bg_achievements.h"

const bgAchievementTierDef_t bg_distanceAchievementTiers[] = {
        { 10.0, "Sunday Driver", "Cover a relaxed 10 km overall." },
        { 50.0, "Daily Commuter", "Cruise through a combined 50 km." },
        { 150.0, "Road Tripper", "Accumulate 150 km behind the wheel." },
        { 300.0, "Night Rider", "Push past 300 km of distance." },
        { 600.0, "Highway Hero", "Rack up 600 km on the odometer." },
        { 1500.0, "Endurance Ace", "Stay in the race for 1,500 km total." },
        { 5000.0, "Globetrotter", "Log an epic 5,000 km journey." },
        { 10000.0, "Legend of Asphalt", "Master the asphalt for 10,000 km." }
};

const bgAchievementTierDef_t bg_killAchievementTiers[] = {
        { 10.0, "Spark Starter", "Score 10 takedowns." },
        { 25.0, "Arc Blazer", "Deliver 25 total kills." },
        { 50.0, "Demolition Driver", "Knock rivals out 50 times." },
        { 100.0, "Pit Boss", "Dominate the arena with 100 kills." },
        { 250.0, "Arena Menace", "Send 250 opponents packing." },
        { 500.0, "Road Reaper", "Leave 500 wrecks behind." },
        { 1000.0, "Overdrive Executioner", "Achieve 1,000 eliminations." },
        { 2500.0, "Apocalypse Engine", "Crush 2,500 opponents." }
};

const bgAchievementTierDef_t bg_winAchievementTiers[] = {
    { 1.0, "Checkered Debut", "Win your very first race." },
    { 3.0, "Podium Regular", "Collect 3 total victories." },
    { 10.0, "Championship Hopeful", "Secure 10 race wins." },
    { 20.0, "Series Star", "Reach 20 gold finishes." },
    { 30.0, "Circuit Royalty", "Earn 30 overall wins." },
    { 40.0, "Dynasty Driver", "Stack up 40 victories." },
    { 50.0, "Hall of Fame", "Celebrate 50 race wins." },
    { 100.0, "Centennial Champion", "Claim 100 career victories." }
};

const bgAchievementTierDef_t bg_sprintWinAchievementTiers[] = {
    { 1.0, "Sprint Rookie", "Win your first sprint race." },
    { 3.0, "Quick Podiums", "Collect 3 sprint victories." },
    { 10.0, "Sprint Specialist", "Win 10 sprint races." },
    { 20.0, "Speed Series Star", "Reach 20 sprint wins." },
    { 30.0, "Dash Dominator", "Earn 30 sprint victories." },
    { 40.0, "Momentum Master", "Stack up 40 sprint wins." },
    { 50.0, "Sprint Hall of Fame", "Celebrate 50 sprint wins." },
    { 100.0, "Sprint Century", "Bring home 100 sprint victories." }
};

const bgAchievementTierDef_t bg_flagCaptureAchievementTiers[] = {
        { 1.0, "Flag Rookie", "Capture your first flag." },
        { 5.0, "Fast Courier", "Deliver 5 flags to base." },
        { 10.0, "Relay Racer", "Bank 10 successful captures." },
        { 25.0, "Siege Runner", "Snatch 25 flags." },
        { 50.0, "Banner Bandit", "Swipe 50 flags." },
        { 75.0, "Frontline Phantom", "Steal 75 flags unnoticed." },
        { 100.0, "Flagship", "Secure 100 captures." },
        { 150.0, "Mythic Messenger", "Run home 150 flags." }
};

const bgAchievementTierDef_t bg_flagAssistAchievementTiers[] = {
        { 1.0, "Helping Hand", "Assist with 1 flag capture." },
        { 5.0, "Wingman", "Support 5 flag scores." },
        { 10.0, "Shield Mate", "Help with 10 captures." },
        { 25.0, "Escort Elite", "Escort 25 flags safely." },
        { 50.0, "Guardian Angel", "Guide 50 flags home." },
        { 75.0, "Formation Leader", "Add 75 total assists." },
        { 100.0, "Tactical Anchor", "Reach 100 flag assists." },
        { 150.0, "Legendary Support", "Record 150 flag assists." }
};

const bgAchievementTierDef_t bg_fuelAchievementTiers[] = {
        { 10.0, "Fuel Sipper", "Burn through 10 L of fuel." },
        { 50.0, "Tank Tipper", "Spend 50 L on the throttle." },
        { 100.0, "Octane Addict", "Consume 100 L overall." },
        { 250.0, "Combustion Captain", "Use 250 L chasing speed." },
        { 500.0, "Turbo Baron", "Torch 500 L of fuel." },
        { 1000.0, "Inferno Investor", "Pour 1,000 L into momentum." },
        { 2500.0, "Petrol Pharaoh", "Spend 2,500 L keeping pace." },
        { 5000.0, "Galaxy Guzzler", "Atomize 5,000 L in total." }
};

const bgAchievementTierDef_t bg_accuracyAchievementTiers[] = {
        { 1.0, "Sharpshooter", "Finish a match with 75% accuracy." },
        { 5.0, "Deadeye", "Post 75% accuracy in 5 matches." },
        { 10.0, "Pinpoint", "Hit the 75% mark in 10 matches." },
        { 20.0, "Bullseye", "Hold 75% accuracy across 20 matches." },
        { 35.0, "Laser Focus", "Reach 75% accuracy in 35 matches." },
        { 50.0, "Hawkeye", "Log 50 high-accuracy matches." },
        { 75.0, "True Aim", "Strike 75% accuracy in 75 matches." },
        { 100.0, "Mark V Master", "Break 100 matches with 75% accuracy." }
};

const bgAchievementTierDef_t bg_excellentAchievementTiers[] = {
        { 1.0, "Quick Combo", "Earn a double kill medal." },
        { 5.0, "Chain Reaction", "Score 5 Excellent medals." },
        { 10.0, "Volley Driver", "Rack up 10 Excellent medals." },
        { 20.0, "Momentum Maker", "Stack 20 double kills." },
        { 35.0, "Blitz Conductor", "Collect 35 Excellent medals." },
        { 50.0, "Overdrive Duellist", "Secure 50 Excellent medals." },
        { 75.0, "Carnage Maestro", "Reach 75 Excellent medals." },
        { 100.0, "Legendary Combo", "Achieve 100 Excellent medals." }
};

const bgAchievementTierDef_t bg_impressiveAchievementTiers[] = {
        { 1.0, "Rail Pair", "Land 2 rail hits in a row." },
        { 5.0, "Polished Aim", "Earn 5 Impressive medals." },
        { 10.0, "Steel Focus", "Earn 10 Impressive medals." },
        { 20.0, "Ion Sight", "Collect 20 Impressive medals." },
        { 35.0, "Rail Virtuoso", "Collect 35 Impressive medals." },
        { 50.0, "Beam Savant", "Earn 50 Impressive medals." },
        { 75.0, "Arc Maestro", "Secure 75 Impressive medals." },
        { 100.0, "Impeccable", "Reach 100 Impressive medals." }
};

const bgAchievementTierDef_t bg_perfectAchievementTiers[] = {
        { 1.0, "Unscathed", "Finish a match without dying." },
        { 3.0, "Untouched", "Win 3 matches without dying." },
        { 5.0, "Flawless", "Win 5 matches without dying." },
        { 10.0, "Immaculate", "Finish 10 matches death-free." },
        { 20.0, "Ghost Driver", "Complete 20 matches without a death." },
        { 35.0, "Untouchable", "Survive 35 matches without falling." },
        { 50.0, "Perfect Storm", "End 50 matches without dying." },
        { 75.0, "Mythic Survivor", "Reach 75 perfect finishes." }
};

const bgAchievementTierDef_t bg_podiumAchievementTiers[] = {
        { 1.0, "Champagne Shower", "Finish on the podium once." },
        { 5.0, "Box Visitor", "Reach the podium 5 times." },
        { 10.0, "Podium Regular", "Collect 10 podium finishes." },
        { 25.0, "Trophy Cabinet", "Stand on the podium 25 times." },
        { 50.0, "Silverware Collector", "Collect 50 podium finishes." },
        { 100.0, "Century on the Box", "Reach the podium 100 times." },
        { 200.0, "Podium Machine", "Collect 200 podium finishes." },
        { 350.0, "Eternal Podium", "Stand on the podium 350 times." }
};

const bgAchievementTierDef_t bg_topSpeedAchievementTiers[] = {
        { 120.0, "Highway Pace", "Reach 120 km/h." },
        { 150.0, "Overtaking Lane", "Reach 150 km/h." },
        { 180.0, "Autobahn Cruiser", "Reach 180 km/h." },
        { 200.0, "Double Ton", "Reach 200 km/h." },
        { 220.0, "Two-Twenty Club", "Reach 220 km/h." },
        { 240.0, "Speed Demon", "Reach 240 km/h." },
        { 260.0, "Sound of Speed", "Reach 260 km/h." },
        { 280.0, "Light Speed", "Reach 280 km/h." }
};

const bgAchievementTierDef_t bg_dragWinAchievementTiers[] = {
        { 1.0, "Off the Line", "Win your first Drag Race." },
        { 3.0, "Quarter Miler", "Win 3 Drag Races." },
        { 10.0, "Tree Reader", "Win 10 Drag Races." },
        { 20.0, "Launch Control", "Win 20 Drag Races." },
        { 30.0, "Strip Regular", "Win 30 Drag Races." },
        { 40.0, "Christmas Tree King", "Win 40 Drag Races." },
        { 50.0, "Drag Royalty", "Win 50 Drag Races." },
        { 100.0, "Top Fuel", "Win 100 Drag Races." }
};

const bgAchievementTierDef_t bg_derbyWreckAchievementTiers[] = {
        { 5.0, "Fender Bender", "Wreck 5 cars in Derby." },
        { 25.0, "Bumper Car", "Wreck 25 cars in Derby." },
        { 50.0, "Panel Beater", "Wreck 50 cars in Derby." },
        { 100.0, "Wrecking Ball", "Wreck 100 cars in Derby." },
        { 250.0, "Scrapyard Supplier", "Wreck 250 cars in Derby." },
        { 500.0, "Crumple Zone", "Wreck 500 cars in Derby." },
        { 1000.0, "Demolition Expert", "Wreck 1,000 cars in Derby." },
        { 2500.0, "Junkyard King", "Wreck 2,500 cars in Derby." }
};

const bgAchievementTierDef_t bg_survivorAchievementTiers[] = {
        { 1.0, "Last One Running", "Win Last Car Standing, Elimination or Hot Potato once." },
        { 3.0, "Still Standing", "Be the last car 3 times." },
        { 10.0, "Hard to Kill", "Be the last car 10 times." },
        { 20.0, "Iron Chassis", "Be the last car 20 times." },
        { 30.0, "Endurance Shell", "Be the last car 30 times." },
        { 40.0, "Unbreakable", "Be the last car 40 times." },
        { 50.0, "Last Car Legend", "Be the last car 50 times." },
        { 100.0, "Immortal Engine", "Be the last car 100 times." }
};

const bgAchievementTierDef_t bg_zoneTimeAchievementTiers[] = {
        { 5.0, "Squatter", "Hold zones for 5 minutes." },
        { 15.0, "Holding Ground", "Hold zones for 15 minutes." },
        { 30.0, "Zone Keeper", "Hold zones for 30 minutes." },
        { 60.0, "Hill Holder", "Hold zones for an hour." },
        { 120.0, "Territory Boss", "Hold zones for 2 hours." },
        { 240.0, "Landlord", "Hold zones for 4 hours." },
        { 480.0, "Fortress", "Hold zones for 8 hours." },
        { 1000.0, "King of All Hills", "Hold zones for 1,000 minutes." }
};

const bgAchievementTierDef_t bg_autoballGoalAchievementTiers[] = {
        { 1.0, "First Goal", "Score your first Autoball goal." },
        { 5.0, "Hat-Trick Hunter", "Score 5 Autoball goals." },
        { 10.0, "Box Striker", "Score 10 Autoball goals." },
        { 25.0, "Goal Machine", "Score 25 Autoball goals." },
        { 50.0, "Golden Boot", "Score 50 Autoball goals." },
        { 100.0, "Century Striker", "Score 100 Autoball goals." },
        { 200.0, "Stadium Hero", "Score 200 Autoball goals." },
        { 350.0, "Autoball Legend", "Score 350 Autoball goals." }
};

const bgAchievementTierDef_t bg_teamWinAchievementTiers[] = {
        { 1.0, "Team Player", "Win with a team once." },
        { 5.0, "Shared Glory", "Win 5 team matches." },
        { 10.0, "Squad Goals", "Win 10 team matches." },
        { 25.0, "Crew Chief", "Win 25 team matches." },
        { 50.0, "Team Captain", "Win 50 team matches." },
        { 100.0, "Dynasty Squad", "Win 100 team matches." },
        { 200.0, "Hall of Teams", "Win 200 team matches." },
        { 350.0, "Eternal Squad", "Win 350 team matches." }
};

const bgAchievementTierDef_t bg_nosAchievementTiers[] = {
        { 60.0, "First Squirt", "Burn a minute of NOS." },
        { 300.0, "Nitro Habit", "Burn 5 minutes of NOS." },
        { 900.0, "Bottle Popper", "Burn 15 minutes of NOS." },
        { 1800.0, "Boost Junkie", "Burn 30 minutes of NOS." },
        { 3600.0, "Purple Flame", "Burn an hour of NOS." },
        { 7200.0, "Nitrous Baron", "Burn 2 hours of NOS." },
        { 18000.0, "Rocket Fuel", "Burn 5 hours of NOS." },
        { 36000.0, "Nitro Legend", "Burn 10 hours of NOS." }
};

const bgAchievementTierDef_t bg_schoolAchievementTiers[] = {
        { 1.0, "Learner", "Earn a gold medal in the driving school." },
        { 2.0, "Probation", "Earn gold in 2 driving school lessons." },
        { 3.0, "Licensed", "Earn gold in 3 lessons." },
        { 4.0, "Advanced Driver", "Earn gold in 4 lessons." },
        { 5.0, "Instructor's Pet", "Earn gold in 5 lessons." },
        { 6.0, "Honour Roll", "Earn gold in 6 lessons." },
        { 7.0, "Top of the Class", "Earn gold in 7 lessons." },
        { 8.0, "Graduate with Honours", "Earn gold in all 8 lessons." }
};

const bgAchievementTierDef_t bg_ghostAchievementTiers[] = {
        { 1.0, "Phantom Chaser", "Beat the ghost in a Ghost Race." },
        { 3.0, "Shadow Beater", "Beat the ghost 3 times." },
        { 10.0, "Self Improver", "Beat the ghost 10 times." },
        { 20.0, "Personal Best", "Beat the ghost 20 times." },
        { 30.0, "Haunted Lap", "Beat the ghost 30 times." },
        { 40.0, "Spectre Slayer", "Beat the ghost 40 times." },
        { 50.0, "Time Bender", "Beat the ghost 50 times." },
        { 100.0, "Beyond the Ghost", "Beat the ghost 100 times." }
};

/* Hot Potato: bombs rammed on to another car */
const bgAchievementTierDef_t bg_hotPotatoPassAchievementTiers[] = {
        { 1.0, "Hot Hands", "Ram the bomb on to another car in Hot Potato." },
        { 25.0, "Not It!", "Pass the bomb on 25 times." },
        { 100.0, "Quick Release", "Pass the bomb on 100 times." },
        { 250.0, "Fuse Dodger", "Pass the bomb on 250 times." },
        { 500.0, "Bomb Courier", "Pass the bomb on 500 times." },
        { 1000.0, "Potato Juggler", "Pass the bomb on 1,000 times." },
        { 2500.0, "Detonation Dealer", "Pass the bomb on 2,500 times." },
        { 5000.0, "Master of the Fuse", "Pass the bomb on 5,000 times." }
};

/* the medals: menu/achievements/medal_<name>_{locked,unlocked,t1..t8}
   (tools/ui_webstyle/hud_design/build_achievement_medals.py) */
#define MEDAL( name ) "menu/achievements/medal_" name
#define MEDAL_TIERS( name ) { MEDAL( name ) "_t1", MEDAL( name ) "_t2", MEDAL( name ) "_t3", MEDAL( name ) "_t4", \
                              MEDAL( name ) "_t5", MEDAL( name ) "_t6", MEDAL( name ) "_t7", MEDAL( name ) "_t8" }
#define MEDAL_NAMES( X ) X( "driven" ) X( "kills" ) X( "wins" ) X( "sprint" ) X( "flags" ) X( "assists" ) \
                         X( "fuel" ) X( "accuracy" ) X( "excellent" ) X( "impressive" ) X( "perfect" ) \
                         X( "podium" ) X( "speed" ) X( "drag" ) X( "derby" ) X( "survivor" ) X( "zones" ) \
                         X( "autoball" ) X( "team" ) X( "nos" ) X( "school" ) X( "ghost" ) \
                         X( "hotpotato" )
#define MEDAL_LOCKED( name ) MEDAL( name ) "_locked",
#define MEDAL_UNLOCKED( name ) MEDAL( name ) "_unlocked",
#define MEDAL_TIER_ROW( name ) MEDAL_TIERS( name ),

const char *const bg_achievementMedalLockedPaths[BG_ACHIEVEMENT_ICON_COUNT] = { MEDAL_NAMES( MEDAL_LOCKED ) };
const char *const bg_achievementMedalUnlockedPaths[BG_ACHIEVEMENT_ICON_COUNT] = { MEDAL_NAMES( MEDAL_UNLOCKED ) };
const char *const bg_achievementMedalTierPaths[BG_ACHIEVEMENT_ICON_COUNT][BG_ACHIEVEMENT_MAX_TIERS] = {
    MEDAL_NAMES( MEDAL_TIER_ROW )
};

const bgAchievementCategoryDef_t bg_achievementCategories[BG_ACHIEVEMENT_CATEGORY_COUNT] = {
    { "Distance Driven", bg_distanceAchievementTiers, ARRAY_LEN( bg_distanceAchievementTiers ), BG_ACHIEVEMENT_ICON_DRIVEN },
    { "Kills", bg_killAchievementTiers, ARRAY_LEN( bg_killAchievementTiers ), BG_ACHIEVEMENT_ICON_KILLS },
    { "Races Won", bg_winAchievementTiers, ARRAY_LEN( bg_winAchievementTiers ), BG_ACHIEVEMENT_ICON_WINS },
    { "Sprint Wins", bg_sprintWinAchievementTiers, ARRAY_LEN( bg_sprintWinAchievementTiers ), BG_ACHIEVEMENT_ICON_SPRINT },
    { "Flags Captured", bg_flagCaptureAchievementTiers, ARRAY_LEN( bg_flagCaptureAchievementTiers ), BG_ACHIEVEMENT_ICON_FLAGS },
    { "Flag Assists", bg_flagAssistAchievementTiers, ARRAY_LEN( bg_flagAssistAchievementTiers ), BG_ACHIEVEMENT_ICON_FLAG_ASSISTS },
    { "Fuel Consumed", bg_fuelAchievementTiers, ARRAY_LEN( bg_fuelAchievementTiers ), BG_ACHIEVEMENT_ICON_FUEL },
    { "Accuracy", bg_accuracyAchievementTiers, ARRAY_LEN( bg_accuracyAchievementTiers ), BG_ACHIEVEMENT_ICON_ACCURACY },
    { "Excellent", bg_excellentAchievementTiers, ARRAY_LEN( bg_excellentAchievementTiers ), BG_ACHIEVEMENT_ICON_EXCELLENT },
    { "Impressive", bg_impressiveAchievementTiers, ARRAY_LEN( bg_impressiveAchievementTiers ), BG_ACHIEVEMENT_ICON_IMPRESSIVE },
    { "Perfect", bg_perfectAchievementTiers, ARRAY_LEN( bg_perfectAchievementTiers ), BG_ACHIEVEMENT_ICON_PERFECT },
    { "Podiums", bg_podiumAchievementTiers, ARRAY_LEN( bg_podiumAchievementTiers ), BG_ACHIEVEMENT_ICON_PODIUM },
    { "Top Speed", bg_topSpeedAchievementTiers, ARRAY_LEN( bg_topSpeedAchievementTiers ), BG_ACHIEVEMENT_ICON_SPEED },
    { "Drag Wins", bg_dragWinAchievementTiers, ARRAY_LEN( bg_dragWinAchievementTiers ), BG_ACHIEVEMENT_ICON_DRAG },
    { "Derby Wrecks", bg_derbyWreckAchievementTiers, ARRAY_LEN( bg_derbyWreckAchievementTiers ), BG_ACHIEVEMENT_ICON_DERBY },
    { "Last One Standing", bg_survivorAchievementTiers, ARRAY_LEN( bg_survivorAchievementTiers ), BG_ACHIEVEMENT_ICON_SURVIVOR },
    { "Zone Holder", bg_zoneTimeAchievementTiers, ARRAY_LEN( bg_zoneTimeAchievementTiers ), BG_ACHIEVEMENT_ICON_ZONES },
    { "Autoball Goals", bg_autoballGoalAchievementTiers, ARRAY_LEN( bg_autoballGoalAchievementTiers ), BG_ACHIEVEMENT_ICON_AUTOBALL },
    { "Team Wins", bg_teamWinAchievementTiers, ARRAY_LEN( bg_teamWinAchievementTiers ), BG_ACHIEVEMENT_ICON_TEAM },
    { "Nitro Burned", bg_nosAchievementTiers, ARRAY_LEN( bg_nosAchievementTiers ), BG_ACHIEVEMENT_ICON_NOS },
    { "Driving School", bg_schoolAchievementTiers, ARRAY_LEN( bg_schoolAchievementTiers ), BG_ACHIEVEMENT_ICON_SCHOOL },
    { "Ghost Beaten", bg_ghostAchievementTiers, ARRAY_LEN( bg_ghostAchievementTiers ), BG_ACHIEVEMENT_ICON_GHOST },
    { "Bomb Passes", bg_hotPotatoPassAchievementTiers, ARRAY_LEN( bg_hotPotatoPassAchievementTiers ), BG_ACHIEVEMENT_ICON_HOTPOTATO }
};

int BG_AchievementCategoryCount( void ) {
    return BG_ACHIEVEMENT_CATEGORY_COUNT;
}

const bgAchievementCategoryDef_t *BG_AchievementGetCategory( int index ) {
    if ( index < 0 || index >= BG_ACHIEVEMENT_CATEGORY_COUNT ) {
        return NULL;
    }

    return &bg_achievementCategories[index];
}

int BG_AchievementTierCount( int categoryIndex ) {
    const bgAchievementCategoryDef_t *category = BG_AchievementGetCategory( categoryIndex );

    return category ? category->tierCount : 0;
}

const bgAchievementTierDef_t *BG_AchievementGetTier( int categoryIndex, int tierIndex ) {
    const bgAchievementCategoryDef_t *category = BG_AchievementGetCategory( categoryIndex );

    if ( !category || tierIndex < 0 || tierIndex >= category->tierCount ) {
        return NULL;
    }

    return &category->tiers[tierIndex];
}

int BG_AchievementUnlockedTiers( const bgAchievementCategoryDef_t *category, double progress ) {
    int unlocked = 0;
    int i;

    if ( !category ) {
        return 0;
    }

    for ( i = 0; i < category->tierCount; ++i ) {
        if ( progress >= category->tiers[i].threshold ) {
            unlocked = i + 1;
        }
    }

    return unlocked;
}

int BG_AchievementSchoolGolds( int schoolGoldMask ) {
    int n = 0;

    for ( ; schoolGoldMask; schoolGoldMask &= schoolGoldMask - 1 ) {
        n++;
    }

    return n;
}

/* What counts for a category, from a profile's stats. */
double BG_AchievementProgress( int categoryIndex, const profile_stats_t *s ) {
    if ( !s ) {
        return 0.0;
    }

    switch ( categoryIndex ) {
    case BG_ACHIEVEMENT_DISTANCE:       return s->distanceKm;
    case BG_ACHIEVEMENT_KILLS:          return s->kills;
    case BG_ACHIEVEMENT_WINS:           return s->wins;
    case BG_ACHIEVEMENT_SPRINT_WINS:    return s->sprintWins;
    case BG_ACHIEVEMENT_FLAG_CAPTURES:  return s->flagCaptures;
    case BG_ACHIEVEMENT_FLAG_ASSISTS:   return s->flagAssists;
    case BG_ACHIEVEMENT_FUEL:           return s->fuelUsed;
    case BG_ACHIEVEMENT_ACCURACY:       return s->accuracyAwards;
    case BG_ACHIEVEMENT_EXCELLENT:      return s->excellentAwards;
    case BG_ACHIEVEMENT_IMPRESSIVE:     return s->impressiveAwards;
    case BG_ACHIEVEMENT_PERFECT:        return s->perfectAwards;
    case BG_ACHIEVEMENT_PODIUMS:
        return s->racingPodiums + s->racingDmPodiums + s->teamRacingPodiums + s->teamRacingDmPodiums;
    case BG_ACHIEVEMENT_TOP_SPEED:      return s->topSpeedKph;
    case BG_ACHIEVEMENT_DRAG_WINS:      return s->dragWins;
    case BG_ACHIEVEMENT_DERBY_WRECKS:   return s->derbyKills;
    case BG_ACHIEVEMENT_SURVIVOR:       return s->lcsWins + s->eliminationWins + s->hotPotatoWins;
    case BG_ACHIEVEMENT_ZONE_TIME:
        return ( (double)s->dominationZoneHoldMs + (double)s->kothZoneHoldMs ) / 60000.0;
    case BG_ACHIEVEMENT_AUTOBALL_GOALS: return s->autoballGoals;
    case BG_ACHIEVEMENT_TEAM_WINS:
        return s->teamWins + s->teamRacingWins + s->teamRacingDmWins + s->ctfWins + s->ctf4Wins
             + s->dominationWins + s->kothWins + s->autoballWins;
    case BG_ACHIEVEMENT_NOS:            return s->nosUsedMs / 1000.0;
    case BG_ACHIEVEMENT_SCHOOL:         return BG_AchievementSchoolGolds( s->schoolGoldMask );
    case BG_ACHIEVEMENT_GHOST:          return s->ghostBeaten;
    case BG_ACHIEVEMENT_HOTPOTATO_PASSES: return s->hotPotatoPasses;
    default:
        break;
    }

    return 0.0;
}
