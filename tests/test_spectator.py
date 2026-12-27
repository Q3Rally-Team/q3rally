"""Watching a match: spectators and drivers who are out.

- A driver who is out follows someone straight away (the car that put him
  out, the bomb carrier, the race's best-placed car, the leader), and the
  camera moves on by itself when the one followed drops out.
- Hot Potato's bomb cam goes with every pass.
- Keys: forward/back and fire/alt fire pick the driver, the handbrake (or
  keypad 0) the view; no console lines for the switches.
"""
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def read(*parts):
    with open(os.path.join(ROOT, *parts), encoding='latin-1') as f:
        return f.read()


ACTIVE = read('engine', 'code', 'game', 'g_active.c')


def test_auto_target_order():
    body = ACTIVE[ACTIVE.index('static int G_SpectatorAutoTarget'):ACTIVE.index('/* the watching client goes over')]
    order = [body.index(s) for s in ('G_SpectatorTargetValid( preferred )', 'level.potatoCarrier',
                                     'STAT_POSITION', 'PERS_SCORE')]
    assert order == sorted(order)


def test_out_driver_follows_at_once():
    i = ACTIVE.index('ent->raceObserver = qtrue;')
    after = ACTIVE[i:i + 600]
    assert 'G_SpectatorAutoTarget( ent, client->lasthurt_client )' in after
    assert 'SPECTATOR_FOLLOW' in after


def test_camera_moves_on_when_target_drops_out():
    end = ACTIVE[ACTIVE.index('void SpectatorClientEndFrame'):]
    i = end.index('the one followed is out or gone')
    assert 'G_SpectatorAutoTarget( ent, -1 )' in end[i:i + 400]
    # before the old fallbacks (free camera / frozen view)
    assert i < end.index('drop them to free spectators unless they are dedicated camera followers')


def test_bomb_cam():
    g = read('engine', 'code', 'game', 'g_hotpotato.c')
    give = g[g.index('static void G_HotPotato_Give'):]
    give = give[:give.index('\n}\n')]
    assert 'G_Spectator_BombPassed( from, clientNum )' in give
    passed = ACTIVE[ACTIVE.index('void G_Spectator_BombPassed'):ACTIVE.index('void SpectatorThink')]
    assert 'cl->sess.spectatorClient == giver' in passed and 'followBomb' in passed


def test_keys():
    think = ACTIVE[ACTIVE.index('void SpectatorThink'):ACTIVE.index('ClientInactivityTimer')]
    assert 'ucmd->forwardmove' in think and 'BUTTON_ALT_ATTACK' in think
    assert 'Cmd_FollowCycle_f( ent, -1 )' in think
    assert re.search(r'BUTTON_REARATTACK.*\n.*BUTTON_HANDBRAKE', think)
    hud = read('engine', 'code', 'cgame', 'cg_hud_modern.c')
    assert 'trap_Key_GetKey( "+button14" )' in hud and '"%s %s DRIVER"' in hud


def test_no_console_lines_for_switches():
    assert 'print \\"Spectator Mode' not in ACTIVE
    assert 'Couldnt find valid observer spot' not in read('engine', 'code', 'game', 'g_rally_observer_cams.c')


def test_hot_potato_hud_when_following():
    c = read('engine', 'code', 'cgame', 'cg_hotpotato.c')
    assert 'mine = potato.carrier == cg.snap->ps.clientNum && !( cg.snap->ps.pm_flags & PMF_FOLLOW )' in c


VIEW = read('engine', 'code', 'cgame', 'cg_view.c')


def test_view_cycle_has_tv_cameras():
    think = ACTIVE[ACTIVE.index('void SpectatorThink'):ACTIVE.index('ClientInactivityTimer')]
    i = think.index('the views in turn')
    assert 'client->tvCam = qtrue' in think[i:i + 600]
    end = ACTIVE[ACTIVE.index('void SpectatorClientEndFrame'):]
    assert 'if ( ent->client->tvCam ) ent->client->ps.pm_flags |= PMF_TVCAM;' in end
    bg = re.sub(r'/\*.*?\*/', '', read('engine', 'code', 'game', 'bg_public.h'), flags=re.S)
    flags = {int(v) for v in re.findall(r'#define PMF_\w+\s+(\d+)', bg)}
    assert len(flags) == len(re.findall(r'#define PMF_\w+\s+\d+', bg)), 'two pmove flags share a bit'


def test_tv_camera_on_the_client():
    assert 'static qboolean CG_TVCamView( void )' in VIEW
    assert 'if ( CG_TVCamView() )' in VIEW
    assert 'if ( cg.tvCamFov > 0.0f )' in VIEW
    place = VIEW[VIEW.index('static qboolean CG_TVCam_Place'):VIEW.index('static qboolean CG_TVCamView')]
    assert 'MASK_SOLID' in place and 'down[2] -= 420.0f' in place	# sees the car, ground under it


def test_director():
    d = ACTIVE[ACTIVE.index('static void G_SpectatorDirector'):ACTIVE.index('G_Spectator_BombPassed')]
    assert 'DIRECTOR_HOLD' in d and 'DIRECTOR_MARGIN' in d and 'G_SpectatorInterest( i )' in d
    interest = ACTIVE[ACTIVE.index('static float G_SpectatorInterest'):ACTIVE.index('static void G_SpectatorDirector')]
    assert 'level.potatoCarrier' in interest and 'STAT_POSITION' in interest
    think = ACTIVE[ACTIVE.index('void SpectatorThink'):ACTIVE.index('ClientInactivityTimer')]
    assert 'client->director = !client->director' in think		# enter toggles it
    assert think.count('client->director = qfalse') >= 3		# picking a driver by hand ends it
    hud = read('engine', 'code', 'cgame', 'cg_hud_modern.c')
    assert '"AUTO \\xb7 TV CAMERA"' in hud and '%s AUTO' in hud


def test_derby_hit_flash():
    d = read('engine', 'code', 'cgame', 'cg_hud_derby.c')
    assert 'CG_SetScreenPlacement( PLACE_STRETCH, PLACE_STRETCH )' in d and 'PMF_TVCAM' in d


def test_follower_keeps_his_own_score_and_place():
    """Following copies the followed car's playerState for the snapshot. His
    score, kills and place must not become the follower's: the exit rules,
    the scoreboard and the Ladder read them (a Hot Potato match reported every
    car with the winner's score). The copy keeps them and the end of the frame
    puts the followed car's in for the HUD only."""
    a = read('engine', 'code', 'game', 'g_active.c')
    body = a[a.index('void SpectatorClientEndFrame( gentity_t *ent ) {'):]
    body = body[:body.index('\n}\n')]
    copy = body.index('memcpy( &ent->client->ps, &cl->ps, sizeof(playerState_t) );')
    assert body.index('G_FollowRestoreOwn( ent->client );') < copy
    assert 'memcpy( ent->client->ps.persistant, ownPersistant, sizeof( ownPersistant ) );' in body[copy:]
    assert 'ent->client->ps.stats[STAT_POSITION] = ownPosition;' in body[copy:]
    assert 'void G_FollowShowFollowed( void ) {' in a

    m = read('engine', 'code', 'game', 'g_main.c')
    frame = m[m.index('void G_RunFrame( int levelTime ) {'):]
    frame = frame[:frame.index('\n}\n')]
    assert frame.index('G_FollowRestoreOwn( &level.clients[i] );') < frame.index('G_RunWeather();')
    # after the exit rules, as the very last step
    assert frame.index('CheckExitRules();') < frame.index('G_FollowShowFollowed();')
    assert frame.rstrip().endswith('G_FollowShowFollowed();')

    c = read('engine', 'code', 'game', 'g_cmds.c')
    assert 'G_FollowRestoreOwn( ent->client );' in c[c.index('void StopFollowing( gentity_t *ent ) {'):]
    board = c[c.index('void DeathmatchScoreboardMessage( gentity_t *ent ) {'):]
    board = board[:board.index('\n}\n')]
    assert 'pers = G_ClientOwnPersistant( cl );' in board
    assert 'cl->ps.persistant[' not in board
    assert 'G_ClientOwnPosition( cl ),' in board
    assert 'G_FollowRestoreOwn( client );' in read('engine', 'code', 'game', 'g_client.c')


def test_followers_get_the_derby_messages():
    """Who watches a Derby driver sees his hit toasts and his NO RAM
    warning, also for a bot (a bot's hits are only worked out when someone
    watches it)."""
    a = read('engine', 'code', 'game', 'g_active.c')
    assert 'int G_SendToFollowers( int clientNum, const char *cmd ) {' in a
    assert 'qboolean G_HasFollowers( int clientNum ) {' in a
    flush = a[a.index('static void G_DerbyFlushHit( gentity_t *ent ) {'):]
    flush = flush[:flush.index('\n}\n')]
    assert "if ( !( ent->r.svFlags & SVF_BOT ) )" in flush
    assert 'G_SendToFollowers( ent - g_entities, cmd );' in flush
    note = a[a.index('static void G_DerbyNoteHit('):]
    note = note[:note.index('\n}\n')]
    assert '( attacker->r.svFlags & SVF_BOT ) && !G_HasFollowers( attacker->s.number )' in note
    m = read('engine', 'code', 'game', 'g_main.c')
    noram = m[m.index('"cp \\"NO RAM! HIT AN OPPONENT - %d\\""'):]
    assert 'G_SendToFollowers( i, cmd );' in noram[:300]


def test_director_shows_the_blast():
    """A car that has just gone out (the bomb, a wreck, the finish line) stays
    on screen for its explosion: the director does not cut away for a while,
    and the hold ends before the wreck turns into an observer."""
    d = ACTIVE[ACTIVE.index('static void G_SpectatorDirector'):ACTIVE.index('G_Spectator_BombPassed')]
    assert 'level.clients[cur].finishRaceTime' in d and 'DIRECTOR_OUT_HOLD' in d
    hold = int(re.search(r'#define DIRECTOR_OUT_HOLD\s+(\d+)', ACTIVE).group(1))
    observer = int(re.search(r'#define RACE_OBSERVER_DELAY\s+(\d+)',
                             read('engine', 'code', 'game', 'bg_public.h')).group(1))
    assert 2000 <= hold < observer
    # the hold comes before the search for a better car
    assert d.index('DIRECTOR_OUT_HOLD') < d.index('G_SpectatorInterest( i )')


def test_no_lap_record_for_the_car_followed():
    """Out and following another car, the player's cgame sees that car's
    number: its finish is no lap record of his. Derby, LCS and Hot Potato have
    no laps at all."""
    r = read('engine', 'code', 'cgame', 'cg_rally_racetools.c')
    own = r[r.index('static qboolean CG_OwnLapRecord'):]
    own = own[:own.index('\n}\n')]
    assert 'PMF_FOLLOW' in own and 'BG_GametypeIsLastStanding( cgs.gametype )' in own
    assert r.count('CG_OwnLapRecord( client )') == 2
    assert 'if ( client == cg.snap->ps.clientNum ) {\n\t\t\tCG_GhostKeepBestSplits' not in r
