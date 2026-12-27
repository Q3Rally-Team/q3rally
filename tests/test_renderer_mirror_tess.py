"""The mirror/water visibility test must not leave its surface in the shared tess buffer.

SurfIsOffscreen tessellates the tested surface into tess. Left there, the back end's
next RB_EndSurface (RB_DrawBuffer at the start of the next frame) drew it again with
the screen framebuffer and the 2D projection: on q3r_riviera with r_water 1 the sea
covered the whole picture, HUD included, in its blue.
"""
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))


def read(*parts):
    with open(os.path.join(ROOT, *parts), encoding='latin-1') as f:
        return f.read()


def test_offscreen_test_clears_tess():
    s = read('engine', 'code', 'renderergl2', 'tr_main.c')
    wrapper = s[s.index('static qboolean SurfIsOffscreen( const drawSurf_t *drawSurf, vec4_t clipDest[128] ) {'):]
    wrapper = wrapper[:wrapper.index('\n}\n')]
    assert 'SurfIsOffscreenTest( drawSurf, clipDest );' in wrapper
    for field in ('numIndexes', 'firstIndex', 'numVertexes'):
        assert re.search(r'tess\.%s = 0;' % field, wrapper)
    # the mirror code goes through the wrapper
    assert 'if ( SurfIsOffscreen( drawSurf, clipDest ) ) {' in s
    assert s.count('SurfIsOffscreenTest(') == 2  # definition and the wrapper's call
