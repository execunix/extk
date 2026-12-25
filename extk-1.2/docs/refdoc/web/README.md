# 그누보드용 EXTK 한영 레퍼런스

`extk-refdoc-web.zip`을 풀고 `refdoc/index.html`을 브라우저에서 열어 보세요. 웹 서버 없이도 두 언어의 API와 앱 설명서, 코드, 그림을 볼 수 있습니다. 게시판과 GitHub 소스 링크는 인터넷에 연결되어 있을 때 열립니다.

| 항목 | 한국어 시작 파일 | 영어 시작 파일 |
| --- | --- | --- |
| API 레퍼런스 | `refdoc/ko/api/index.html` | `refdoc/en/api/index.html` |
| APP 예제 | `refdoc/ko/app/index.html` | `refdoc/en/app/index.html` |

- 고정 링크는 한국어로 열립니다. 오른쪽 위에서 언어를 바꾸면 같은 문서의 해당 절로 이동합니다. 상단에서 API와 APP을 오갈 때는 선택한 언어를 유지합니다.
- 본문 위와 아래의 화살표로 같은 분야의 이전·다음 문서를 엽니다. 긴 문서에서는 위쪽의 **맨 아래로**와 아래쪽의 **맨 위로**를 눌러 양 끝을 오갈 수 있습니다.
- PC에서는 왼쪽 20%에 검색창과 하위 링크, 가운데 60%에 본문을 표시합니다. 오른쪽 20%는 광고를 위해 `#extk-ad-right`로 비워 둡니다.
- 너비가 849px 이하이면 왼쪽 메뉴 버튼으로 하위 링크를 열 수 있습니다. 광고 영역을 숨기고 본문이 화면 너비를 사용합니다. 긴 코드와 표는 그 영역 안에서 가로로 스크롤할 수 있습니다.
- `/`를 누르면 클래스, 함수 또는 앱과 절 이름을 검색할 수 있습니다. 본문 그림을 누르면 원본을 볼 수 있습니다.

## 앱별 상세 문서

APP 예제에서 앱 이름을 누르면 사용법과 여섯 장의 목차가 열립니다. 왼쪽 메뉴에서 장 번호와 제목을 선택하거나 검색창에 앱 이름 또는 주제를 입력하면 됩니다. 장을 읽다가 상단 경로의 앱 이름을 누르면 그 앱의 목차로 돌아갑니다.

상세 원고는 `refdoc/ko/app/`와 `refdoc/en/app/`에 `appdemo-01.md`처럼 앱 이름과 두 자리 번호로 저장해주세요. 첫 제목은 `# appdemo 01 · 실행 준비와 첫 화면`처럼 씁니다. 각 앱의 원래 설명서에서 새 장을 연결하고 두 언어의 제목 단계와 순서를 맞춰 주세요. 마지막 문단에는 이전 장, 앱 목차, 다음 장 링크를 차례로 둡니다. 첫 장의 이전 링크와 마지막 장의 다음 링크는 앱 색인(`README.md`)으로 연결해주세요. 생성기는 번호와 목차, 이동 링크를 검사한 후 각 앱의 설명서 다음에 상세 문서를 번호순으로 배치합니다.

## 그누보드에 게시하기

배포 파일 중 `refdoc/`만 정적 웹 문서입니다. `theme/refdoc-links.patch`는 EXTK.API에서 사용하는 그누보드 `theme/basic`의 변경 사항입니다. 기존 게시글, 메뉴 설정, 데이터베이스는 변경하지 않습니다.

1. 그누보드의 `theme/basic/head.php`, `theme/basic/extk-layout.lib.php`, `theme/basic/css/extk-layout.css`와 기존 `refdoc/`이 있으면 웹 공개 경로 밖에 백업해주세요.
2. 아래 예시에서 `bundle`을 ZIP을 푼 절대 경로로 바꾸세요. Linux에서 `theme/basic/`이 있는 그누보드 설치 폴더로 이동해 패치 적용 여부를 확인해주세요. 충돌이 있으면 먼저 운영 테마의 차이를 확인해주세요.

   ```sh
   bundle=/srv/releases/extk-refdoc-web
   patch --dry-run --fuzz=0 -p1 < "$bundle/theme/refdoc-links.patch"
   ```

3. 압축을 푼 `refdoc/` 폴더를 그누보드 설치 폴더 바로 아래에 배치해주세요. 기존 배포본을 갱신할 때는 전체 폴더를 새 버전으로 교체해주세요. `/board/refdoc/ko/api/index.html`과 `/board/refdoc/ko/app/index.html`을 먼저 열어 보세요.
4. 첫 설치 시 같은 작업 폴더에서 패치를 적용해주세요. 이후 문서만 갱신할 때는 패치를 다시 적용할 필요가 없습니다.

   ```sh
   patch --fuzz=0 -p1 < "$bundle/theme/refdoc-links.patch"
   php -l theme/basic/extk-layout.lib.php
   php -l theme/basic/head.php
   ```

5. 게시판 홈을 새로 고쳐 PC의 왼쪽 게시판 목록 아래와 모바일의 공지사항 바로 아래에 두 링크가 표시되는지 확인해주세요. 공지사항을 표시할 수 없는 모바일 환경에서는 게시판 목록 끝에 링크가 나옵니다. 두 링크에서 세부 문서와 언어를 바꿔 보고 상단 EXTK.API 로고로 게시판에 돌아가 보세요.

변경을 되돌리려면 같은 폴더에서 다음 명령으로 패치를 역적용한 뒤 백업해 둔 문서 폴더를 복원해주세요. 패치 적용 중 일부 파일만 변경된 경우에는 백업한 원본 파일을 복원해주세요.

```sh
patch --dry-run -R --fuzz=0 -p1 < "$bundle/theme/refdoc-links.patch"
patch -R --fuzz=0 -p1 < "$bundle/theme/refdoc-links.patch"
```

## 저장소에서 다시 생성하기

Linux의 저장소 `extk-1.2/`에서 Python 3.10 이상과 Git을 사용합니다. Python 패키지는 생성할 때만 사용합니다.

```sh
python3 -m venv out/refdoc-venv
out/refdoc-venv/bin/python -m pip install -r docs/refdoc/web/requirements.txt
out/refdoc-venv/bin/python docs/refdoc/web/build.py --zip
```

`docs/refdoc/ko/`와 `docs/refdoc/en/` 아래의 `api/`, `app/` 원고와 이미지를 읽고 한영 파일과 제목 구조, 내부 링크, 그림, 번역된 절의 위치를 검사합니다. 검사에 성공하면 `out/refdoc/`을 교체합니다. `--zip`을 지정하면 `out/extk-refdoc-web.zip`도 만듭니다. 별도 검사는 `python3 docs/refdoc/web/check.py`로 실행합니다.

한영 레퍼런스에서 `extk.api/intro/`의 원고로 연결하면 웹페이지에서는 해당 EXTK.API 게시글이 열립니다. `appdemo2-01.md`부터 `appdemo2-11.md`까지는 게시글 8~18번에 순서대로 대응합니다. `libex2-01.md`부터 `libex2-07.md`까지는 게시글 1~7번에 대응합니다. `ref-api.md`와 `ref-app.md`는 각각 게시글 19번과 20번에 대응합니다. 생성기는 두 문서의 게시글 주소를 [게시글 목록](../../extk.api/intro/README.md)에서 확인하고 연재 글의 주소는 각 원고에서 확인합니다. 특정 절로 연결할 때는 절의 위치를 유지하도록 GitHub 링크를 사용합니다.

소스 링크에는 기본적으로 두 언어의 원고 경로에 마지막으로 커밋한 Git 리비전을 사용합니다. 그 커밋이 GitHub에 공개되었는지 확인해주세요. 다른 공개 버전에 연결하려면 생성할 때 `--revision`에 40자리 커밋 ID를 지정해주세요. 외부 사이트의 응답은 검사하지 않습니다.

번역을 편집할 때는 양쪽의 파일명, 제목 순서와 단계를 맞춰 주세요. 앱을 추가할 때는 두 앱 색인의 표와 `build.py`의 `APPS`에 미리 보기 이미지도 함께 등록해주세요.
