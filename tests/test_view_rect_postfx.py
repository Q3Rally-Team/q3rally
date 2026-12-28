"""Screen space passes in a view smaller than the screen (demo archive preview).

The haze, motion blur, ambient occlusion and wet ground reflections read the
screen sized depth and colour buffers. In a smaller view they have to read
only the view's part of them (u_ViewRect), or the whole buffer is squeezed
into the view and shows as a faint, shifted copy of the scene.
"""
import os
import re

ROOT = os.path.join(os.path.dirname(__file__), '..')
R2 = os.path.join(ROOT, 'engine', 'code', 'renderergl2')


def read(*parts):
    return open(os.path.join(R2, *parts), encoding='latin-1').read()


def function(src, head):
    i = src.index(head)
    return src[i:src.index('\n}\n', i) + 3]


def test_uniform_table_matches_enum():
    local = read('tr_local.h')
    enum = local[local.index('typedef enum\n{\n\tUNIFORM_DIFFUSEMAP'):]
    enum = enum[:enum.index('UNIFORM_COUNT')]
    names = re.findall(r'^\s*(UNIFORM_\w+)', enum, re.M)
    glsl = read('tr_glsl.c')
    table = glsl[glsl.index('static uniformInfo_t uniformsInfo[] ='):]
    table = table[:table.index('};')]
    entries = re.findall(r'\{\s*"(u_\w+)"', table)
    assert len(names) == len(entries)
    i = names.index('UNIFORM_VIEWRECT')
    assert entries[i] == 'u_ViewRect'


def test_view_rect_from_viewport():
    body = function(read('tr_postprocess.c'), 'void RB_ViewRect( int width, int height, vec4_t rect )')
    for field in ('viewportX', 'viewportY', 'viewportWidth', 'viewportHeight'):
        assert field in body


def test_passes_set_view_rect():
    post = read('tr_postprocess.c')
    haze = function(post, 'void RB_Haze( FBO_t *dstFbo, ivec4_t dstBox )')
    assert 'UNIFORM_VIEWRECT' in haze
    # the depth is read from the view's part only
    assert 'FBO_BlitFromTexture( tr.hdrDepthImage, depthCorners' in haze
    assert 'UNIFORM_VIEWRECT' in function(post, 'void RB_MotionBlur(FBO_t *srcFbo, ivec4_t srcBox)')
    backend = read('tr_backend.c')
    ssao = backend[backend.index('GLSL_BindProgram(&tr.ssaoShader);'):]
    assert 'UNIFORM_VIEWRECT' in ssao[:ssao.index('RB_InstantQuad2')]
    shade = read('tr_shade.c')
    assert 'UNIFORM_VIEWRECT' in shade[shade.index('UNIFORM_WETPARAMS'):]


def test_shaders_work_in_the_view():
    haze = read('glsl', 'haze_fp.glsl')
    assert 'uniform vec4   u_ViewRect;' in haze
    assert '(1.0 - 2.0 * view.x)' in haze and '(2.0 * view.y - 1.0)' in haze

    blur = read('glsl', 'motionblur_fp.glsl')
    assert 'uniform vec4   u_ViewRect;' in blur
    assert 'vec4(view * 2.0 - 1.0' in blur
    assert 'var_Tex1 * 2.0 - 1.0' not in blur
    # samples stay inside the view
    assert 'u_ViewRect.xy + u_ViewRect.zw - u_InvTexRes * 0.5' in blur

    ssao = read('glsl', 'ssao_fp.glsl')
    assert '(tex - u_ViewRect.xy) / u_ViewRect.zw' in ssao
    assert 'offset *= u_ViewRect.zw;' in ssao

    wet = read('glsl', 'wetground_fp.glsl')
    assert 'u_ViewRect.xy + v * u_ViewRect.zw' in wet
    # every depth read goes through the view
    assert wet.count('texture2D(u_ScreenDepthMap') == 1


def corners(rect):
    """The texture corners RB_Haze passes (FBO_Blit's order: x0, y1, x1, y0)."""
    return (rect[0], rect[1] + rect[3], rect[0] + rect[2], rect[1])


def test_full_screen_is_unchanged():
    # the normal game view: the whole buffer, the same corners as before
    assert corners((0.0, 0.0, 1.0, 1.0)) == (0.0, 1.0, 1.0, 0.0)


def test_preview_reads_its_part():
    # a 762 x 302 preview at 419, 136 (GL, from below) of 1280 x 720
    rect = (419 / 1280, 136 / 720, 762 / 1280, 302 / 720)
    x0, y1, x1, y0 = corners(rect)
    assert abs(x0 - 419 / 1280) < 1e-9 and abs(x1 - 1181 / 1280) < 1e-9
    assert abs(y0 - 136 / 720) < 1e-9 and abs(y1 - 438 / 720) < 1e-9
    # the view ray of the preview's centre is the view's centre
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    vx, vy = (cx - rect[0]) / rect[2], (cy - rect[1]) / rect[3]
    assert abs(vx - 0.5) < 1e-9 and abs(vy - 0.5) < 1e-9
