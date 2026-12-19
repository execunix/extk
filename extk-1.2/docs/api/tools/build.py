#!/usr/bin/env python3
"""libex2 API 문서 생성기

src_*.py의 원고로 pages/libex2/, _tree.libex2.php, preview.html을 만들고
모든 예제를 libex2 헤더로 문법 검사합니다.

사용법: python3 build.py [출력 폴더]   (기본값: docs/api)
필요한 것: g++, pkg-config, cairo와 freetype2 개발 패키지
"""
import sys,os,shutil,html,subprocess,tempfile,concurrent.futures as cf
sys.dont_write_bytecode=True
HERE=os.path.dirname(os.path.abspath(__file__))
LIBEX2=os.path.normpath(os.path.join(HERE,'../../../libex2'))
sys.path.insert(0,HERE)
import core
# 가져오는 순서가 문서의 메뉴 순서입니다.
import src_app_window,src_widget,src_timer_watch_msg,src_draw_type
from core import *
OUT=sys.argv[1] if len(sys.argv)>1 else os.path.dirname(HERE)
root=os.path.join(OUT,'pages/libex2')
idx='''<p>libex2는 임베디드 Linux와 Windows에서 동작하는 C++ GUI 툴킷입니다. 이 레퍼런스는 앱을 만들 때 자주 쓰는 함수와 타입을 한 페이지에 하나씩 설명합니다.</p>

<h2>처음 보신다면</h2>
<p>다음 순서로 읽으면 앱의 기본 흐름을 이해할 수 있습니다.</p>
<ol>
'''+''.join(f'<li><a href="{url(p)}">{html.escape(T(p))}</a>: {t}</li>\n' for p,t in [('app/init','라이브러리 초기화'),('window/create','창 만들기'),('widget/create','위젯 만들기'),('type/funcs','그리기 함수와 콜백 연결'),('widget/addlistener','입력 처리'),('app/mainloop','메인 루프 실행')])+'''</ol>

<h2>문서의 기준</h2>
<ul>
<li>extk 1.2의 <code>libex2</code> 헤더와 구현 코드를 기준으로 작성했습니다. 헤더 주석과 실제 동작이 다르면 실제 동작을 설명했습니다.</li>
<li>동작은 Linux x86-64에서 확인했습니다. Windows 설명은 코드를 읽고 정리한 것입니다.</li>
<li>Synopsis에서 <code>A</code>, <code>B</code>, <code>C</code>, <code>W</code> 같은 한 글자 타입은 템플릿 매개변수입니다.</li>
<li>예제는 설명에 필요한 부분만 담았습니다. <code>#include "ex.h"</code>는 생략했습니다.</li>
<li>내부 구현용 함수와, cairo 함수를 그대로 감싼 <code>cr_*</code> 함수는 다루지 않습니다.</li>
</ul>

<h2>전체 목록</h2>
'''
for k,t,ps in SECS:
    idx+=f'<h3>{html.escape(t)}</h3>\n<table>\n'+''.join(f'<tr><td><a href="{url(d["path"])}">{html.escape(d["title"])}</a></td><td>{inl(d["lead"])}</td></tr>\n' for d in ps)+'</table>\n'
shutil.rmtree(root,ignore_errors=True)
for d in PAGES:
    f=os.path.join(root,d['path']+'.html');os.makedirs(os.path.dirname(f),exist_ok=True);open(f,'w').write(page(d))
open(os.path.join(root,'index.html'),'w').write(idx)
q=lambda s:"'"+s.replace("\\","\\\\").replace("'","\\'")+"'"
php='''<?php
// libex2 API 레퍼런스의 트리 메뉴입니다.
// apidoc/_tree.php의 목록에 다음 한 줄을 추가하세요.
//     include __DIR__.'/_tree.libex2.php',
return array('title' => 'libex2 API 레퍼런스', 'children' => array(
    array('title' => '개요와 전체 목록', 'page' => 'libex2/index'),
'''
for k,t,ps in SECS:
    php+=f"    array('title' => {q(t)}, 'children' => array(\n"+''.join(f"        array('title' => {q(d['title'])}, 'page' => {q(BASE+d['path'])}),\n" for d in ps)+"    )),\n"
php+='));\n'
open(os.path.join(OUT,'_tree.libex2.php'),'w').write(php)
# 미리보기
import re
conv=lambda s:re.sub(r'href="\?p=libex2/([^"]+)"',r'href="#\1"',s)
nav='<a href="#index">개요와 전체 목록</a>'+''.join(f'<h4>{html.escape(t)}</h4>'+''.join(f'<a href="#{d["path"]}">{html.escape(d["title"])}</a>' for d in ps) for k,t,ps in SECS)
arts=f'<article id="index"><h1>libex2 API 레퍼런스</h1>{conv(idx)}</article>'+''.join(f'<article id="{d["path"]}"><h1>{html.escape(d["title"])}</h1>{conv(page(d))}</article>' for d in PAGES)
css='''*{box-sizing:border-box}body{margin:0;font:14px/1.82 "Noto Sans KR","Malgun Gothic",sans-serif;color:#222;background:#fff}
nav{position:fixed;inset:0 auto 0 0;width:280px;overflow:auto;padding:16px;border-right:1px solid #ddd;background:#f8f8f8;font-size:13px;line-height:1.5}
nav a{display:block;padding:3px 0;color:#333;text-decoration:none;overflow-wrap:anywhere}nav a.on{color:#1a56b0;font-weight:700}nav h4{margin:16px 0 4px;font-size:13px}
main{margin-left:280px;padding:24px 32px;max-width:960px}article{display:none}article.on{display:block}h1{font-size:22px;line-height:1.4;margin:0 0 12px}h2{font-size:20px;margin:28px 0 8px}h3{font-size:17px;margin:22px 0 6px}
pre{overflow-x:auto;padding:12px;border:1px solid #ddd;background:#f6f7f8;line-height:1.5}code{font-family:"D2Coding",Consolas,monospace;font-size:13px}:not(pre)>code{background:#f0f1f3;padding:1px 4px}
table{border-collapse:collapse;width:100%}th,td{border:1px solid #ddd;padding:6px 10px;text-align:left;vertical-align:top}th{background:#f4f4f4;font-weight:600}dt{margin-top:8px}dd{margin:0 0 4px 20px}dd p{margin:2px 0}a{color:#1a56b0}
@media(max-width:760px){nav{position:static;width:auto;max-height:40vh;border:0;border-bottom:1px solid #ddd}main{margin:0;padding:16px}}'''
js='''function s(){var h=decodeURIComponent(location.hash.slice(1))||"index";if(!document.getElementById(h))h="index";document.querySelectorAll("article").forEach(function(a){a.classList.toggle("on",a.id===h)});document.querySelectorAll("nav a").forEach(function(a){a.classList.toggle("on",a.getAttribute("href")==="#"+h)});scrollTo(0,0)}addEventListener("hashchange",s);s()'''
open(os.path.join(OUT,'preview.html'),'w').write(f'<!DOCTYPE html>\n<html lang="ko"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>libex2 API 레퍼런스 미리보기</title><style>{css}</style></head><body><nav>{nav}</nav><main>{arts}</main><script>{js}</script></body></html>\n')
# 예제 컴파일
tmp=tempfile.TemporaryDirectory()
fl=subprocess.check_output('pkg-config --cflags cairo freetype2',shell=True,text=True).split()
def cc(d):
    f=os.path.join(tmp.name,d['path'].replace('/','_')+'.cpp')
    open(f,'w').write('#include "ex.h"\n#include <list>\n#line 1 "'+d['path']+'"\n'+d['ex']+'\n')
    r=subprocess.run(['g++','-std=c++17','-Wall','-Wno-unused-function','-fsyntax-only','-I'+LIBEX2,*fl,f],capture_output=True,text=True)
    return d['path'],r.returncode,r.stderr
bad=0
with cf.ThreadPoolExecutor(8) as ex:
    for p,c,e in ex.map(cc,PAGES):
        m=[l for l in e.split('\n') if l.startswith(p+':') and ('error' in l or 'warning' in l)]
        if c or m: bad+=1;print('##',p,c,*(m or e.split('\n')[:4]),sep='\n  ')
print('pages',len(PAGES)+1,'example problems',bad)
tmp.cleanup()
sys.exit(1 if bad else 0)
