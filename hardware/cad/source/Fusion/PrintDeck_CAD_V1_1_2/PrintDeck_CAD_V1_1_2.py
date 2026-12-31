"""Fusion 360 script. Run from Utilities > Scripts and Add-Ins, not system Python.
The geometry is generated as editable sketch/extrude features. Change user
parameters then explicitly Run again in this generated document to rebuild.
"""
import os, math, traceback, importlib.util
import adsk.core
import adsk.fusion
from adsk.core import ValueInput, Point3D
GROUP='PrintDeck_CAD_V1_1_2'
ASSEMBLY='PrintDeck Retro Industrial V1.1.2'
_here=os.path.dirname(os.path.abspath(__file__))
_spec=importlib.util.spec_from_file_location('printdeck_v1_geometry',os.path.join(_here,'geometry.py'))
geo=importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(geo)

def pt(v):
    return Point3D.create(*(a/10 for a in v))

def xyz(axis,u,v,w):
    if axis=='z': return (u,v,w)
    if axis=='y': return (u,w,v)
    return (w,u,v)

def setup_parameters(design):
    result={}
    for name,(default,unit,note) in geo.PARAMS.items():
        prm=design.userParameters.itemByName(name)
        if not prm:
            expression=str(default)+(' '+unit if unit else '')
            prm=design.userParameters.add(name,ValueInput.createByString(expression),unit,note)
        result[name]=prm.value*(10 if unit=='mm' else 180/math.pi if unit=='deg' else 1)
    return result

def make_sketch(comp,axis,lo,poly,index):
    base={'z':comp.xYConstructionPlane,'y':comp.xZConstructionPlane,'x':comp.yZConstructionPlane}[axis]
    if abs(lo)<1e-9:
        plane=base
    else:
        inp=comp.constructionPlanes.createInput()
        normal=base.geometry.normal
        sign=1 if getattr(normal,axis)>0 else -1
        inp.setByOffset(base,ValueInput.createByReal(lo/10*sign))
        plane=comp.constructionPlanes.add(inp)
        plane.name='Offset %02d'%index
        plane.isLightBulbOn=False
    sketch=comp.sketches.add(plane)
    sketch.name='Contour %02d'%index
    sketch.isComputeDeferred=True
    try:
        points=[sketch.modelToSketchSpace(pt(xyz(axis,u,v,lo))) for u,v in poly]
        # Validate plane coordinate assumption, rather than silently projecting wrong offsets.
        if max(abs(q.z) for q in points)>1e-5:
            raise RuntimeError('Sketch offset plane mismatch: '+axis+' '+str(lo))
        lines=sketch.sketchCurves.sketchLines
        first=prev=lines.addByTwoPoints(points[0],points[1])
        for q in points[2:]:
            prev=lines.addByTwoPoints(prev.endSketchPoint,q)
        lines.addByTwoPoints(prev.endSketchPoint,first.startSketchPoint)
    finally:
        sketch.isComputeDeferred=False
    if sketch.profiles.count!=1:
        raise RuntimeError('Expected one closed profile, got %d'%sketch.profiles.count)
    # Get true sketch normal from mapped local axes.
    origin=sketch.sketchToModelSpace(Point3D.create(0,0,0))
    vx=origin.vectorTo(sketch.sketchToModelSpace(Point3D.create(1,0,0)))
    vy=origin.vectorTo(sketch.sketchToModelSpace(Point3D.create(0,1,0)))
    normal=vx.crossProduct(vy)
    return sketch,{'x':normal.x,'y':normal.y,'z':normal.z}[axis]>0

def make_component(parent,part):
    occ=parent.occurrences.addNewComponent(adsk.core.Matrix3D.create())
    comp=occ.component
    comp.name=part['name']
    comp.attributes.add(GROUP,'reference','true' if part['reference'] else 'false')
    comp.attributes.add(GROUP,'rgb',','.join(str(x) for x in part['color']))
    ext=comp.features.extrudeFeatures
    for i,(kind,axis,lo,hi,poly) in enumerate(part['ops']):
        sketch,positive=make_sketch(comp,axis,lo,poly,i)
        operation=(adsk.fusion.FeatureOperations.NewBodyFeatureOperation if i==0 else
                   adsk.fusion.FeatureOperations.JoinFeatureOperation if kind=='add' else
                   adsk.fusion.FeatureOperations.CutFeatureOperation)
        inp=ext.createInput(sketch.profiles.item(0),operation)
        distance=adsk.fusion.DistanceExtentDefinition.create(ValueInput.createByReal((hi-lo)/10))
        direction=(adsk.fusion.ExtentDirections.PositiveExtentDirection if positive else
                   adsk.fusion.ExtentDirections.NegativeExtentDirection)
        inp.setOneSideExtent(distance,direction)
        if kind=='cut':
            inp.participantBodies=[body for body in comp.bRepBodies]
        feature=ext.add(inp)
        feature.name=('%02d '%i)+('Cut' if kind=='cut' else 'Solid')
        sketch.isLightBulbOn=False
    if comp.bRepBodies.count!=1:
        raise RuntimeError(part['name']+' expected 1 solid body; got '+str(comp.bRepBodies.count))
    comp.bRepBodies.item(0).name=part['name']
    return occ

def run(context):
    app=adsk.core.Application.get()
    ui=app.userInterface
    design=None
    new_occ=None
    try:
        design=adsk.fusion.Design.cast(app.activeProduct)
        if not design or not design.rootComponent.attributes.itemByName(GROUP,'generated'):
            app.documents.add(adsk.core.DocumentTypes.FusionDesignDocumentType)
            design=adsk.fusion.Design.cast(app.activeProduct)
            design.designType=adsk.fusion.DesignTypes.ParametricDesignType
            design.rootComponent.attributes.add(GROUP,'generated','true')
        root=design.rootComponent
        p=setup_parameters(design)
        parts=geo.build(p) # reject impossible configurations before changing geometry
        old=[o for o in root.occurrences if o.component.attributes.itemByName(GROUP,'assembly')]
        if old:
            answer=ui.messageBox('Rebuild generated assembly from current user parameters? Manual edits INSIDE generated components will be removed. Save a version first. Other root components are kept.', 'PrintDeck CAD', adsk.core.MessageBoxButtonTypes.YesNoButtonType)
            if answer!=adsk.core.DialogResults.DialogYes: return
        new_occ=root.occurrences.addNewComponent(adsk.core.Matrix3D.create())
        new_occ.component.name=ASSEMBLY+' (building)'
        new_occ.component.attributes.add(GROUP,'assembly','true')
        progress=ui.createProgressDialog()
        progress.isCancelButtonShown=True
        progress.show('PrintDeck CAD V1.1.2','Creating component %v of %m',0,len(parts),1)
        try:
            for i,part in enumerate(parts):
                if progress.wasCancelled: raise RuntimeError('Cancelled')
                make_component(new_occ.component,part)
                progress.progressValue=i+1
                adsk.doEvents()
        finally:
            progress.hide()
        # Old assembly is retained until a new assembly is successfully created.
        for o in old:
            if not o.deleteMe():
                raise RuntimeError('Could not remove old generated assembly. Save your work and inspect the previous component.')
        new_occ.component.name=ASSEMBLY
        new_occ=None
        app.activeViewport.fit()
        ui.messageBox('Generated '+str(len(parts))+' components. REF_ parts are electronics envelopes; do not print them.\nSave the document as a Fusion design. Modify > Change Parameters, then Run again to rebuild.\nV1.1.2 prototype: verify measurements and fit before printing.')
    except:
        if new_occ and new_occ.isValid:
            try: new_occ.deleteMe()
            except: pass
        ui.messageBox('PrintDeck build failed:\n'+traceback.format_exc())
