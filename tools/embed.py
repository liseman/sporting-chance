from pathlib import Path

def header(files,tag):
    text=''
    for i,p in enumerate(files):
        data=p.read_bytes()
        text+=f'static const uint8_t {tag}{i}[]={{\n'+''.join(','.join(map(str,data[n:n+64]))+',\n' for n in range(0,len(data),64))+'};\n'
    text+=f'static const uint8_t* const {tag}[]={{'+','.join(tag+str(i) for i in range(4))+'};\n'
    text+=f'static const int {tag}Sizes[]={{'+','.join('sizeof('+tag+str(i)+')' for i in range(4))+'};\n'
    Path('SportingChance/'+tag.title()+'.h').write_text(text)
