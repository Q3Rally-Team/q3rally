"""HeightField: the ground as a grid of corner heights with triangulated cells."""

import math


class HeightField:
    """grid: (x, y) -> height of a corner; mat: (x, y) -> ground layer index
    (the q3map2 index map); leaves: the cells (x0, y0, size, diagonal) after
    merging flat areas; leafof: the cell that holds each STEP square; tris:
    the ground triangles. bounds: x0, x1, y0, y1 of the grid (the scripts keep
    more keys in the same dict). The script's build_terrain() fills them."""

    def __init__(self, step, bounds=None):
        self.step = step
        self.grid = {}
        self.mat = {}
        self.leaves = []
        self.leafof = {}
        self.tris = []
        self.bounds = {} if bounds is None else bounds

    def cell_height(self, x0, y0, size, diag, x, y):
        grid = self.grid
        u, v = (x - x0) / size, (y - y0) / size
        a, b = grid[x0, y0], grid[x0 + size, y0]
        c, d = grid[x0 + size, y0 + size], grid[x0, y0 + size]
        if diag == "ac":
            if v <= u:
                return a + (b - a) * u + (c - b) * v
            return a + (c - d) * u + (d - a) * v
        if u + v <= 1:
            return a + (b - a) * u + (d - a) * v
        return c + (d - c) * (1 - u) + (b - c) * (1 - v)

    def ground(self, x, y):
        """Height of the ground at x, y, on its triangles."""
        bounds, step = self.bounds, self.step
        fx = bounds["x0"] + math.floor((x - bounds["x0"]) / step) * step
        fy = bounds["y0"] + math.floor((y - bounds["y0"]) / step) * step
        lx, ly, size, diag = self.leafof[fx, fy]
        return self.cell_height(lx, ly, size, diag, x, y)

    def index_map(self, path):
        """Write the ground layers as the q3map2 index map (8 bit PCX, north up)."""
        from PIL import Image
        bounds, step = self.bounds, self.step
        x0, x1, y0, y1 = bounds["x0"], bounds["x1"], bounds["y0"], bounds["y1"]
        w, h = (x1 - x0) // step + 1, (y1 - y0) // step + 1
        im = Image.new("L", (w, h))
        im.putdata([self.mat[x0 + i * step, y1 - j * step] for j in range(h) for i in range(w)])
        im.save(path)
