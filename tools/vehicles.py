"""Build the four v1.0.0 vehicle inputs locally from the supported progress dataset."""
import hashlib, json, re, struct, sys
from pathlib import Path
from collections import defaultdict
from phonekit import rbftree
from phonekit.game import joaat

if not __debug__:
    raise SystemExit("Run without -O to keep validation enabled")
if len(sys.argv)!=3:
    raise SystemExit("Expected data_concat.rpf and a new output directory")
archive=Path(sys.argv[1])
output=Path(sys.argv[2])
catalog_rows={}
def entries():
    return list(catalog_rows.values())
labels={'sultan': 'Sultan', 'dominator': 'Dominator', 'dominatorbuggy': "Dominator Buggy '67", 'stanier55': "Stanier '55", 'tulip': "Tulip '72", 'dominatorclassic': "Dominator '65", 'caracara4x4': 'Caracara 4x4', 'transgressor': "Transgressor '67", 'zombieb': 'Zombie Bobber', 'avarus': 'Avarus', 'ganado': "Ganado '70", 'mambagt': "Mamba GT '64"}
expected = 'eef3b0a36423148e5014eb9e09a5cbcb146c2a08a2a0675d978ef9a51316fdb1'
def values(nodes, path=''):
    for node in nodes:
        if node[0] == 'S':
            yield from values(node[3], path + '/' + node[1])
        elif node[0] == 'B':
            yield path, node[1].rstrip(b'\0').decode('latin1')


RATINGS = ('SPEED','ACCELERATION','ASPHALT_HANDLING','OFFROAD_HANDLING','STRENGTH')

def fields(n):
    return {x[1]:x[3][0][1].rstrip(b'\0').decode('latin1')
            for x in n[3] if x[0]=='S' and x[3] and x[3][0][0]=='B'}

def walk(nodes, path=()):
    for node in nodes:
        if node[0]=='S':
            f=fields(node)
            yield node, f, path
            yield from walk(node[3], path+((f['ID'],) if 'ID' in f else ()))

def datasets():
    # Sequential reads avoid per-page network filesystem overhead on Docker Desktop.
    marker=b'RBF0\xfb\xff\x01\x00\x00\x00\x11\x00uiProgressDataset\x00'
    digest=hashlib.sha256()
    buf=b''
    records=[]
    with archive.open('rb') as stream:
        while chunk:=stream.read(4*1024*1024):
            digest.update(chunk)
            buf+=chunk
            while True:
                start=buf.find(marker)
                if start<0:
                    buf=buf[-(len(marker)-1):]
                    break
                end=buf.find(b'RBF0',start+4)
                if end<0:
                    buf=buf[start:]
                    break
                records.append(buf[start:end].rstrip(b'\0'))
                buf=buf[end:]
            if len(buf)+sum(map(len,records))>128*1024*1024:
                raise ValueError('Unexpected dataset size')
    if digest.hexdigest()!=expected:
        raise ValueError('Unsupported data_concat.rpf for PPSA38500 01.002.001')
    return records

def audit(stat_refs=None):
    rows={}
    for raw in datasets():
        top,nodes=rbftree.parse(raw)
        assert bytes(rbftree.serialize(top,nodes))==raw
        for node,fields0,path in walk(nodes):
            tex=fields0.get('DisplayTiledTextureId')
            if 'vehicles_card' not in path or not tex or not tex.startswith("GRID_SML_L_VEH_"):
                continue
            specs={v.removeprefix('VEHICLESPEC_').removesuffix('_BASE_SPEC_ITEM_DESC').lower() for _,v in values([node])
                   if re.fullmatch('VEHICLESPEC_[A-Z0-9_]+_BASE_SPEC_ITEM_DESC',v)}
            if not specs or path[-1].removeprefix('vehicles_') not in PRIMARY:
                continue
            assert len(specs)==1
            model=specs.pop()
            if model=='wyman_mambagt' and fields0['ID']=='mambagt':
                model='mambagt'
            assert re.fullmatch("GRID_SML_L_VEH_[A-Z0-9_]+",tex)
            assert model not in catalog_rows and re.fullmatch("[a-z0-9_]+",model)
            item=joaat("vehiclespec_"+model+"_base_spec_item")
            name=labels.get(model,model.replace("_"," ").title())
            catalog_rows[model]=(joaat(model),None,item,name,tex,path[-1])
            assert item not in rows
            info={}
            for child,f0,_ in walk(node[3]):
                label=f0.get('ItemLabel','').removeprefix('PROG_VEHICLES_')
                if label in RATINGS:
                    pair={x[1]:struct.unpack('<d' if x[2]==64 else '<q',x[3])[0]
                          for x in child[3] if x[0]=='A' and x[1] in ('CurrentValue','MaxValue') and x[2] in (16,64)}
                    assert label not in info and pair['MaxValue']==10
                    info[label]=pair['CurrentValue']
                elif 'ContentLabel' in f0 and label:
                    info[label]=f0['ContentLabel']
                elif label in ('TOP_SPEED','DISTANCE','TRAVEL_TIME','TRAVEL_TIME_BIKES','TRAVEL_TIME_AIRCRAFT'):
                    ref, = (fields(c) for c in child[3] if c[1]=='StatId')
                    info[label]=ref['BaseId']
                    if stat_refs is not None:
                        stat_refs.append((item, name, label, f0['UnitType'], ref))
            rows[item]=info
    assert len(rows)==271==len(entries())
    return rows

UNITS = {
    'TOP_SPEED': ('FastestSpeed', 'LocalizedSpeed'),
    'DISTANCE': ('Dist', 'LocalizedDistance'),
    'TRAVEL_TIME': ('TimeTraveling', 'LocalizedLongTime'),
}

def inspect(catalog, refs):
    models = defaultdict(dict)
    for item, name, label, unit, ref in refs:
        key = 'TRAVEL_TIME' if label.startswith('TRAVEL_TIME') else label
        assert set(ref) == {'BaseId', 'Scope', 'ItemId'}, ref
        assert ref['Scope'] == 'Story000' and (ref['BaseId'], unit) == UNITS[key], ref
        assert joaat('vehiclespec_' + ref['ItemId'].lower() + '_item') == item, name
        assert key not in models[item], name
        models[item][key] = dict(ref, UnitType=unit, Label=label, Model=name)
    assert models.keys() == catalog.keys()
    assert all(row.keys() == UNITS.keys() for row in models.values())
    assert len({ref['ItemId'].lower() for *_, ref in refs}) == len(models)
    for item, row in models.items():
        ids = [r['ItemId'] for r in row.values()]
        assert len(set(i.lower() for i in ids)) == 1
        if len(set(ids)) > 1:
            print('Preserve exact case', hex(item), {k:r['ItemId'] for k,r in row.items()})
    print('PASS', len(models), 'models,', len(refs), 'Story000 references')
    return models

PRIMARY = {
    'aircraft_items': 'Aircraft', 'bikes_items': 'Bike', 'watercraft_items': 'Watercraft',
    'cars_coupe': 'Coupe', 'cars_muscle': 'Muscle', 'cars_offroad': 'Off-road',
    'cars_pickup': 'Pickup', 'cars_sedan': 'Sedan', 'cars_sports': 'Sports',
    'cars_super': 'Super', 'cars_suv': 'SUV', 'cars_vans': 'Van',
    'service_emergency': 'Emergency', 'service_industrial': 'Industrial',
    'service_military': 'Military', 'service_transport': 'Transport',
    'service_trucks': 'Truck', 'service_utility': 'Utility',
}
SECONDARY = {
    '': '', 'NONE': '', 'BIKE': 'Bicycle', 'CHOP': 'Chopper', 'COMM': 'Commercial',
    'COMP': 'Compact', 'CONV': 'Convertible', 'DIRTB': 'Dirt bike', 'HELI': 'Helicopter',
    'HYPER': 'Hypercar', 'JET': 'Jet', 'LUX': 'Luxury', 'MINI': 'Minivan',
    'MOTO': 'Motorhome', 'MUSCLE': 'Muscle', 'OFFR': 'Off-road', 'PASS': 'Passenger',
    'PERSW': 'Personal watercraft', 'PICK': 'Pickup', 'PLANE': 'Plane',
    'POWERB': 'Powerboat', 'QUADB': 'Quad bike', 'RIVERB': 'Riverboat', 'SCOOT': 'Scooter',
    'SPEEDB': 'Speedboat', 'SPORTB': 'Sport bike', 'SPORTS': 'Sports', 'SUPERB': 'Superbike',
    'WAGON': 'Wagon', 'WATER': 'Water taxi', 'WORKB': 'Workboat', 'YACHT': 'Yacht',
}
SHOP = {
    '': '', 'NA': '', 'CHOPPER': 'Chopper', 'DIRTBIKE': 'Dirt bike', 'DONK': 'Donk',
    'HOTROD': 'Hot rod', 'LOWRIDER': 'Lowrider', 'LUXURY': 'Luxury', 'MUSCLE': 'Muscle',
    'OFFROAD': 'Off-road', 'SPORTSB': 'Sport bike', 'TUNER': 'Tuner',
}


def extract(raw):
    result = {}
    for _, _, item, name, _, group in entries():
        row = raw[item]
        primary = PRIMARY[group.removeprefix('vehicles_')]
        secondary = SECONDARY[row.get('SECONDARY_CLASS', '').removeprefix('PROG_VEHICLES_SECONDARY_CLASS_VAL_')]
        shop = SHOP[row.get('MODSHOP_SPECIALIST', '').removeprefix('PROG_VEHICLES_MODSHOP_SPECIALIST_')]
        period = re.fullmatch(r'PROG_VEHICLES_ERA_([0-9]{4})_([A-Z]+)', row['ERA'])
        assert period, name
        labels = (primary, secondary, period[1] + 's', period[2].title(), shop)
        vals = [row[k] for k in RATINGS if k in row]
        assert len(vals) in (0, 5) and all(0 <= v <= 10 for v in vals), name
        scores = tuple(round(v * 10) for v in vals) if vals else (255,) * 5
        assert item not in result and 0 < item <= 0xffffffff
        result[item] = (labels, scores)
    assert len(result) == 271 and sum(scores[0] != 255 for _, scores in result.values()) == 199
    assert sum(bool(labels[4]) for labels, _ in result.values()) == 150
    return result


def header(rows):
    labels = sorted({s for values, _ in rows.values() for s in values})
    assert labels[0] == '' and len(labels) <= 256
    lines = ['#pragma once', '#include <stdint.h>',
             'struct spec368 { const char *category,*secondary,*decade,*era,*shop; const unsigned char *ratings; };',
             'static inline struct spec368 spec368_lookup(uint32_t item){',
             '    static const char labels[][' + str(max(map(len, labels)) + 1) + ']={',
             '        ' + ','.join(map(json.dumps, labels)) + '};',
             '    static const uint32_t keys[]={',
             '        ' + ','.join('0x%08xu' % item for item in sorted(rows)) + '};',
             '    static const unsigned char data[][10]={']
    for item in sorted(rows):
        values, scores = rows[item]
        indexes = [labels.index(s) for s in values]
        lines.append('        {' + ','.join(map(str, [*indexes, *scores])) + '},')
    lines.append("""    };
    unsigned lo=0, hi=sizeof(keys)/sizeof(keys[0]);
    while(lo<hi){
        unsigned i=lo+(hi-lo)/2;
        if(item<keys[i])hi=i;
        else if(item>keys[i])lo=i+1;
        else {
            const unsigned char *v=data[i];
            return (struct spec368){labels[v[0]],labels[v[1]],labels[v[2]],labels[v[3]],
                                    labels[v[4]],v[5]==255?0:v+5};
        }
    }
    return (struct spec368){"","","","","",0};
}
""")
    return '\n'.join(lines).encode('ascii')

refs=[]
raw=audit(refs)
models=inspect(raw,refs)
pairs=[]
for item, group in sorted(models.items()):
    key,={joaat(r['ItemId'].lower()) for r in group.values()}
    pairs.append('{0x%08xu,0x%08xu}'%(item,key))
order=list(labels)+sorted(set(catalog_rows)-labels.keys(),key=lambda m:(catalog_rows[m][-1],m))
ordered=[catalog_rows[m] for m in order]
assert len(set(e[4] for e in ordered))==271
files={
    'models.inc':', '.join(pairs).encode(),
    'items.inc':''.join('{0x%08Xu,%s},\r\n'%(r[2],json.dumps(r[3])) for r in ordered).encode(),
    'textures.txt':'\r\n'.join(r[4] for r in ordered).encode(),
    'specs368.h':header(extract(raw))
}
manifest=Path(__file__).with_name('inputs.sha256')
digests={name:h for h,name in (line.split() for line in manifest.read_text().splitlines())}
for name,data in files.items():
    if hashlib.sha256(data).hexdigest()!=digests[name]:
        raise SystemExit('Mismatch: '+name)
output.mkdir(exist_ok=False)
for name,data in files.items():
    (output/name).write_bytes(data)
    print(name,'OK')
