"""ShaderKit: the shader script blocks the map generators write."""


class ShaderKit:
    """tex: the map's texture folder under textures/ ("q3r_riviera/");
    layer_tex: per ground layer (name, image, tile size in units);
    tint: layer name -> rgbGen line for the blended ground stages."""

    def __init__(self, tex, layer_tex=(), tint=None):
        self.tex = tex
        self.layer_tex = layer_tex
        self.tint = {} if tint is None else tint

    def lit(self, name, image, extra=(), tex_extra=()):
        """A plain lightmapped surface."""
        rg = [] if any("rgbGen" in s for s in tex_extra) else ["\t\trgbGen identity"]
        return [f"textures/{self.tex}{name}", "{", f"\tqer_editorimage {image}", *extra, "\t{", f"\t\tmap {image}",
                *tex_extra, *rg, "\t}", "\t{", "\t\tmap $lightmap", "\t\tblendFunc GL_DST_COLOR GL_ZERO",
                "\t\trgbGen identity", "\t}", "}", ""]

    def glow(self, name, rgb, light):
        """A self-lit surface of one colour (lamps, signs)."""
        return [f"textures/{self.tex}{name}", "{", "\tqer_editorimage textures/q3r_signage/white.jpg",
                "\tsurfaceparm nomarks", "\tsurfaceparm nolightmap", "\tsurfaceparm nonsolid",
                f"\tq3map_surfacelight {light}", f"\tq3map_lightRGB {rgb[0]} {rgb[1]} {rgb[2]}", "\t{",
                "\t\tmap textures/q3r_signage/white.jpg", f"\t\trgbGen const ( {rgb[0]} {rgb[1]} {rgb[2]} )", "\t}",
                "}", ""]

    def tail(self):
        """The macro texture and the lightmap after the ground stages."""
        return ["\t{", f"\t\tmap textures/{self.tex}macro.jpg", "\t\tblendFunc GL_DST_COLOR GL_SRC_COLOR",
                "\t\ttcGen vector ( 0.00023 0 0 ) ( 0 0.00023 0 )", "\t\trgbGen identity", "\t}",
                "\t{", "\t\tmap $lightmap", "\t\tblendFunc GL_DST_COLOR GL_ZERO", "\t\trgbGen identity", "\t}"]

    def tinted(self, name, image, rgb, extra=()):
        return self.lit(name, image, extra, (f"\t\trgbGen const ( {rgb[0]:.2f} {rgb[1]:.2f} {rgb[2]:.2f} )",))

    def stage(self, layer, blend):
        """One ground layer as a stage, blended by vertex alpha when not the first."""
        lines = ["\t{", f"\t\tmap {self.layer_tex[layer][1]}"]
        if blend:
            lines += ["\t\tblendFunc GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA", "\t\talphaGen vertex"]
        return lines + [self.tcgen(layer), self.tint.get(self.layer_tex[layer][0], "\t\trgbGen identity"), "\t}"]

    def tcgen(self, layer):
        name, _, tile = self.layer_tex[layer]
        k = 1.0 / tile
        if name == "cliff":
            return f"\t\ttcGen vector ( {0.71 * k:.7f} {0.71 * k:.7f} 0 ) ( 0 0 {k:.7f} )"
        return f"\t\ttcGen vector ( {k:.7f} 0 0 ) ( 0 {k:.7f} 0 )"
