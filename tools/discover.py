"""Find short public-domain or Creative Commons videos using Wikimedia Commons."""
import json,random,re,urllib.parse,urllib.request,html,tempfile,time
from pathlib import Path
from pack import pack

root=Path('media')
queries=['fish school','downhill bike','kitesurfing','thunderstorm']
terms=[r'school.of.fish|shoal|sardines',r'downhill|mountain.bik|mtb',r'kitesurf|kiteboard',r'lightning|thunderstorm']
def fetch(url,limit):
    req=urllib.request.Request(url,headers={'User-Agent':'SportingChance/1.0 (https://github.com/liseman/sporting-chance)'})
    with urllib.request.urlopen(req,timeout=40) as f:
        if urllib.parse.urlsplit(f.url).hostname not in ['upload.wikimedia.org','commons.wikimedia.org']:raise ValueError('host')
        data=f.read(limit+1)
    if len(data)>limit:raise ValueError('size')
    return data

def search(q):
    params=dict(action='query',generator='search',gsrsearch=q+' filetype:video',gsrnamespace=6,gsrlimit=35,
                prop='imageinfo',iiprop='url|size|extmetadata|sha1|mime',format='json',formatversion=2)
    pages=json.loads(fetch('https://commons.wikimedia.org/w/api.php?'+urllib.parse.urlencode(params),6000000)).get('query',{}).get('pages',[])
    random.shuffle(pages)
    return pages

def refresh():
    index=json.loads((root/'index.json').read_text())
    info=root/'fresh.json'
    credits=json.loads(info.read_text()) if info.exists() else {}
    for i,q in enumerate(queries):
        time.sleep(1)
        try: pages=search(q)
        except Exception as exc: print('Discovery unavailable',exc);continue
        for p in pages:
            try:
                title=p['title']
                if not re.search(terms[i],title,re.I) or re.search('accident|fatal|crash|injury|war|firearm|nude',title,re.I):continue
                src=p['imageinfo'][0];url=src['url'];meta=src['extmetadata']
                ident=src['sha1']
                if ident[:7] in ('df50306','ac11261','02bab2d'):continue
                if not re.fullmatch('[a-f0-9]{40}',ident) or ident in credits:continue
                if not url.startswith('https://upload.wikimedia.org/wikipedia/commons/') or src['mime']!='video/webm' or src['size']>110000000:continue
                if src['width']<640 or src['width']<src['height']:continue
                def field(k):return html.unescape(re.sub('<[^>]+>','',meta.get(k,{}).get('value',''))).strip().replace('http://creativecommons.org','https://creativecommons.org')
                license=field('LicenseShortName')
                if not re.fullmatch(r'CC BY(-SA)? (3|4)\.0|CC0',license):continue
                author=field('Attribution') or field('Artist')
                if not author or not field('LicenseUrl').startswith('https://creativecommons.org/'):continue
                name='new-'+ident+'.scv'
                with tempfile.TemporaryDirectory() as tmp:
                    f=Path(tmp)/'source.webm';f.write_bytes(fetch(url,110000000))
                    pack(str(f),2,root/name,6)
                credits[ident]=dict(title=title,author=author,source=src['descriptionurl'],license=license,
                                    license_url=field('LicenseUrl'),changes='Silent excerpt, crop, resizing, color adjustment and re-encoding. Same license.')
                index[i].insert(0,name)
                extra=[v for v in index[i] if v.startswith('new-')]
                for old in extra[6:]:
                    if re.fullmatch('new-[a-f0-9]{40}.scv',old):
                        index[i].remove(old);(root/old).unlink(missing_ok=True)
                break
            except Exception as exc:print('Skipped candidate',type(exc).__name__)
    if credits:
        info.write_text(json.dumps(credits,indent=2))
        (root/'index.json').write_text(json.dumps(index,indent=2))
if __name__=='__main__':refresh()
