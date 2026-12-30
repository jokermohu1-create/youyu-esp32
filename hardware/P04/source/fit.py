"""Screen-seat tolerances and orientation checks. All values in mm."""
from design import *
def screen_check():
    c=components(); fixture=screen_jig().translate((0,0,floor))
    ground=base()
    checks=[]
    # Vary real hole pitch relative to the locating pair, fixing the left datum.
    # A second sweep translates the whole populated board to test edge setback.
    for dx,long,short,dia,width in [(0,68,36.5,3.5,42),(0,67,36.5,3.5,42),(0,69.5,36.5,3.5,42),
            (0,68,36.0,3.,42),(0,68,37.,3.,42),(0,68,36.5,2.5,42),
            (-.5,68,36.5,3,42.5),(.5,68,36.5,3,42.5)]:
        x0=holes[0][0]
        card=block(L,width,T,cx+dx,cy,post)
        for x in (x0,x0+long):
            for s in (-1,1):card-=peg(dia,5,x,cy+s*short/2,post-.5)
        models={'card':card,**{k:c[k].translate((dx,0,0)) for k in ['panel','sd','plug','touchpins']}}
        overlap={};areas=[]
        for k,a in models.items():
            for j,b in [('base',ground),('jig',fixture)]:
                vol=(a^b).volume()
                if vol>1e-5:overlap[k+'-'+j]=vol
        for b in screen_tops(post).decompose():
            area=(path(card,-.02)^b).volume()/.02
            areas.append(round(area,2))
        assert not overlap and min(areas)>5,(overlap,areas)
        checks.append(dict(x_shift=dx,pitch=[long,short],assumed_dia=dia,width=width,contact_area=areas,overlap=overlap))
    # Verify the seated board & perpendicular header can drop down onto the jig.
    for k in ['panel','pcb','sd','plug','touchpins']:
        assert (c[k].minkowski_sum(block(.002,.002,55))^fixture).volume()<.02,k
    assert abs(jig_height-P['plug_height']-23.8)<.001
    # Pad contact remains even with 2.5/3.0 mm holes. Check spacing of right fences.
    edge=sorted(b.bounding_box() for b in (screen_tops(post)^block(140,140,.4,z=post+.2)).decompose() if b.bounding_box()[0]>0)
    gap=edge[1][1]-edge[0][4]
    assert len(edge)==2 and abs(gap-B-2*P['edge_gap'])<.0001
    # Read back the actual exported STL seat, aligning origin at its lower left.
    actual=tr.load_mesh(R/'01-gauges/lcdseat.stl')
    sec=actual.section([0,0,1],[0,0,jig_height+.5])
    left=[v for v in sec.discrete if v[:,0].mean()<10]
    assert len(left)==2
    measured=abs(np.diff([(row[:,1].max()+row[:,1].min())*.5 for row in left]))[0]
    assert abs(measured-across)<.002
    usbend=c['usb0'].bounding_box()[3]
    report=dict(units='mm',seat_height=jig_height,right_clear_width=round(gap,3),post_spacing_STL=round(float(measured),3),
        plate_to_lid=H-post,under_plug=round(jig_height-P['plug_height'],3),header_side_wall_gap=round(W/2-wall-(cx+L/2),3),
        main_slot=el+2*P['end_play'],main_incl_antenna=el+P['antenna'],incl_usb_extra=round(usbend-(xe-el-P['antenna']),3),
        jig_downward_insertion=True,screen_variants=checks)
    print('Jig vs. base',len(checks),'variants. Minimum nominal pad contacts',min(min(r['contact_area']) for r in checks))
    print({k:v for k,v in report.items() if k!='screen_variants'})
    (R/'fit.json').write_text(json.dumps(report,indent=2))
if __name__=='__main__':screen_check()
