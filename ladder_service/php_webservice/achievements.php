<?php

declare(strict_types=1);

const LADDER_ACHIEVEMENT_COUNT = 23;
const LADDER_ACHIEVEMENT_MAX_TIER = 8;

// Indices and thresholds follow bg_achievementCategories in bg_achievements.c.
// 19-21 (Nitro Burned, Driving School, Ghost Beaten) come only from the local
// client snapshot; 22 (Bomb Passes) counts the career's Hot Potato passes.
const LADDER_ACHIEVEMENT_CAREER_RULES = [
    0 => [['distanceKm'], [10, 50, 150, 300, 600, 1500, 5000, 10000]],
    1 => [['kills'], [10, 25, 50, 100, 250, 500, 1000, 2500]],
    2 => [['wins'], [1, 3, 10, 20, 30, 40, 50, 100]],
    3 => [['sprintWins'], [1, 3, 10, 20, 30, 40, 50, 100]],
    4 => [['flagCaptures'], [1, 5, 10, 25, 50, 75, 100, 150]],
    5 => [['flagAssists'], [1, 5, 10, 25, 50, 75, 100, 150]],
    6 => [['fuelUsed'], [10, 50, 100, 250, 500, 1000, 2500, 5000]],
    7 => [['accuracyAwards'], [1, 5, 10, 20, 35, 50, 75, 100]],
    8 => [['excellentAwards'], [1, 5, 10, 20, 35, 50, 75, 100]],
    9 => [['impressiveAwards'], [1, 5, 10, 20, 35, 50, 75, 100]],
    10 => [['perfectAwards'], [1, 3, 5, 10, 20, 35, 50, 75]],
    11 => [['racingPodiums', 'racingDmPodiums', 'teamRacingPodiums', 'teamRacingDmPodiums'], [1, 5, 10, 25, 50, 100, 200, 350]],
    12 => [['topSpeedKph'], [120, 150, 180, 200, 220, 240, 260, 280]],
    13 => [['dragWins'], [1, 3, 10, 20, 30, 40, 50, 100]],
    14 => [['derbyKills'], [5, 25, 50, 100, 250, 500, 1000, 2500]],
    15 => [['lcsWins', 'eliminationWins', 'hotPotatoWins'], [1, 3, 10, 20, 30, 40, 50, 100]],
    16 => [['dominationZoneHoldMs', 'kothZoneHoldMs'], [5, 15, 30, 60, 120, 240, 480, 1000], 60000],
    17 => [['autoballGoals'], [1, 5, 10, 25, 50, 100, 200, 350]],
    18 => [['teamWins', 'teamRacingWins', 'teamRacingDmWins', 'ctfWins', 'ctf4Wins', 'dominationWins', 'kothWins', 'autoballWins'],
           [1, 5, 10, 25, 50, 100, 200, 350]],
    22 => [['hotPotatoPasses'], [1, 25, 100, 250, 500, 1000, 2500, 5000]],
];

/** Merge earned tiers by category. Null means the category has no reported progress. */
function ladder_achievement_tiers(array $career, mixed ...$snapshots): array
{
    $tiers = array_fill(0, LADDER_ACHIEVEMENT_COUNT, null);
    foreach ($snapshots as $snapshot) {
        if (!is_array($snapshot)) {
            continue;
        }
        foreach ($tiers as $index => $existing) {
            $tier = $snapshot[$index] ?? null;
            if (is_int($tier) && $tier >= 0 && $tier <= LADDER_ACHIEVEMENT_MAX_TIER) {
                $tiers[$index] = max($existing ?? 0, $tier);
            }
        }
    }

    foreach (LADDER_ACHIEVEMENT_CAREER_RULES as $index => $rule) {
        [$fields, $thresholds] = $rule;
        $progress = 0.0;
        foreach ($fields as $field) {
            $value = $career[$field] ?? null;
            if (is_numeric($value)) {
                $progress += max(0, (float)$value);
            }
        }
        if ($progress <= 0) {
            continue;
        }
        $progress /= $rule[2] ?? 1;
        $tier = 0;
        foreach ($thresholds as $threshold) {
            if ($progress < $threshold) {
                break;
            }
            ++$tier;
        }
        $tiers[$index] = max($tiers[$index] ?? 0, $tier);
    }

    while ($tiers && end($tiers) === null) {
        array_pop($tiers);
    }
    return $tiers;
}
