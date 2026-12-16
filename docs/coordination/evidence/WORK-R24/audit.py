from pathlib import Path
here=Path(__file__).resolve().parent
s=(here.parent/'WORK-R19/writer-audit.py').read_text().replace('i1-client','i2-client').replace('i1-resident','i2-resident')
s=s.replace('    transfers=', '''    if name=="i2-client":
        code+="\\n"+(snes/"i2-nav.i65").read_text()+"\\n"+(snes/"i2-wire.i65").read_text()
        labels["i2_final"]=int(re.search(r"([0-9A-F]+) i2_final",(snes/"i2-resident.map").read_text())[1],16)
    transfers=''')
s=s.replace('    transfers=',"""    for module in ('i2-panel','i2-watch'):
        labels.update({k:int(a,16) for a,k in re.findall(r"^([A-F0-9]{6}) (r24_.*)$",(snes/(module+'.map')).read_text(),re.M)})
    transfers=""").replace('("i2-client","i2-resident")','("i2-panel","i2-watch","i2-client","i2-resident")')
exec(s)
end=labels['i2_spin']-0xc00000
assert image[end-6:end+2]==bytes.fromhex("a95b8f002a0080fe")
print('resident tail',image[labels['i2_final']-0xc00000:end+2].hex(' '))
