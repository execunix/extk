# appdemo2 05 · 한글 이름 편집과 저장 충돌

[appdemo2](appdemo2.md) · [앱 색인](README.md) · [English](../../en/app/appdemo2-05.md)

## 개요

**두 윈도우에서 서로 다른 사용자를 편집해도 두 번째로 저장할 때 충돌이 생길 수 있습니다.** 한글 이름을 입력해 사용자를 한 명 추가한 뒤, 편집한 목록이 언제 파일에 저장되는지 확인합니다.

**핵심 요약**

- `ExHangulInput`이 화면 자판의 자모를 조합합니다. 이름 입력란은 확정한 글자와 조합 중인 글자를 따로 보관합니다.
- 편집기에서 **저장**을 누르면 편집한 행만 사용자 리스트뷰에 반영됩니다. 리스트뷰에서도 **저장**을 눌러야 설정 파일이 바뀝니다.
- 사용자 목록을 수정한 뒤 저장할 때 `saveEnv()`는 파일을 잠그고 최신 목록을 읽습니다. 최신 목록이 처음 읽은 목록과 편집본 모두와 다르면 `saveEnv()`가 `UserConflict`를 반환합니다.

## 같은 설정으로 두 윈도우 열기

Linux x86-64의 X11 세션에서 `extk-1.2/`의 [앱 실행 안내](appdemo2.md#examples)에 따라 디버그 빌드를 준비해주세요. 터미널 A와 B에서 같은 `appdemo2.ini`를 사용합니다.

1. A에서 `extk-1.2/`로 이동해 `realpath out/dbg/appdemo2_x11_x64_a.bin`으로 절대 경로를 확인해주세요. `mktemp -d`로 빈 디렉터리를 한 번만 만들어주세요.
2. 두 터미널 모두 `cd`로 **같은 디렉터리**에 들어가 위 절대 경로로 실행해주세요. 양쪽에 `user`를 입력해 `Demo User` 한 명만 있는지 확인해주세요.
3. A에서 **추가**, B에서 `Demo User`의 **편집**을 눌러주세요. B의 역할 버튼으로 `Operator`를 `Observer`로 바꾸고 저장하기 전에 A로 돌아가주세요.

## 이름 한 글자를 두 가지 방법으로 지우기

A의 이름 필드에서 F6으로 **두벌식**을 선택하고 화면 자판의 ㅎ, ㅏ, ㄴ, ㄱ, ㅡ, ㄹ(영문 `gksrmf`)을 눌러주세요. 마지막 글자에 밑줄이 있는 상태에서 지우기를 한 번 누르면 `한그`가 됩니다. ㄹ을 다시 누르고 End로 조합을 확정한 뒤 Backspace를 누르면 `한`이 남습니다. ㄱ, ㅡ, ㄹ을 다시 입력해주세요.

영문과 두벌식은 키 배치가 같아 전환할 때 키의 위치를 유지하고 글자와 선택 표시를 바꿉니다. 천지인으로 바꾸거나 천지인에서 다른 모드로 전환하면 [`WgtUserEdit::setMode()`](../../../../appdemo2/src/view/wgtuseredit.cpp)가 `layoutKeys()`로 문자 키만 다시 배치합니다.

[`WgtUserEdit::inputCharacter()`](../../../../appdemo2/src/view/wgtuseredit.cpp)는 자모 하나를 [`ExHangulInput::inputJamo()`](../../../../libex2/exux/exhangulinput.cpp)에 넘깁니다. `dispatch()`가 보낸 글자를 `NameField::textInput()`이 받습니다. 확정한 글자(`Commit`)는 UTF-8 문자열 `draft_name`에 넣고, 조합 중인 글자(`Preedit`)는 `preview`에 두어 커서 위치에 그립니다.

입력 중인 초성과 뒤에 있던 중성이 한 글자로 합쳐지면 밑줄은 그 글자 전체를 덮습니다. 조합 끝의 커서는 글자 뒤에 있으므로 확정해도 위치가 바뀌지 않습니다.

`backspace()`는 조합 중이면 한 단계를 되돌립니다. 확정 후에는 [`exPrevGrapheme()`](../../../../libex2/exux/extextlayout.cpp)으로 이전 문자 경계를 찾아 그 구간의 바이트를 지웁니다. [이름 검증](../../../../appdemo2/src/env.cpp)은 출력 가능한 ASCII와 지원하는 한글 자모·완성형을 합해 32개 코드 포인트까지 허용합니다. 공백만 입력한 이름은 저장할 수 없습니다.

## 편집기와 리스트뷰에서 차례로 저장하기

A의 편집기에서 **저장**을 누르면 `save()`가 조합을 확정합니다. 앞뒤 공백을 뺀 이름과 역할을 [`UserProfile`](../../../../appdemo2/src/env.h)에 담습니다. [`editProfile()`](../../../../appdemo2/src/view/wgtuserlistpopup.cpp)이 `draft`에 한 건을 추가하고 `refreshRows()`가 새 항목을 선택합니다. 여기서 리스트뷰의 **취소**를 누르면 추가한 이름도 사라집니다.

이번에는 A의 사용자 리스트뷰에서도 **저장**을 눌러주세요. `askModal()`이 `profiles.swap(draft)`로 목록을 넘기고 [`WndMain::showUserList()`](../../../../appdemo2/src/view/wndmain.cpp)가 `env.users`와 편집본을 교환합니다. 상태 바에서 두 명이 저장됐는지 확인한 다음 B의 편집기와 리스트뷰에서 차례로 저장해주세요.

## 두 번째 저장의 결과 판정하기

[`saveEnv()`](../../../../appdemo2/src/env.cpp)는 `appdemo2.ini.lock`을 잠그고 최신 설정을 다시 읽습니다. B의 `sameProfiles()`는 세 목록을 비교할 때 사용자 순서와 이름, 역할이 모두 일치하는지 검사합니다.

| B에서 본 목록 | 첫 번째 사용자 | 두 번째 사용자 |
| --- | --- | --- |
| 시작할 때의 `saved_local.users` | Demo User · Operator | 없음 |
| B의 `current.users` | Demo User · Observer | 없음 |
| A가 기록한 `latest.users` | Demo User · Operator | 한글 · Operator |

B도 목록을 수정했습니다. 디스크의 최신 목록이 B의 편집 전 목록과 편집본 모두와 달라 `UserConflict`가 반환됩니다. B는 최신 목록을 불러옵니다. B에서 사용자 리스트뷰를 다시 열어 `한글`을 확인한 뒤 역할을 다시 바꿔 저장해주세요. 파일 오류인 `Error`이면 B는 교환해 둔 이전 목록을 복원합니다. 작업 디렉터리에 잠금 파일과 임시 파일을 만들 수 있는지 확인해주세요.

## 마치며

사용자 한 명만 수정해도 저장할 때는 목록 전체를 비교합니다. 파일에 이미 편집본과 같은 목록이 있으면 충돌이 발생하지 않습니다. 충돌이 나면 리스트뷰를 다시 열고 최신 목록에 변경 사항을 다시 적용하면 됩니다.

다음 글에서는 입력 녹화와 재생 검증을 살펴봅니다. 읽어 주셔서 감사합니다.

[이전 · 04](appdemo2-04.md) · [앱 목차](appdemo2.md) · [다음 · 06](appdemo2-06.md)
