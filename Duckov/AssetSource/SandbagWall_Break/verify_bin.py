import struct, json, sys, numpy as np
path, wall_json = sys.argv[1], sys.argv[2]
b=open(path,'rb').read(); o=0
def rd(fmt):
    global o; v=struct.unpack_from(fmt,b,o); o+=struct.calcsize(fmt); return v
magic=b[0:4]; o=4; ver,typ=rd('<II'); print("header",magic,ver,typ)
nb,=rd('<I'); bones=[]
for i in range(nb):
    L,=rd('<I'); name=b[o:o+L].decode(); o+=L; par,=rd('<i')
    m=np.array(rd('<16f')).reshape(4,4).T   # engine transposes
    bones.append((name,par,m))
print("bones",[(n,p) for n,p,_ in bones])
nm,=rd('<I'); meshes=[]
for i in range(nm):
    mat,stride,nv=rd('<III'); V=np.frombuffer(b,np.float32,nv*22,o).reshape(nv,22).copy(); o+=nv*88
    ni,=rd('<I'); I=np.frombuffer(b,np.uint32,ni,o).reshape(-1,3); o+=ni*4
    nmb,=rd('<I'); mb=[]
    for j in range(nmb):
        bi,=rd('<i'); off=np.array(rd('<16f')).reshape(4,4).T; mb.append((bi,off))
    meshes.append((mat,stride,nv,V,I,mb)); print("mesh",i,"mat",mat,"stride",stride,"verts",nv,"tris",len(I),"meshbones",[bones[x][0] for x,_ in mb])
nmat,=rd('<I')
for i in range(nmat):
    nt,=rd('<I')
    for t in range(nt):
        ty,L=rd('<II'); print(" tex",ty,b[o:o+L].decode()); o+=L
na,=rd('<I'); anims=[]
for a in range(na):
    L,=rd('<I'); name=b[o:o+L].decode(); o+=L; dur,tps,nc=rd('<ffI'); chans=[]
    for c in range(nc):
        bi,nk=rd('<iI'); K=np.frombuffer(b,np.float32,nk*11,o).reshape(nk,11); o+=nk*44; chans.append((bi,K))
    anims.append((name,dur,tps,chans)); print("anim",name,"dur",dur,"tps",tps,"channels",nc,"keys",[len(k) for _,k in chans][:3])
print("parsed bytes",o,"/",len(b))

def qmat(q):
    x,y,z,w=q
    return np.array([[1-2*(y*y+z*z),2*(x*y+z*w),2*(x*z-y*w),0],
                     [2*(x*y-z*w),1-2*(x*x+z*z),2*(y*z+x*w),0],
                     [2*(x*z+y*w),2*(y*z-x*w),1-2*(x*x+y*y),0],[0,0,0,1]])  # XMMatrixRotationQuaternion (row-vector)
def pose(t_index):
    local=[m.copy() for _,_,m in bones]
    if t_index is not None:
        for bi,K in anims[0][3]:
            k=K[min(t_index,len(K)-1)]
            S=np.diag([k[0],k[1],k[2],1]); R=qmat(k[3:7]); T=np.eye(4); T[3,:3]=k[7:10]
            local[bi]=S@R@T
    comb=[None]*len(bones)
    for i,(_,p,_) in enumerate(bones):
        comb[i]=local[i] if p<0 else local[i]@comb[p]
    return comb
def skin(comb):
    out=[]
    for mat,stride,nv,V,I,mb in meshes:
        P=np.c_[V[:,:3],np.ones(nv)]; idx=V[:,14:18].view(np.uint32).astype(int); w=V[:,18:22]
        BM=[off@comb[bi] for bi,off in mb]
        acc=np.zeros((nv,4))
        for s in range(4):
            for j in range(len(BM)):
                sel=(idx[:,s]==j)&(w[:,s]>0)
                acc[sel]+=w[sel,s:s+1]*(P[sel]@BM[j])
        out.append(acc[:,:3])
    return np.vstack(out)
W=json.load(open(wall_json)); orig=np.array(W["pos"])
bind=skin(pose(None))
d=np.sqrt(((bind[:,None,:]-orig[None,:,:])**2).sum(2)); print("bind->orig nearest max err", d.min(1).max().round(4), "| orig->bind", d.min(0).max().round(4), "bbox", bind.min(0).round(2), bind.max(0).round(2))
nk=len(anims[0][3][0][1])
for f in [0,3,6,10,15,20,26,30,35,nk-1]:
    p=skin(pose(f)); print(f"frame{f:2d} bbox min{p.min(0).round(2)} max{p.max(0).round(2)}")
# winding check at bind
V,I=meshes[0][3],meshes[0][4]
fn=np.cross(V[I[:,1],:3]-V[I[:,0],:3],V[I[:,2],:3]-V[I[:,0],:3]); vn=V[I,3:6].mean(1)
print("winding agree", np.mean((fn*vn).sum(1)>0), "| weights sum ok", np.allclose(V[:,18:22].sum(1),1,atol=1e-3))
