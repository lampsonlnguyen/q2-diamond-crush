#!/usr/bin/env python3
"""Inventory only; does not extract or distribute game executable content."""
import sys,zipfile,struct
with zipfile.ZipFile(sys.argv[1]) as z:
    for name in ("bejeweled_game1.ro","bejeweled_game2.ro"):
        d=z.read(name)
        assert d[60:68]==b"RESOpRES"
        n=struct.unpack_from(">H",d,76)[0]
        entries=[struct.unpack_from(">4sHI",d,78+10*i) for i in range(n)]
        print(name,len(d),n)
        for kind,id,o in entries:
            end=min([x[2] for x in entries if x[2]>o]+[len(d)])
            print(kind.decode(),id,end-o)
            if kind==b"aBST":
                count=struct.unpack_from(">H",d,o+10)[0]
                for i in range(count):
                    print("  ",struct.unpack_from(">6H",d,o+528+i*12))
