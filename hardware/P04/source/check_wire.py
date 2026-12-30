"""Recheck nominal and alternative symmetrical plugs, all 165 mm end-to-end."""
import wires as w
from wires import *
def compare():
    solid=parts()
    nominal=P['wire_len']-P['wire_ends']
    head0=P['wire_ends']/2
    height0=P['plug_height']
    res=[]
    for mm in [nominal,*P['soft_test']]:
        head=round((P['wire_len']-mm)/2,4)
        P['wire_ends']=2*head
        P['plug_height']=round(height0+head-head0,4)
        w.ends[:,1]=ribY-head
        w.starts[:,2]=post-P['plug_height']
        if mm==nominal:
            lines,metrics=get_wires()
        else:
            ctrl=solve(mm,init())
            lines={'line'+str(i):tube(q) for i,q in enumerate(basis(111)[0]@ctrl)}
            metrics=report(ctrl)
        fixed=components()
        contacts=[]
        for (i,a),(j,b) in itertools.combinations({**lines,**solid,**fixed}.items(),2):
            if not any(k.startswith(('line','plug','jack')) for k in (i,j)):continue
            mb=np.array(a.bounding_box());nb=np.array(b.bounding_box())
            if np.any(mb[:3]>=nb[3:]-1e-6) or np.any(nb[:3]>=mb[3:]-1e-6):continue
            v=(a^b).volume()
            if v>.00001:contacts.append([i,j,round(v,4)])
        print(head,mm,metrics,contacts,flush=True)
        assert not contacts and min(metrics['min_R_mm'])>7.5 and metrics['surface_gap_mm']>0
        assert max(abs(np.array(metrics['length_mm'])-mm))<.1
        res.append(dict(total=P['wire_len'],each_shell=head,flex=mm,below=round(post-P['plug_height']-floor,2),checks=metrics,overlap=contacts))
    (R/'wire_tests.json').write_text(json.dumps(res,indent=2))
if __name__=='__main__':compare()
