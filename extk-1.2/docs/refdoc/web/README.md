# 그누보드용 EXTK 한영 레퍼런스

[English](README.en.md)

`extk-refdoc-web.zip`을 풀고 `refdoc/index.html`을 브라우저에서 열어보면 됩니다. 웹 서버 없이도 한영 API 레퍼런스와 앱 설명서, 코드, 그림을 볼 수 있습니다. 게시판이나 GitHub 소스 링크를 열려면 인터넷 연결이 필요합니다.

| 항목 | 한국어 시작 파일 | 영어 시작 파일 |
| --- | --- | --- |
| API 레퍼런스 | `refdoc/ko/api/index.html` | `refdoc/en/api/index.html` |
| APP 예제 | `refdoc/ko/app/index.html` | `refdoc/en/app/index.html` |

게시글에서 `EtButton.html`처럼 이전 API 이름을 쓴 링크를 열면 같은 언어의 새 문서로 이동합니다.
생성기는 `docs/refdoc/web/redirects.py`의 이름 변경 목록에 따라 이전 주소에 이동 안내 페이지를 만듭니다.

- 고정 링크는 한국어로 열립니다. 오른쪽 위에서 언어를 바꾸면 같은 문서의 대응하는 절로 이동합니다. 상단에서 API와 APP을 오갈 때는 선택한 언어를 유지합니다.
- API 메뉴의 `libec2 / libex2`에는 콘솔 앱과 UX 앱이 공통으로 쓰는 API 문서를 모았습니다. `ExWatch`의 모달 루프처럼 공통 문서에 나오는 UX 전용 기능은 각 항목의 **Library**에서 확인하면 됩니다. `libex2 · UX`는 위젯과 화면 처리 등 UX 전용 기능을, `libextk`는 공용 위젯과 툴킷을 다룹니다.
- 본문 위와 아래의 화살표로 같은 분야의 이전·다음 문서를 엽니다. 긴 문서에서는 위쪽의 **맨 아래로**와 아래쪽의 **맨 위로**를 눌러 양 끝을 오갈 수 있습니다.
- PC에서는 왼쪽 20%에 검색창과 하위 링크, 가운데 60%에 본문을 표시합니다. 오른쪽 20%는 광고를 위해 `#extk-ad-right`로 비워 둡니다.
- 화면 너비가 849px 이하이면 왼쪽 메뉴 버튼으로 하위 링크를 엽니다. 광고 영역이 사라지고 본문이 화면 너비를 모두 차지합니다. 긴 코드와 표는 각 영역 안에서 가로로 스크롤할 수 있습니다.
- `/`를 누르면 클래스, 함수, 앱이나 절 이름을 검색할 수 있습니다. 본문 그림을 누르면 원본이 열립니다.

## 앱별 코드 해설

APP 예제에서 앱 이름을 누르면 사용법과 코드 해설 목차가 열립니다. 왼쪽 메뉴에서 읽을 편을 고르거나 검색창에 앱 이름이나 주제를 입력하면 됩니다. 목차로 돌아가려면 본문 위의 경로에서 앱 이름을 누르면 됩니다.

코드 해설 원고는 `refdoc/ko/app/`와 `refdoc/en/app/`에 `appdemo-01.md`처럼 앱 이름과 두 자리 번호로 저장해주세요. 첫 제목은 `# appdemo 01 · 실행 준비와 첫 화면`처럼 씁니다. 앱 설명서에 새 글의 링크를 추가하고 두 언어의 제목 단계와 순서를 맞춰주세요. 마지막 문단에는 이전 글, 앱 목차, 다음 글 링크를 차례로 둡니다. 01편의 이전 글 링크와 마지막 편의 다음 글 링크는 앱 색인(`README.md`)으로 연결해주세요. 생성기는 번호와 목차, 이동 링크를 검사한 후 각 앱의 설명서 다음에 코드 해설을 번호순으로 배치합니다.

## 그누보드에 게시하기

배포 파일 중 `refdoc/`만 정적 웹 문서입니다. `theme/refdoc-links.patch`는 EXTK.API에서 사용하는 그누보드 `theme/basic`의 변경 사항입니다. 기존 게시글, 메뉴 설정, 데이터베이스는 변경하지 않습니다.

1. 그누보드의 `theme/basic/head.php`, `theme/basic/extk-layout.lib.php`, `theme/basic/css/extk-layout.css`와 기존 `refdoc/`이 있으면 웹 공개 경로 밖에 백업해주세요.
2. 아래 예시에서 `bundle`을 ZIP을 푼 절대 경로로 바꿔주세요. Linux에서 `theme/basic/`이 있는 그누보드 설치 폴더로 이동해 패치 적용 여부를 확인해주세요. 충돌이 있으면 먼저 운영 테마의 차이를 확인해주세요.

   ```sh
   bundle=/srv/releases/extk-refdoc-web
   patch --dry-run --fuzz=0 -p1 < "$bundle/theme/refdoc-links.patch"
   ```

3. 압축을 푼 `refdoc/` 폴더를 그누보드 설치 폴더 바로 아래에 배치해주세요. 기존 배포본을 갱신할 때는 전체 폴더를 새 버전으로 교체해주세요. `/board/refdoc/ko/api/index.html`과 `/board/refdoc/ko/app/index.html`을 먼저 열어보면 됩니다.
4. 첫 설치 시 같은 작업 폴더에서 패치를 적용해주세요. 이후 문서만 갱신할 때는 패치를 다시 적용할 필요가 없습니다.

   ```sh
   patch --fuzz=0 -p1 < "$bundle/theme/refdoc-links.patch"
   php -l theme/basic/extk-layout.lib.php
   php -l theme/basic/head.php
   ```

5. 게시판 홈을 새로 고쳐 PC의 왼쪽 게시판 목록 아래와 모바일의 공지사항 바로 아래에 두 링크가 표시되는지 확인해주세요. 공지사항을 표시할 수 없는 모바일 환경에서는 게시판 목록 끝에 링크가 나옵니다. 두 링크에서 세부 문서와 언어를 바꿔 보고 상단 EXTK.API 로고로 게시판에 돌아가보면 됩니다.

변경을 되돌리려면 같은 폴더에서 다음 명령으로 패치를 역적용한 뒤 백업해 둔 문서 폴더를 복원해주세요. 패치 적용 중 일부 파일만 변경된 경우에는 백업한 원본 파일을 복원해주세요.

```sh
patch --dry-run -R --fuzz=0 -p1 < "$bundle/theme/refdoc-links.patch"
patch -R --fuzz=0 -p1 < "$bundle/theme/refdoc-links.patch"
```

## 저장소에서 다시 생성하기

Linux의 저장소 `extk-1.2/`에서 Python 3.10 이상을 사용합니다. Python 패키지는 생성할 때만 사용합니다.

```sh
python3 -m venv out/refdoc-venv
out/refdoc-venv/bin/python -m pip install -r docs/refdoc/web/requirements.txt
out/refdoc-venv/bin/python docs/refdoc/web/build.py --zip
```

`docs/refdoc/ko/`와 `docs/refdoc/en/` 아래의 `api/`, `app/` 원고와 이미지를 읽고 한영 파일과 제목 구조, 내부 링크, 그림, 번역된 절의 위치를 검사합니다. 검사에 성공하면 `out/refdoc/`을 교체합니다. `--zip`을 지정하면 `out/extk-refdoc-web.zip`도 만듭니다. 별도 검사는 `python3 docs/refdoc/web/check.py`로 실행합니다.

레퍼런스에서 소개 글을 누르면 같은 언어의 게시글 목록에 기록한 게시판 주소가 열립니다.
[한국어 목록](../../extk.api/intro/README.md)과 [영어 목록](../../extk.api/intro/en/README.md)은
게시 상태를 따로 관리합니다.
목록의 01~30번은 게시 순서이며, 생성기는 파일명으로 글을 찾아 게시판 주소를 읽습니다.
01~28번은 게시판 주소가 원고의 탐색 링크와 일치하는지 확인합니다.
29번 `ref-api.md`와 30번 `ref-app.md`는 목록에만 게시판 주소를 기록합니다.
게시 전 원고나 특정 절을 가리키는 링크는 공개 저장소의 `main`으로 연결합니다.
이때 절의 위치도 유지합니다.

`extkbldr` 한영 설명서의 선택 행 예제는 배포본의 `refdoc/examples/selection.xml`을 엽니다.
검사기는 두 링크를 확인하고 예제 내용을 `extk-1.2/extkbldr/test/selection.xml`과 비교합니다.

그 밖의 소스 파일과 디렉터리 링크는 공개 저장소의 `main`을 가리킵니다.
생성기는 파일에 `blob/main/`, 디렉터리에 `tree/main/`을 사용합니다.
검사기는 이 주소 형식을 확인하며 외부 사이트에는 접속하지 않습니다.

번역을 편집할 때는 양쪽의 파일명, 제목 순서와 단계를 맞춰주세요. 앱을 추가할 때는 두 앱 색인의 표와 `build.py`의 `APPS`에 미리 보기 이미지도 함께 등록해주세요.
