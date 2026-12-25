"""Author the market town modules in metres. Run beside models.py with NumPy."""
from math import cos, sin, tau, pi
from random import Random
import numpy as np
from models import Mesh, unit

STONE, LIME, OAK, TILE, SLATE, DARK, WOOD, RED, TEAL, GOLD, RUSSET, OCHRE = range(12)


class Town(Mesh):
    def face(self, style, *corners, tone=1):
        pts = np.array(corners, float)
        u = unit(pts[1]-pts[0])
        n = unit(np.cross(u, pts[2]-pts[0]))
        v = np.cross(n, u)
        first = len(self.verts)
        for p in pts:
            delta = p-pts[0]
            self.vertex(p, n, (np.dot(delta,u), np.dot(delta,v)), tone, style)
        self.faces.append((first, first+1, first+2))
        if len(pts) == 4:
            self.faces.append((first, first+2, first+3))

    def box(self, x, y, z, w, d, h, style, tone=1):
        a,b,c,e = x-w/2,x+w/2,y-d/2,y+d/2
        ring = [(a,c,z),(b,c,z),(b,e,z),(a,e,z)]
        cap = [(i,j,z+h) for i,j,_ in ring]
        self.face(style, *cap, tone=tone)
        for k in range(4):
            self.face(style,ring[k-1],ring[k],cap[k],cap[k-1],tone=tone)

    def roof(self, width, depth, z, lift, style, plaster):
        a = width/2 + .33
        b = depth/2 + .42
        for s in (-1, 1):
            x = s*a
            self.face(style,(x,-b*s,z),(x,b*s,z),(0,b*s,z+lift),(0,-b*s,z+lift))
            y = s*depth/2
            self.face(plaster,(a*s,y,z),(-a*s,y,z),(0,y,z+lift))
            self.box(0,y,z,.19,.22,lift,OAK)
            self.box(0,y,z+.41*lift,width*.57,.19,.16,OAK)
            self.box(x,0,z-.14,.17,2*b,.18,OAK)
        self.box(0,0,z+lift-.06,.22,2*b,.2,style)

    def home(self, variant):
        r = Random(53 + variant)
        w,d = r.uniform(5.5,7.6),r.uniform(8.7,11.6)
        levels = [2,1,2,3,2,1][variant]
        plaster = [LIME, OCHRE, LIME, OCHRE, LIME, STONE][variant]
        roof = [RUSSET, TILE, SLATE, TILE, RUSSET, SLATE][variant]
        self.box(0,0,-4,w-.32,d-.32,4.55,STONE)
        for floor in range(levels):
            z = .55 + floor*2.94
            self.box(0,0,z,w,d,2.94,plaster, .82+.05*variant)
            self.box(0,0,z,w+.24,d+.24,.23,OAK)
            for s in (-1,1):
                for x in (-w/2,0,w/2):
                    self.box(x,s*d/2,z,.21,.24,2.94,OAK)
                for x in (-w*.24,w*.24):
                    door = x < 0 and floor == 0
                    self.box(x,s*d/2,z+(-.68 if door else .91),1.22 if door else .91,
                             .16,2.97 if door else 1.12,WOOD if door else DARK)
                    if not door:
                        self.box(x,s*d/2,z+.83,1.32,.35,.11,OAK)
                        self.box(x,s*(d/2+.10),z+.9,.07,.09,1.14,WOOD)
                        self.box(x,s*(d/2+.10),z+1.58,1,.09,.07,WOOD)
                        if variant in (0,2,3):
                            for j in (-1,1):
                                self.box(x+j*.69,s*(d/2+.1),z+.91,.39,.1,1.15,TEAL if variant==2 else WOOD)
                for k in (-1,0,1):
                    self.box(s*w/2,k*d*.3,z+.89,.14,1.08,1.24,DARK)
                if not self.lod:
                    for k in (-1,1):
                        self.box(s*w/2,k*d*.16,z,.18,.18,2.94,OAK)
                # Diagonal braces, alternating direction by bay.
                for k in (-1,1):
                    x=s*(w/2+.104)
                    a,b=k*.16*d,k*.04*d
                    self.face(OAK,(x,a,z+.17),(x,a+.16,z+.17),(x,b+.16,z+2.85),(x,b,z+2.85))
                if floor and variant in (0,2,3):
                    self.box(0,s*(d/2+.16),z-.06,w+.42,.43,.28,OAK)
                    for i in range(-3,4):
                        self.box(i*w*.14,s*(d/2+.12),z-.4,.2,.56,.38,WOOD)
            if floor==0 and variant in (1,3,4):
                for k in range(5):
                    a=w*.24+(k-2.5)*.47
                    self.face(RED if k%2 else OCHRE,(a,-d/2,2.86),(a+.47,-d/2,2.86),
                              (a+.47,-d/2-1.25,2.24),(a,-d/2-1.25,2.24))
                self.box(w*.24,-d/2-1.25,2.18,2.58,.09,.1,OAK)
        eaves = levels*2.94+.55
        self.box(0,0,eaves-.2,w+.3,d+.3,.22,OAK)
        self.roof(w,d,eaves,w*r.uniform(.52,.79),roof,plaster)
        for s in (-1,1):
            for j in range(-4,5):
                self.box(s*w*.49,j*d*.11,eaves-.43,.88,.14,.22,OAK)
            for j in (-1,1):
                a,b = j*.21*w,j*.45*w
                y = s*(d/2+.13)
                self.face(OAK,(a,y,eaves),(a+j*.2,y,eaves),(b+j*.2,y,eaves+1.5),(b,y,eaves+1.5))
        self.box(w*.22,d*.25,eaves-.25,.79,.86,w*.64,STONE)
        self.box(w*.22,d*.25,eaves+w*.64-.32,1,1,.24,RUSSET)
        if variant%2 == 0:
            self.box(-w*.51,-d*.15,-2,w*.6,d*.62,5.3,STONE)
            self.face(roof,(-w*.81,-d*.47,3.3),(-w*.81,d*.17,3.3),
                      (-w*.47,d*.17,5.2),(-w*.47,-d*.47,5.2))

    def tower(self, x, y, z, radius, h, pointed):
        count = 24
        def circle(i, r, t):
            return (x+r*cos(tau*i/count), y+r*sin(tau*i/count), z+t)
        for i in range(count):
            for low, high, extent in [(-9,h,radius),(-9,1.6,radius+.36),(1.56,1.88,radius+.47),
                                      (h-6,h-5.71,radius+.21),(h-1.55,h-1.08,radius+.39),
                                      (h-1.08,h+.21,radius+.56),(h-.23,h+.17,radius+.73)]:
                self.face(STONE,circle(i,extent,low),circle(i+1,extent,low),
                          circle(i+1,extent,high),circle(i,extent,high))
                if extent > radius:
                    for level in (low,high):
                        self.face(STONE,circle(i,radius,level),circle(i+1,radius,level),
                                  circle(i+1,extent,level),circle(i,extent,level),tone=.76)
            self.face(STONE,circle(i,radius,h),circle(i+1,radius,h),(x,y,z+h))
            self.box(*circle(i,radius+.14,h-2.41),.52,.52,1.25,STONE)
            if not pointed and i%2:
                self.box(*circle(i,radius+.22,h),radius*.26,radius*.26,1.52,STONE)
                self.box(*circle(i,radius+.22,h+1.43),radius*.29,radius*.29,.17,STONE)
            if pointed:
                # Flared bellcast eaves, a break in pitch and projecting slate courses.
                rings = [(radius+.92,h+.15),(radius*.84,h+radius*.28),
                         (radius*.53,h+radius*.92),(radius*.57,h+radius*.92),
                         (radius*.22,h+radius*1.64),(.15,h+radius*2.17)]
                for j,((a,t),(b,u)) in enumerate(zip(rings,rings[1:])):
                    self.face(SLATE,circle(i,a,t),circle(i+1,a,t),circle(i+1,b,u),circle(i,b,u),
                              tone=.7+.05*((j+2*i)%7))
                if i%2==0:
                    self.box(*circle(i,radius+.21,h-.85),.21,.21,1.06,OAK)
                    for j in range(3):
                        self.face(WOOD,circle(i,radius+.61,h-.95+j*.24),
                                  circle(i+1,radius+.61,h-.95+j*.24),
                                  circle(i+1,radius+.61,h-.73+j*.24),circle(i,radius+.61,h-.73+j*.24))
            for j in ([h-5,h-11] if h>15 else [h-5]):
                if i%2: continue
                for l,r,base,top,mat,depth in [(.18,.82,0,1.97,STONE,.105),(.32,.68,.11,1.74,DARK,.16)]:
                    self.face(mat,circle(i+l,radius+depth,j+base),circle(i+r,radius+depth,j+base),
                              circle(i+r,radius+depth,j+top),circle(i+l,radius+depth,j+top))
                    self.face(mat,circle(i+l,radius+depth,j+top),circle(i+r,radius+depth,j+top),
                              circle(i+.5,radius+depth,j+top+.37))
                self.box(*circle(i+.5,radius,j-.16),.8,.8,.23,STONE)
        if pointed:
            self.box(x,y,z+h+radius*2.17-.15,.18,.18,1.2,GOLD)

    def arch(self,x,y,z,radius,depth):
        # Radial voussoirs with a projecting keystone and a dark inner soffit.
        for i in range(17):
            def point(k,r,d):
                return (x+r*cos(k*pi/17),y+d,z+r*sin(k*pi/17))
            outer = radius + (.97 if i==8 else .65)
            for d in (0,depth):
                self.face(STONE,point(i,radius,d),point(i+1,radius,d),
                          point(i+1,outer,d),point(i,outer,d),tone=.72+.25*((i*7)%11)/10)
            for r in (radius,outer):
                self.face(STONE,point(i,r,0),point(i+1,r,0),point(i+1,r,depth),point(i,r,depth),tone=.65)

    def banner(self, x, y, z, shade):
        self.box(x,y,z,.15,.15,6,OAK)
        for k in range(6):
            def edge(i, h):
                return x-i*1.04,y+.45*sin(i*1.6),z+h+.27*sin(i*1.2)
            self.face(shade,edge(k,6),edge(k+1,6),edge(k+1,3.8),edge(k,3.8))

    def keep(self):
        # Enclosed bailey, four drum towers and a roofed great hall.
        for s in (-1,1):
            if s > 0:
                self.box(0,20,-11,52,2.8,21,STONE)
            else:
                self.gateway(-20,2.9,4.12,2.8,23.1)
            self.box(s*26,0,-11,2.8,40,21,STONE)
            for k in range(-10,11):
                self.box(k*2.47,s*20,10,1.35,2.8,1.4,STONE)
            for k in range(-8,9):
                self.box(s*26,k*2.41,10,2.8,1.35,1.4,STONE)
            for t in (-1,1):
                self.tower(s*26,t*20,0,5.1,16.5+t*1.5, t>0)
        self.box(0,0,-2,25,28,27,STONE)
        self.box(0,0,23,26.7,29.7,2,STONE)
        self.roof(24,27,25,9,SLATE,STONE)
        self.hall()

    def lancet(self, centre, wall, floor, side=False):
        # Work in the facade plane so the jambs and drip mould wrap the corners.
        def p(u, depth, h):
            depth *= -1 if wall>0 else 1
            return (wall+depth,centre+u,floor+h) if side else (centre+u,wall+depth,floor+h)
        def post(u, w, z, height, d, style):
            x,y,z = p(u,-d/3,z)
            self.box(x,y,z,d if side else w,w if side else d,height,style)
        post(0,1.58,0,3.15,.09,DARK)
        post(0,.115,0,3.8,.26,LIME)
        post(0,1.62,2.3,.14,.28,STONE)
        post(0,2.48,-.28,.29,.68,STONE)
        for s in (-1,1):
            for j in range(6):
                post(s*.91,.29,j*.53,.515,.36+.06*(j%2),STONE)
            for j in range(5):
                def curve(k,w):
                    t=k/5
                    return p(s*((.78+w)*(1-t**1.85)),-.29-w*.16,3.15+(1.32+w)*t)
                self.face(DARK,p(0,-.08,3.14),curve(j,0),curve(j+1,0))
                self.face(STONE,curve(j,0),curve(j,.31),curve(j+1,.31),curve(j+1,0),tone=.75+.06*j)

    def ivy(self, x, y, top, seed):
        r = Random(seed)
        for stem in range(10):
            a,depth = x+r.uniform(-1.4,1.4), y-r.uniform(.04,.19)
            for k in range(r.randint(7,28)):
                a+=r.uniform(-.12,.12)
                b = top-.19*k
                w = r.uniform(.12,.29)
                self.face(TEAL,(a-w,depth,b),(a,depth,b+w*.84),
                          (a+w,depth,b),(a,depth-.12,b-1.38*w),tone=r.uniform(.37,.95))

    def hall(self):
        for s in (-1,1):
            # Deep offsets, with quoins on the exposed front corners.
            for k in range(19):
                self.box(s*12.28,-13.74,.11+1.19*k,1.03+.57*(k%2),
                         1.47-.54*(k%2),1.14,STONE,.78+.06*(k%4))
            if s<0:
                for z in (8.2,14,22.5):
                    self.box(0,0,z,25.66,28.66,.38,STONE)
            self.tower(s*12,12,0,4.9,31,True)
            self.tower(s*12,-10,0,4,27,False)
            self.banner(s*15.6,-10,27,RED)
            self.box(s*8,-21.51,2,2,.3,7,RED)
            for j in range(-1,2):
                self.lancet(4.1*j,s*12.5,15.4,True)
                self.lancet(4.1*j,s*12.5,9,True)
            for j in (-6.15,-2.05,2.05,6.15):
                self.box(s*12.6,j,-1,1.31,.83,23.6,STONE)
            for j in range(-2,3):
                self.lancet(3.62*j,s*14,15.5)
                self.lancet(3.62*j,s*14,9.05)
            for j in range(-3,3):
                x = 3.62*(j+.5)
                self.box(x,s*14,-1,1.07,1.74,10,STONE)
                self.box(x,s*14,9,.81,1.29,13.65,STONE)
                for k in range(3):
                    self.box(x+(k-1)*1.2,s*14,21.66,.42,1.08,1.5,STONE)
        self.ivy(-5,-14.02,14,141)
        self.ivy(10,-21.45,9,382)
        self.ivy(-16,-21.45,8,724)
        # Traceried wheel on the gable above the engine decks.
        for j in range(24):
            def rim(k,r):
                return (r*cos(tau*k/24),-14.16,28.25+r*sin(tau*k/24))
            self.face(DARK,(0,-14.16,28.25),rim(j,1.84),rim(j+1,1.84))
            self.face(STONE,rim(j,1.84),rim(j,2.19),rim(j+1,2.19),rim(j+1,1.84))
            if j%3==0:
                self.face(LIME,(0,-14.25,28.25),rim(j-.18,1.84),rim(j+.18,1.84))
        self.arch(0,-22,4.15,2.86,1)
        for s in (-1,1):
            self.box(3.17*s,-21.6,-4,.71,.92,8.2,STONE)


    def cask(self,x,y,z):
        # Staves bulge about the middle. A pair of iron hoops at each end.
        def p(k,r,h):
            return (x+r*cos(k*pi/6), y+r*sin(k*pi/6), z+h)
        for i in range(12):
            for low,high,r,t in [(0,.52,.32,.39),(.52,1.04,.39,.32)]:
                self.face(WOOD,p(i,r,low),p(i+1,r,low),p(i+1,t,high),p(i,t,high),tone=.68+.08*(i%5))
            for h in (.06,.28,.72,.94):
                r=.346+.13*min(h,1-h)
                self.face(DARK,p(i,r,h),p(i+1,r,h),p(i+1,r,h+.048),p(i,r,h+.048))
            self.face(OAK,p(i,.32,1.04),p(i+1,.32,1.04),(x,y,z+1.04))

    def barrels(self):
        for x,y in [(-.51,-.3),(.31,-.33),(.04,.46)]:
            self.cask(x,y,-.07)

    def cart(self):
        self.box(0,0,.51,2.29,.18,.18,OAK)
        for i in range(8):
            self.box(0,.15*(2*i-7),.72,1.56,.28,.1,WOOD)
        for s in (-1,1):
            for y in (-1,0,1):
                self.box(s*.72,y,.68,.12,.11,.82,OAK)
            for h in (.85,1.11,1.37):
                self.box(s*.79,0,h,.08,2.4,.2,WOOD)
                self.box(0,-1.15,h,1.55,.09,.2,WOOD)
            self.box(s*.52,1.18,.57,.11,4.32,.14,OAK)
            def wheel(k,r,d):
                return (s*(1+d),r*cos(k*pi/10),.61+r*sin(k*pi/10))
            for k in range(20):
                for d in (-.07,.07):
                    self.face(WOOD,wheel(k,.54,d),wheel(k,.65,d),wheel(k+1,.65,d),wheel(k+1,.54,d))
                self.face(DARK,wheel(k,.65,-.07),wheel(k,.65,.07),wheel(k+1,.65,.07),wheel(k+1,.65,-.07))
                if k%2==0:
                    self.face(OAK,wheel(k-.42,.09,0),wheel(k-.17,.55,0),wheel(k+.17,.55,0),wheel(k+.42,.09,0))
        self.cask(-.21,-.61,.82)
        self.cask(.22,.24,.82)

    def gateway(self, y, half, spring, depth, side):
        # A curtain wall with an arched passage at ground level.
        for s in (-1,1):
            self.box(s*(half+side/2),y,-11,side,depth,21,STONE)
        self.box(0,y,-11,2*half,depth,10.97,STONE)
        crown = spring+half
        self.box(0,y,crown,2*half,depth,10-crown,STONE)
        steps = 18
        for i in range(steps):
            a,b = -half+2*half*i/steps, -half+2*half*(i+1)/steps
            low = [spring+(half*half-x*x)**.5 if abs(x)<half else spring for x in (a,b)]
            for t in (y-depth/2,y+depth/2):
                if crown-min(low) > .01:
                    self.face(STONE,(a,t,low[0]),(b,t,low[1]),(b,t,crown+.01),(a,t,crown+.01))
            self.face(STONE,(a,y-depth/2,low[0]),(b,y-depth/2,low[1]),
                      (b,y+depth/2,low[1]),(a,y+depth/2,low[0]),tone=.62)

    def leaf(self, width, height):
        # One door leaf, hung at the origin and reaching along +x.
        planks = 7
        for i in range(planks):
            w = width/planks
            self.box((i+.5)*w,0,0,w-.02,.17,height-.05*(i%3),WOOD,tone=.7+.09*((i*5)%4))
        for z in (.42,height*.36,height*.68,height-.62):
            for s in (-1,1):
                self.box(width*.49,s*.12,z,width*.94,.09,.3,OAK)
                self.box(width*.45,s*.18,z+.07,width*.86,.05,.15,DARK)
                for k in range(5):
                    self.box(width*(.1+.18*k),s*.21,z+.10,.09,.06,.09,DARK)
        self.box(0,0,0,.24,.3,height,OAK)
        self.box(width-.21,.27,height*.3,.12,.16,.52,DARK)

    def rubble(self, count, wide, deep, seed, wood=False):
        r = Random(seed)
        for i in range(count):
            x,y = r.uniform(-wide,wide),r.gauss(0,deep)
            edge = min(1,abs(x)/wide)**3
            size = r.uniform(.22,.55)*(1+1.5*edge)
            tone,spin = r.uniform(.62,1),r.uniform(0,pi)
            first = len(self.verts)
            if wood and i%3:
                self.box(0,0,-.05,r.uniform(1.1,3.1),r.uniform(.17,.42),.17,WOOD if i%2 else OAK,tone)
            else:
                self.box(0,0,-.2,size,size*r.uniform(.6,1.2),.2+size*(.34+.8*edge),STONE,tone)
            lean = r.uniform(-.2,.2)
            for k in range(first,len(self.verts)):
                v = list(self.verts[k])
                for j in (0,3):       # stored as x, up, -y
                    a,h,b = v[j:j+3]
                    a,h = a*cos(lean)-h*sin(lean),a*sin(lean)+h*cos(lean)
                    v[j],v[j+1],v[j+2] = a*cos(spin)-b*sin(spin),h,a*sin(spin)+b*cos(spin)
                v[0] += x
                v[2] -= y
                self.verts[k] = tuple(v)

    def breach(self):
        # What is left of a wall length: torn stubs at both ends and stones men can climb over.
        for s in (-1,1):
            for k in range(6):
                self.box(s*(5.96-.11*k),0,-7+1.4*k if k else -7,.28+.05*(k%2)+.22*(5-k)/2,
                         2.1-.13*k,8.4 if not k else 1.42,STONE,tone=.72+.05*k)
        self.rubble(120,5.7,1.9,71)

    def gate(self):
        for s in (-1,1):
            self.tower(8*s,0,0,4.8,13,False)
            self.box(8*s,-5.34,4.25,1.87,.09,6.43,RED)
            self.box(8*s,-5.36,10.67,2.59,.16,.16,WOOD)
            for j in (-1,1):
                self.box(8*s+j*.86,-5.40,4.28,.045,.04,6.32,GOLD)
            self.face(GOLD,(8*s,-5.41,6.72),(8*s-.54,-5.41,7.83),
                      (8*s,-5.41,8.94),(8*s+.54,-5.41,7.83))
            self.box(s*3.53,0,-8,.78,6.87,12.3,STONE)
            self.box(s*3.6,0,4.06,1.15,7.22,.35,STONE)
            self.box(s*3.75,0,4.26,1.08,6.1,2.48,STONE)
        self.box(0,0,7.4,13,6,3.4,STONE)
        self.arch(0,-3.44,4.26,3.19,6.88)
        self.box(0,0,10.15,13,6.91,.42,STONE)
        for i in range(-3,4):
            self.box(i*1.43,-3.1,8.63,.51,.29,1.14,DARK)
            self.box(i*1.43,-3.21,8.48,.85,.45,.17,STONE)
        self.roof(12,6,10.8,4,SLATE,STONE)
        self.banner(0,0,14.8,RED)
        # The deck meets the high gate above the riverbank. Fall into the market road.
        self.box(0,-2.5,-10,7.3,13,10,STONE)
        self.face(STONE,(-3.65,4,0),(3.65,4,0),(3.65,19,-2.75),(-3.65,19,-2.75))
        for s in (-1,1):
            x = s*3.65
            self.face(STONE,(x,4,0),(x,19,-2.75),(x,19,-10),(x,4,-10))
            self.box(s*3.49,-6.5,0,.37,5,.72,STONE)

    def wall(self):
        self.box(0,0,-7,12.2,2,13.8,STONE)
        self.box(0,0,-7,12.2,2.74,8.3,STONE)
        self.box(0,0,1.25,12.2,2.95,.27,STONE)
        self.box(0,0,6.46,12.2,2.45,.39,STONE)
        for k in range(6):
            self.box(k*2-5,0,6.8,1.05,2,1.07,STONE)
            self.box(k*2-5,0,7.83,1.19,2.17,.19,STONE)
            self.box(k*2-5,0,5.73,.53,2.36,.9,STONE)
        self.box(0,0,-7,1.36,3.67,12.54,STONE)
        self.box(0,0,5.42,1.53,3.83,.29,STONE)

    def stall(self, color):
        for s in (-1,1):
            for t in (-1,1):
                self.box(2*s,1.6*t,-1,.14,.14,3.8,OAK)
            for k in range(7):
                x = (k-3.5)*.65
                self.face(color if k%2 == 0 else GOLD, (x,1.94*s,2.68),(x+.65,1.94*s,2.68),
                          (x+.65,0,3.72),(x,0,3.72))
        self.box(0,-1.34,-.6,4,1,1.53,WOOD)


if __name__ == '__main__':
    for i in range(6):
        m = Town(0)
        m.home(i)
        print('house',i,m.save('home'+str(i)))
    for name in ['cart','barrels','keep','gate','wall','tower','redstall','bluestall','gateleaf','keepleaf','breach','wreck']:
        m = Town(0)
        if name == 'tower':
            m.tower(0,0,0,4,11,True)
        elif name == 'gateleaf':
            m.leaf(3.12,7.25)
        elif name == 'keepleaf':
            m.leaf(2.88,7.0)
        elif name == 'wreck':
            m.rubble(46,2.9,1.7,19,wood=True)
        elif name.endswith('stall'):
            m.stall(RED if name == 'redstall' else TEAL)
        else:
            getattr(m,name)()
        print(name,m.save(name))
