#ifndef BG_ACHIEVEMENTS_H
#define BG_ACHIEVEMENTS_H

#include "../qcommon/q_shared.h"
#include "profile_shared.h"

// Icons shared by achievements
typedef enum {
    BG_ACHIEVEMENT_ICON_DRIVEN = 0,
    BG_ACHIEVEMENT_ICON_KILLS,
    BG_ACHIEVEMENT_ICON_WINS,
    BG_ACHIEVEMENT_ICON_SPRINT,
    BG_ACHIEVEMENT_ICON_FLAGS,
    BG_ACHIEVEMENT_ICON_FLAG_ASSISTS,
    BG_ACHIEVEMENT_ICON_FUEL,
    BG_ACHIEVEMENT_ICON_ACCURACY,
    BG_ACHIEVEMENT_ICON_EXCELLENT,
    BG_ACHIEVEMENT_ICON_IMPRESSIVE,
    BG_ACHIEVEMENT_ICON_PERFECT,
    BG_ACHIEVEMENT_ICON_PODIUM,
    BG_ACHIEVEMENT_ICON_SPEED,
    BG_ACHIEVEMENT_ICON_DRAG,
    BG_ACHIEVEMENT_ICON_DERBY,
    BG_ACHIEVEMENT_ICON_SURVIVOR,
    BG_ACHIEVEMENT_ICON_ZONES,
    BG_ACHIEVEMENT_ICON_AUTOBALL,
    BG_ACHIEVEMENT_ICON_TEAM,
    BG_ACHIEVEMENT_ICON_NOS,
    BG_ACHIEVEMENT_ICON_SCHOOL,
    BG_ACHIEVEMENT_ICON_GHOST,
    BG_ACHIEVEMENT_ICON_HOTPOTATO,
    BG_ACHIEVEMENT_ICON_COUNT
} bgAchievementIcon_t;

typedef struct {
    double threshold;
    const char *name;
    const char *description;
} bgAchievementTierDef_t;

typedef struct {
    const char *title;
    const bgAchievementTierDef_t *tiers;
    int tierCount;
    bgAchievementIcon_t icon;
} bgAchievementCategoryDef_t;

typedef enum {
    BG_ACHIEVEMENT_DISTANCE = 0,
    BG_ACHIEVEMENT_KILLS,
    BG_ACHIEVEMENT_WINS,
    BG_ACHIEVEMENT_SPRINT_WINS,
    BG_ACHIEVEMENT_FLAG_CAPTURES,
    BG_ACHIEVEMENT_FLAG_ASSISTS,
    BG_ACHIEVEMENT_FUEL,
    BG_ACHIEVEMENT_ACCURACY,
    BG_ACHIEVEMENT_EXCELLENT,
    BG_ACHIEVEMENT_IMPRESSIVE,
    BG_ACHIEVEMENT_PERFECT,
    /* v0.9: the newer modes; appended, the ladder keeps the order */
    BG_ACHIEVEMENT_PODIUMS,
    BG_ACHIEVEMENT_TOP_SPEED,
    BG_ACHIEVEMENT_DRAG_WINS,
    BG_ACHIEVEMENT_DERBY_WRECKS,
    BG_ACHIEVEMENT_SURVIVOR,
    BG_ACHIEVEMENT_ZONE_TIME,
    BG_ACHIEVEMENT_AUTOBALL_GOALS,
    BG_ACHIEVEMENT_TEAM_WINS,
    BG_ACHIEVEMENT_NOS,
    BG_ACHIEVEMENT_SCHOOL,
    BG_ACHIEVEMENT_GHOST,
    BG_ACHIEVEMENT_HOTPOTATO_PASSES,	/* appended: the ladder keeps the order */
    BG_ACHIEVEMENT_CATEGORY_COUNT
} bgAchievementCategory_t;

#define BG_ACHIEVEMENT_MAX_TIERS 8
#define BG_ACHIEVEMENT_TOTAL_COUNT (BG_ACHIEVEMENT_CATEGORY_COUNT * BG_ACHIEVEMENT_MAX_TIERS)

extern const bgAchievementTierDef_t bg_distanceAchievementTiers[];
extern const bgAchievementTierDef_t bg_killAchievementTiers[];
extern const bgAchievementTierDef_t bg_winAchievementTiers[];
extern const bgAchievementTierDef_t bg_sprintWinAchievementTiers[];
extern const bgAchievementTierDef_t bg_flagCaptureAchievementTiers[];
extern const bgAchievementTierDef_t bg_flagAssistAchievementTiers[];
extern const bgAchievementTierDef_t bg_fuelAchievementTiers[];
extern const bgAchievementTierDef_t bg_accuracyAchievementTiers[];
extern const bgAchievementTierDef_t bg_excellentAchievementTiers[];
extern const bgAchievementTierDef_t bg_impressiveAchievementTiers[];
extern const bgAchievementTierDef_t bg_perfectAchievementTiers[];
extern const bgAchievementTierDef_t bg_podiumAchievementTiers[];
extern const bgAchievementTierDef_t bg_topSpeedAchievementTiers[];
extern const bgAchievementTierDef_t bg_dragWinAchievementTiers[];
extern const bgAchievementTierDef_t bg_derbyWreckAchievementTiers[];
extern const bgAchievementTierDef_t bg_survivorAchievementTiers[];
extern const bgAchievementTierDef_t bg_zoneTimeAchievementTiers[];
extern const bgAchievementTierDef_t bg_autoballGoalAchievementTiers[];
extern const bgAchievementTierDef_t bg_teamWinAchievementTiers[];
extern const bgAchievementTierDef_t bg_nosAchievementTiers[];
extern const bgAchievementTierDef_t bg_schoolAchievementTiers[];
extern const bgAchievementTierDef_t bg_ghostAchievementTiers[];
extern const bgAchievementTierDef_t bg_hotPotatoPassAchievementTiers[];

extern const char *const bg_achievementMedalLockedPaths[BG_ACHIEVEMENT_ICON_COUNT];
extern const char *const bg_achievementMedalUnlockedPaths[BG_ACHIEVEMENT_ICON_COUNT];
extern const char *const bg_achievementMedalTierPaths[BG_ACHIEVEMENT_ICON_COUNT][BG_ACHIEVEMENT_MAX_TIERS];

extern const bgAchievementCategoryDef_t bg_achievementCategories[BG_ACHIEVEMENT_CATEGORY_COUNT];

int BG_AchievementCategoryCount( void );
const bgAchievementCategoryDef_t *BG_AchievementGetCategory( int index );
int BG_AchievementTierCount( int categoryIndex );
const bgAchievementTierDef_t *BG_AchievementGetTier( int categoryIndex, int tierIndex );
int BG_AchievementUnlockedTiers( const bgAchievementCategoryDef_t *category, double progress );
double BG_AchievementProgress( int categoryIndex, const profile_stats_t *stats );
int BG_AchievementSchoolGolds( int schoolGoldMask );

#endif // BG_ACHIEVEMENTS_H
