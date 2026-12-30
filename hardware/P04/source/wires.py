"""Nominal routing between plastic backshell exits. Distances in mm."""
import os
os.environ['OPENBLAS_NUM_THREADS']='1'
from design import *
import scipy.interpolate as si,scipy.optimize as so
from scipy.spatial import cKDTree
n=13
mapping=[0,0,7,5,6,4,3,1]
ends=np.array([[ex-26.67+i*2.54,ribY-P["wire_ends"]/2,ez+eh/2+(12.7 if j!=1 else -12.7)] for j,i in enumerate(mapping)])
starts=np.array([[cx+L/2-1.9,cy+(j-6.5)*2.54,post-P['plug_height']] for j in range(8)])
r=P['wire_d']/2
def basis(m):
    f=si.BSpline(np.r_[[0]*3,np.linspace(0,1,n-2),[1]*3],np.eye(n),3)
    return [f(np.linspace(0,1,m),i) for i in range(3)]
def mag(v):return np.sqrt((v*v).sum(-1)+1e-18)
def init():
    paths=[]
    for j,(a,b) in enumerate(zip(starts,ends)):
        level=6+(7-j)*2
        x,y,z=a;X,Y,Z=b;U=-26+j*1.1
        paths.append([a,[x,y,z-6],[40,y+(-7 if j<2 else 6),level],[23,y-5,level],[6,y-6,level],[U+4,y-5,level],[U-3,y+5,level],[U+1,1+j*1.2,level],[X-8,6,level],[X,8,Z-13 if j!=1 else Z],[X,9,Z],[X,Y-6,Z],b])
    return np.array(paths,float)
def solve(target,matrix):
    def loss(flat,B,D,K,weight):
        a=flat.reshape(8,n,3)
        p=B@a;v=D@a;acc=K@a
        seg=np.diff(p,axis=1);lens=mag(seg)
        delta=lens.sum(1)-target
        value=(delta**2).sum()*1.8
        sg=3.6*delta[:,None,None]*seg/lens[:,:,None]
        g=np.zeros_like(p);g[:,1:]+=sg;g[:,:-1]-=sg
        # Stay inside tray and leave room for the flared roots of the standoffs.
        lo=np.array([-43,-45,4.65]);hi=np.array([45,ends[0,1],36.4])
        q=np.minimum(p-lo,0)+np.maximum(p-hi,0)
        for x,y in holes:
            d=p[:,:,:2]-[x,y];R=mag(d)
            q[:,:,:2]+=np.minimum(0,1-4.85/R)[:,:,None]*d
        value+=weight*(q*q).sum();g+=2*weight*q
        # Keep cables out of the other wires and their plug landing zones.
        pts=p.reshape(-1,3)
        i,j=cKDTree(pts).query_pairs(2.15,output_type='ndarray').T
        other=(i//len(B)!=j//len(B))|(np.abs(i-j)>len(B)//5)
        i=i[other];j=j[other];dist=pts[i]-pts[j];rr=mag(dist)
        q=(rr-2.15)
        value+=weight*(q*q).sum()
        grad=2*weight*(q/rr)[:,None]*dist
        np.add.at(g.reshape(-1,3),i,grad);np.add.at(g.reshape(-1,3),j,-grad)
        # Keep bundles apart from the upright tips and the ESP plugs.
        for axis,lim,RC in [(2,starts[0,2],2.9),(1,ends[0,1],2.9)]:
            low=p[:,:,axis]-lim
            dp=np.where(low<0,low,0)
            mask=np.ones_like(p);mask[:,:,axis]=0
            for k,head in enumerate(starts if axis==2 else ends):
                d=(p-head)*mask;d[:,:,axis]=dp
                rr=mag(d);q=np.minimum(rr-RC,0);q[k,:]=0
                value+=weight*(q*q).sum()
                g+=2*weight*(q/rr)[:,:,None]*d
        # Curvature bound using |v x a| / |v|^3 and a mild smoothing cost.
        speed=mag(v);cross=np.cross(v,acc);cn=mag(cross)
        curve=cn/speed**3
        k0=np.maximum(0,curve-1/8)
        value+=weight*180*(k0*k0).sum()+.22*(curve*curve).sum()
        h=weight*360*k0+.44*curve
        hcross=(h/(cn*speed**3))[:,:,None]*cross
        gv=np.cross(acc,hcross)-(3*h*curve/speed**2)[:,:,None]*v
        ga=np.cross(hcross,v)
        value+=.00006*((speed-target)**2).sum()
        gv+=(.00012*(speed-target)/speed)[:,:,None]*v
        da=B.T@g+D.T@gv+K.T@ga
        return value,da.ravel()
    b=[]
    for i in range(8):
        for j in range(n):
            for k in range(3):
                v=matrix[i,j,k]
                b.append((v,v) if j in [0,n-1] or (j==1 and k!=2) or (j==n-2 and k!=1) else ((v-3,v+2) if j in (1,n-2) else (None,None)))
    for m,w,steps in [(53,1,150),(105,4,220),(161,15,160)]:
        result=so.minimize(loss,matrix.ravel(),jac=True,method='L-BFGS-B',args=(*basis(m),w),bounds=b,options=dict(maxiter=steps,maxcor=9))
        matrix=result.x.reshape(8,n,3)
        print('fit',m,w,result.fun,flush=True)
    return matrix
def report(ctrl):
    B,D,K=basis(601);p=B@ctrl;v=D@ctrl;acc=K@ctrl
    lens=mag(np.diff(p,axis=1)).sum(1)
    radii=(mag(v)**3/mag(np.cross(v,acc))).min(1)
    dist=min(cKDTree(a).query(b)[0].min() for a,b in itertools.combinations(p,2))
    return {'length_mm':lens.round(2).tolist(),'min_R_mm':radii.round(2).tolist(),'surface_gap_mm':round(float(dist-2*r),3),'min_floor_gap_mm':round(float(p[:,:,2].min()-r-floor),2)}
def tube(path):
    vs=[];fs=[];k=12
    v=np.gradient(path,axis=0);v[0]=[0,0,-1];v[-1]=[0,1,0]
    e=np.array([1.,0,0])
    for row,(c,u) in enumerate(zip(path,v)):
        u=u/mag(u);e-=u*np.dot(e,u);e=e/mag(e);g=np.cross(u,e)
        for j in range(k):
            a=2*np.pi*j/k;vs.append(c+r*(e*np.cos(a)+g*np.sin(a)))
            if row:
                m=(row-1)*k+j;t=(row-1)*k+(j+1)%k
                fs.extend([[m,t,t+k],[t+k,m+k,m]])
    for j in range(1,k-1):
        last=(len(path)-1)*k;fs.extend([[0,j+1,j],[last,last+j,last+j+1]])
    m=M(md.Mesh(np.array(vs,'f'),np.array(fs,'uint32')))
    assert m.status()==md.Error.NoError
    return m
def get_wires():
    data=json.loads((R/'paths.json').read_text())
    assert data['params']==P,'Regenerate wires.py for the new dimensions'
    return {'line'+str(i):tube(q) for i,q in enumerate(basis(111)[0]@np.array(data['ctrl']))},data['checks']
if __name__=='__main__':
    ctrl=solve(P['wire_len']-P['wire_ends'],init())
    checks=report(ctrl);print(checks,flush=True)
    (R/'paths.json').write_text(json.dumps(dict(params=P,ctrl=ctrl.tolist(),checks=checks),indent=1))
