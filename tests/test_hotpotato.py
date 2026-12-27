"""Hot Potato (GT_HOTPOTATO): the fuse rule, the menus and the maps."""
import os
import re
import subprocess

import pytest

ROOT = os.path.join(os.path.dirname(__file__), '..')
CODE = os.path.join(ROOT, 'engine', 'code')


def read(*parts):
    return open(os.path.join(ROOT, *parts), encoding='latin-1').read()


@pytest.fixture(scope='module')
def fuse(tmp_path_factory):
    """G_HotPotato_FuseSeconds compiled on its own, with the cvars stubbed."""
    src = read('engine', 'code', 'game', 'g_hotpotato.c')
    i = src.index('int G_HotPotato_FuseSeconds( int alive ) {')
    body = src[i:src.index('\n}\n', i) + 3]
    prog = r'''
#include <stdio.h>
#include <stdlib.h>
typedef struct { int integer; } vmCvar_t;
vmCvar_t g_hotPotatoFusePerCar, g_hotPotatoMinFuse;
vmCvar_t g_hotPotatoRandomFuse, g_hotPotatoRandomFuseMin, g_hotPotatoRandomFuseMax;
''' + body + r'''
int main( int argc, char **argv ) {
	int i, n = argc > 7 ? atoi( argv[7] ) : 1;
	g_hotPotatoFusePerCar.integer = atoi( argv[1] );
	g_hotPotatoMinFuse.integer = atoi( argv[2] );
	if ( argc > 6 ) {
		g_hotPotatoRandomFuse.integer = atoi( argv[4] );
		g_hotPotatoRandomFuseMin.integer = atoi( argv[5] );
		g_hotPotatoRandomFuseMax.integer = atoi( argv[6] );
	}
	for ( i = 0; i < n; i++ )
		printf( "%d\n", G_HotPotato_FuseSeconds( atoi( argv[3] ) ) );
	return 0;
}
'''
    d = tmp_path_factory.mktemp('potato')
    (d / 'f.c').write_text(prog)
    subprocess.run(['gcc', '-Wall', '-Werror', '-o', str(d / 'f'), str(d / 'f.c')], check=True)
    def run(per, minimum, alive, rnd=None, n=1):
        args = [str(d / 'f'), str(per), str(minimum), str(alive)]
        if rnd:
            args += [str(v) for v in rnd] + [str(n)]
        out = [int(v) for v in subprocess.run(args, capture_output=True, text=True).stdout.split()]
        return out[0] if n == 1 else out
    return run


def test_fuse(fuse):
    # 5 s per car still in, never under 20 s
    assert [fuse(5, 20, n) for n in (8, 7, 6, 5, 4, 3, 2)] == [40, 35, 30, 25, 20, 20, 20]
    # broken settings fall back to the defaults
    assert fuse(0, 0, 8) == 40


def test_random_fuse(fuse):
    """The mutator: 15 to 25 seconds whatever the number of cars, broken
    bounds clamped (at least 5 s, max not under min)."""
    got = fuse(5, 20, 8, (1, 15, 25), 400)
    assert min(got) >= 15 and max(got) <= 25 and len(set(got)) > 5
    assert set(fuse(5, 20, 2, (1, 15, 25), 200)) <= set(range(15, 26))
    assert set(fuse(5, 20, 8, (1, 1, 3), 50)) == {5}
    assert set(fuse(5, 20, 8, (1, 30, 10), 50)) == {30}
    assert fuse(5, 20, 8, (0, 15, 25)) == 40


def test_gametype_value():
    assert re.search(r'GT_HOTPOTATO\s*=\s*10,', read('engine', 'code', 'qcommon', 'q_gametype.h'))
    bg = read('engine', 'code', 'game', 'bg_misc.c')
    assert 'case GT_HOTPOTATO:      return "hotpotato";' in bg
    assert 'case GT_HOTPOTATO:      return "Hot Potato";' in bg


def test_start_server_lists_match():
    """The display list, GT_ to list and list to GT_ tables must agree."""
    src = read('engine', 'code', 'q3_ui', 'ui_rally_startserver.c')
    items = re.findall(r'"([^"]+)"', src[src.index('static const char *gametype_items[] = {'):
                                         src.index('0\n};', src.index('static const char *gametype_items[] = {'))])
    remap = re.findall(r'GT_\w+', src[src.index('static int gametype_remap[] = {'):src.index('};', src.index('static int gametype_remap[] = {'))])
    block = src[src.index('static int gametype_remap2[] = {'):src.index('};', src.index('static int gametype_remap2[] = {'))]
    remap2 = [int(x) for x in re.findall(r'^\s*(\d+),', block, re.M)]
    values = {m.group(1): int(m.group(2)) for m in re.finditer(r'(GT_\w+)\s*=\s*(\d+)', read('engine', 'code', 'qcommon', 'q_gametype.h'))}
    assert len(items) == len(remap)
    assert re.search(r'static const char \*gametype_items\[%d\];' % (len(items) + 1), src)
    for index, gt in enumerate(remap):
        assert remap2[values[gt]] == index, gt
    assert items[remap.index('GT_HOTPOTATO')] == 'Hot Potato'


def test_maps():
    arenas = {}
    for name in os.listdir(os.path.join(ROOT, 'baseq3r', 'scripts')):
        if name.endswith('.arena') and name != 'test.arena':
            m = re.search(r'type\s+"([^"]*)"', read('baseq3r', 'scripts', name))
            if m:
                arenas[name] = m.group(1).split()
    for name, types in arenas.items():
        if 'q3r_dm' in types or 'q3r_autoball' in types:
            assert 'q3r_hotpotato' in types, name
    assert sum('q3r_hotpotato' in t for t in arenas.values()) >= 10


def test_assets_and_config():
    for path in ('models/hotpotato/bomb.md3', 'models/hotpotato/bomb_body.tga', 'models/hotpotato/bomb_cap.tga',
                 'models/hotpotato/bomb_fuse.tga', 'sound/feedback/potato_tick.wav',
                 'sound/feedback/potato_alarm.wav', 'scripts/q3r_hotpotato.shader', 'q3r_hotpotato.cfg'):
        assert os.path.exists(os.path.join(ROOT, 'baseq3r', path)), path
    cfg = read('baseq3r', 'q3r_hotpotato.cfg')
    assert 'g_gametype 10' in cfg and 'sv_ladderEnabled 0' in cfg
    cgame = read('engine', 'code', 'cgame', 'cg_main.c')
    for path in ('models/hotpotato/bomb.md3', 'sound/feedback/potato_tick.wav', 'sound/feedback/potato_alarm.wav'):
        assert path in cgame


def test_status_parse_does_not_trust_sscanf_count():
    """The QVM's sscanf returns 0 whatever it read (bg_lib.c): a test on its
    result hid the bomb, the fuse and the toasts in the QVM build."""
    src = read('engine', 'code', 'cgame', 'cg_hotpotato.c')
    i = src.index('void CG_ParseHotPotatoStatus( void ) {')
    body = src[i:src.index('\n}\n', i)]
    assert not re.search(r'sscanf\([^;]*\)\s*[<>=!]', body)


def test_no_fuel():
    """Hot Potato never burns fuel; game and cgame ask the same helper."""
    bg = read('engine', 'code', 'game', 'bg_misc.c')
    i = bg.index('qboolean BG_GametypeUsesFuel( int gametype ) {')
    body = bg[i:bg.index('\n}\n', i)]
    for gt in ('GT_HOTPOTATO', 'GT_AUTOBALL', 'GT_DRAG'):
        assert gt in body
    assert 'BG_GametypeUsesFuel( g_gametype.integer )' in read('engine', 'code', 'game', 'g_active.c')
    assert 'BG_GametypeUsesFuel( cgs.gametype )' in read('engine', 'code', 'cgame', 'cg_predict.c')


def test_bomb_shield_rules():
    """The shield: never to the carrier, blocks passes and new bombs, spawns on
    deathmatch spawn points, never in the last duel."""
    g = read('engine', 'code', 'game', 'g_hotpotato.c')
    touch = g[g.index('static void G_HotPotato_ShieldTouch'):g.index('/* the pickup on a deathmatch spawn point')]
    assert 'n == level.potatoCarrier' in touch
    contact = g[g.index('void G_HotPotato_VehicleContact'):g.index('/* cars take damage only')]
    assert 'G_HotPotato_Shielded( taker )' in contact
    frame = g[g.index('void G_HotPotato_Frame'):g.index('void G_HotPotato_VehicleContact')]
    assert '!G_HotPotato_Shielded( list[i] )' in frame
    assert 'info_player_deathmatch' in g
    plan = g[g.index('static void G_HotPotato_PlanShields'):g.index('static void G_HotPotato_ShieldTouch')]
    assert 'slots = alive - 2' in plan and 'HOTPOTATO_MAX_SHIELDS' in plan
    assert 'alive <= 2' in g
    # the cvars and their defaults
    m = read('engine', 'code', 'game', 'g_main.c')
    for cvar, default in (('g_hotPotatoShields', '2'), ('g_hotPotatoShieldTime', '20'),
                          ('g_hotPotatoRandomFuse', '0'), ('g_hotPotatoRandomFuseMin', '15'),
                          ('g_hotPotatoRandomFuseMax', '25')):
        assert re.search(r'"%s", "%s"' % (cvar, default), m), cvar
        assert cvar in read('baseq3r', 'server_example.cfg')
    # bots: the carrier ignores shielded cars
    assert 'G_HotPotato_Shielded( i )' in read('engine', 'code', 'game', 'ai_dmnet.c')


def test_bomb_shield_client():
    """cgame reads the shield pairs (all 13 fields), draws the shell and the
    pickup; the start server menu has both options; the assets are there."""
    c = read('engine', 'code', 'cgame', 'cg_hotpotato.c')
    scan = c[c.index('sscanf( status'):]
    assert scan[:scan.index(';')].count('%i') == 13
    assert 'CG_HotPotato_ShieldShell( ent, state )' in read('engine', 'code', 'cgame', 'cg_players.c')
    ui = read('engine', 'code', 'q3_ui', 'ui_rally_startserver.c')
    assert '"Random Fuse:"' in ui and '"Bomb Shields:"' in ui and '"g_hotPotatoShields"' in ui
    for f in ('shield.md3', 'shield_shell.tga', 'shield_sign.tga'):
        assert os.path.isfile(os.path.join(ROOT, 'baseq3r', 'models', 'hotpotato', f)), f
    with open(os.path.join(ROOT, 'baseq3r', 'models', 'hotpotato', 'shield.md3'), 'rb') as fh:
        assert fh.read(4) == b'IDP3'
    sh = read('baseq3r', 'scripts', 'q3r_hotpotato.shader')
    for name in ('models/hotpotato/shield_bubble', 'models/hotpotato/shield_sign', 'hotpotato/shieldshell'):
        assert re.search(r'^%s\s*$' % re.escape(name), sh, re.M), name


def test_exit_rules_count_cars_by_slot():
    """A driver who is out and follows another car carries that car's
    playerState (number and health included). The exit checks must ask
    isRaceObserver by slot and skip followers, or the last car never wins
    (Hot Potato hung on q3r_dm02 with the player following the winner)."""
    m = read('engine', 'code', 'game', 'g_main.c')
    body = m[m.index('void CheckExitRules( void ) {'):]
    body = body[:body.index('\n}\n')]
    assert 'isRaceObserver( cl->ps.clientNum )' not in body
    assert body.count('isRaceObserver( i ) || ( cl->ps.pm_flags & PMF_FOLLOW )') == 3
    assert 'winner->ps.clientNum' not in body


def test_ladder_report():
    """The Ladder gets the Hot Potato career (wins, rounds, bomb passes) in
    the profile snapshot, the bombs a car rammed on in this match, and the
    Hot Potato wins for the Last One Standing tier (bg_achievements.c adds
    lcsWins, eliminationWins and hotPotatoWins)."""
    h = read('engine', 'code', 'game', 'bg_ladder.h')
    snap = h[:h.index('} ladderProfileSnapshot_t;')]
    for field in ('hotPotatoWins', 'hotPotatoCompleted', 'hotPotatoPasses'):
        assert re.search(r'int\s+' + field + ';', snap)
    player = h[h.index('} ladderProfileSnapshot_t;'):h.index('} ladderPlayerPayload_t;')]
    assert 'hotPotatoPasses;' in player

    p = read('engine', 'code', 'game', 'g_profile.c')
    for field in ('hotPotatoWins', 'hotPotatoCompleted', 'hotPotatoPasses'):
        assert 'outSnapshot->%s = s_profileState.stats.%s;' % (field, field) in p

    m = read('engine', 'code', 'game', 'g_main.c')
    assert 'player->hotPotatoPasses = client->potatoPasses;' in m
    for field in ('hotPotatoWins', 'hotPotatoCompleted', 'hotPotatoPasses'):
        assert 'snap->%s = G_Profile_ParseIntPublic( statsBuf, "%s", 0 );' % (field, field) in m
    assert 'ps.hotPotatoWins = snap->hotPotatoWins;' in m
    assert 'hotPotatoWins' in read('engine', 'code', 'game', 'bg_achievements.c')

    s = read('engine', 'code', 'server', 'sv_ladder.c')
    for field in ('hotPotatoWins', 'hotPotatoCompleted', 'hotPotatoPasses'):
        assert re.search(r'SNAP_INT\(\s*"%s",\s*%s\s*\)' % (field, field), s)
    assert 'payload->gametype == GT_HOTPOTATO ? qtrue : qfalse' in s


def test_score_is_blasts_survived():
    """A follower carries the followed car's health: he is not alive in Hot
    Potato (he scored for every bomb). The bomb is no suicide either: no point
    off for the carrier."""
    h = read('engine', 'code', 'game', 'g_hotpotato.c')
    alive = h[h.index('static qboolean G_HotPotato_Alive( int clientNum ) {'):]
    alive = alive[:alive.index('\n}\n')]
    assert 'cl->sess.spectatorState != SPECTATOR_FOLLOW' in alive
    assert '!( cl->ps.pm_flags & PMF_FOLLOW )' in alive
    c = read('engine', 'code', 'game', 'g_combat.c')
    assert re.search(r'if \( meansOfDeath != MOD_HOTPOTATO \)\s*AddScore\( attacker, self->r.currentOrigin, -1 \);', c)


def test_bomb_passes_achievement():
    """Bomb Passes: its own category, appended (the Ladder keeps the order),
    checked on every pass, with medals and a Paintshop sticker."""
    h = read('engine', 'code', 'game', 'bg_achievements.h')
    cats = h[h.index('BG_ACHIEVEMENT_DISTANCE = 0'):h.index('BG_ACHIEVEMENT_CATEGORY_COUNT')]
    assert cats.rstrip().splitlines()[-1].strip().startswith('BG_ACHIEVEMENT_HOTPOTATO_PASSES,')
    c = read('engine', 'code', 'game', 'bg_achievements.c')
    assert 'case BG_ACHIEVEMENT_HOTPOTATO_PASSES: return s->hotPotatoPasses;' in c
    table = c[c.index('bg_hotPotatoPassAchievementTiers[] = {'):]
    table = table[:table.index('};')]
    assert [float(x) for x in re.findall(r'\{ ([\d.]+),', table)] == [1, 25, 100, 250, 500, 1000, 2500, 5000]
    assert '"Bomb Passes", bg_hotPotatoPassAchievementTiers' in c
    assert 'X( "hotpotato" )' in c
    assert '#define LADDER_ACHIEVEMENT_CATEGORY_COUNT 23' in read('engine', 'code', 'game', 'bg_ladder.h')
    p = read('engine', 'code', 'game', 'g_profile.c')
    rec = p[p.index('void G_Profile_RecordHotPotatoPass( gclient_t *client ) {'):]
    rec = rec[:rec.index('\n}\n')]
    assert 'G_Profile_CheckAchievementProgress( client, BG_ACHIEVEMENT_HOTPOTATO_PASSES );' in rec
    for suffix in ['locked', 'unlocked'] + ['t%d' % i for i in range(1, 9)]:
        assert os.path.isfile(os.path.join(ROOT, 'baseq3r', 'menu', 'achievements', 'medal_hotpotato_%s.png' % suffix))
    assert os.path.isfile(os.path.join(ROOT, 'baseq3r', 'gfx', 'paintshop', 'stickers', 'ach_hotpotato.png'))
    assert '{ "ach_hotpotato", "Bomb Passes", 12, 0.8163f },' in read('engine', 'code', 'qcommon', 'paintshop_stickers.h')


def test_last_blast_ranks_again():
    """The bomb takes no point off its carrier, so no AddScore ranks the field
    after the blast: player_die must, or the car the last bomb blew up stays
    ahead of the winner (it ranked by health while both were alive). The rank
    update ends the match from inside the blast, so the exit rules must not
    declare the winner a second time."""
    c = read('engine', 'code', 'game', 'g_combat.c')
    assert re.search(r'if \( meansOfDeath != MOD_HOTPOTATO \)\s*AddScore\( attacker, self->r.currentOrigin, -1 \);'
                     r'\s*else[^;]*?CalculateRanks\(\);', c, re.S)
    m = read('engine', 'code', 'game', 'g_main.c')
    block = m[m.index('G_HotPotato_Frame();'):]
    block = block[:block.index('won %s!')]
    assert re.search(r'G_HotPotato_Frame\(\);.*?if \( level.finishRaceTime \)\s*return;', block, re.S)
