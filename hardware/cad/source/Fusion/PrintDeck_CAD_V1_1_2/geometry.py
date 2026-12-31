"""Shared mechanical geometry, millimetres. X toward physical left, Y up, Z toward rear.
Each operation extrudes a planar contour from lo to hi on the given axis.
Reference electronics are envelopes only; not printable parts.
"""
import math
# name: default, unit, provenance / description
PARAMS = {
 'body_width': (136,'mm','Proposed enclosure width'),
 'body_height': (72,'mm','Proposed enclosure height'),
 'body_depth': (48,'mm','Proposed enclosure depth'),
 'wall': (2.4,'mm','Proposed FDM wall'),
 'corner_radius': (5,'mm','Proposed exterior radius'),
 'panel_thickness': (2.4,'mm','Proposed face panel thickness'),
 'clearance': (0.20,'mm','User confirmed nominal per-side fit allowance'),
 'tft_pcb_w': (58.3,'mm','MEASURED by user'),
 'tft_pcb_h': (37.6,'mm','MEASURED by user'),
 'tft_glass_w': (48.8,'mm','MEASURED by user'),
 'tft_glass_h': (35.4,'mm','MEASURED by user'),
 'tft_glass_rise': (2,'mm','MEASURED above PCB'),
 'tft_total_h': (6,'mm','MEASURED total thickness'),
 'tft_hole_pitch_x': (53.5,'mm','MEASURED center distance'),
 'tft_hole_pitch_y': (31.2,'mm','MEASURED center distance'),
 'tft_hole_d': (3,'mm','MEASURED hole diameter'),
 'tft_pilot_d': (2.1,'mm','Proposed M2.5 pilot; test with screw'),
 'tft_pcb_thickness': (1.6,'mm','ASSUMED bare PCB'),
 'tft_active_w': (40.64,'mm','Nominal 2 inch 4:3 diagonal, not measured'),
 'tft_active_h': (30.48,'mm','Nominal 2 inch 4:3 diagonal, not measured'),
 'encoder_w': (26.5,'mm','MEASURED by user'),
 'encoder_d': (19.3,'mm','MEASURED by user'),
 'encoder_total_h': (30,'mm','MEASURED total by user'),
 'encoder_shaft_d': (6,'mm','MEASURED D shaft diameter'),
 'encoder_shaft_len': (13.5,'mm','Reference image dimension'),
 'encoder_thread_d': (6.8,'mm','Reference image dimension'),
 'encoder_body_w': (12,'mm','MEASURED encoder body square'),
 'encoder_hole_d': (3,'mm','MEASURED hole diameter'),
 'encoder_hole_pitch': (17,'mm','MEASURED center distance parallel to PCB long side'),
 'encoder_hole_offset': (6.2,'mm','ASSUMED rearward row offset from PCB center; measure'),
 'encoder_header_overhang': (4.5,'mm','31 mm overall minus 26.5 mm PCB'),
 'encoder_d_flat': (4.5,'mm','ASSUMED across flat to opposite shaft edge; measure'),
 'encoder_socket_clearance': (.18,'mm','Proposed radial clearance; test print'),
 'encoder_press_travel': (.5,'mm','ASSUMED encoder push travel'),
 'encoder_mount_pitch': (18,'mm','Rear-facing P14 screw center pitch'),
 'encoder_mount_wall': (3,'mm','Rear mounting plate thickness'),
 'encoder_mount_boss_length': (6,'mm','Boss axial length; M3 self-tapping recommended'),
 'encoder_mount_head_d': (5.5,'mm','Reference low-profile screw head diameter'),
 'encoder_mount_head_h': (2,'mm','Reference low-profile screw head height; max 2.5'),
 'encoder_shaft_top_gap': (1.5,'mm','Proposed shaft clearance from knob top'),
 'knob_d': (26,'mm','Proposed'),
 'knob_exposure': (5,'mm','Proposed height above shell'),
 'sht_w': (10.5,'mm','MEASURED by user'),
 'sht_h': (15,'mm','MEASURED by user'),
 'esp_w': (18,'mm','Waveshare PCB width'),
 'esp_h': (23.5,'mm','Waveshare PCB length'),
 'esp_header_drop': (6,'mm','ASSUMED header drop below PCB; measure'),
 'esp_pcb_t': (1.6,'mm','ASSUMED PCB thickness'),
 'esp_usb_center_up': (3.25,'mm','ASSUMED connector center above PCB lower face'),
 'esp_usb_offset': (0,'mm','ASSUMED centered USB-C; measure'),
 'switch_w': (6,'mm','MEASURED / selected switch footprint'),
 'switch_h': (6,'mm','MEASURED / selected switch footprint'),
 'switch_total_h': (5,'mm','MEASURED / user confirmed total from bottom to released plunger'),
 'switch_body_h': (3.5,'mm','ASSUMED switch housing height'),
 'switch_gap': (.15,'mm','Proposed released cap-to-plunger gap'),
 'led_count': (18,'','Proposed integer count'),
 'led_per_m': (144,'','User strip density'),
 'led_width': (12,'mm','MEASURED by user'),
 'led_strip_thickness': (0.8,'mm','ASSUMED flexible PCB envelope'),
 'grille_angle': (45,'deg','Proposed diagonal angle'),
 'grille_width': (2.5,'mm','Proposed perpendicular slot width'),
 'grille_pitch': (5,'mm','Proposed perpendicular slot pitch'),
 'button_w': (22,'mm','Proposed cap'),
 'button_h': (8,'mm','Proposed cap'),
 'button_travel': (.6,'mm','Proposed cap travel; verify switch travel'),
 'diffuser_h': (3,'mm','Proposed visible light guide height'),
 'screw_clearance_d': (3.2,'mm','Proposed M3 clearance'),
 'pilot_d': (2.5,'mm','ASSUMED pilot; verify fastener or insert'),
}
DEFAULTS={k:x[0] for k,x in PARAMS.items()}
def rect(x0,y0,x1,y1):
    return [(x0,y0),(x1,y0),(x1,y1),(x0,y1)]
def rounded(x0,y0,x1,y1,r):
    r=min(r,(x1-x0)/2,(y1-y0)/2)
    if r<=0:return rect(x0,y0,x1,y1)
    pts=[]
    for cx,cy,a in [(x1-r,y0+r,-90),(x1-r,y1-r,0),(x0+r,y1-r,90),(x0+r,y0+r,180)]:
        pts += [(cx+r*math.cos(math.radians(a+i*90/12)),cy+r*math.sin(math.radians(a+i*90/12))) for i in range(13)]
    return pts
def circle(x,y,r,n=64):
    return [(x+r*math.cos(2*math.pi*i/n),y+r*math.sin(2*math.pi*i/n)) for i in range(n)]
def clip(poly, n, b):
    out=[]
    for a,c in zip(poly,poly[1:]+poly[:1]):
        da=a[0]*n[0]+a[1]*n[1]-b; dc=c[0]*n[0]+c[1]*n[1]-b
        if da<=1e-8: out.append(a)
        if (da < -1e-8 and dc > 1e-8) or (da > 1e-8 and dc < -1e-8):
            t=da/(da-dc);out.append((a[0]+t*(c[0]-a[0]),a[1]+t*(c[1]-a[1])))
    return out
def band(poly,normal,b,w):
    return clip(clip(poly,normal,b+w/2),(-normal[0],-normal[1]),-b+w/2)
def area(poly):
    return abs(sum(a[0]*b[1]-a[1]*b[0] for a,b in zip(poly,poly[1:]+poly[:1])))/2
def build(p):
    W,H,D,T,R,C,P=[p[k] for k in ('body_width','body_height','body_depth','wall','corner_radius','clearance','panel_thickness')]
    L=W/2-1.6; right=L+0.8; x1=W-T-C; y0=7.4; y1=H-T-C
    cx=(right+x1)/2; cy=H-30.5; kz=D/2
    gw,gh=p['tft_glass_w'],p['tft_glass_h']; bw,bh=p['tft_pcb_w'],p['tft_pcb_h']
    ledlen=1000*p['led_count']/p['led_per_m']; lx=(W-ledlen)/2
    if abs(round(p['led_count'])-p['led_count'])>1e-8: raise ValueError('led_count must be integer')
    if min(W,H,D,T,P,C)<=0 or W<125 or H<69 or D<40 or R<T or lx<T+1 or bw+2*C>x1-right or cy+bh/2>y1-2 or cy-bh/2<20: raise ValueError('Dimensions conflict with V1.1.2 layout; check enclosure, LED and TFT clearances.')
    # coordinates in pre-reflection drafting convention
    by=15.1
    py0=y0+C
    front_centers=[(right+3.6,py0+3.6),(x1-3.6,py0+3.6),(right+3.6,y1-3.6),(x1-3.6,y1-3.6)]
    tft_centers=[(cx+sx*p['tft_hole_pitch_x']/2,cy+sy*p['tft_hole_pitch_y']/2) for sx in (-1,1) for sy in (-1,1)]
    pcb_z=.5+p['tft_glass_rise']; pcb_back=pcb_z+p['tft_pcb_thickness']
    shaft_top=H+p['knob_exposure']-p['encoder_shaft_top_gap']
    ey=shaft_top-p['encoder_total_h']
    shaft_bottom=shaft_top-p['encoder_shaft_len']
    enc_centers=[(cx+sx*p['encoder_hole_pitch']/2,kz+p['encoder_hole_offset']) for sx in (-1,1)]
    # Rear-facing screw axes: a straight tool path from open rear.
    enc_plate_back=D-T-3.1
    enc_plate_front=enc_plate_back-p['encoder_mount_wall']
    enc_mount_y=H-T-8
    enc_mount_centers=[(cx+sgn*p['encoder_mount_pitch']/2,enc_mount_y) for sgn in (-1,1)]
    if enc_plate_back+p['encoder_mount_head_h']>D-T-.3:
        raise ValueError('P14 screw head exceeds rear cover clearance')
    esp_x=24; esp_y=24; esp_z=D-T-p['esp_h']
    esp_usb_y=esp_y+p['esp_usb_center_up']; esp_usb_x=esp_x+p['esp_usb_offset']
    cap_stem_end=P+p['button_travel']+3.5
    switch_front=cap_stem_end+p['switch_gap']
    switch_rear=switch_front+p['switch_total_h']
    sht_x=10; sht_y=H-25; sht_z=P+6
    if pcb_back>P+5 or p['tft_total_h']<p['tft_glass_rise']+p['tft_pcb_thickness'] or p['encoder_press_travel']>=.75 or p['encoder_d_flat']<=p['encoder_shaft_d']/2 or p['encoder_d_flat']>=p['encoder_shaft_d']:
        raise ValueError('Check PCB/encoder dimensions and knob clearance')
    parts=[]
    def part(name,color,ref=False):
        a={'name':name,'color':color,'reference':ref,'ops':[]};parts.append(a);return a['ops']
    def op(a,kind,axis,lo,hi,poly):
        if len(poly)>=3 and area(poly)>0.01 and hi>lo:a.append((kind,axis,lo,hi,poly))
    def add(a,axis,lo,hi,poly):op(a,'add',axis,lo,hi,poly)
    def cut(a,axis,lo,hi,poly):op(a,'cut',axis,lo,hi,poly)
    cream=(0.91,0.85,0.74); black=(0.12,0.13,0.15); orange=(1,.32,.035); milky=(1,.90,.67); metal=(.58,.60,.63); green=(.08,.36,.22)
    # main shell, open front & rear, integrated front lower bridge and rim ledge
    a=part('P01_Main_shell',cream)
    outer=rounded(0,0,W,H,R); inner=rounded(T,T,W-T,H-T,R-T)
    add(a,'z',0,D-T,outer);cut(a,'z',-1,D+1,inner)
    add(a,'z',0,P,rounded(T-.15,T-.15,W-T+.15,y0+.1,.8))
    # Narrow light slot; front band enough solid above and below
    cut(a,'z',-.1,P+.1,rounded(lx-C,3.15,lx+ledlen+C,3.15+p['diffuser_h']+2*C,1.2))
    # ledges along panel edges; four ledge rails independent but fused to shell
    add(a,'z',P,P+1.8,rect(T-.15,y0,W-T+.15,y0+1.0))
    add(a,'z',P,P+1.8,rect(T-.15,H-T-1.2,W-T+.15,H-T+.15))
    add(a,'z',P,P+1.8,rect(T-.15,y0,T+1.4,H-T))
    add(a,'z',P,P+1.8,rect(W-T-1.4,y0,W-T+.15,H-T))
    # central front divider connected to rails
    add(a,'z',P,P+1.8,rect(L-.25,y0,L+.75,H-T))
    # recessed encoder hole through top (axis Y, 2D x,z)
    kr=p['knob_d']/2+2.1
    cut(a,'y',H-T-.2,H+.5,circle(cx,kz,kr))
    # rear corner screw bosses; connect to edge walls
    rear_centers=[(5.2,5.2),(W-5.2,5.2),(5.2,H-5.2),(W-5.2,H-5.2)]
    for x,y in rear_centers:
        add(a,'z',D-11,D-T,circle(x,y,4.1))
        cut(a,'z',D-10.5,D-T+.1,circle(x,y,p['pilot_d']/2))
    # Stand screw receiver bosses, supported by the side and bottom shell.
    for lo,hi,clo,chi in [(T-.2,7,-.1,6.5),(W-7,W-T+.2,W-6.5,W+.1)]:
        add(a,'x',lo,hi,circle(4,30,3.5))
        cut(a,'x',clo,chi,circle(4,30,p['pilot_d']/2))
    # Face/bezel screw anchors. Central posts join the central divider; outer posts join sidewall.
    for x,y in front_centers:
        if x<cx:
            add(a,'z',P+1.8,P+9.1,rect(L-.25,y-2.55,L+.75,y+2.55))
            add(a,'z',P+5,P+9.1,rect(L-.25,y-2.55,x+2.65,y+2.55))
        else:
            add(a,'z',P+5,P+9.1,rect(x-2.65,y-2.55,W-T+.15,y+2.55))
        cut(a,'z',P+4.9,P+8.5,circle(x,y,p['pilot_d']/2))
    # Rear-facing mounting bosses attached to roof by solid webs.
    # Screw starts at rear of P14, passes through the plate and enters the boss toward front.
    for x,y in enc_mount_centers:
        # Web begins clear of the round knob well and joins roof inner face.
        add(a,'y',y+1.5,H-T+.15,rect(x-2.2,enc_plate_front-2,x+2.2,enc_plate_front))
        add(a,'z',enc_plate_front-p['encoder_mount_boss_length'],enc_plate_front,circle(x,y,3.7))
        cut(a,'z',enc_plate_front-p['encoder_mount_boss_length']+.4,enc_plate_front+.1,circle(x,y,p['pilot_d']/2))
    # front panels use rear adhesive or clips later; bezel screws placeholder holes
    a=part('P02_Left_grille',cream)
    px0=T+C; px1=L; py0=y0+C; py1=y1
    add(a,'z',0,P,rounded(px0,py0,px1,py1,2.3))
    n=(-math.sin(math.radians(p['grille_angle'])),math.cos(math.radians(p['grille_angle'])))
    for z0,z1 in [(py0+2,py0+15),(py0+31,py1-2)]:
        poly=rounded(px0+2,z0,px1-2,z1,1.1)
        for j in range(-30,31):
            q=band(poly,n,j*p['grille_pitch'],p['grille_width'])
            cut(a,'z',-.1,P+.1,q)
    # three raised 45 degree inlays on solid branding band (separate bodies)
    for i in range(3):
        a=part('P04_Orange_accent_%d'%(i+1),orange)
        x=px1-20+i*4.7; y=py0+23
        add(a,'z',-.65,0,[(x-4,y-5),(x-1.3,y-5),(x+7.3,y+5),(x+4.6,y+5)])
    a=part('P03_Grille_backing',black)
    add(a,'z',P+2.05,P+3.65,rounded(px0+1.6,py0+1.7,px1-1.6,py1-1.7,1.4))
    # horizontal openings behind grille allow air path, keep the visual dark
    for y in [py0+6,py1-7]:
        cut(a,'z',P+1.9,P+3.9,rounded(px0+5,y,px1-5,y+2,0.6))
    # SHT41 slide-in cradle, supports PCB edges without relying on unknown hole position.
    # clearance for PCB inserted from above; sensor faces grille.
    for edge in (sht_x,sht_x+p['sht_w']):
        lo=edge-1.3 if edge==sht_x else edge+C
        hi=edge-C if edge==sht_x else edge+1.3
        add(a,'z',P+3.65,sht_z+2.8,rect(lo,sht_y,hi,sht_y+p['sht_h']-1.5))
        liplo=edge-1.3 if edge==sht_x else edge-.55
        liphi=edge+.55 if edge==sht_x else edge+1.3
        add(a,'z',sht_z+1.8,sht_z+2.8,rect(liplo,sht_y,liphi,sht_y+p['sht_h']-1.5))
    add(a,'z',P+3.65,sht_z,rect(sht_x-1.3,sht_y-1.1,sht_x+p['sht_w']+1.3,sht_y+.7))
    a=part('P05_TFT_bezel',black)
    add(a,'z',0,P,rounded(right,py0,x1,y1,2.7))
    cut(a,'z',-.1,P+.1,rounded(cx-gw/2-C,cy-gh/2-C,cx+gw/2+C,cy+gh/2+C,.8))
    button_centers=[cx-14,cx+14]; by=15.1
    for x in button_centers:
        cut(a,'z',-.1,P+.1,rounded(x-p['button_w']/2-C,by-p['button_h']/2-C,x+p['button_w']/2+C,by+p['button_h']/2+C,1.5))
    front_centers=[(right+3.6,py0+3.6),(x1-3.6,py0+3.6),(right+3.6,y1-3.6),(x1-3.6,y1-3.6)]
    for x,y in front_centers:cut(a,'z',-.1,P+.1,circle(x,y,p['screw_clearance_d']/2))
    # front bezel mounting rails, removable placeholder M3 screw bosses
    a=part('P11_TFT_carrier',black)
    # two side rails remain outside footprint of PCB; cross members above/below board
    ix0=cx-bw/2-C; ix1=cx+bw/2+C; iy0=cy-bh/2-C; iy1=cy+bh/2+C
    add(a,'z',P+1.8,P+5.0,rect(right+.3,py0+.8,x1-.3,y1-.8))
    cut(a,'z',P+1.7,P+5.1,rect(ix0,iy0,ix1,iy1))
    for x in button_centers:cut(a,'z',P+1.7,P+5.1,rect(x-p['button_w']/2-1,by-p['button_h']/2-1,x+p['button_w']/2+1,by+p['button_h']/2+1))
    # TFT PCB contacts four rear standoffs; tabs bridge to carrier sides.
    for x,y in tft_centers:
        edge=ix0-.3 if x<cx else ix1+.3
        add(a,'z',pcb_back,P+5,rect(min(x,edge),y-2.0,max(x,edge),y+2.0))
        add(a,'z',pcb_back,P+5,circle(x,y,2.55))
        cut(a,'z',pcb_back-.1,P+5.1,circle(x,y,p['tft_pilot_d']/2))
    for x,y in front_centers:cut(a,'z',P+1.7,P+5.1,circle(x,y,p['screw_clearance_d']/2))
    # Two switch pockets behind the moving caps. Open sides for solder leads.
    # Outer frames start on solid material around the button windows; rear walls support switches.
    for x in button_centers:
        q=p['switch_w']/2+C
        h=p['switch_h']/2+C
        # bridge from solid carrier strip below button cut, no overlap with cap
        add(a,'z',P+5,switch_rear+1.6,rect(x-q-1.1,by-6.1,x+q+1.1,by-5.15))
        add(a,'z',switch_front+1.5,switch_rear+1.6,rect(x-q-1.1,by-6.1,x+q+1.1,by+h+1.1))
        cut(a,'z',switch_front+1.4,switch_rear,rect(x-q,by-h,x+q,by+h))
        # open side lead relief slots; bottom rail retained
        for dx in (-1,1):
            cut(a,'z',switch_front+1.4,switch_rear+.1,rect(x+dx*q-1.4,by-1.4,x+dx*q+1.4,by+1.4))
    # cap + rear retaining flange; switch actuator
    for index,x in enumerate(button_centers):
        a=part('P07_Pause_cap' if index==0 else 'P08_Stop_cap',cream if index==0 else orange)
        w,h=p['button_w'],p['button_h']
        add(a,'z',-1.6,P+p['button_travel'],rounded(x-w/2,by-h/2,x+w/2,by+h/2,1.6))
        # flange sized small enough to move within carrier opening
        add(a,'z',P+p['button_travel'],P+p['button_travel']+.8,rounded(x-w/2-.65,by-h/2-.65,x+w/2+.65,by+h/2+.65,1.4))
        add(a,'z',P+p['button_travel']+.8,P+p['button_travel']+3.5,rect(x-2,by-2,x+2,by+2))
        for j,dx in enumerate([-1.9,0.7] if index==0 else [-1.7]):
            a=part('P07a_Pause_symbol_%d'%(j+1) if index==0 else 'P08a_Stop_symbol',black if index==0 else cream)
            add(a,'z',-1.9,-1.6,rect(x+dx,by-1.8,x+dx+(1.2 if index==0 else 3.4),by+1.8))
    # knob well with collar, through hole for encoder thread
    a=part('P06a_Encoder_well',black)
    add(a,'y',H-5,H,circle(cx,kz,kr-C))
    cut(a,'y',H-3.65,H+.1,circle(cx,kz,p['knob_d']/2+.55))
    cut(a,'y',H-5.1,H+.1,circle(cx,kz,p['encoder_thread_d']/2+C))
    a=part('P06_Knob',orange)
    bottom=H-2.6; top=H+p['knob_exposure']; rad=p['knob_d']/2
    knurl=[(cx+(rad if i%4 in (0,3) else rad-.45)*math.cos(i*2*math.pi/128),kz+(rad if i%4 in (0,3) else rad-.45)*math.sin(i*2*math.pi/128)) for i in range(128)]
    add(a,'y',bottom,top,knurl)
    # D shaft socket; top clearance prevents bottoming out during push.
    dflat=cx+p['encoder_d_flat']-p['encoder_shaft_d']/2
    socket=clip(circle(cx,kz,p['encoder_shaft_d']/2+p['encoder_socket_clearance']),(1,0),dflat+p['encoder_socket_clearance'])
    cut(a,'y',bottom-.1,shaft_top+.35,socket)
    # EC11 bracket: L-shaped carrier, PCB holes vertical and shell holes horizontal.
    a=part('P14_Encoder_bracket',black)
    row_z=kz+p['encoder_hole_offset']
    half=max(12.8,p['encoder_mount_pitch']/2+3.8)
    add(a,'y',ey-3,ey,rect(cx-half,row_z-2.8,cx+half,enc_plate_back))
    add(a,'z',enc_plate_front,enc_plate_back,rect(cx-half,ey-3,cx+half,enc_mount_y+3.8))
    for x,z in enc_centers:
        cut(a,'y',ey-3.1,ey+.1,circle(x,z,p['tft_pilot_d']/2))
    for x,y in enc_mount_centers:
        cut(a,'z',enc_plate_front-.1,enc_plate_back+.1,circle(x,y,p['screw_clearance_d']/2))
    # Simplified reference M3 x 8 low-profile screw: core only, no thread.
    # Not an STL or fabrication component; checked for nominal interference.
    for i,(x,y) in enumerate(enc_mount_centers):
        a=part('REF_P14_mount_screw_%d'%(i+1),metal,True)
        add(a,'z',enc_plate_back-8,enc_plate_back,circle(x,y,1.15))
        add(a,'z',enc_plate_back,enc_plate_back+p['encoder_mount_head_h'],circle(x,y,p['encoder_mount_head_d']/2))

    # horizontal WS2812B, facing upward into light guide; open wire space at ends
    a=part('P09_LED_diffuser',milky)
    add(a,'z',.25, P+1,rounded(lx,3.15+C,lx+ledlen,3.15+C+p['diffuser_h'],1))
    add(a,'z',P+1,5+p['led_width'],rect(lx,max(3.15+C,T+.65+p['led_strip_thickness']+.1),lx+ledlen,3.15+C+p['diffuser_h']))
    a=part('P09a_LED_tray',black)
    add(a,'y',T,T+.65,rect(lx-.5,4.5,lx+ledlen+.5,5.5+p['led_width']))
    # back panel; screw holes, USB port provisional and cooling vents
    a=part('P10_Rear_cover',cream)
    add(a,'z',D-T,D,outer)
    for x,y in rear_centers:cut(a,'z',D-T-.1,D+.1,circle(x,y,p['screw_clearance_d']/2))
    cut(a,'z',D-T-.1,D+.1,rounded(esp_usb_x-6.2,esp_usb_y-3.1,esp_usb_x+6.2,esp_usb_y+3.1,1.3))
    for x in range(10,57,6):cut(a,'z',D-T-.1,D+.1,rounded(x,H-23,x+2.5,H-9,1))
    # Four back-cover posts support removable electronics tray.
    for x,y in [(13,15),(L-9,15),(13,H-12),(L-9,H-12)]:
        add(a,'z',D-10,D-T,circle(x,y,3.3))
        cut(a,'z',D-10-.1,D-T-1,circle(x,y,p['pilot_d']/2))
    # modular electronics tray; provisional tape/standoff mounting
    a=part('P12_Electronics_tray',black)
    add(a,'z',D-12,D-10,rounded(9,11,L-5,H-8,2))
    for x,y in [(13,15),(L-9,15),(13,H-12),(L-9,H-12)]:
        cut(a,'z',D-12.1,D-9.9,circle(x,y,1.6))
    # ESP board sits perpendicular to rear cover with USB facing rear.
    # Cut tray passage for board, header, and wiring. Keep mounting posts untouched.
    ew=p['esp_w']/2
    cut(a,'z',D-12.1,D-9.9,rect(esp_x-ew-1,esp_y-p['esp_header_drop']-.1,esp_x+ew+1,esp_y+5.5))
    # two thin side guide rails, attached to tray edges; pin headers remain open underneath.
    for side in (-1,1):
        edge=esp_x+side*(ew+C)
        lo,hi=(edge-1.8,edge) if side<0 else (edge,edge+1.8)
        add(a,'y',esp_y-1.0,esp_y+2.6,rect(lo,esp_z-.4,hi,D-T-.3))
        # small lip above board edge to limit lift, but allow sliding from front.
        lo2,hi2=(lo,esp_x-ew+.6) if side<0 else (esp_x+ew-.6,hi)
        add(a,'y',esp_y+p['esp_pcb_t']+C,esp_y+2.6,rect(lo2,esp_z-.4,hi2,D-T-.3))
    # center rail under PCB; notch for center pins can be enlarged after measuring.
    add(a,'y',esp_y-p['esp_header_drop']-1.5,esp_y-p['esp_header_drop'],rect(esp_x-ew-2,esp_z-.4,esp_x+ew+2,D-T-.3))
    # link center rail to side guides at front end, outside board envelope
    add(a,'y',esp_y-p['esp_header_drop']-1.5,esp_y,rect(esp_x-ew-2,esp_z-1.8,esp_x+ew+2,esp_z-.4))
    add(a,'y',esp_y-1.6,esp_y,rect(esp_x-3,esp_z-.4,esp_x+3,D-T-.3))
    # Clearance around rear-cover mounting posts, above tray mating plane.
    cut(a,'z',D-10,D-T+.1,circle(13,15,3.6))
    # stand: open U planar base, side brackets outside shell
    a=part('P13_U_stand',metal)
    add(a,'y',-15,-10,rounded(-5,-5,W+5,34,4))
    cut(a,'y',-15.1,-9.9,rounded(1,1,W-1,35,3))
    for x0,x2 in [(-5,0),(W,W+5)]:
        add(a,'x',x0,x2,rounded(-13,26,8,34,2)) # 2D y,z
        cut(a,'x',x0-.1,x2+.1,circle(4,30,1.65))
    # electronic envelope components (excluded from print)
    a=part('REF_TFT_glass',black,True)
    add(a,'z',.5,.5+p['tft_glass_rise'],rect(cx-gw/2,cy-gh/2,cx+gw/2,cy+gh/2))
    a=part('REF_TFT_active_area',(.025,.03,.04),True)
    add(a,'z',.45,.5,rect(cx-p['tft_active_w']/2,cy-p['tft_active_h']/2,cx+p['tft_active_w']/2,cy+p['tft_active_h']/2))
    a=part('REF_TFT_PCB',green,True)
    z=.5+p['tft_glass_rise']
    add(a,'z',z,z+p['tft_pcb_thickness'],rect(cx-bw/2,cy-bh/2,cx+bw/2,cy+bh/2))
    for x,y in tft_centers:cut(a,'z',z-.1,z+p['tft_pcb_thickness']+.1,circle(x,y,p['tft_hole_d']/2))
    a=part('REF_TFT_rear_components',green,True)
    add(a,'z',pcb_back,.5+p['tft_total_h'],rect(cx-bw/2+6,cy-bh/2+5,cx+bw/2-6,cy+bh/2-5))
    a=part('REF_EC11_PCB',green,True)
    add(a,'y',ey,ey+1.6,rect(cx-p['encoder_w']/2,kz-p['encoder_d']/2,cx+p['encoder_w']/2,kz+p['encoder_d']/2))
    for x,z in enc_centers:cut(a,'y',ey-.1,ey+1.7,circle(x,z,p['encoder_hole_d']/2))
    a=part('REF_EC11_header',black,True)
    add(a,'y',ey+1.6,ey+5.0,rect(cx+p['encoder_w']/2-2,kz-7,cx+p['encoder_w']/2+p['encoder_header_overhang'],kz+7))
    a=part('REF_EC11_body_and_shaft',metal,True)
    r=p['encoder_body_w']/2
    add(a,'y',ey+1.6,shaft_bottom-5.5,rect(cx-r,kz-r,cx+r,kz+r))
    add(a,'y',shaft_bottom-5.5,shaft_bottom,circle(cx,kz,p['encoder_thread_d']/2))
    add(a,'y',shaft_bottom,shaft_top,clip(circle(cx,kz,p['encoder_shaft_d']/2),(1,0),dflat))
    # Switch housing & plunger envelope; leads not modelled.
    for i,x in enumerate(button_centers):
        a=part('REF_switch_%d'%(i+1),black,True)
        add(a,'z',switch_front,switch_rear-p['switch_body_h'],circle(x,by,1.7))
        add(a,'z',switch_rear-p['switch_body_h'],switch_rear,rect(x-p['switch_w']/2,by-p['switch_h']/2,x+p['switch_w']/2,by+p['switch_h']/2))
    a=part('REF_ESP32_S3_Zero',green,True)
    add(a,'y',esp_y,esp_y+p['esp_pcb_t'],rect(esp_x-ew,esp_z,esp_x+ew,D-T))
    a=part('REF_ESP_USB_C',metal,True)
    add(a,'z',D-T-6,D-T,rounded(esp_usb_x-4.5,esp_usb_y-1.65,esp_usb_x+4.5,esp_usb_y+1.65,.7))
    for i,side in enumerate((-1,1)):
        a=part('REF_ESP_pin_header_%d'%(i+1),metal,True)
        edge=esp_x+side*(ew-1.5)
        add(a,'y',esp_y-p['esp_header_drop'],esp_y,rect(edge-1.25,esp_z+2,edge+1.25,D-T-3))
    a=part('REF_SHT41',green,True)
    add(a,'z',sht_z,sht_z+1.6,rect(sht_x,sht_y,sht_x+p['sht_w'],sht_y+p['sht_h']))
    a=part('REF_WS2812B_strip',green,True)
    add(a,'y',T+.65,T+.65+p['led_strip_thickness'],rect(lx,5,lx+ledlen,5+p['led_width']))
    # The CAD system is right handed. With Y up and +Z toward the rear,
    # +X is physical left when viewing the front. Reflect drafting coordinates
    # to preserve the approved front appearance (grille left, TFT right).
    for part in parts:
        ops=[]
        for kind,axis,lo,hi,poly in part['ops']:
            if axis=='x':
                ops.append((kind,axis,W-hi,W-lo,poly))
            else:
                ops.append((kind,axis,lo,hi,[(W-u,v) for u,v in reversed(poly)]))
        part['ops']=ops
    return parts
