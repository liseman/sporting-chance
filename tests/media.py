import json,struct,io,pathlib
from PIL import Image
root=pathlib.Path('media')
clips=json.loads((root/'index.json').read_text())
assert len(clips)==4
total=0
for row in clips:
    assert len(row)>=4
    for name in row:
        d=(root/name).read_bytes()
        assert len(d)<=950000 and d[:4]==b'SCV1'
        p=4;n=0
        while p<len(d):
            l=struct.unpack_from('<I',d,p)[0];p+=4
            assert 32<l<=64000 and p+l<=len(d)
            frame=Image.open(io.BytesIO(d[p:p+l]))
            frame.load()
            assert frame.size==(400,168) and not frame.info.get('progressive')
            n+=1;p+=l
        assert n>=20
        total+=n
print(sum(map(len,clips)),'loops',total,'decoded frames')
