"""Reproduce Telly's small radio-only keyword filter on a CPU.
Arguments: synthetic corpus directory, compiled radio_features library, output directory.
Build the dynamic library with clang++ -O3 -std=c++17 -dynamiclib -Imain
tools/radio_features.cpp -o features.dylib. Linux uses -fPIC -shared.
Never includes the test speakers or connected-speech challenge set in training.
"""
from pathlib import Path
import ctypes as ct
import argparse, json, time
import numpy as np
import torch
from torch import nn
from torch.nn.utils.fusion import fuse_conv_bn_eval
ap=argparse.ArgumentParser()
ap.add_argument("corpus",type=Path)
ap.add_argument("features",type=Path)
ap.add_argument("out",type=Path)
ap.add_argument("--context",type=Path,nargs='+')
ap.add_argument("--pair",action="store_true")
ap.add_argument("--contrast",action="store_true",help="emphasize start/stop discrimination in the long window")
ap.add_argument("--epochs",default=72,type=int)
ap.add_argument("--seed",default=71,type=int)
opt=ap.parse_args()
out=opt.out
out.mkdir(parents=True,exist_ok=True)
torch.set_num_threads(3)
torch.manual_seed(opt.seed)
r=np.random.default_rng(opt.seed)
lib=ct.CDLL(str(opt.features.absolute()))
lib.features.argtypes=(ct.c_void_p,ct.c_void_p,ct.c_int)
lib.features.restype=None
items=json.loads((opt.corpus/"index.json").read_text())
def clips(fold):
    waves=[[],[],[],[],[],[],[]]
    for root in (opt.context or []) if fold=="fit" else []:
        for extra in json.loads((root/"index.json").read_text()):
            assert extra["fold"]=="fit" and extra["label"] in (0,4,5)
            label=extra["label"]
            if opt.pair and label==5 and 'radio' in extra['text'].lower():label=6
            w=np.fromfile(root/extra['file'],dtype='<i2').astype('f')
            waves[label].append(w)
            if opt.contrast and label==6 and 'start' in extra['text'].lower():
                waves[label].extend([w,w])
    for it in items:
        lab=it['label']
        if opt.pair and fold=='validation' and lab==3:
            i=int(it['file'][3:5])
            lab=4 if i<30 else 6 if i==34 else 5
        if it['fold']==fold and (lab<3 or lab>3):
            pcm=np.fromfile(opt.corpus/it['file'],dtype='<i2').astype('f')
            waves[lab].append(pcm)
    return waves
T=128 if opt.pair else 80
L=T*320
def make(fold,N):
    waves=clips(fold)
    def sample(lab):
        w=waves[lab][r.integers(len(waves[lab]))]
        # Alter pitch and speaking rate. Samples already span seven speaking rates.
        return np.interp(np.arange(0,len(w),r.uniform(.84,1.19)),np.arange(len(w)),w).astype('f')
    def put(x,w,t,gain=1):
        off=max(0,-t)
        n=min(len(w)-off,L-max(t,0))
        if n>0:x[max(0,t):max(0,t)+n]+=w[off:off+n]*gain
    balance=[.38,.35,.27] if opt.contrast else [.48,.34,.18]
    labels=r.choice(3,N,p=balance if opt.pair else [.56,.22,.22])
    feats=np.zeros((N,T,18),dtype='i1')
    for k,lab in enumerate(labels):
        w=sample(lab)
        # Include the start of the next word at the right edge, plus some
        # speech ahead of the command, to handle a natural single breath.
        end=int(L+r.uniform(-4700,1350))
        start=end-len(w)
        x=np.zeros(L,'f')
        p=r.random()
        if opt.pair:
            end=int(L+r.uniform(-7800,950)) if opt.contrast else int(L+r.uniform(-6800,2250))
            if lab==1 and p<.81:w=sample(4)
            elif lab==1:
                term=w
                w=sample(2)
                put(x,term,end-len(w)-len(term)+int(r.uniform(-5500,1750)),r.uniform(.6,1.3))
            elif lab==2:w=sample(6)
            elif p<.55:w=sample(5)
            elif p<.73:
                # A standalone request or partial lead must not be sufficient.
                w=sample(2)
            elif p<.88:
                w=sample(4)
                end=L+int(r.uniform(.33,.64)*len(w))
            start=end-len(w)
            if r.random()<.76:
                v=sample(0)
                put(x,v,start-len(v)+int(r.uniform(-3700,800)),r.uniform(.3,1.0))
            put(x,w,start)
            if r.random()<.56:put(x,sample(0),end+int(r.uniform(-450,4700)))
        elif waves[4] and p<(.19 if lab==0 else .4):
            # Wake near the initial 40-45% of the continuous utterance.
            # For terminal commands use the real end of speech.
            w=sample(4 if (lab==2 or (lab==1 and r.random()<.55)) else 5)
            if lab==1:end+=int(len(w)*r.uniform(.51,.63))
            put(x,w,end-len(w))
        elif lab==0 and p<.35:
            # Partial leads and decaying tails should not fire either head.
            w=sample(1 if r.random()<.5 else 2)
            offset=int(r.uniform(.16,.55)*len(w))
            put(x,w,L-offset if r.random()<.5 else -len(w)+offset)
        else:
            if r.random()<.74:
                before=1 if lab==2 and r.random()<.58 else 0
                v=sample(before)
                put(x,v,start-len(v)+int(r.uniform(-4500,950)),r.uniform(.6,1.2))
            if r.random()<.87:
                after=2 if lab==1 and r.random()<.56 else 0
                put(x,sample(after),end+int(r.uniform(-950,2300)),r.uniform(.6,1.2))
            if lab==0 and r.random()<.35:
                start=int(r.uniform(-len(w)*.32,L-2000))
            if lab!=0 or r.random()<.94:put(x,w,start)
        if r.random()<.74:
            v=waves[0][r.integers(len(waves[0]))]
            y=np.resize(v,L+12000)
            a=r.integers(12000)
            x+=y[a:a+L]*r.uniform(.01,.44 if opt.pair and not opt.contrast else .33)
        for _ in range(int(r.integers(4))):
            j=int(r.uniform(17,1290))
            x[j:]+=x[:-j]*r.uniform(-.27,.38)
        x[1:]+=x[:-1]*r.uniform(-.82,.85)
        if r.random()<.31:
            x[2:]=.24*x[2:]+.51*x[1:-1]+.25*x[:-2]
        x+=r.standard_normal(L,dtype='f')*10**r.uniform(.8,2.75 if opt.contrast else 2.95)
        x*=10**r.uniform(-1.2,.24)
        pcm=np.int16(np.clip(x,-32000,32000))
        lib.features(pcm.ctypes.data,feats[k].ctypes.data,T)
        if (k+1)%5000==0:print("generated",k+1,flush=True)
    return torch.tensor(feats,dtype=torch.float32).transpose(1,2).contiguous()/40,torch.tensor(labels)
def model():
    layers=[]
    for i,o,k in [(18,16,5),(16,24,5),(24,28,5),(28,32,5 if opt.pair else 3)]:
        layers.extend([nn.Conv1d(i,o,k,stride=2,padding=k//2,bias=False),nn.BatchNorm1d(o),nn.ReLU()])
    return nn.Sequential(*layers,nn.Flatten(),nn.Dropout(.23),nn.Linear(32*(T//16),3))
def emit(net,path):
    net.eval()
    lines=["// Produced by tools/train_radio.py. Synthetic speech, no personal data."]
    def decl(ty,name,a,fmt,cols):
        flat=a.flatten()
        lines.append(f"static constexpr {ty} {name}[]={{")
        for i in range(0,len(flat),cols):
            lines.append("    "+','.join(fmt(v) for v in flat[i:i+cols])+',')
        lines.append("};")
    for i in range(5):
        if i<4:q=fuse_conv_bn_eval(net[i*3],net[i*3+1])
        else:q=net[-1]
        wt=q.weight.detach().numpy().reshape(len(q.bias),-1,T//16 if i==4 else q.kernel_size[0]).transpose(0,2,1)
        scale=np.abs(wt).max(axis=(1,2))/127
        w=np.rint(wt/scale[:,None,None]).astype('i1')
        IQ=40 if i==0 else 18
        OQ=1 if i==4 else 18
        decl('int8_t',f'w{i}',w,str,24)
        decl('float',f'g{i}',scale*(OQ/IQ),lambda x:f"{x:.9e}f",5)
        decl('float',f'b{i}',q.bias.detach().numpy()*OQ,lambda x:f"{x:.9e}f",5)
    path.write_text('\n'.join(lines)+'\n')
timer=time.time()
net=model()
optim=torch.optim.AdamW(net.parameters(),lr=.004,weight_decay=.008)
loss=nn.CrossEntropyLoss(label_smoothing=.012)
sched=torch.optim.lr_scheduler.CosineAnnealingLR(optim,opt.epochs,eta_min=.00012)
xt,yt=make("validation",2000)
best=10
for epoch in range(opt.epochs):
    if epoch%(10 if opt.pair else 9)==0:xs,ys=make("fit",12000 if opt.pair else 16000)
    net.train()
    for batch in torch.randperm(len(xs)).split(144):
        x=xs[batch]
        # Mild feature dropout imitates reflections and incomplete attenuation.
        masks=torch.rand(len(batch),18,1)>.045
        x=x*masks+.045*torch.randn_like(x)
        z=net(x)
        err=loss(z,ys[batch])
        optim.zero_grad(set_to_none=True)
        err.backward()
        optim.step()
    sched.step()
    net.eval()
    with torch.no_grad():
        p=net(xt)
        counts=torch.bincount(yt*3+p.argmax(1),minlength=9)
        cost=loss(p,yt).item()
        if cost<best:
            best=cost
            emit(net,out/("radio_pair.inc" if opt.pair else "radio_weights.inc"))
            torch.save(net.state_dict(),out/"trained.pt")
        print(epoch+1,int(time.time()-timer),round(cost,4),counts.tolist(),flush=True)
