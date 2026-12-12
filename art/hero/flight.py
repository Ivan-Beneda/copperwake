"""Two folding glider panels per side and a three-link woven scarf."""

from mathutils import Vector
from hardware import Y, Z


def wing(b, side, sign):
    # The bind pose has the spars extended. The engine folds each outer
    # panel back over its inboard partner when the courier is on foot.
    root = Vector((.131*sign, -.193, .604))
    # Raise the knuckle above the sheet, leaving room for the brass trim
    # when the two painted faces meet at the end of the fold.
    knuckle = .022
    pivot = root + Vector((.333*sign, -.019, knuckle))
    inner = b.add('Wing_'+side, root, 'Pack')
    tip = b.add('WingTip_'+side, pivot, 'Wing_'+side)

    def xy(p, u, v, h=0):
        return p.center + Vector((u*sign, v, h - (knuckle if p is tip else 0)))

    def panel(p, t, outline, color, edge='Bronze'):
        p.prism([xy(p,u,v,-t*.5) for u,v in outline], (0,0,t), color, edge)

    def spar(p, outline, thickness, color):
        p.tube([xy(p,u,v) for u,v in outline], thickness, color, 7)

    # A scalloped first fan with burnished brass rails and ceramic inserts.
    rim = [(0,.019),(.082,.036),(.237,.034),(.318,.016),(.328,-.012),
           (.326,-.162),(.29,-.178),(.276,-.207),(.21,-.19),(.188,-.226),
           (.121,-.183),(.099,-.202),(.033,-.131),(.008,-.064)]
    panel(inner,.019,rim,'Petrol')
    panel(inner,.022,[(.018,.016),(.194,.032),(.32,.008),(.318,-.016),
                      (.139,-.004),(.026,-.022)],'Brass')
    panel(inner,.024,[(.043,-.037),(.095,-.044),(.123,-.146),(.094,-.177),
                      (.042,-.118)],'Amber')
    panel(inner,.022,[(.075,-.056),(.084,-.067),(.076,-.084),(.059,-.074)],'Gilt')
    panel(inner,.025,[(.108,-.052),(.167,-.04),(.215,-.16),(.183,-.205),
                      (.135,-.168)],'Silk')
    panel(inner,.027,[(.17,-.084),(.204,-.154),(.185,-.192)],'Amber')
    panel(inner,.024,[(.182,-.034),(.243,-.037),(.288,-.14),(.268,-.187),
                      (.227,-.163)],'Silk')
    panel(inner,.026,[(.232,-.078),(.28,-.14),(.267,-.177)],'Amber')
    panel(inner,.023,[(.256,-.039),(.301,-.035),(.317,-.137),(.298,-.151)],
          'Verdigris')
    panel(inner,.029,[(.087,-.027),(.116,-.015),(.238,-.019),(.193,-.028)],
          'ArcLight')
    spar(inner,rim[:5],.012,'Gilt')
    spar(inner,[(.024,-.027),(.166,-.035),(.311,-.028)],.014,'Petrol')
    for u,v in ((.035,.013),(.123,.014),(.238,.014),(.3,.002)):
        for normal in (Z,-Z):
            inner.bolt(xy(inner,u,v)+normal*.01,normal,.0073)
    for u,v,r,h in ((0,0,.033,0),(.333,-.019,.025,knuckle)):
        inner.rod(xy(inner,u,v-.04,h),xy(inner,u,v+.028,h),r,'Copper',12,rim=.004,cap='Gilt')
        inner.rod(xy(inner,u,v-.039,h),xy(inner,u,v-.046,h),r*.74,'Bronze',12,cap='Petrol')
        inner.bolt(xy(inner,u,v-.046,h),-Y,.011,'Gilt')
    inner.rod(pivot-Y*.14, pivot-Y*.042, .006, 'Steel', 8)
    inner.rod(xy(inner,.304,-.153), pivot-Y*.134, .011, 'Bronze', 8)
    inner.bolt(pivot-Y*.141, -Y, .01, 'Gilt')

    # A longer enamelled tip sweeps behind the shoulder.
    blade = [(0,.028),(.091,.046),(.203,.051),(.323,.031),(.446,-.011),
             (.41,-.052),(.311,-.084),(.277,-.127),(.199,-.132),
             (.149,-.167),(.071,-.156),(.023,-.182),(.007,-.142)]
    panel(tip,.016,blade,'Petrol')
    panel(tip,.019,[(.028,.018),(.167,.041),(.312,.021),(.39,-.006),
                     (.345,-.019),(.24,.006),(.077,.006)],'Jade')
    panel(tip,.021,[(.047,-.019),(.087,-.01),(.102,-.123),(.035,-.156),
                     (.025,-.093)],'Amber')
    panel(tip,.02,[(.102,-.009),(.164,-.005),(.202,-.11),(.143,-.151),
                    (.112,-.127)],'Silk')
    panel(tip,.022,[(.118,-.048),(.177,-.116),(.148,-.135)],'Amber')
    panel(tip,.021,[(.176,-.007),(.227,-.012),(.29,-.086),(.266,-.116),
                     (.214,-.11)],'Silk')
    panel(tip,.023,[(.217,-.044),(.28,-.089),(.262,-.109)],'Amber')
    panel(tip,.021,[(.245,-.013),(.307,-.021),(.383,-.048),(.307,-.068)],
          'Silk')
    panel(tip,.021,[(.326,.024),(.431,-.009),(.41,-.035),(.374,-.033)],
          'Brass')
    panel(tip,.024,[(.349,.01),(.42,-.01),(.397,-.02)],'ArcLight')
    panel(tip,.022,[(.094,.019),(.191,.024),(.273,.014),(.176,.017)],'ArcLight')
    spar(tip,blade[:5],.009,'Gilt')
    spar(tip,[(.022,.0),(.129,.003),(.239,-.005),(.338,-.025)],.01,'Bronze')
    tip.rod(pivot-Y*.119,pivot-Y*.053,.012,'Brass',10)
    for v in (.067,.104):
        tip.rod(xy(tip,.033,-v),pivot-Y*v,.01,'Bronze',8)
    for u, v in ((.03,-.01),(.031,-.108),(.24,.017)):
        for normal in (Z,-Z):
            tip.bolt(xy(tip,u,v)+normal*.01,normal,.006,'Gilt')


def scarf(b):
    links = [Vector(v) for v in [(-.138,-.122,.673),(-.158,-.23,.687),
                                 (-.187,-.375,.73),(-.228,-.549,.73)]]
    # The upper selvage passes outside the helmet and twists towards the sky.
    span = Vector((-.65,0,.76)).normalized()
    thickness = Vector((.76,0,.65)).normalized()
    widths = [.024, .034, .04, .044]
    for j, suffix in enumerate('ABC'):
        parent = 'Body' if j==0 else 'Scarf'+'AB'[j-1]
        part = b.add('Scarf'+suffix, links[j],parent)
        start,end = links[j:j+2]
        a, b_width = widths[j:j+2]

        def knot(t,v,d=0):
            wide = a + (b_width-a)*t
            return start.lerp(end,t)+span*(wide*v)+thickness*d

        outline=[(-.08,-1),(-.08,1),(.26,1.14),(.68,.93),(1.06,1)]
        if j==2:
            outline.append((.77,-.03))
        outline += [(1.06,-1),(.51,-.89),(.19,-1.08)]
        part.prism([knot(t,v,-.009) for t,v in outline], thickness*.018,'Scarlet','Cord')
        part.tube([knot(t,v) for t,v in outline[:5]],.0055,'Flame',6,thickness)
        part.prism([knot(t,v,-.01) for t,v in [(.05,.4),(.38,.93),(.95,.76),(.4,.61)]],
                   thickness*.02,'Flame')
        if j==2:
            for t, w in ((.42,.09),(.59,.045)):
                band=[(t,-.88),(t,.91),(t+w,.91),(t+w,-.88)]
                part.prism([knot(u,v,-.011) for u,v in band],thickness*.022,'Silk')
