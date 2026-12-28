"""Headlights over the network, the Autoball full time, the team podium and the
"Start match" wording.

- EF_HEADLIGHTS has to be one of the 19 eFlags bits the server sends (msg.c),
  or nobody sees another car's lights. The award sprites became a number in
  three bits (EF_AWARD_MASK) to make room.
- Autoball: the deciding goal is celebrated in full, the winners then
  celebrate for g_autoballEndDelay seconds (fireworks, "RED WINS!") before
  the end screen.
- A team podium on the end screen shows its drivers' cars in turn.
- Menus say "match" in the modes that are no race.
"""
import os
import re

ROOT = os.path.join(os.path.dirname(__file__), '..')
CODE = os.path.join(ROOT, 'engine', 'code')


def read(*parts):
    return open(os.path.join(CODE, *parts), encoding='latin-1').read()


def function(src, head):
    i = src.index(head)
    return src[i:src.index('\n}\n', i) + 3]


def flags():
    src = read('qcommon', 'q_shared.h')
    return {name: int(value, 16) for name, value in
            re.findall(r'^#define\s+(EF_\w+)\s+0x([0-9A-Fa-f]+)', src, re.M)}


def sent_bits():
    msg = read('qcommon', 'msg.c')
    return int(re.search(r'\{ NETF\(eFlags\), (\d+) \}', msg).group(1))


def test_headlights_are_sent():
    f = flags()
    assert sent_bits() == 19                    # unchanged: old demos still play
    assert f['EF_HEADLIGHTS'] < 1 << 19
    assert f['EF_REPLAY'] < 1 << 19
    # both conversions set it: the server sends its cars through the
    # extrapolating one (g_active.c)
    bg = read('game', 'bg_misc.c')
    for head in ('void BG_PlayerStateToEntityState( playerState_t *ps, entityState_t *s, qboolean snap ) {',
                 'void BG_PlayerStateToEntityStateExtraPolate('):
        assert 'CF_HEADLIGHTS' in function(bg, head), head


def test_sent_flags_do_not_share_bits():
    f = flags()
    awards = {name: value for name, value in f.items() if name.startswith('EF_AWARD_') and name != 'EF_AWARD_MASK'}
    mask = f['EF_AWARD_MASK']
    sent = {name: value for name, value in f.items()
            if value < 1 << 19 and name not in awards and name != 'EF_AWARD_MASK'}
    # the single flags: one bit each, none in another's or the awards' bits
    seen = 0
    for name, value in sent.items():
        assert value & (value - 1) == 0, name
        assert not value & seen, name
        assert not value & mask, name
        seen |= value
    # the awards: different numbers inside the mask, none zero
    sent_awards = {n: v for n, v in awards.items() if v < 1 << 19}
    assert all(v & ~mask == 0 and v for v in sent_awards.values())
    assert len(set(sent_awards.values())) == len(sent_awards) == 7


def test_awards_are_set_one_at_a_time_and_compared_as_numbers():
    for path in ('g_team.c', 'g_weapon.c', 'g_active.c', 'g_combat.c'):
        src = read('game', path)
        # every award is cleared through the mask
        assert '&= ~( EF_AWARD' not in src and '&= ~(EF_AWARD' not in src, path
    players = read('cgame', 'cg_players.c')
    sprites = function(players, 'static void CG_PlayerSprites( centity_t *cent ) {')
    assert re.search(r'eFlags & EF_AWARD_(?!MASK)', sprites) is None
    assert sprites.count('( cent->currentState.eFlags & EF_AWARD_MASK ) == EF_AWARD_') == 7


def test_deciding_goal_is_celebrated_then_the_winners():
    ball = read('game', 'g_autoball.c')
    hold = function(ball, 'qboolean G_Autoball_HoldMatchEnd( void ) {')
    assert 'return level.time < level.autoballStateEnd ? qtrue : qfalse;' in hold
    assert 'level.time >= level.autoballStateEnd && !G_Autoball_MatchDecided()' in ball
    full = function(ball, 'void G_Autoball_FullTime( void ) {')
    assert 'AUTOBALL_SOUND_GOAL_HORN' in full and 'AUTOBALL_SOUND_CROWD' in full
    delay = function(ball, 'int G_Autoball_EndDelay( void ) {')
    assert 'g_autoballEndDelay.integer' in delay
    main = read('game', 'g_main.c')
    assert '{ &g_autoballEndDelay, "g_autoballEndDelay", "6", CVAR_ARCHIVE, 0, qfalse },' in main
    assert 'G_Autoball_FullTime();' in function(main, 'void LogExit( const char *string ) {')
    exits = function(main, 'void CheckExitRules( void ) {')
    assert 'G_Autoball_EndDelay()' in exits
    capture = exits[exits.index('g_capturelimit.integer ) {'):]
    assert capture.index('G_Autoball_HoldMatchEnd()') < capture.index('LogExit( "Capturelimit hit." )')


def test_full_time_fireworks_and_result():
    ball = read('cgame', 'cg_autoball.c')
    winner = function(ball, 'int CG_Autoball_FullTimeWinner( void ) {')
    for part in ('cg.intermissionStarted', 'PM_INTERMISSION', 'cgs.scores1', 'cgs.scores2'):
        assert part in winner
    assert 'CG_Autoball_FullTimeEffects();' in function(ball, 'void CG_Autoball_AddSceneEffects( void ) {')
    # the goal camera lets go at full time
    shot = function(ball, 'static int CG_Autoball_TVGoalShot(')
    assert shot.index('CG_Autoball_FullTimeWinner()') < shot.index('AUTOBALL_STATE_GOAL')
    # and looks at the winners' cars
    assert 'CG_Autoball_TeamCars( CG_Autoball_FullTimeWinner(), spots )' in function(ball, 'static void CG_Autoball_TVShoot(')
    hud = read('cgame', 'cg_hud_modern.c')
    messages = function(hud, 'void CG_ModernHUD_DrawMessages( void ) {')
    assert messages.index('MH_AutoballFullTime()') < messages.index('MH_AutoballGoal()')
    assert '"RED WINS!"' in hud and '"BLUE WINS!"' in hud and 'FULL TIME' in hud
    cfg = open(os.path.join(ROOT, 'baseq3r', 'server_example.cfg'), encoding='latin-1').read()
    assert 'g_autoballEndDelay 6' in cfg


def test_team_podium_cycles_the_cars():
    hud = read('cgame', 'cg_hud_modern.c')
    assert hud.count('mhEnd.memberClient[') >= 3        # both team podiums fill it
    shown = function(hud, 'static int MH_PodiumShown( int k ) {')
    assert 'MH_PODIUM_CYCLE' in shown and 'infoValid' in shown and 'count < 2' in shown
    assert 'car = mhEnd.memberClient[k][shown]' in hud


def test_menus_say_match_outside_races():
    ingame = read('q3_ui', 'ui_ingame.c')
    assert 'BG_GametypeIsRace( atoi( Info_ValueForKey( info, "g_gametype" ) ) )' in function(ingame, 'qboolean InGame_IsRace( void ) {')
    for word in ('RESTART', 'RESUME', 'LEAVE'):
        assert f'"{word} MATCH"' in ingame
    assert '"Start match"' in read('q3_ui', 'ui_rally_offlinerules.c')
    assert '"START MATCH"' in read('q3_ui', 'ui_rally_startserver.c')
    # and the headings: "YOUR NEXT MATCH.", "YOUR MATCH", "MATCH RULES"
    rules = read('q3_ui', 'ui_rally_offlinerules.c')
    for words in ('"MATCH."', '"YOUR MATCH"', '"MATCH RULES"'):
        assert words in rules
    assert '"MATCH."' in read('q3_ui', 'ui_rally_offline.c')
    assert 'l->match ? "YOUR MATCH" : "YOUR RACE"' in read('q3_ui', 'ui_rally_offlinerulelayout.c')
    layout = read('q3_ui', 'ui_rally_offlinerulelayout.c')
    assert 'l->startLabel' in layout and 'Start server' not in layout
    config = read('q3_ui', 'ui_rally_configlayout.c')
    assert '"Resume match"' in config and 'InGame_IsRace' not in config   # the layout stays pure
