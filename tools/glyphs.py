"""uv run --with fonttools python tools/glyphs.py"""
from pathlib import Path
from fontTools.ttLib import TTFont
from fontTools.pens.basePen import BasePen
import json

class Outline(BasePen):
    def _moveTo(self, p):
        self.paths.append([p])
    def _lineTo(self, p):
        self.paths[-1].append(p)
    def _qCurveToOne(self, control, end):
        start = self.paths[-1][-1]
        for t in (.25, .5, .75, 1):
            self._lineTo(tuple((1-t)**2*a+2*t*(1-t)*b+t*t*c for a,b,c in zip(start,control,end)))

root = Path(__file__).resolve().parents[1]
font = TTFont(root/'resources/DejaVuSans.ttf')
glyphs = font.getGlyphSet()
signs = []
for code in [*range(9800,9812),*map(ord,'SILENOQURXV0123456789')]:
    if code==ord('S'):
        font = TTFont(root/'resources/Bodoni.ttf')
        glyphs = font.getGlyphSet(location={'wght':680,'opsz':10})
    pen = Outline(glyphs)
    pen.paths = []
    glyphs[font.getBestCmap()[code]].draw(pen)
    x,y = zip(*(p for path in pen.paths for p in path))
    scale = 224/max(max(x)-min(x),max(y)-min(y))
    signs.append([[[round((a-(min(x)+max(x))/2)*scale),round(((min(y)+max(y))/2-b)*scale)]
                   for a,b in path] for path in pen.paths])
(root/'src/signs.json').write_text(json.dumps(signs,separators=(',',':')))
