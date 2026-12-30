from pathlib import Path
import sys,struct
def header(files,tag):
    text=''
    for i,p in enumerate(files):
        data=p.read_bytes()
        if tag=='loops':
            j=4
            for _ in range(22):j+=4+struct.unpack_from('<I',data,j)[0]
            data=data[:j]
        text+=f'static const uint8_t {tag}{i}[]={{\n'+''.join(','.join(map(str,data[n:n+64]))+',\n' for n in range(0,len(data),64))+'};\n'
    text+=f'static const uint8_t* const {tag}[]={{'+','.join(tag+str(i) for i in range(4))+'};\n'
    text+=f'static const int {tag}Sizes[]={{'+','.join('sizeof('+tag+str(i)+')' for i in range(4))+'};\n'
    Path('SportingChance/'+tag.title()+'.h').write_text(text)
if __name__=='__main__':header([Path('media/'+k+'.scv') for k in ('fish21','bike1','kite2','storm2')],'loops')
