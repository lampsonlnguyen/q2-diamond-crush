#!/usr/bin/env python3
"""Inspect local original Bejeweled resources, without extracting proprietary pixels."""
import argparse, hashlib, json, struct, wave, io, zipfile
def inventory(z):
    result={}
    for name in ('bejeweled_game1.ro','bejeweled_game2.ro'):
        data=z.read(name)
        if data[60:68]!=b'RESOpRES': raise ValueError(name)
        n=struct.unpack_from('>H',data,76)[0]
        entries=[struct.unpack_from('>4sHI',data,78+10*i) for i in range(n)]
        if any(o<78+10*n or o>=len(data) for _,_,o in entries): raise ValueError('bad offsets')
        banks=[]
        for kind,id_,offset in entries:
            end=min([o for _,_,o in entries if o>offset]+[len(data)])
            raw=data[offset:end]
            item={'kind':kind.decode(),'id':id_,'bytes':len(raw)}
            if kind==b'aPLN':
                item['dimensions']=struct.unpack_from('>HH',raw,10)
            if kind==b'aBST':
                count=struct.unpack_from('>H',raw,10)[0]
                if 528+12*count>len(raw): raise ValueError('bad bank')
                item['sprites']=[dict(zip(('id','width','height'),struct.unpack_from('>HHH',raw,528+12*i))) for i in range(count)]
            banks.append(item)
        result[name]={'sha256':hashlib.sha256(data).hexdigest(),'resources':banks}
    sounds=[]
    for name in z.namelist():
        if name.lower().endswith('.wav'):
            with wave.open(io.BytesIO(z.read(name))) as w:
                sounds.append({'path':name,'channels':w.getnchannels(),'bits':8*w.getsampwidth(),'rate':w.getframerate(),'frames':w.getnframes()})
    result['wav']=sounds
    return result
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('ipg');a=p.parse_args()
    with zipfile.ZipFile(a.ipg) as z: print(json.dumps(inventory(z),indent=2))
