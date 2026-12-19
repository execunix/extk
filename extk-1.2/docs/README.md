# EXTK 문서

| 폴더 | 내용 | 게시하는 곳 |
|---|---|---|
| [api/](api/) | libex2 함수·타입별 API 레퍼런스 (QNX 스타일) | api.execunix.net의 `apidoc/` |
| [app/](app/) | 라이브러리 개요와 주제별 안내 글 | www.execunix.net 블로그 |
| [../appdemo2/doc/](../appdemo2/doc/README.md) | appdemo2 예제로 배우는 libex2 사용 유형 | EXTK.API 게시판 |

작성 기준은 [AGENTS.md](../AGENTS.md)에 있습니다.

## api: API 레퍼런스

| 파일 | 내용 |
|---|---|
| [preview.html](api/preview.html) | 브라우저에서 바로 여는 전체 미리보기. 서버에는 올리지 않습니다. |
| [pages/libex2/](api/pages/libex2/) | 본문 HTML. `index.html`은 개요와 전체 목록입니다. |
| [_tree.libex2.php](api/_tree.libex2.php) | 왼쪽 트리 메뉴 |
| [tools/](api/tools/) | 원고(`src_*.py`)와 생성 스크립트(`build.py`). 서버에는 올리지 않습니다. |

위의 HTML과 메뉴는 생성된 파일이므로 직접 고치지 마세요. 원고를 고친 뒤 `extk-1.2` 폴더에서 다음 명령을 실행하면 모두 다시 만들고 예제의 문법도 검사합니다(Linux).

```sh
python3 docs/api/tools/build.py
```

서버에 적용하는 방법은 다음과 같습니다.

1. `pages/libex2/`와 `_tree.libex2.php`를 서버의 `apidoc/` 아래에 같은 구조로 올립니다.
2. 처음 한 번만 서버의 `apidoc/_tree.php` 목록에 `include __DIR__.'/_tree.libex2.php',`를 추가합니다.

## app: 개요와 안내 글

| 문서 | 내용 |
|---|---|
| [libex2-api.html](app/libex2-api.html) | 클래스별 API 개요와 앱 골격 |
| [appdemo-guide.html](app/appdemo-guide.html) | appdemo 빌드, 실행, 화면과 소스 구성 |
| [excallback-guide.html](app/excallback-guide.html) | ExCallback 설계와 Photon, Qt 비교 |
| [exwatch-guide.html](app/exwatch-guide.html) | Windows/Linux 공용 이벤트 루프와 동기화 |
| [exrender-guide.html](app/exrender-guide.html) | 영역 기반 컬링과 그리기 최적화 |
| [exwidget-tree-guide.html](app/exwidget-tree-guide.html) | 위젯 계층 트리 구조와 성능 비교 |
| [mkcore-build-guide.html](app/mkcore-build-guide.html) | mkcore 빌드 시스템 |

그림은 [app/images/](app/images/)에 둡니다. 저장소 첫 화면의 README도 이 그림을 사용하므로 이름을 바꿀 때 함께 고칩니다.
