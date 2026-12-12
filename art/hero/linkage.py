"""Rigid shoulder armour, articulated arms, spring legs and rounded boots."""

from math import cos, sin, tau

from hardware import X, Y, Z


def arms(b, side, s):
    x=.178*s
    axis=s*X
    shoulder=b.add('UpperArm_'+side,(x,0,.608))
    shoulder.oval((x,0,.607),.048,'Ink',12,6)
    shoulder.rod((x,0,.598),(x,0,.483),.022,'Steel',10)
    shoulder.lathe((x,0,.595),Z,[
        (-.043,.045),(-.035,.053),(-.011,.052),(.017,.044),(.026,.034),
        (.032,.021)],'Jade',14,.82,bands=['Brass','Petrol','Jade','Brass','Gilt'])
    shoulder.rod((x+s*.037,0,.593),(x+s*.055,0,.593),.029,'Bronze',12,
                 r2=.024,cap='Gilt')
    shoulder.bolt((x+s*.055,0,.593),axis,.012,'Petrol')
    shoulder.rod((x,0,.504),(x,0,.538),.027,'Bronze',10,rim=.004,cap='Gilt')
    shoulder.rod((x,0,.528),(x,0,.544),.03,'Gilt',10)
    shoulder.rod((x+s*.018,.015,.498),(x+s*.018,.015,.56),.0063,'Brass',7)

    elbow=b.add('Forearm_'+side,(x,0,.479),'UpperArm_'+side)
    elbow.rod((x-.034,0,.479),(x+.034,0,.479),.038,'Ink',12,rim=.005)
    elbow.rod((x+s*.032,0,.479),(x+s*.039,0,.479),.025,'Brass',12,cap='Bronze')
    elbow.bolt((x+s*.039,0,.479),axis,.013)
    elbow.lathe((x,0,.413),Z,[
        (-.056,.032),(-.049,.045),(-.042,.045),(-.036,.041),(.018,.034),
        (.027,.031),(.038,.024),(.061,.019)],'Ink',12,.84,
        bands=['Copper','Gilt','Ink','Brass','Gilt','Bronze','Steel'])
    elbow.plate(x,.036,.406,[(-.017,-.022),(-.017,.02),(.017,.02),(.017,-.022)],
                .005,'Petrol','Bronze')
    elbow.rod((x,.039,.41),(x,.044,.41),.01,'Bronze',9,cap='ArcLight')
    elbow.rod((x,0,.352),(x,0,.365),.032,'Petrol',11)

    hand=b.add('Hand_'+side,(x,0,.349),'Forearm_'+side)
    hand.oval((x,0,.329),(.034,.04,.034),'Ink',11,6)
    hand.rod((x+s*.021,0,.331),(x+s*.035,0,.331),.031,'Brass',9,cap='Copper')
    hand.rod((x+s*.034,0,.331),(x+s*.036,0,.331),.02,'Petrol',10)
    hand.bolt((x+s*.036,0,.331),axis,.008)
    for k in (-1,0,1):
        y=k*.023
        tip=.281+abs(k)*.005
        hand.rod((x+s*.015,y,.322),(x+s*.011,y,tip),.0118,'Steel',8,r2=.011)
        hand.rod((x+s*.013,y,tip+.006),(x-s*.015,y+.001,tip+.002),.0115,
                 'Brass',8,r2=.009,rim=.003)
    hand.rod((x-s*.013,.025,.338),(x-s*.04,.036,.315),.014,'Gilt',8,rim=.004)
    hand.oval((x-s*.038,.036,.313),(.014,.013,.012),'Bronze',9,4)


def legs(b, side, s):
    x=.09*s
    axis=s*X
    thigh=b.add('Thigh_'+side,(x,0,.425))
    thigh.oval((x,0,.407),(.047,.05,.049),'Ink',13,6)
    thigh.rod((x,0,.409),(x+.057*s,0,.409),.035,'Bronze',12,r2=.029,cap='Gilt')
    thigh.bolt((x+.056*s,0,.409),axis,.016,'Petrol')
    thigh.lathe((x,0,.339),Z,[
        (-.076,.027),(-.036,.028),(-.028,.036),(-.013,.044),(.032,.047),
        (.047,.043),(.055,.032)],'Ink',14,.85,
        bands=['Steel','Bronze','Gilt','Petrol','Jade','Brass'])
    thigh.rod((x-.014*s,-.031,.277),(x-.014*s,-.034,.353),.009,'Gilt',8)
    thigh.rod((x+.029*s,.013,.302),(x+.035*s,.014,.377),.008,'Brass',8)
    thigh.rod((x,0,.279),(x,0,.29),.034,'Copper',12,rim=.003)

    shin=b.add('Shin_'+side,(x,0,.25),'Thigh_'+side)
    shin.rod((x-.045,0,.25),(x+.045,0,.25),.044,'Ink',14,rim=.007)
    shin.rod((x+s*.039,0,.25),(x+s*.049,0,.25),.035,'Bronze',14,cap='Brass')
    shin.rod((x+s*.047,0,.25),(x+s*.053,0,.25),.022,'Gilt',12,cap='Petrol')
    shin.bolt((x+s*.054,0,.25),axis,.01,'Amber')
    shin.lathe((x,0,.25),Y,[(-.006,.043,.039),(.034,.046,.043),(.047,.041,.039),
                               (.054,.032,.03)],'Brass',12,.72,
               bands=['Ink','Bronze','Gilt'])
    shin.rod((x,.054,.25),(x,.057,.25),.018,'Petrol',9)
    shin.rod((x,0,.21),(x,0,.09),.023,'Steel',12)
    shin.rod((x+.018*s,-.028,.238),(x+.018*s,-.029,.106),.009,'Gilt',8)
    shin.rod((x+.018*s,-.028,.176),(x+.018*s,-.029,.118),.013,'Copper',8)
    spring=[(x+.032*cos(tau*i/10),.032*sin(tau*i/10),.205-.084*i/30)
            for i in range(31)]
    shin.tube(spring,.0065,'Brass',6)
    shin.lathe((x,0,.125),Z,[(-.044,.034),(-.026,.041),(-.007,.043),
                               (.002,.045),(.01,.04)],'Ink',14,.85,
               bands=['Ink','Jade','Brass','Gilt'])

    foot=b.add('Foot_'+side,(x,0,.075),'Shin_'+side)
    foot.oval((x,.001,.076),(.053,.056,.046),'Steel',12,6)
    foot.rod((x,0,.074),(x+.06*s,0,.074),.036,'Bronze',12,rim=.003,cap='Brass')
    foot.bolt((x+s*.06,0,.074),axis,.015,'Petrol')

    # A compact roller heel and a broad sole taper into the toe cap.
    rows=[]
    for h,rx,ry,offset in [
        (0,.056,.09,.028),(.009,.065,.1,.029),(.021,.065,.101,.03),
        (.029,.066,.103,.031),(.042,.065,.102,.031),(.06,.061,.092,.03),
        (.077,.055,.069,.021),(.087,.046,.056,.012)
    ]:
        ring=[]
        for i in range(16):
            a=tau*i/16
            u,v=cos(a),sin(a)
            ring.append((x+rx*u*abs(u)**-.27 if abs(u)>1e-8 else x,
                         offset+ry*v*abs(v)**-.33 if abs(v)>1e-8 else offset,h))
        rows.append(ring)
    foot.skin(rows,'Ink',bands=['Soot','Ink','Bronze','Gilt','Brass','Petrol','Jade'])
    foot.lathe((x,0,.048),Y,[
        (.071,.061,.035),(.078,.062,.036),(.107,.061,.031),(.13,.051,.023),
        (.137,.039,.018)],'Copper',12,.68,bands=['Bronze','Gilt','Brass','Gilt'])
    foot.rod((x,-.053,.052),(x,-.075,.052),.027,'Petrol',12,r2=.023,cap='Bronze')
    foot.rod((x,-.075,.052),(x,-.078,.052),.012,'Gilt',9,cap='ArcLight')
    foot.plate(x,-.067,.033,[(-.042,-.01),(-.043,0),(.043,0),(.042,-.01)],
               -.006,'Steel')
