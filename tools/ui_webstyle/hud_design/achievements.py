"""Achievement medals of the v0.9 look: categories, glyphs, tier materials and the medal SVG.

Shared by gen.py (the design boards) and, once a direction is chosen, the PNG builder for
menu/achievements/. Glyphs are 24x24 stroke icons with round caps, like the HUD's (icons.py).
"""
from icons import ICON_PATHS

GLYPHS = {
    'distance': '<path d="M7 21L10 3M17 21L14 3"/><path d="M12 19v-2M12 13v-2M12 7V5"/>',
    'kills': '<path d="M6 11a6 6 0 0 1 12 0v4h-3v4H9v-4H6z"/><circle cx="9.5" cy="11" r="1.2"/><circle cx="14.5" cy="11" r="1.2"/>',
    'wins': '<path d="M5 21V4h14v9H5"/><path d="M5 8.5h14M9.7 4v9M14.3 4v9"/>',
    'sprint': '<circle cx="5" cy="12" r="2"/><circle cx="19" cy="12" r="2"/><path d="M7 12h9M13.5 9l3 3-3 3"/>',
    'flags': ICON_PATHS['flag'],
    'assists': '<path d="M12 3l7 3v5c0 5-3 8-7 10-4-2-7-5-7-10V6z"/><path d="M9 12l2 2 4-4"/>',
    'fuel': '<path d="M6 7h9l3 3v11H6z"/><path d="M9 4h4v3M9 12l6 6M15 12l-6 6"/>',
    'accuracy': ICON_PATHS['gun'],
    'excellent': '<path d="M6 13l6-6 6 6M6 19l6-6 6 6"/>',
    'impressive': '<path d="M13 2L5 14h6l-1 8 8-12h-6z"/>',
    'perfect': '<path d="M12 3l7 3v5c0 5-3 8-7 10-4-2-7-5-7-10V6z"/><path d="M12 8.5l1 2.2 2.4.3-1.8 1.6.5 2.4-2.1-1.2-2.1 1.2.5-2.4-1.8-1.6 2.4-.3z"/>',
    'podium': '<path d="M3 20h18M9 20V9h6v11M3 20v-6h6M15 20v-8h6v8"/>',
    'speed': '<path d="M4 17a8 8 0 1 1 16 0"/><path d="M12 17l5-6M4 17h2M18 17h2M12 9v2"/>',
    'drag': '<rect x="8" y="2" width="8" height="20" rx="2"/><circle cx="12" cy="7" r="1.6"/><circle cx="12" cy="12" r="1.6"/><circle cx="12" cy="17" r="1.6"/>',
    'derby': '<path d="M12 3l1.8 5 4.7-2.2-2.2 4.7L21 12l-4.7 1.5 2.2 4.7-4.7-2.2L12 21l-1.8-5-4.7 2.2 2.2-4.7L3 12l4.7-1.5-2.2-4.7 4.7 2.2z"/>',
    'survivor': '<path d="M4 18h16M5 18L4 8l5 4 3-6 3 6 5-4-1 10"/>',
    'zones': '<path d="M12 3l8 4.5v9L12 21l-8-4.5v-9z"/><circle cx="12" cy="12" r="2.5"/>',
    'autoball': ICON_PATHS['ball'],
    'team': '<circle cx="8" cy="8" r="3"/><circle cx="16" cy="8" r="3"/><path d="M3 20c0-4 2-6 5-6s5 2 5 6M11 20c0-4 2-6 5-6s5 2 5 6"/>',
    'nos': ICON_PATHS['nos'],
    'school': '<rect x="4" y="4" width="16" height="16" rx="2"/><path d="M10 8v8h5"/>',
    'ghost': '<path d="M6 20V10a6 6 0 0 1 12 0v10l-2-2-2 2-2-2-2 2-2-2z"/><circle cx="10" cy="11" r="1.1"/><circle cx="14" cy="11" r="1.1"/>',
    # the Hot Potato bomb: a round body, its cap, the burning fuse
    'hotpotato': '<circle cx="10" cy="14.5" r="6.5"/><path d="M14.4 9.7l1.9-1.9"/>'
                 '<path d="M16.3 7.8c.9-1.6 2.3-2.1 3.6-1.6"/><path d="M20.7 4.1l.4-1.7M21.9 5.4l1.6-.8M22 7.1l1.6.5"/>',
}

# the eight tiers: name, ring light, ring dark (a material each, iron to legend)
MATERIALS = [
    ('Iron', '#8a8f94', '#4a4e52'),
    ('Steel', '#c3ccd4', '#6d7780'),
    ('Bronze', '#e0a46a', '#8a5226'),
    ('Silver', '#f2f5f7', '#9aa4ad'),
    ('Gold', '#ffe08a', '#b8841f'),
    ('Platinum', '#e8fbff', '#7fb4c4'),
    ('Carbon', '#5a5a5a', '#161616'),
    ('Legend', '#ffb066', '#ff5500'),
]

# category: key, title, glyph, what counts, unit, thresholds, tier names; new: not in the game yet;
# track: needs a new stat
CATEGORIES = [
    ('distance', 'Distance Driven', 'distance', 'km driven', 'km', [10, 50, 150, 300, 600, 1500, 5000, 10000],
     ['Sunday Driver', 'Daily Commuter', 'Road Tripper', 'Night Rider', 'Highway Hero', 'Endurance Ace',
      'Globetrotter', 'Legend of Asphalt'], False, False),
    ('kills', 'Kills', 'kills', 'kills', '', [10, 25, 50, 100, 250, 500, 1000, 2500],
     ['Spark Starter', 'Arc Blazer', 'Demolition Driver', 'Pit Boss', 'Arena Menace', 'Road Reaper',
      'Overdrive Executioner', 'Apocalypse Engine'], False, False),
    ('wins', 'Wins', 'wins', 'wins in any mode', '', [1, 3, 10, 20, 30, 40, 50, 100],
     ['Checkered Debut', 'Podium Regular', 'Championship Hopeful', 'Series Star', 'Circuit Royalty',
      'Dynasty Driver', 'Hall of Fame', 'Centennial Champion'], False, False),
    ('sprint', 'Sprint Wins', 'sprint', 'sprint wins', '', [1, 3, 10, 20, 30, 40, 50, 100],
     ['Sprint Rookie', 'Quick Podiums', 'Sprint Specialist', 'Speed Series Star', 'Dash Dominator',
      'Momentum Master', 'Sprint Hall of Fame', 'Sprint Century'], False, False),
    ('flags', 'Flag Captures', 'flags', 'flags captured', '', [1, 5, 10, 25, 50, 75, 100, 150],
     ['Flag Rookie', 'Fast Courier', 'Relay Racer', 'Siege Runner', 'Banner Bandit', 'Frontline Phantom',
      'Flagship', 'Mythic Messenger'], False, False),
    ('assists', 'Flag Assists', 'assists', 'flag assists', '', [1, 5, 10, 25, 50, 75, 100, 150],
     ['Helping Hand', 'Wingman', 'Shield Mate', 'Escort Elite', 'Guardian Angel', 'Formation Leader',
      'Tactical Anchor', 'Legendary Support'], False, False),
    ('fuel', 'Fuel Burned', 'fuel', 'litres of fuel', 'l', [10, 50, 100, 250, 500, 1000, 2500, 5000],
     ['Fuel Sipper', 'Tank Tipper', 'Octane Addict', 'Combustion Captain', 'Turbo Baron', 'Inferno Investor',
      'Petrol Pharaoh', 'Galaxy Guzzler'], False, False),
    ('accuracy', 'Accuracy', 'accuracy', 'matches at 75 % accuracy', '', [1, 5, 10, 20, 35, 50, 75, 100],
     ['Sharpshooter', 'Deadeye', 'Pinpoint', 'Bullseye', 'Laser Focus', 'Hawkeye', 'True Aim',
      'Mark V Master'], False, False),
    ('excellent', 'Excellent', 'excellent', 'Excellent medals', '', [1, 5, 10, 20, 35, 50, 75, 100],
     ['Quick Combo', 'Chain Reaction', 'Volley Driver', 'Momentum Maker', 'Blitz Conductor',
      'Overdrive Duellist', 'Carnage Maestro', 'Legendary Combo'], False, False),
    ('impressive', 'Impressive', 'impressive', 'Impressive medals', '', [1, 5, 10, 20, 35, 50, 75, 100],
     ['Rail Pair', 'Polished Aim', 'Steel Focus', 'Ion Sight', 'Rail Virtuoso', 'Beam Savant', 'Arc Maestro',
      'Impeccable'], False, False),
    ('perfect', 'Perfect', 'perfect', 'matches without dying', '', [1, 3, 5, 10, 20, 35, 50, 75],
     ['Unscathed', 'Untouched', 'Flawless', 'Immaculate', 'Ghost Driver', 'Untouchable', 'Perfect Storm',
      'Mythic Survivor'], False, False),
    # new, from stats the profile already keeps
    ('podium', 'Podiums', 'podium', 'podium finishes (Racing, Racing DM, team races)', '',
     [1, 5, 10, 25, 50, 100, 200, 350],
     ['Champagne Shower', 'Box Visitor', 'Podium Regular', 'Trophy Cabinet', 'Silverware Collector',
      'Century on the Box', 'Podium Machine', 'Eternal Podium'], True, False),
    ('speed', 'Top Speed', 'speed', 'top speed reached', 'km/h', [120, 150, 180, 200, 220, 240, 260, 280],
     ['Highway Pace', 'Overtaking Lane', 'Autobahn Cruiser', 'Double Ton', 'Two-Twenty Club', 'Speed Demon',
      'Sound of Speed', 'Light Speed'], True, False),
    ('drag', 'Drag Wins', 'drag', 'Drag Race wins', '', [1, 3, 10, 20, 30, 40, 50, 100],
     ['Off the Line', 'Quarter Miler', 'Tree Reader', 'Launch Control', 'Strip Regular', 'Christmas Tree King',
      'Drag Royalty', 'Top Fuel'], True, False),
    ('derby', 'Derby Wrecks', 'derby', 'cars wrecked in Derby', '', [5, 25, 50, 100, 250, 500, 1000, 2500],
     ['Fender Bender', 'Bumper Car', 'Panel Beater', 'Wrecking Ball', 'Scrapyard Supplier', 'Crumple Zone',
      'Demolition Expert', 'Junkyard King'], True, False),
    ('survivor', 'Last One Standing', 'survivor', 'wins in Last Car Standing, Elimination and Hot Potato', '',
     [1, 3, 10, 20, 30, 40, 50, 100],
     ['Last One Running', 'Still Standing', 'Hard to Kill', 'Iron Chassis', 'Endurance Shell', 'Unbreakable',
      'Last Car Legend', 'Immortal Engine'], True, False),
    ('zones', 'Zone Holder', 'zones', 'minutes holding zones (Domination, King of the Hill)', 'min',
     [5, 15, 30, 60, 120, 240, 480, 1000],
     ['Squatter', 'Holding Ground', 'Zone Keeper', 'Hill Holder', 'Territory Boss', 'Landlord', 'Fortress',
      'King of All Hills'], True, False),
    ('autoball', 'Autoball Goals', 'autoball', 'Autoball goals', '', [1, 5, 10, 25, 50, 100, 200, 350],
     ['First Goal', 'Hat-Trick Hunter', 'Box Striker', 'Goal Machine', 'Golden Boot', 'Century Striker',
      'Stadium Hero', 'Autoball Legend'], True, False),
    ('team', 'Team Wins', 'team', 'wins with a team (TDM, team races, CTF, Domination, Autoball)', '',
     [1, 5, 10, 25, 50, 100, 200, 350],
     ['Team Player', 'Shared Glory', 'Squad Goals', 'Crew Chief', 'Team Captain', 'Dynasty Squad',
      'Hall of Teams', 'Eternal Squad'], True, False),
    # new, need a new stat
    ('nos', 'Nitro Burned', 'nos', 'seconds of NOS burned', 's', [60, 300, 900, 1800, 3600, 7200, 18000, 36000],
     ['First Squirt', 'Nitro Habit', 'Bottle Popper', 'Boost Junkie', 'Purple Flame', 'Nitrous Baron',
      'Rocket Fuel', 'Nitro Legend'], True, True),
    ('school', 'Driving School', 'school', 'gold medals in the driving school', '', [1, 2, 3, 4, 5, 6, 7, 8],
     ['Learner', 'Probation', 'Licensed', 'Advanced Driver', "Instructor's Pet", 'Honour Roll',
      'Top of the Class', 'Graduate with Honours'], True, True),
    ('ghost', 'Ghost Beaten', 'ghost', 'Ghost Races finished faster than the ghost', '',
     [1, 3, 10, 20, 30, 40, 50, 100],
     ['Phantom Chaser', 'Shadow Beater', 'Self Improver', 'Personal Best', 'Haunted Lap', 'Spectre Slayer',
      'Time Bender', 'Beyond the Ghost'], True, True),
    ('hotpotato', 'Bomb Passes', 'hotpotato', 'bombs rammed on in Hot Potato', '',
     [1, 25, 100, 250, 500, 1000, 2500, 5000],
     ['Hot Hands', 'Not It!', 'Quick Release', 'Fuse Dodger', 'Bomb Courier', 'Potato Juggler',
      'Detonation Dealer', 'Master of the Fuse'], True, False),
]

_uid = [0]


def _id(prefix):
    _uid[0] += 1
    return f'{prefix}{_uid[0]}'


def glyph(key, color, width=1.8):
    return (f'<g fill="none" stroke="{color}" stroke-width="{width}" stroke-linecap="round" '
            f'stroke-linejoin="round">{GLYPHS[key]}</g>')


def medal_hex(key, tier, size=120, badge=False):
    """Direction A, the plaque: a hexagon, its ring the tier's material, the glyph on a dark field and
    eight pips for the tiers. tier 0: locked; badge: the category's own medal (an accent ring, no pips)."""
    g = _id('g')
    if badge:
        tier = 8
    pts = lambda r: ' '.join(f'{50 + r * x:.2f},{50 + r * y:.2f}' for x, y in
                             ((0, -1), (0.866, -0.5), (0.866, 0.5), (0, 1), (-0.866, 0.5), (-0.866, -0.5)))
    if tier == 0:
        ring = f'<polygon points="{pts(46)}" fill="#1c1c1c" stroke="#3a3a3a" stroke-width="2"/>'
        field, gl, pip_on = '#121212', '#4a4a4a', '#3a3a3a'
        glow = ''
    else:
        name, light, dark = MATERIALS[tier - 1]
        ring = (f'<defs><linearGradient id="{g}" x1="0" y1="0" x2="0.4" y2="1"><stop offset="0" stop-color="{light}"/>'
                f'<stop offset="1" stop-color="{dark}"/></linearGradient></defs>'
                f'<polygon points="{pts(46)}" fill="url(#{g})"/>')
        field = '#141414' if tier != 7 else '#0d0d0d'
        gl = '#ffffff' if tier < 8 else '#ffb066'
        pip_on = light if tier not in (7,) else '#ff5500'
        glow = (f'<polygon points="{pts(49)}" fill="none" stroke="#ff5500" stroke-opacity="0.45" stroke-width="3"/>'
                if tier == 8 else '')
    inner = f'<polygon points="{pts(37)}" fill="{field}" stroke="#000" stroke-opacity="0.5" stroke-width="1"/>'
    if badge:
        ring = (f'<defs><linearGradient id="{g}" x1="0" y1="0" x2="0.4" y2="1"><stop offset="0" stop-color="#ff8a3d"/>'
                f'<stop offset="1" stop-color="#c23f00"/></linearGradient></defs><polygon points="{pts(46)}" fill="url(#{g})"/>')
        glow, gl = '', '#ffffff'
    pips = '' if badge else ''.join(f'<rect x="{30.5 + k * 5:.1f}" y="70" width="3.6" height="3.6" '
                   f'fill="{pip_on if k < tier else "#2c2c2c"}"/>' for k in range(8))
    icon = f'<g transform="translate(32 26) scale(1.5)">{glyph(key, gl, 1.6)}</g>'
    return (f'<svg width="{size}" height="{size}" viewBox="0 0 100 100" xmlns="http://www.w3.org/2000/svg">'
            f'{glow}{ring}{inner}{icon}{pips}</svg>')


def medal_plate(key, tier, size=120):
    """Direction B, the rally plate: a rounded door plate, a band in the tier's material, the glyph,
    the tier as a roman numeral."""
    g = _id('p')
    roman = ['', 'I', 'II', 'III', 'IV', 'V', 'VI', 'VII', 'VIII'][tier]
    if tier == 0:
        band = '<rect x="10" y="10" width="80" height="16" rx="4" fill="#2a2a2a"/>'
        plate, gl, num = '#161616', '#4a4a4a', '#3a3a3a'
        edge = '#333'
    else:
        name, light, dark = MATERIALS[tier - 1]
        band = (f'<defs><linearGradient id="{g}" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="{dark}"/>'
                f'<stop offset="0.5" stop-color="{light}"/><stop offset="1" stop-color="{dark}"/></linearGradient></defs>'
                f'<rect x="10" y="10" width="80" height="16" rx="4" fill="url(#{g})"/>')
        plate, gl, num, edge = '#f1efe9', '#141414', '#141414', light
        if tier == 7:
            plate, gl, num = '#1a1a1a', '#ffffff', '#ff5500'
        if tier == 8:
            plate, gl, num, edge = '#ff5500', '#111111', '#111111', '#ffb066'
    return (f'<svg width="{size}" height="{size}" viewBox="0 0 100 100" xmlns="http://www.w3.org/2000/svg">'
            f'<rect x="8" y="8" width="84" height="84" rx="10" fill="{plate}" stroke="{edge}" stroke-width="3"/>'
            f'{band}<g transform="translate(32 31) scale(1.5)">{glyph(key, gl, 2.0)}</g>'
            f'<text x="50" y="86" text-anchor="middle" font-family="Barlow Condensed, sans-serif" font-weight="700" '
            f'font-style="italic" font-size="14" fill="{num}">{roman}</text></svg>')


def medal_order(key, tier, size=120):
    """Direction C, the order: a round medal on a ribbon (like the driving school's medals), the ribbon
    in the tier's material, the glyph struck into the disc."""
    g = _id('o')
    if tier == 0:
        ribbon = '<path d="M34 4h12l8 26h-12zM66 4H54l-8 26h12z" fill="#2a2a2a"/>'
        disc = '<circle cx="50" cy="60" r="32" fill="#1c1c1c" stroke="#3a3a3a" stroke-width="2"/>'
        gl = '#4a4a4a'
        stars = ''
    else:
        name, light, dark = MATERIALS[tier - 1]
        ribbon = (f'<path d="M34 4h12l8 26h-12z" fill="#ff5500"/><path d="M66 4H54l-8 26h12z" fill="#1a1a1a"/>'
                  f'<path d="M40 4h6l8 26h-6z" fill="#ffffff" fill-opacity="0.85"/>')
        disc = (f'<defs><radialGradient id="{g}" cx="0.35" cy="0.3" r="0.8"><stop offset="0" stop-color="{light}"/>'
                f'<stop offset="1" stop-color="{dark}"/></radialGradient></defs>'
                f'<circle cx="50" cy="60" r="32" fill="url(#{g})"/>'
                f'<circle cx="50" cy="60" r="25" fill="none" stroke="#000" stroke-opacity="0.25" stroke-width="2"/>')
        gl = '#1a1a1a' if tier not in (7,) else '#ffffff'
        stars = ''.join(f'<circle cx="{50 + (k - (tier - 1) / 2) * 6:.1f}" cy="96" r="1.8" fill="{light}"/>'
                        for k in range(tier))
    return (f'<svg width="{size}" height="{size}" viewBox="0 0 100 100" xmlns="http://www.w3.org/2000/svg">'
            f'{ribbon}{disc}<g transform="translate(32 42) scale(1.5)">{glyph(key, gl, 2.0)}</g>{stars}</svg>')


STYLES = {'hex': medal_hex, 'plate': medal_plate, 'order': medal_order}
