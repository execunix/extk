"""원고를 HTML로 바꾸는 함수

sec(키, 제목): 메뉴 묶음을 시작합니다.
P(경로, 제목, 한 줄 설명, 헤더, Synopsis, [(인자, 설명)], Description, Returns,
  (사용 안 함: None), 예제, 호출 스레드, [Caveats], [See also 경로], plat=플랫폼)

본문 표기: `코드`, **굵게**, [[문서 경로]], [글자](https://주소),
"- "로 시작하면 목록, "|"로 시작하면 표(첫 줄이 제목)
"""
import html,re
PAGES=[];SECS=[]
G='GUI 스레드. 다른 스레드에서는 `exWatchDisp`를 `enter()`로 잠근 뒤 호출하세요.'
def sec(k,t): SECS.append((k,t,[]))
def P(path,title,lead,hdr,syn,args,desc,ret,err,ex,thread,cav,see,plat='Linux, Windows'):
    d=dict(path=path,title=title,lead=lead,hdr=hdr,syn=syn.strip('\n'),args=args,desc=desc,ret=ret,ex=ex.strip('\n'),thread=thread,cav=cav,see=see,plat=plat)
    PAGES.append(d);SECS[-1][2].append(d)
BASE='libex2/'
def T(p):
    for d in PAGES:
        if d['path']==p:return d['title']
    raise KeyError(p)
def url(p):T(p) if p!='index' else 0;return '?p='+BASE+p
def inl(s):
    out=[]
    for i,x in enumerate(re.split(r'(`[^`]+`)',s)):
        if i%2: out.append('<code>'+html.escape(x[1:-1],False)+'</code>');continue
        x=html.escape(x,False)
        x=re.sub(r'\*\*(.+?)\*\*',r'<strong>\1</strong>',x)
        x=re.sub(r'\[\[(.+?)\]\]',lambda m:f'<a href="{url(m[1])}">{html.escape(T(m[1]))}</a>',x)
        x=re.sub(r'\[([^\]]+)\]\((https?://[^)]+)\)',r'<a href="\2">\1</a>',x)
        out.append(x)
    s=''.join(out)
    return re.sub(r'\*\*(.+?)\*\*',r'<strong>\1</strong>',s)
def table(rows,head=True):
    h='<table>\n'
    for i,r in enumerate(rows):
        t='th' if head and i==0 else 'td'
        h+='<tr>'+''.join(f'<{t}>{inl(c)}</{t}>' for c in r)+'</tr>\n'
    return h+'</table>\n'
def blk(s):
    out='';
    lines=s.strip('\n').split('\n');i=0
    while i<len(lines):
        l=lines[i]
        if not l.strip(): i+=1;continue
        if l.startswith('- '):
            out+='<ul>\n'
            while i<len(lines) and lines[i].startswith('- '): out+='<li>'+inl(lines[i][2:])+'</li>\n';i+=1
            out+='</ul>\n'
        elif l.startswith('|'):
            r=[]
            while i<len(lines) and lines[i].startswith('|'): r.append(lines[i][1:].split('|'));i+=1
            out+=table(r)
        else: out+='<p>'+inl(l)+'</p>\n';i+=1
    return out
def pre(s):return '<pre><code>'+html.escape(s,False)+'</code></pre>\n'
def page(d):
    h=f'<p>{inl(d["lead"])}.</p>\n\n' 
    h+='<h2>Synopsis</h2>\n'+pre(d['syn'])
    if d['args']:
        name='Members' if d['path'] in('type/cbinfo','type/exmsg') else 'Arguments'
        h+=f'\n<h2>{name}</h2>\n<dl>\n'+''.join(f'<dt><code>{html.escape(a,False)}</code></dt>\n<dd>{blk(b)}</dd>\n' for a,b in d['args'])+'</dl>\n'
    h+='\n<h2>Library</h2>\n<p>libex2</p>\n'
    h+='\n<h2>Description</h2>\n'+blk(d['desc'])
    if d['ret']: h+='\n<h2>Returns</h2>\n'+blk(d['ret'])
    h+='\n<h2>Examples</h2>\n'+pre(d['ex'])
    rows=[('헤더',f'`{d["hdr"]}` (`ex.h`에 포함)'),('플랫폼',d['plat'])]
    h+='\n<h2>Classification</h2>\n<table>\n'+''.join(f'<tr><th>{a}</th><td>{inl(b)}</td></tr>\n' for a,b in rows)
    if d['thread']:
        t=blk(d['thread']) if d['thread'].startswith('- ') else inl(d['thread'])
        h+=f'<tr><th>호출 스레드</th><td>{t}</td></tr>\n'
    h+='</table>\n'
    if d['cav']: h+='\n<h2>Caveats</h2>\n<ul>\n'+''.join(f'<li>{inl(c)}</li>\n' for c in d['cav'])+'</ul>\n'
    h+='\n<h2>See also</h2>\n<p>'+', '.join(f'<a href="{url(s)}">{html.escape(T(s))}</a>' for s in d['see'])+'</p>\n'
    return h
