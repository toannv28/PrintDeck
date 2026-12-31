"""Regenerate STEP and STL from the same geometry used by Fusion. Requires cadquery."""
import sys,json,itertools
from pathlib import Path
import cadquery as cq
root=Path(__file__).resolve().parent
sys.path.insert(0,str(root/'Fusion/PrintDeck_CAD_V1_1_2'))
from geometry import DEFAULTS,build
p=DEFAULTS.copy()
if len(sys.argv)>1: p.update(json.loads(Path(sys.argv[1]).read_text()))
planes={'z':((1,0,0),(0,0,1)), 'y':((1,0,0),(0,-1,0)), 'x':((0,1,0),(1,0,0))}
def solid(axis,lo,hi,poly):
    origin={'x':(lo,0,0),'y':(0,lo,0),'z':(0,0,lo)}[axis]
    xd,n=planes[axis]
    return cq.Workplane(cq.Plane(origin,xd,n)).polyline(poly).close().extrude((hi-lo)*(-1 if axis=='y' else 1)).val()
def make(part):
    s=None
    for op,axis,lo,hi,poly in part['ops']:
        tool=solid(axis,lo,hi,poly)
        s=tool if s is None else (s.fuse(tool) if op=='add' else s.cut(tool))
    return s.clean()
if __name__=='__main__':
    models=[]
    print('Building',flush=True)
    for part in build(p):
        s=make(part); name=part['name']; bb=s.BoundingBox()
        assert s.isValid() and len(s.Solids())==1 and s.Volume()>0,(name,len(s.Solids()),s.isValid())
        print(name,round(s.Volume(),2),flush=True)
        models.append((part,s))
    assembly=cq.Assembly(name='PrintDeck_CAD_V1_1_2')
    physical=cq.Assembly(name='PrintDeck_mechanical')
    for part,s in models:
        name=part['name']; col=cq.Color(*part['color'])
        assembly.add(s,name=name,color=col)
        if not part['reference']:
            physical.add(s,name=name,color=col)
            cq.exporters.export(s,str(root/'STEP'/f'{name}.step'))
            cq.exporters.export(s,str(root/'STL'/f'{name}.stl'),tolerance=.08,angularTolerance=.10)
    assembly.save(str(root/'STEP/PrintDeck_complete_assembly.step'))
    physical.save(str(root/'STEP/PrintDeck_mechanical_assembly.step'))
    overlaps=[]
    for (pa,a),(pb,b) in itertools.combinations(models,2):
        aa,bb=a.BoundingBox(),b.BoundingBox()
        if any(getattr(aa,k+'max')<=getattr(bb,k+'min')+1e-6 or getattr(bb,k+'max')<=getattr(aa,k+'min')+1e-6 for k in ['x','y','z']):continue
        v=a.intersect(b).Volume()
        if v>.02:overlaps.append((pa['name'],pb['name'],round(v,3)))
    report={'parameters_mm_deg':p,'parts':[{'name':a['name'],'reference':a['reference'],'volume_mm3':round(s.Volume(),3),'valid':s.isValid(),'solids':len(s.Solids())} for a,s in models],'overlaps_mm3':overlaps}
    (root/'validation.json').write_text(json.dumps(report,indent=2))
    print('OVERLAPS',overlaps,flush=True)
