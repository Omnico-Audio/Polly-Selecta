import math
BG,OFF,G,C,A,T="#0B0F0D","#1D2A24","#3CF08F","#3CD9F0","#F0D23C","#D8F5E6"
P,S,GAP=56,68,32  # pad size, pad pitch, extra gap between column groups
def x(c): return c*S+(c//3)*GAP
def y(r): return r*S
def colour(r,c):
    a=round(3+2.6*math.sin(c/8*2*math.pi)); b=round(3-2.6*math.sin(c/5.33*2*math.pi+0.6))
    if r==a and r==b: return A
    if r==a: return G
    if r==b: return C
    return OFF
gw=x(8)+P; gh=y(6)+P
def pads(ox,oy):
    return "".join(f'<rect x="{ox+x(c)}" y="{oy+y(r)}" width="{P}" height="{P}" rx="12" fill="{colour(r,c)}"/>' for r in range(7) for c in range(9))
# mark only (square, padded)
m=96; W=gw+2*m; H=gh+2*m; side=max(W,H)
mark=f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {side} {side}" width="{side}" height="{side}"><rect width="{side}" height="{side}" rx="96" fill="{BG}"/>{pads((side-gw)/2,(side-gh)/2)}</svg>'
open("Polly-Selecta-mark.svg","w").write(mark)
# full lockup with wordmark
LW=side; LH=side+300
font="Inter, 'Inter Display', Helvetica, Arial, sans-serif"
lock=(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {LW} {LH}" width="{LW}" height="{LH}"><rect width="{LW}" height="{LH}" rx="96" fill="{BG}"/>{pads((LW-gw)/2,(side-gh)/2)}'
 f'<text x="{LW/2-12}" y="{side+70}" text-anchor="middle" font-family="{font}" font-weight="500" font-size="120" letter-spacing="24" fill="{T}">POLLY</text>'
 f'<text x="{LW/2-15}" y="{side+180}" text-anchor="middle" font-family="{font}" font-weight="400" font-size="78" letter-spacing="30" fill="{G}">SELECTA</text></svg>')
open("Polly-Selecta-logo.svg","w").write(lock)
