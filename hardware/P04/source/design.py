"""游屿 P04 • mm. +Z up, -Y viewer. Run from this directory with cad on PYTHONPATH."""
from pathlib import Path
import json, itertools, zipfile, xml.etree.ElementTree as ET
import manifold3d as md
import trimesh as tr
import numpy as np
R=Path(__file__).resolve().parent
P=json.loads((R/'尺寸.json').read_text('utf8'))
W,D,H=P['body']; floor=2.6; wall=2.8; rad=12
L,B,T=P['pcb']; cx=P['pcb_center_x']; cy=P['lcd_y']; post=P['post_top']
ax,ay=P['active_offset']; ox=cx+ax; oy=cy+ay
pitch,across=P['hole_pitch']; holes=[(P['hole_center_x']+s*pitch/2,cy+t*across/2) for s,t in itertools.product([-1,1],repeat=2)]
pr=P['glass']; seat=pr+2*P['side_gap']; win=P['window']; lidH=5; lip=4
el,eh,et=P['esp']; xe=P['esp_end']; ex=xe-el/2; ey=P['esp_y']; ez=P['esp_bottom']; top=ez+eh
stations=[xe-30,xe-12]
posts=[(-21.5,ey-7.9),(46,ey-7.9)]
ribY=ey-et/2-2.54
u=ey+et/2
th=H-top-.8
M=md.Manifold; C=md.CrossSection
def rr(w,d,r=0):
    if not r:return C.square((w,d),True)
    return C.square((w-2*r,d-2*r),True).offset(r,quality=64)
def block(w,d,h,x=0,y=0,z=0,r=0):return rr(w,d,r).extrude(h).translate((x,y,z))
def peg(d,h,x,y,z):return M.cylinder(h,d/2,quality=40).translate((x,y,z))
def path(p,z):return p.translate((0,0,z))
def total(parts):return M.batch_boolean(parts,md.OpType.Add)
def cut(p,q):return M.batch_boolean([p]+q,md.OpType.Subtract)
def scale(w,d,r,z,h,diff):
    return path(rr(w,d,r).extrude(h,scale_top=((w+diff)/w,(d+diff)/d)),z)
def xport(w,h,x,y,z,depth=12,r=1.6):
    return block(h,w,depth,r=r).rotate((0,90,0)).translate((x-depth/2,y,z))
def yport(w,h,x,y,z,depth=12,r=1.6):
    return block(w,h,depth,r=r).rotate((90,0,0)).translate((x,y+depth/2,z))
def mesh(p):
    raw=p.to_mesh()
    return tr.Trimesh(raw.vert_properties[:,:3],raw.tri_verts,process=True)
def upin(x,y,z,d,h):
    return peg(d,h-.6,x,y,z)+M.cylinder(.6,d/2,d/2-.32,quality=40).translate((x,y,z+h-.6))
# Colour islands are also shallow moulded reliefs on the monochrome print.
sprite=[
'       OOOOOO       ',
'      OOOOWWOO      ',
'    OOOOOOWWOOOO    ',
'OO OWWOOOOOWWOOOO   ',
'OOOOWWOOOOOWWOKKOO  ',
'OOOOOWWOOOOOWOKKOY  ',
' OOOOWWOOOOOWWOOYYY ',
'OOOOWWOOYYOOWWOOO   ',
'OO OWWOOOYYOWWOOO   ',
'    OOOOOWWWWOOO    ',
'      YYYYYYY       ']
def art():
    tiles=[]; s=1.85
    for j,line in enumerate(sprite):
        for i,c in enumerate(line):
            if c!=' ':tiles.append((c,(i-10.8)*s,22.2+(5-j)*s,s,s))
    for x,z,n in [(19.6,26.8,4),(26.9,31.3,3),(26.9,21.2,2),(-26.5,26.5,2)]:
        for i in range(n):
            for j in range(n):
                if (i in (0,n-1))+(j in (0,n-1))==(1 if n>2 else 2):
                    tiles.append(('A',x+(i-(n-1)/2)*1.55,z+(j-(n-1)/2)*1.55,1.55,1.55))
    for x in (-31,-24,20,27):
        tiles += [('B',x,12.8,4.8,1.4),('B',x+3.4,14.2,2,1.4)]
    return [(k,x,z+(H-43)/2,w,h) for k,x,z,w,h in tiles]
def mark(code=None):
    parts=[C.square((w,h),True).translate((x,z)) for k,x,z,w,h in art() if code==None or k==code]
    a=C.batch_boolean(parts,md.OpType.Add)
    # Join diagonally adjacent squares without non-manifold point connections.
    if not code:a=a.offset(.11,md.JoinType.Miter)
    return a.extrude(.86 if not code else .08).rotate((90,0,0)).translate((0,-D/2+(.25 if not code else -.62),0))
# Shallow channel straddles the underside/upper edge of the PCB AND the yellow
# plastic header strip at two unused columns. Wires go on the antenna side.
def groove(x,z,upper=False):
    h=.82; zz=z-h if upper else z-.1
    return total([block(7,1.5,h+.1,x,ribY-1.2,zz),block(7,1.5,h+.1,x,u+1.2,zz)])
# Support the four mounting pads, locate in two holes on the non-header side.
# Rails on the header side touch the board edges only if the board shifts.
def screen_tops(z):
    seats=[]
    for x,y in holes:
        seats.append(peg(5.6,4,x,y,z-4))
        if x<cx:
            seats.append(upin(x,y,z-.1,P['pin_d'],T+1.0))
        else:
            s=1 if y>cy else -1
            # 45 degree printable ramp with a low side lip, clear of display glass.
            rim=B/2+P['edge_gap']-across/2
            length=rim+1.6
            assert 2.8<rim and length<=5.3 and 0<P['edge_lip']<T
            section=[(0,-3.95),(1.25,-3.95),(length,0),(length,P['edge_lip']),(rim,P['edge_lip']),(rim,0),(0,0)]
            a=C([section]).extrude(4).rotate((90,0,90)).translate((-2,0,0))
            if s<0:a=a.mirror((0,1,0))
            seats.append(a.translate((x,y,z)))
    return total(seats)
def pillars():
    cols=[screen_tops(post)]
    for x,y in holes:
        cols+=[peg(5.6,post-floor-3+.15,x,y,floor-.15),M.cylinder(4,5.1,2.8,quality=40).translate((x,y,floor-.1))]
    return total(cols)
jig_height=post-floor
def screen_jig():
    # Actual seat geometry. Leave the right header unobstructed beside the frame.
    z=jig_height
    outer=block(pitch+5.6,across+5.6,2.2,P['hole_center_x'],cy,r=2.8)
    win=block(pitch-5.6,across-5.6,4,P['hole_center_x'],cy,-1,r=2)
    feet=[M.cylinder(4,4,2.8,quality=40).translate((x,y,1)) for x,y in holes]
    return total([outer-win,screen_tops(z)]+feet+[peg(5.6,z-3.5,x,y,0) for x,y in holes])
def guide():

    z=top+.35
    a=block(72.8,14,th,12.2,ey-4,z,2.4)
    for x in stations:a+=groove(x,z,True)
    for x,y in posts:a-=peg(4.3,th+3,x,y,top-1)
    a-=block(42,4,th+3,11,ey-7.5,top-1,1.7)
    return a
def ledge(slack=0):
    # Narrow locating rib above the supporting wall. Shallow groove under lid.
    return (rr(W-1.6+slack*2,D-1.6+slack*2,rad-.8+slack)-
            rr(W-4.4-slack*2,D-4.4-slack*2,rad-2.2-slack))
# The rear cassette drops down into a pair of rails before the lid goes on.
# x and z from the 22-pin board photograph, depth is a trial dimension.
bx=ex+P['boot_offset'][0]; bz=ez+P['boot_offset'][1]
back=D/2; deck=H+lidH; key_z=7.0; sw_h=P['button_h']
def rear_case(a):
    a-=block(50.2,15,H+4,0,back,key_z)
    for side in [-1,1]:
        # front rail y=48.2..49.8, rear rail y=53.4..55
        for y in [back-wall-1.2,back+1.2]:
            a+=block(7.6,1.6,H-5.5,side*25,y,5.5,.35)
            a+=block(3.5,3, H-5.5,side*27,y+(1 if y<back else -1),5.5,.45)
        # Bottom rest supporting both lower corners of the insert
        a+=block(8.5,5.8,key_z-5.5,side*25,back-wall/2,5.5,.4)
    return a
def keypanel():
    a=block(49.5,wall,H-key_z-.4,0,back-wall/2,key_z)
    # U-shaped slot releases an integral PETG cantilever. Outside prints down.
    left=bx-27.5; end=bx+5.0
    for i in [-1,1]:
        a-=yport(end-left+1.2,1.2,(end+left)/2,back,bz+i*4.7,8,.52)
    a-=block(1.2,7,9.4,end,back,bz-4.7)
    a-=block(end-left+.6,6,9.4,(end+left)/2,back-4.4,bz-4.7)
    tip=u+sw_h+P['key_free']
    a+=yport(2.55,2.55,bx,(tip+back-1.3)/2,bz,back-1.3-tip,.5)
    # A recessed pixel arrow. Back view is reversed relative to X.
    for i in range(3):
        a-=block(1.21,.7,1.6+2*i*1.35,bx-1.2+1.2*i,back-.05,bz-.8-i*1.35)
    return a
def panelrails():
    # A short cut of the real board mounts, back opening, and both guides.
    a=rear_case(block(W,wall,H,0,back-wall/2))
    a+=block(92,23,floor,7,back-11.5)
    for x in stations:
        a+=block(7,8,ez-floor+.1,x,(ribY+u)/2,floor-.1,1)
        a+=groove(x,ez)
    for side in [-1,1]:
        x=ex+side*(el/2+1.3+P['end_play'])
        if side<0:a+=block(2.6,5,ez+3.4-floor,x,ey,floor-.1,.7)
        else:a+=block(2.6,2.1,ez+3.4-floor,x,ribY-.65,floor-.1,.35)
    return a^block(86,32,23,7,back-11)
# Four identical hooks, each held by a flat pull pin inserted from the
# nearest short face. All socket features stay above the deck.
sx=seat/2+3.8; sy=pr/2-4.0
def corners():
    for n,(s,t) in enumerate(itertools.product([-1,1],repeat=2)):
        yield str(n),s,t,ox+s*sx,oy+t*sy
def receiver(x,y):
    return block(8.8,11,10.2,x,y,deck-.2,1)
def socketCuts(x,y):
    return [block(4.65,5.65,11,x,y,deck),block(3.05,14,3.55,x,y,deck+3.725)]
def clamp(s,x,y):
    reach=sx-pr/2+3.8
    z=deck+pr+P['head_gap']
    a=block(4,5,z-deck+3.2,x,y,deck)
    a+=block(reach+2,5,3.2,x+s*(2-reach)/2,y,z)
    return a-block(3.05,8,3.55,x,y,deck+3.725)
def lockpin(t,x,y):
    return block(2.4,12,3,x,y+t*.25,deck+4)+block(5.8,3.8,3,x,y+t*7.9,deck+4,.5)
def clampTrial():
    x,y=sx,sy
    a=block(17,17,2.4,x,y,deck-2.4,1)+receiver(x,y)
    return cut(a,socketCuts(x,y))

def base():
    a=block(W-5,D-5,2,r=rad-2.5)+scale(W-5,D-5,rad-2.5,2,2.5,5)
    a+=block(W,D,H-4.5,z=4.5,r=rad)
    a-=block(W-2*wall,D-2*wall,H,z=floor,r=rad-wall)
    a+=path(ledge().extrude(1.8),H-.1)
    a=rear_case(a)
    # Keep the side COM and USB connectors accessible.
    cutters=[xport(15,32,W/2,ey+2,ez+eh/2,18,2.4)]
    for s in (-1,1):
        for i,k in enumerate([0,1,2,3,2,1,0]):
            cutters.append(xport(3.2,9+3*k,s*W/2,-6+6.0*(i-3),21.8,10,.85))
    a=cut(a,cutters)+mark()
    for x in stations:
        a+=block(7,8,ez-floor+.1,x,(ribY+u)/2,floor-.1,1)
        a+=groove(x,ez)
    for side in (-1,1):
        x=ex+side*(el/2+1.3+P['end_play'])
        if side<0:a+=block(2.6,5,ez+3.4-floor,x,ey,floor-.1,.7)
        else:a+=block(2.6,2.1,ez+3.4-floor,x,ribY-.65,floor-.1,.35)
    for x,y in posts:
        a+=peg(5.8,top+.35-floor+.1,x,y,floor-.1)
        a+=upin(x,y,top+.25,3.5,th-.6)
    return a+pillars()
def cover():
    a=block(W,D,lidH-2,r=rad)+scale(W,D,rad,lidH-2,2,-4)
    a-=path(ledge(.35).extrude(2.55),-.5)
    rim=block(seat+5.6,seat+5.6,lip+.2,ox,oy,lidH-.2,4.2)
    rim-=block(seat,seat,lip+.6,ox,oy,lidH-.3,1.1)
    a+=rim
    a-=block(win,win,lidH+2,ox,oy,-1,1.5)
    a=path(a,H)
    for n,s,t,x,y in corners():
        a=cut(a+receiver(x,y),socketCuts(x,y))
    return a
def parts():
    a=dict(base=base(),keeper=guide(),lid=cover(),paddle=keypanel())
    for n,s,t,x,y in corners():
        a['hook'+n]=clamp(s,x,y)
        a['pull'+n]=lockpin(t,x,y)
    return a

def components():
    pcb=block(L,B,T,cx,cy,post)
    for x,y in holes:pcb-=peg(P['hole_d'],5,x,y,post-.5)
    pw,pd,ph=P['panel']
    hp=cx+L/2-1.9
    out=dict(pcb=pcb,panel=block(pw,pd,ph,P['panel_center_x'],cy,post+T,.9),
             sd=block(33,21,3.5,-6,cy-10.5,post-3.5,1),
             plug=block(2.9,20.32,P['plug_height'],hp,cy-7.62,post-P['plug_height'],.5),
             touchpins=block(2.54,15.24,8.8,hp,cy+10.16,post-8.8),
             glass=block(pr,pr,pr,ox,oy,H+lidH),
             esp=block(el,et,eh,ex,ey,ez),
             module=block(19,3.4,17.6,ex-el/2+9.5,u+1.7,ez+(eh-17.6)/2),
             antenna=block(P['antenna'],1.2,17.6,ex-el/2-P['antenna']/2,u+.6,ez+(eh-17.6)/2))
    for k,sign in enumerate([-1,1]):
        z=ez+eh/2+sign*12.7
        out['strip'+str(k)]=block(53.34+2.54,2.54,2.54,ex,(ey-et/2+ribY)/2,z-1.27)
        for i in range(22):
            x=ex-26.67+i*2.54
            jump=(i==0 or (k and i in [1,3,4,5,6,7]))
            t=P["wire_ends"]/2 if jump else 6.1
            w=2.5 if jump else .62
            out[('jack' if jump else 'pin')+str(k)+'_'+str(i)]=block(w,t,w,x,ribY-t/2,z-w/2)
        out['usb'+str(k)]=block(7.5,3.6,9,xe-2.35,u+1.8,ez+eh/2+sign*7-4.5)
        out['button'+str(k)]=block(3.2,sw_h,4.2,bx-5.3*k,u+sw_h/2,bz-2.1,.4)
    return out
def gauges():
    p=screen_jig()
    g=block(seat+5.6,seat+5.6,3,0,0,0,4.2)-block(seat,seat,6,0,0,-1,1.1)
    # Miniature USB opening with the same corner radii as the right wall.
    b=block(21,38,2.8,r=3)-block(15,32,6,z=-1,r=2.4)
    slot=block(10,9,2,0,(ribY+u)/2,0,.6)+groove(0,2)
    d=block(10,10,2,r=1)-peg(4.3,4,0,0,-1)
    e=block(10,10,2,r=1)+upin(0,0,1.9,3.5,4.4)
    return dict(lcdseat=p,glassfit=g,usbfit=b,socket=d,stud=e,railtest=panelrails(),paddle=keypanel(),dock=clampTrial(),hook0=clamp(1,sx,sy),pull0=lockpin(1,sx,sy))
def verify(a,models):
    assert P['pin_d']<P['hole_d'] and th>=2 and H-post-T-P['panel'][2]>=1.0
    assert seat>pr and pr-win>=7 and post-P['plug_height']-floor>=8
    assert abs(ox)+seat/2+4<W/2-wall and abs(oy)+seat/2+4<D/2-wall
    assert min(win,pr)>39
    obs=dict(a,**models)
    # Check only overlapping bounding boxes, also check the lower USB plug path.
    for i in [0,1]:
        obs['cable'+str(i)]=block(30,10.6,13,xe+16.4,u+1.8,ez+eh/2+(i*2-1)*7-6.5,1)
    from wires import get_wires
    wires,wirecheck=get_wires()
    obs.update(wires)
    overlaps=[]; pairs=0
    for (k,m),(j,n) in itertools.combinations(obs.items(),2):
        mb=np.array(m.bounding_box());nb=np.array(n.bounding_box())
        if np.any(mb[:3]>=nb[3:]-1e-6) or np.any(nb[:3]>=mb[3:]-1e-6):continue
        pairs+=1;v=(m^n).volume()
        if v>1e-5:overlaps.append((k,j,round(v,4)))
    print('boolean checks',pairs,'positive intersections',overlaps,flush=True)
    if overlaps:raise ValueError(overlaps)
    contacts={}
    for f,g in [('glass','lid'),('lid','base'),('pcb','base'),('keeper','base'),('esp','base')]:
        area=round((path(obs[f],-.02)^obs[g]).volume()/.02,2)
        assert area>1,(f,g,area)
        contacts[f+' -> '+g]=area
    # Vertical removal of the cover, glass, bridge and LCD in sequence.
    stationary=dict(obs)
    for k in wires:stationary.pop(k)
    for n,s,t,x,y in corners():
        pin=stationary.pop('pull'+n)
        swept=pin.minkowski_sum(block(.002,18,.002,0,9*t,-.001))
        for j,b in stationary.items():
            assert (swept^b).volume()<.01,(n,j)
    for names in [['hook'+str(i) for i in range(4)],['glass'],['lid'],['keeper'],['pcb','panel','sd','plug','touchpins']]:
        moving=[stationary.pop(n) for n in names]
        for n in moving:
            m=n.minkowski_sum(block(.002,.002,55))
            for j,b in stationary.items():
                mb=np.array(m.bounding_box());nb=np.array(b.bounding_box())
                if np.any(mb[:3]>=nb[3:]-1e-6) or np.any(nb[:3]>=mb[3:]-1e-6):continue
                assert (m^b).volume()<.05,(names,j,(m^b).volume())
    # The rear insert rises clear after lifting the lid. Independent jig.
    chk=stationary.pop('paddle')
    for j,b in stationary.items():
        assert (chk.minkowski_sum(block(.002,.002,55))^b).volume()<.05,('paddle',j)
    jig=panelrails()
    for j,b in stationary.items():
        if j!='base':assert (jig^b).volume()<.01,('railtest',j)
    assert (jig^chk).volume()<.01
    assert abs(chk.bounding_box()[1]-obs['button0'].bounding_box()[4]-P['key_free'])<.001
    assert ((block(2.55,10,2.55,bx,u+4,bz-1.275)^obs['button1']).volume()<.0001)
    assert (clampTrial()^clamp(1,sx,sy)).volume()<.01
    assert (clampTrial()^lockpin(1,sx,sy)).volume()<.01
    # Last to lift is the development board, after unplugging the side cable.
    for k,m in stationary.items():
        if k=='base' or k.startswith('cable'):continue
        up=m.minkowski_sum(block(.002,.002,55))
        assert (up^a['base']).volume()<.05,k
    print('contact area mm2',contacts)
    return dict(pairs=pairs,wirecheck=wirecheck,interface_mm2=contacts,overlaps=overlaps,vertical_removal='extract pins horizontally > hooks > glass > lid > keeper > LCD > key insert > ESP (flexible wires disconnected for removal)',panel_to_lid_mm=round(H-post-T-P['panel'][2],2),under_connector_mm=round(post-P['plug_height']-floor,2))

def plate(path,parts):
    types='<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/></Types>'
    rel='<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Target="/3D/3dmodel.model" Id="r1" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/></Relationships>'
    doc=ET.Element('model',{'unit':'millimeter','xml:lang':'zh-CN','xmlns':'http://schemas.microsoft.com/3dmanufacturing/core/2015/02'})
    objs=ET.SubElement(doc,'resources');build=ET.SubElement(doc,'build')
    placed=[]; x=5; y=5; row=0
    for i,(name,part) in enumerate(parts.items(),1):
        m=part.copy(); w,d,h=m.extents
        if x+w>170:x=5;y+=row+6;row=0
        m.apply_translation([x,y,0]-m.bounds[0]);placed.append(m)
        x+=w+6;row=max(d,row)
        assert y+d<175
        obj=ET.SubElement(objs,'object',id=str(i),type='model',name=name)
        solid=ET.SubElement(obj,'mesh'); vertices=ET.SubElement(solid,'vertices');tris=ET.SubElement(solid,'triangles')
        for a,b,c in m.vertices:ET.SubElement(vertices,'vertex',x=f'{a:.6f}',y=f'{b:.6f}',z=f'{c:.6f}')
        for a,b,c in m.faces:ET.SubElement(tris,'triangle',v1=str(a),v2=str(b),v3=str(c))
        ET.SubElement(build,'item',objectid=str(i))
    for m,n in itertools.combinations(placed,2):
        assert np.max(np.maximum(m.bounds[0]-n.bounds[1],n.bounds[0]-m.bounds[1]))>=5.99
    with zipfile.ZipFile(path,'w',zipfile.ZIP_DEFLATED) as f:
        for item,src in [('[Content_Types].xml',types),('_rels/.rels',rel),('3D/3dmodel.model',ET.tostring(doc,encoding='UTF-8',xml_declaration=True))]:f.writestr(item,src)
    with zipfile.ZipFile(path) as f:
        assert f.testzip() is None
        xml=ET.fromstring(f.read('3D/3dmodel.model')); saved=xml.findall('.//{*}mesh')
        assert len(saved)==len(xml.findall('.//{*}item'))==len(placed)
        for m,data in zip(placed,saved):
            pts=[[float(p.get(c)) for c in 'xyz'] for p in data[0]]
            tri=[[int(p.get('v'+c)) for c in '123'] for p in data[1]]
            n=tr.Trimesh(pts,tri)
            assert n.is_volume and n.body_count==1 and np.allclose(n.bounds,m.bounds,atol=.0001)
    return np.max([m.bounds[1] for m in placed],axis=0).round(2).tolist()
def save():
    a=parts(); models=components(); g=gauges()
    stats=verify(a,models)
    stats['parts']={}
    # Reuse gauge paddle, one hook and pin in final assembly.
    for folder,kit in [('01-gauges',g),('02-base',dict(base=a['base'],keeper=a['keeper'])),('03-deck',{k:v for k,v in a.items() if k=='lid' or k[-1:] in ['1','2','3']})]:
        p=R/folder;p.mkdir(exist_ok=True); group={}
        for k,b in kit.items():
            if k=='keeper':b=b.rotate((180,0,0))
            if k.startswith('hook'):b=b.rotate((90,0,0))
            if k=='paddle':b=b.rotate((-90,0,0))
            m=mesh(b);m.apply_translation(-m.bounds[0])
            m.export(p/(k+'.stl'));chk=tr.load_mesh(p/(k+'.stl'))
            print(k,chk.extents.round(2),chk.is_volume,chk.body_count)
            assert chk.is_volume and chk.body_count==1 and abs(chk.bounds[0,2])<.001
            assert np.isclose(chk.volume,m.volume,rtol=1e-6,atol=.001)
            stats['parts'][k]=dict(size=chk.extents.round(2).tolist(),mm3=round(chk.volume),closed=True)
            group[k]=chk
        stats[folder]=plate(R/(folder+'.3mf'),group)
    (R/'checks.json').write_text(json.dumps(stats,indent=2),encoding='utf8')
    # render geometry uses original assembly coordinates
    raw={}
    from wires import get_wires
    # Separate painted key surface and recessed symbol in the viewer only.
    window=block(32.5,1.2,8.2,bx-11.25,back+.12,bz-4.1)
    symbol=keypanel()^block(4.1,.33,7.6,bx,back-.51,bz-3.8)
    paint=(keypanel()^window)-symbol
    a.update(paddle=keypanel()-window,tongue=paint,arrow=symbol)
    for k,p in {**a,**models,**get_wires()[0],**{'art'+s:mark(s) for s in 'OWYKAB'}}.items():
        if k.startswith('art'):
            mm=p.to_mesh();vs=np.array(mm.vert_properties[:,:3],float);fs=mm.tri_verts
        else:
            m=mesh(p);vs=m.vertices;fs=m.faces
        raw[k]=[vs.round(5).tolist(),fs.tolist()]
    (R/'model.json').write_text(json.dumps(raw,separators=(',',':')),encoding='utf8')
    print('Files checked',stats['01-gauges'],stats['02-base'],stats['03-deck'])
if __name__=='__main__':save()
