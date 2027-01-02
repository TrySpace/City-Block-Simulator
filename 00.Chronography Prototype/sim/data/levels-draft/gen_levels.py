# usage: python gen.py <sim/data/types.json> <out dir>
import json, math, random, sys
OUT=sys.argv[2].rstrip('/\\')+'/'
BASE=sys.argv[1]
rng=random.Random(1700)

# ---------- new types (weight 0 so random worlds and benchmarks are unchanged) ----------
def T(i,p,name,col=None,**kw):
    d={"id":i,"parent":p,"name":name,"weight":0}
    if col: d["colour"]=col
    d.update(kw); return d
new=[
 T("cabin","residential","Cabin",[150,100,70]), T("cellar","residential","Cellar",[95,75,90]),
 T("roadend","residential","End of the road",[120,120,130]),
 T("outbuilding","building","Outbuilding",[140,120,95],role="leisure"),
 T("shed","outbuilding","Generator shed"), T("woodshed","outbuilding","Woodshed"), T("outhouse","outbuilding","Outhouse"),
 T("blind","outbuilding","Hunting blind",[105,110,80]),
 T("pine","tree","Pine",[38,92,58]), T("spruce","tree","Spruce",[30,76,62]), T("birch","tree","Birch",[150,180,120]),
 T("oak","tree","Oak",[84,122,46]), T("willow","tree","Willow",[110,160,100]), T("deadtree","tree","Dead tree",[125,110,95]),
 T("log","terrain","Fallen log",[120,88,60],solid=True), T("stump","terrain","Stump",[140,105,70],solid=True),
 T("fern","terrain","Ferns",[80,140,80],layer=2), T("berrybush","bush","Berry bush",[130,80,120]),
 T("mushroom","terrain","Mushrooms",[200,120,90],layer=2), T("nettle","terrain","Nettles",[105,150,60],layer=2),
 T("tallgrass","terrain","Tall grass",[150,160,85],layer=2),
 T("raven","bird","Raven",[70,70,95]), T("owl","bird","Owl",[190,160,120]), T("woodpecker","bird","Woodpecker",[200,80,70]),
 T("bat","bird","Bat",[120,100,140]), T("raccoon","mammal","Raccoon",[160,160,170],speed=[20,90]),
 T("bear","mammal","Bear",[125,80,50],speed=[15,110]), T("skunk","mammal","Skunk",[230,230,230],speed=[10,40]),
 T("mouse","mammal","Mouse",[170,150,130],speed=[10,60]),
 T("room","surface","Room",[168,124,84],role="leisure"), T("homeroom","room","Bedroom or living room",[182,136,92],role="home"),
 T("labroom","homeroom","Cellar laboratory",[112,88,128]), T("logwall","terrain","Log wall",[74,50,34],solid=True),
 T("coil","prop","Experiment coil",[120,240,255],fixed=True), T("crystal","item","Tuning crystal",[190,240,255]),
 T("couch","prop","Couch"), T("woodpile","prop","Woodpile"), T("rainbarrel","prop","Rain barrel"),
 T("generator","prop","Generator",fixed=True), T("fusebox","prop","Fuse box",fixed=True), T("compost","prop","Compost heap"),
 T("windchime","prop","Wind chime",fixed=True), T("birdfeeder","prop","Bird feeder"), T("trapdoor","prop","Cellar hatch",fixed=True),
 T("parkedcar","prop","Parked car",[200,110,90]), T("radio","item","Radio"), T("lantern","item","Lantern",[240,200,90]),
 T("fuelcan","item","Fuel can",[210,70,60]), T("matches","item","Matches"), T("axe","item","Axe"), T("note","item","Note",[235,235,215]),
 # test chamber
 T("chamberfloor","landscape","Chamber floor",[62,64,78]), T("plate","surface","Pressure plate",[235,190,70]),
 T("socket","surface","Socket",[90,200,230]), T("staffzone","surface","Staff zone",[150,70,80]),
 T("exitpad","surface","Exit",[90,210,130]),
 T("chamberwall","terrain","Chamber wall",[130,135,165],solid=True), T("labdoor","terrain","Door",[240,140,60],layer=2),
 T("vent","terrain","Vent",[100,105,125],layer=2), T("pod","outbuilding","Dummy station",[110,90,140]),
 T("etherblock","prop","Ether block",[170,140,240]), T("core","item","Power core",[120,240,255]),
 T("bell","prop","Bell",[240,210,80],fixed=True), T("dispenser","prop","Dispenser",fixed=True),
 T("sprinkler","prop","Sprinkler",fixed=True),
 T("dummy","npc","Test dummy",[200,170,255]), T("crawler","creature","Crawler",[180,120,230],speed=[15,60]),
]

def share(clock):  # "HH:MM" in the 17:00-23:00 night -> share of the loop
    h,m=map(int,clock.split(':')); return round(((h-17)*60+m)/360,3)
def day(*steps): return [{"at":share(c),"to":t} for c,t in steps]
def box(t,x,y,w,h,**kw): return {"type":t,"at":[x,y],"box":[w,h],**kw}
def circ(t,x,y,r): return {"type":t,"at":[round(x,1),round(y,1)],"radius":r}
def line(t,pts,w,**kw): return {"type":t,"line":pts,"width":w,**kw}
def at(t,x,y,name=None):
    d={"type":t,"at":[round(x,1),round(y,1)]}
    if name: d["name"]=name
    return d

# ---------- the cabin ----------
S=150
things=[box("grass",75,75,150,150),
 # forest floor by character
 box("woodland",28,30,56,60), box("woodland",75,12,40,24), box("scrub",128,22,44,44), box("meadow",122,112,50,46),
 box("woodland",136,66,28,44), box("scrub",24,126,48,44), box("woodland",14,76,28,30), box("bank",34,106,32,28),
 box("yard",78,71,42,32), box("garden",58,80,8,7)]
# ragged edges so the zones do not read as rectangles
for t,cx,cy,w,h in [(b["type"],*b["at"],*b["box"]) for b in things[1:] if b["type"] in ("woodland","scrub","meadow")]:
    for _ in range(int((w+h)/5)):
        x,y=rng.choice([(cx-w/2,rng.uniform(cy-h/2,cy+h/2)),(cx+w/2,rng.uniform(cy-h/2,cy+h/2)),(rng.uniform(cx-w/2,cx+w/2),cy-h/2),(rng.uniform(cx-w/2,cx+w/2),cy+h/2)])
        if 0<x<S and 0<y<S: things.append(circ(t,x,y,round(rng.uniform(2.5,5),1)))
pond=[(30,104,9),(37,108,7),(25,110,6)]
things+=[circ("water",*p) for p in pond]
stream=[[112,0],[104,20],[84,30],[62,34],[46,52],[36,74],[32,98]]
things.append(line("water",stream,2.4))
bridges=[line("bridge",[[84,26],[86,34]],3), line("bridge",[[39,56],[48,61]],3)]
things+=bridges
drive=[[78,148],[80,132],[88,118],[86,102],[74,94],[68,86]]
things+=[line("road",drive,3.5), box("parking",66,84,9,7)]
trails={
 "pond":[[69,81],[58,88],[48,96],[42,100]],
 "outhouse":[[77.5,60],[86,54],[92,50]],
 "shed":[[86,68.5],[94,66],[100,66]],
 "woodshed":[[62,68.5],[58,65],[54,63]],
 "ravenTree":[[54,63],[45,59],[39,56],[30,48],[22,36]],
 "blind":[[92,50],[104,46],[118,34]],
 "oldWell":[[84,56],[84,40],[85,30],[82,16],[70,10]],
 "meadow":[[86,102],[104,106],[122,112]],
 "birches":[[94,68],[112,70],[128,64]],
}
things+=[line("footpath",p,1.4) for p in trails.values()]
# buildings
things+=[ box("roadend",78,146,7,5,id="town",name="Road to town"),
 box("shed",103,66,5,4,id="shed",name="Generator shed"),
 box("woodshed",52,60,6,4,id="woodshed",name="Woodshed"),
 box("outhouse",94,48,3,3,id="outhouse",name="Outhouse"),
 box("blind",121,32,4,4,id="blind",name="Old blind")]
things+=[box("park",45,103,5,6,id="dock",name="Dock"), box("park",75,84,5,3,id="porch",name="Porch"),
         box("park",22,32,6,6,id="raventree",name="Raven tree"), box("park",68,10,6,6,id="well",name="Old well")]
things+=[circ("deadtree",18,29,1.4), circ("rock",68,13,1.2), circ("oak",64,58,1.8), circ("oak",100,84,2.0), circ("willow",22,94,2.0), circ("willow",43,114,1.8)]

# clearance test so plants keep off paths, water, buildings and the yard
def segd(p,a,b):
    ax,ay=a; bx,by=b; dx,dy=bx-ax,by-ay
    t=max(0,min(1,((p[0]-ax)*dx+(p[1]-ay)*dy)/((dx*dx+dy*dy) or 1)))
    return math.hypot(p[0]-ax-t*dx,p[1]-ay-t*dy)
lines=[(stream,1.2),(drive,1.8)]+[(p,0.7) for p in trails.values()]+[(b["line"],1.5) for b in bridges]
boxes=[t for t in things if t["type"] in ("roadend","shed","woodshed","outhouse","blind","park","parking","yard","garden")]
def free(x,y,gap):
    if not(1<x<S-1 and 1<y<S-1): return False
    for pts,half in lines:
        if any(segd((x,y),a,b)<half+gap for a,b in zip(pts,pts[1:])): return False
    for cx,cy,r in pond:
        if math.hypot(x-cx,y-cy)<r+gap: return False
    for b in boxes:
        if abs(x-b["at"][0])<b["box"][0]/2+gap+0.8 and abs(y-b["at"][1])<b["box"][1]/2+gap+0.8: return False
    return True
placed=[]
def scatter(kinds,cx,cy,w,h,n,spacing,radius,gap):
    got=0
    for _ in range(n*30):
        if got>=n: break
        x=rng.uniform(cx-w/2,cx+w/2); y=rng.uniform(cy-h/2,cy+h/2)
        if not free(x,y,gap) or any(math.hypot(x-a,y-b)<spacing for a,b in placed): continue
        k=rng.choices([k for k,_ in kinds],[w_ for _,w_ in kinds])[0]
        things.append(circ(k,x,y,round(rng.uniform(*radius),1))); placed.append((x,y)); got+=1
# dense old growth, then thinner stands
scatter([("spruce",5),("pine",3),("oak",1),("deadtree",0.3)],28,28,54,54,230,3.0,(0.5,1.1),1.4)
scatter([("pine",5),("spruce",2),("birch",1)],75,12,40,22,60,3.2,(0.4,0.9),1.4)
scatter([("pine",3),("birch",1)],14,76,26,30,55,3.4,(0.4,0.9),1.4)
scatter([("birch",9),("pine",1)],136,66,26,42,90,3.0,(0.3,0.6),1.2)
scatter([("deadtree",3),("pine",1),("birch",1)],128,22,42,42,40,4.5,(0.3,0.9),1.4)
scatter([("pine",2),("oak",1),("birch",1)],122,112,50,46,14,9,(0.6,1.4),2)
scatter([("willow",2),("birch",1),("deadtree",1)],24,130,46,36,45,3.8,(0.4,1.0),1.4)
scatter([("pine",2),("spruce",2),("oak",1),("birch",1)],75,75,148,148,170,4.2,(0.4,1.1),2.5)
# undergrowth
scatter([("fern",1)],28,30,54,56,45,2.2,(0.6,1.4),0.6)
scatter([("mushroom",1)],20,20,36,36,14,2.0,(0.3,0.6),0.5)
scatter([("stump",3),("log",1)],126,28,40,48,22,3.0,(0.4,0.8),1.2)
scatter([("berrybush",1)],110,90,36,16,14,2.6,(0.6,1.1),1.2)
scatter([("tallgrass",1)],122,114,46,40,60,2.0,(0.5,1.1),0.6)
scatter([("reeds",1)],30,108,34,26,30,1.6,(0.5,1.0),0.2)
scatter([("nettle",1)],50,50,26,22,14,2.0,(0.5,1.0),0.6)
scatter([("rock",1)],75,75,148,148,26,6,(0.4,1.2),1.5)
scatter([("bush",2),("berrybush",1),("fern",1)],75,75,100,90,60,3.0,(0.5,1.0),1.5)


# ---------- the house ----------
# rooms: id, name, type, x0, y0, x1, y1
GROUND=[("living","Living room","homeroom",64,70,74,78),("kitchen","Kitchen","room",74,70,84,78),
 ("hall","Hallway","room",64,67,84,70),("dining","Dining room","room",64,60,71,67),("bath","Bathroom","room",71,63,75,67),
 ("mud","Mud room","room",75,62,80,67),("pantry","Pantry","room",80,62,84,67),("study","Uncle's study","room",84,70,92,78)]
ANNEX=[("cot","Uncle's cot","labroom",92,70,98,75),("lab","Laboratory","labroom",92,75,98,83)]  # until there is a real cellar
UPPER=[("bed1","Mara and Theo's room","homeroom",64,70,73,78),("bed2","Jules's room","homeroom",73,70,80,78),
 ("landing","Landing","room",64,67,84,70),("loft","Loft","room",64,62,75,67),("upbath","Upstairs bathroom","room",75,63,80,67),
 ("junk","Junk room","room",80,62,84,67),("balcony","Balcony","room",80,70,84,75)]
CELLAR=[("cot","Uncle's cot","labroom",80,62,86,70),("lab","Laboratory","labroom",86,64,98,80),
 ("coilroom","Coil chamber","room",86,80,96,88),("store","Store room","room",78,70,86,78)]
# doors: x, y on a wall, 2 m wide
D0=[(69,70),(69,78),(78,70),(74,74),(64,68.5),(84,68.5),(84,74),(67.5,67),(73,67),(77.5,67),(77.5,62),(82,67)]
DA=[(92,74),(95,75)]
D1=[(68,70),(76.5,70),(69,67),(77.5,67),(82,67),(82,70)]
DC=[(86,67),(82,70),(86,75),(91,80)]
def house(rooms,doors,level):
    extra={} if level is None else {"level":level}
    out=[box(t,(x0+x1)/2,(y0+y1)/2,x1-x0,y1-y0,id=i,name=n,**extra) for i,n,t,x0,y0,x1,y1 in rooms]
    edges={}
    for _,_,_,x0,y0,x1,y1 in rooms:
        for axis,c,lo,hi in (("h",y0,x0,x1),("h",y1,x0,x1),("v",x0,y0,y1),("v",x1,y0,y1)):
            edges.setdefault((axis,c),[]).append((lo,hi))
    for (axis,c),spans in sorted(edges.items()):
        merged=[]
        for lo,hi in sorted(spans):
            if merged and lo<=merged[-1][1]: merged[-1][1]=max(merged[-1][1],hi)
            else: merged.append([lo,hi])
        gaps=sorted((dx if axis=="h" else dy) for dx,dy in doors if (dy if axis=="h" else dx)==c)
        for lo,hi in merged:
            cur=lo
            for g in [g for g in gaps if lo<g<hi]+[None]:
                end=hi if g is None else g-1
                if end-cur>0.05:
                    pts=[[cur,c],[end,c]] if axis=="h" else [[c,cur],[c,end]]
                    out.append(line("logwall",pts,0.3,**extra))
                if g is not None: cur=g+1
    return out
ground=house(GROUND+ANNEX,D0+DA,None); annex=[]
stairs=[line("stairs",[[65.5,68.5],[71,68.5]],1.5,level=0), line("stairs",[[83,63.5],[83,66]],1.5,level=-1)]
upstairs=house(UPPER,D1,1); below=house(CELLAR,DC,-1)

def evening(cot,lab,mara_room,theo_room,jules_room):
    return [
 {"name":"Mara","type":"homemaker","home":"living","friends":["Theo","Jules"],
  "day":day(("17:40","kitchen"),("18:10","home"),("18:40","porch"),("19:00","home"),("20:30",mara_room),("20:45","home"),("21:10","dock"),("21:45","home"))},
 {"name":"Theo","type":"jobless","home":"living","friends":["Mara","Jules"],
  "day":day(("18:00","woodshed"),("18:25","kitchen"),("18:35","home"),("20:15","porch"),("20:30","home"),("22:05","woodshed"),("22:20",theo_room))},
 {"name":"Jules","type":"employed","home":"town","friends":["Mara","Theo"],
  "day":day(("19:00","kitchen"),("20:00","living"),("21:00",jules_room),("22:12","shed"),("22:45","kitchen"))},
 {"name":"Uncle Barnaby","type":"npc","home":cot,
  "day":day(("17:30",lab),("19:45","kitchen"),("19:55",lab),("20:40","outhouse"),("20:50",lab))},
]
people=evening("cot","lab","bath","living","dining")
creatures=[at("raven",73,88,"Corvin"), at("owl",20,30,"Old Owl"), at("woodpecker",58,22), at("woodpecker",132,58),
 at("raccoon",96,90,"Bandit"), at("bear",124,30,"Bruin"), at("fox",30,62), at("fox",118,122),
 at("deer",120,108,"Hazel"), at("deer",126,116), at("deer",114,118), at("skunk",100,72), at("mouse",101,69), at("mouse",84,80)]
for t,n,cx,cy,r in [("rabbit",8,122,110,18),("squirrel",9,40,34,26),("duck",4,34,106,6),("frog",8,36,112,10),
                    ("hedgehog",3,58,82,8),("bat",6,94,54,10),("sparrow",6,70,80,8),("crow",3,56,50,12),("lizard",3,132,24,14)]:
    for _ in range(n): creatures.append(at(t,min(S-2,cx+rng.uniform(-r,r)),max(2,cy+rng.uniform(-r,r))))
objects=[at("couch",67,75,"Couch"), at("radio",72,72), at("lantern",78.5,64), at("matches",82,73), at("trapdoor",83,64,"Cellar hatch"),
 at("table",67.5,63.5,"Dining table"), at("table",79,75,"Kitchen table"), at("coil",96,81,"The coil"), at("crystal",89,73,"Tuning crystal"),
 at("note",87,76,"Barnaby's notebook"),
 at("windchime",85,64,"Wind chime"), at("birdfeeder",60,74), at("woodpile",86,66,"Woodpile by the wall"), at("rainbarrel",62,62),
 at("fusebox",83,77), at("generator",106.5,66,"Generator"), at("fuelcan",100,68.8,"Fuel can"), at("compost",57,81,"Compost"),
 at("bin",80,60.5,"Kitchen bin"), at("axe",55,63.5), at("key",73,80,"Cellar key"), at("parkedcar",63,84,"The couple's car"),
 at("bench",45,101), at("bicycle",62,80), at("note",69,12,"Note by the well"), at("note",122,35.5,"Logbook"), at("bag",30,46,"Lost backpack")]
cabin={"name":"Cabin in the woods","size":S,"seed":1700,"daySeconds":720,"clock":"17:00","hours":6,"start":[79,138],"things":things+ground+annex,"people":people,
 "creatures":creatures,"objects":objects,"events":[{"kind":"gas","at":share("22:30"),"where":"shed"}]}

full=dict(cabin,name="Cabin in the woods (all floors)",things=things+house(GROUND,D0,None)+upstairs+below+stairs,
 people=evening("cot","lab","bed1","bed1","bed2"))

# ---------- test chambers (40 m) ----------
def chamber(name,seed,extra,people,creatures=(),objects=(),start=(6,20)):
    things=[box("chamberfloor",20,20,40,40)]+[line("chamberwall",p,0.6) for p in
        ([[2,2],[38,2]],[[38,2],[38,38]],[[38,38],[2,38]],[[2,38],[2,2]])]+extra
    return {"name":name,"size":40,"seed":seed,"start":list(start),"things":things,"people":people,
            "creatures":list(creatures),"objects":list(objects),"events":[]}
def pod(i,x,y,name): return box("pod",x,y,3,3,id=i,name=name)
def home(i,x,y): return box("roadend",x,y,3,3,id=i,name="Dummy dock")
def dummy(name,h,*steps): return {"name":name,"type":"dummy","home":h,"day":[{"at":a,"to":t} for a,t in steps]}
def wall(*p): return line("chamberwall",[list(q) for q in p],0.6)

t1=chamber("Tutorial 1 - Meet yourself",101,[
    wall((28,2),(28,17)), wall((28,23),(28,38)), line("labdoor",[[28,17],[28,23]],0.8,id="door1",name="Exit door"),
    box("plate",14,8,3,3,id="plateA",name="Plate A"), box("plate",14,32,3,3,id="plateB",name="Plate B"),
    box("exitpad",34,20,4,4,id="exit",name="Exit"), home("dock",7,33), pod("watch",33,6,"Observation station")],
  [dummy("Observer","dock",(0.5,"watch"),(0.8,"home"))], objects=[at("etherblock",20,26,"Ether block")])
t2=chamber("Tutorial 2 - Don't touch",102,[
    wall((20,2),(20,15)), wall((20,21),(20,38)), line("labdoor",[[20,15],[20,21]],0.8,id="shutter",name="Shutter"),
    line("water",[[29,2],[29,38]],3), line("bridge",[[27,30],[31,30]],3,id="ramp",name="Ramp"),
    box("socket",34,18,2.5,2.5,id="socket",name="Core socket"), box("exitpad",34,34,4,4,id="exit",name="Exit"),
    home("dock",7,6), pod("stationA",16,6,"Station A"), pod("stationB",16,33,"Station B")],
  [dummy("Runner","dock",(0.1,"stationA"),(0.4,"stationB"),(0.7,"stationA"),(0.85,"home"))],
  objects=[at("core",8,20,"Power core"), at("bell",12,34,"Bell")]+[at("tube",24,24,"Conveyor drum")])
t3=chamber("Tutorial 3 - Borrow a body",103,[
    wall((14,2),(14,16)), wall((14,22),(14,38)), wall((14,16),(14,17)), wall((28,2),(28,18)), wall((28,22),(28,38)),
    line("labdoor",[[28,18],[28,22]],0.8,id="staffdoor",name="Staff door"),
    box("staffzone",21,20,13,35,name="Staff zone"), line("vent",[[14,34],[28,34]],1,id="vent",name="Vent"),
    box("exitpad",34,20,4,4,id="exit",name="Exit"),
    home("dockG",21,6), home("dockW",7,6), pod("post1",21,13,"Guard post north"), pod("post2",21,28,"Guard post south"),
    pod("bench",8,30,"Worker bench")],
  [dummy("Guard","dockG",(0.02,"post1"),(0.25,"post2"),(0.5,"post1"),(0.75,"post2")),
   dummy("Worker","dockW",(0.15,"bench"),(0.6,"home"))],
  creatures=[at("crawler",9,34,"Crawler")],
  objects=[at("sprinkler",21,22,"Sprinkler"), at("dispenser",11,10,"Food dispenser"), at("bell",24,34,"Bell")])

files={"d-tutorial-1-meet-yourself.json":t1,"e-tutorial-2-dont-touch.json":t2,"f-tutorial-3-borrow-a-body.json":t3,"g-cabin-in-the-woods.json":cabin,"g-cabin-all-floors.json":full}

# ---------- write, one entry per line ----------
def dump(d):
    out=[]
    for k,v in d.items():
        if isinstance(v,list) and v and isinstance(v[0],dict):
            out.append(f' {json.dumps(k)}: [\n'+',\n'.join('  '+json.dumps(e) for e in v)+'\n ]')
        else: out.append(f' {json.dumps(k)}: {json.dumps(v)}')
    return '{\n'+',\n'.join(out)+'\n}\n'
import os; os.makedirs(OUT,exist_ok=True)
for n,d in files.items(): open(OUT+n,'w').write(dump(d))
open(OUT+'types-additions.json','w').write(dump({"about":"Append these to the types list of sim/data/types.json, in this order.","types":new}))

# ---------- check like the loader does ----------
base=json.load(open(BASE))["types"]
types={}
for t in base+new:
    assert t["id"] not in types, ("dup",t["id"])
    p=t.get("parent"); assert p is None or p in types, ("parent",t["id"])
    types[t["id"]]={**(types[p] if p else {}),**t}
print("types",len(types))
for n,d in files.items():
    ids={t["id"]:t for t in d["things"] if "id" in t}
    for t in d["things"]: assert t["type"] in types,(n,t["type"])
    names=[m.get("name") for m in d["people"]]
    for m in d["people"]+d["creatures"]+d["objects"]:
        ty=types[m["type"]]; assert "kind" in ty,(n,m["type"])
        if ty["kind"]=="npc":
            assert types[ids[m["home"]]["type"]].get("role")=="home",(n,m["name"])
            last=0
            for s in m["day"]:
                assert last<=s["at"]<=1; last=s["at"]
                assert s["to"]=="home" or types[ids[s["to"]]["type"]].get("role",'none')!='none',(n,s)
            for f in m.get("friends",[]): assert f in names
        else: assert "at" in m
    # reachability on a 0.5 m grid, solids grown by 0.3 m
    N=int(d["size"]*2); blocked=bytearray(N*N)
    ts=sorted([t for t in d["things"] if t.get("level",0)==0],key=lambda t:types[t["type"]].get("layer",3))
    for t in ts:
        ty=types[t["type"]]; solid=ty.get("solid",False); over=ty.get("over",False) or ty.get("footway",False)
        if not(solid or over): continue
        val=1 if solid and not over else 0
        g=0.3 if val else 0
        if "line" in t:
            h=t["width"]/2+g
            if val: h=max(h,0.36)
            xs=[p[0] for p in t["line"]]; ys=[p[1] for p in t["line"]]
            x0,x1,y0,y1=min(xs)-h,max(xs)+h,min(ys)-h,max(ys)+h
            inside=lambda x,y:any(segd((x,y),a,b)<=h for a,b in zip(t["line"],t["line"][1:]))
        elif "radius" in t:
            r=t["radius"]+g; cx,cy=t["at"]; x0,x1,y0,y1=cx-r,cx+r,cy-r,cy+r
            inside=lambda x,y:math.hypot(x-cx,y-cy)<=r
        else:
            cx,cy=t["at"]; w,hh=t["box"][0]/2+g,t["box"][1]/2+g; x0,x1,y0,y1=cx-w,cx+w,cy-hh,cy+hh
            inside=lambda x,y:True
        for j in range(max(0,int(y0*2)),min(N,int(y1*2)+1)):
            for i in range(max(0,int(x0*2)),min(N,int(x1*2)+1)):
                x,y=(i+.5)/2,(j+.5)/2
                if x0<=x<=x1 and y0<=y<=y1 and inside(x,y): blocked[j*N+i]=val
    seen=bytearray(N*N); s=(int(d["start"][1]*2))*N+int(d["start"][0]*2); q=[s]; seen[s]=1
    while q:
        c=q.pop(); i,j=c%N,c//N
        for a,b in ((i+1,j),(i-1,j),(i,j+1),(i,j-1)):
            if 0<=a<N and 0<=b<N and not seen[b*N+a] and not blocked[b*N+a]: seen[b*N+a]=1; q.append(b*N+a)
    for i_,t in ids.items():
        if t.get('level',0)!=0: continue
        if types[t["type"]].get("role",'none')=='none': continue
        if not types[t['type']].get('solid'):
            if not seen[int(t['at'][1]*2)*N+int(t['at'][0]*2)]: print('UNREACHABLE',n,i_)
            continue
        cx,cy=t["at"]; w,h=t["box"][0]/2+1,t["box"][1]/2+1
        ok=any(0<=int(x*2)<N and 0<=int(y*2)<N and seen[int(y*2)*N+int(x*2)] for x,y in ((cx,cy+h),(cx,cy-h),(cx+w,cy),(cx-w,cy)))
        if not ok: print("UNREACHABLE",n,i_)
    print(n,"things",len(d["things"]),"people",len(d["people"]),"creatures",len(d["creatures"]),"objects",len(d["objects"]),os.path.getsize(OUT+n),"bytes")

# ---------- preview picture of the cabin ----------
try: from PIL import Image, ImageDraw, ImageFont
except ImportError: sys.exit(0)
K=10; im=Image.new('RGB',(S*K,S*K)); dr=ImageDraw.Draw(im)
def col(t): return tuple(types[t].get("colour",[150,150,150]))
P=lambda p:(p[0]*K,p[1]*K)
for t in sorted(cabin["things"],key=lambda t:types[t["type"]].get("layer",3)):
    c=col(t["type"])
    if "line" in t:
        dr.line([P(p) for p in t["line"]],fill=c,width=int(t["width"]*K),joint='curve')
    elif "radius" in t:
        x,y=P(t["at"]); r=t["radius"]*K; dr.ellipse([x-r,y-r,x+r,y+r],fill=c,outline=None if types[t["type"]].get("layer",3)<3 else tuple(max(0,v-30) for v in c))
    else:
        x,y=P(t["at"]); w,h=t["box"][0]*K/2,t["box"][1]*K/2; dr.rectangle([x-w,y-h,x+w,y+h],fill=c)
try: f=ImageFont.truetype('DejaVuSans-Bold.ttf',22); fs=ImageFont.truetype('DejaVuSans.ttf',17)
except Exception: f=fs=ImageFont.load_default()
for m in creatures+objects:
    x,y=P(m["at"]); c=col(m["type"]); r=6
    if types[m["type"]]["kind"]=="creature": dr.ellipse([x-r,y-r,x+r,y+r],fill=c,outline=(0,0,0))
    else: dr.rectangle([x-4,y-4,x+4,y+4],fill=c,outline=(0,0,0))
def label(p,s,font=f,dy=0):
    x,y=P(p); dr.text((x,y+dy),s,font=font,fill=(255,255,255),anchor='mm',stroke_width=3,stroke_fill=(20,20,20))
for p,s in [((76,57),"THE HOUSE"),((103,62.5),"generator shed"),((52,56.5),"woodshed"),((94,45),"outhouse"),
  ((45,97.5),"dock"),((28,104),"pond"),((75,87),"porch"),((22,39),"raven tree"),((68,6),"old well"),((118,37),"old blind"),
  ((78,142),"road to town"),((28,16),"OLD GROWTH"),((136,56),"BIRCH GROVE"),((122,130),"DEER MEADOW"),((130,10),"DEAD WOOD"),((20,140),"MARSH")]:
    label(p,s)
for m in creatures:
    if m.get("name"): label(m["at"],m["name"],fs,-16)
im.save(OUT+'cabin-map-preview.png')

def plan(title,rooms,doors,ox):
    for t in house(rooms,doors,None):
        if "line" in t:
            dr2.line([((p[0]-60)*18+ox,(p[1]-58)*18+60) for p in t["line"]],fill=(74,50,34),width=7)
        else:
            x,y=t["at"]; w,h=t["box"]; dr2.rectangle([(x-w/2-60)*18+ox,(y-h/2-58)*18+60,(x+w/2-60)*18+ox,(y+h/2-58)*18+60],fill=col(t["type"]))
    for i,n,t,x0,y0,x1,y1 in rooms:
        words=n.split(); k=(len(words)+1)//2
        txt=n if len(n)*10<(x1-x0)*18 else " ".join(words[:k])+"\n"+" ".join(words[k:])
        dr2.multiline_text((((x0+x1)/2-60)*18+ox,((y0+y1)/2-58)*18+60),txt,font=fs,fill=(255,255,255),anchor="mm",align="center",stroke_width=2,stroke_fill=(30,20,10))
    dr2.text((ox+360,30),title,font=f,fill=(30,30,30),anchor="mm")
im2=Image.new("RGB",(2160,640),(235,232,224)); dr2=ImageDraw.Draw(im2)
plan("CELLAR",CELLAR,DC,0); plan("GROUND FLOOR",GROUND,D0,720); plan("UPSTAIRS",UPPER,D1,1440)
im2.save(OUT+"house-floor-plans.png")
