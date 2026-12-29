# extkbldr 05 · 프로젝트 링크와 모달 대화상자

[extkbldr](extkbldr.md) · [앱 색인](README.md) · [English](../../en/app/extkbldr-05.md)

## 개요

[설정 예제](../../../../extkbldr/ui/settings-project/settings-demo.xml)에서 오른쪽 위의 **설정 열기**를 누르면 배경이 어두워지고 가운데 설정 팝업으로 포커스가 이동합니다. **알림 받기**를 끄고 배경의 **일반 콜백 예제**를 눌러보면 됩니다. **닫기**로 팝업을 닫은 뒤 설정을 다시 열어주세요.

**핵심 요약**

- `ExProject::load()`가 모듈을 읽고 `validLink()`가 출발 위젯과 링크 방향을 검사합니다.
- `ExProjectView`는 클릭 콜백에서 화면과 위젯의 수명, 활성 모듈을 확인한 뒤 `openDialog()`로 모달 대화상자를 엽니다.
- 대화상자는 열 때마다 모듈에서 새로 만들어지므로, 선택한 값을 유지하려면 앱이 값을 보관해야 합니다.

## 시작 화면에서 대화상자로 이동하기

Linux X11에서 `extk-1.2/`를 기준으로 실행해주세요. 첫 명령 결과에서 모듈 2개와 링크 2개를 확인합니다.

```sh
bin=./out/dbg/extkbldr_x11_x64_a.bin
project=extkbldr/ui/settings-project/settings-demo.xml
"$bin" check "$project"
"$bin" preview "$project"
```

![어두워진 시작 화면 위의 설정 대화상자와 첫 번째 체크 상자에 표시된 포커스](img/extkbldr-settings-dialog.png)

배경을 클릭해도 시작 화면의 버튼이 동작하지 않습니다. 닫고 다시 열면 **알림 받기**는 켜지고 **도움말 표시**는 꺼집니다. 대화상자를 열 때마다 모듈에서 새 화면을 만들기 때문입니다. 사용자가 선택한 값을 다음에도 표시하려면 앱에서 값을 보관하고 화면이 열릴 때 반영해야 합니다.

## 어떤 파일에서 동작이 결정될까요?

| 파일 | 보관하는 정보 | 재현할 동작 |
| --- | --- | --- |
| [settings-demo.xml](../../../../extkbldr/ui/settings-project/settings-demo.xml) | 시작 모듈 `main`과 두 `Link` | `main.btnSettings`가 `settings`를 열고 `settings.btnClose`가 닫습니다. |
| [main.xml](../../../../extkbldr/ui/settings-project/main.xml) | 800 × 480 시작 화면 | `btnSettings`는 프로젝트 링크를 사용하고 `btnAction`에는 `showMessage`라는 함수 이름이 있습니다. |
| [settings.xml](../../../../extkbldr/ui/settings-project/settings.xml) | 440 × 264 화면과 두 체크 상자 | `chkNotifications`만 `checked="true"`로 시작합니다. |

[ExProject::load()](../../../../libex2/exux/exproject.cpp)가 각 모듈의 모델을 읽고 `validLink()`가 출발 위젯 ID와 클릭 지원 여부를 확인합니다. 열기 링크는 `Window`에서 `Dialog`로 향해야 합니다. 닫기 링크는 `Dialog`에서만 쓰며 대상이 없습니다. 같은 버튼에 일반 `onClick` 함수와 링크를 중복 지정하면 검사에서 거부됩니다.

## 클릭 처리와 포커스 수명

1. [ExProjectView::build()](../../../../libex2/exux/exprojectview.cpp)가 부모 아래에 `stage`를 만들고 시작 화면의 `ExDoc`을 붙입니다. `State::bindLinks()`는 현재 모듈의 출발 위젯에 `ExEvent::Click` 콜백을 등록합니다.
2. 클릭이 오면 콜백은 화면이 아직 연결되어 있는지, 위젯이 파괴되지 않았는지, 활성 모듈의 링크인지 검사합니다. `activeDialog`가 비어 있을 때만 시작 모듈의 링크를 받습니다.
3. `openDialog()`는 콤보 팝업을 닫고 배경을 덮는 `ExDialog`를 만듭니다. 그 아래 새 `ExDoc`을 만들고 링크를 연결한 뒤 모달 입력을 시작합니다. 이 과정에서 다른 콜백이 대화상자를 바꾸면 `dialogRevision`이 달라져 이전 열기 작업을 중단합니다.
4. `closeDialog()`가 호출되면 `closeMountedDialog()`가 활성 ID를 지우고 배경을 파괴합니다. 삭제 알림이 끝날 때까지 지역 변수에 문서를 유지합니다. 모달 처리가 풀리면 다시 배경 화면을 조작할 수 있습니다.

## 화면 크기와 이벤트 결과 확인하기

`resizeDialog()`는 가로와 세로를 각각 부모 크기 이하로 제한하고 남는 공간을 둘로 나눕니다. 800 × 480에서는 왼쪽 위가 `((800−440)/2, (480−264)/2) = (180, 108)`입니다. 윈도우를 줄이면 배경과 대화상자의 위치를 다시 계산합니다.

편집기로 프로젝트를 열고 `Ctrl+T`를 눌러주세요. [buildProjectTest()](../../../../extkbldr/src/editwin.cpp)는 일반 콜백과 링크를 구분해 상태 줄에 서로 다른 메시지를 표시합니다. **일반 콜백 예제**를 누르면 `showMessage`가, **설정 열기**를 누르면 `main.btnSettings`와 대상 `settings`가 나타납니다. 대화상자를 열기 전후에 어떤 위젯을 찾을 수 있는지는 [프로젝트 시험 코드](../../../../extkbldr/test/project_main.cpp)에서 확인하면 됩니다.

## 마치며

XML 링크로 설정 대화상자를 열고 닫을 수 있습니다. 대화상자를 열 때마다 모듈에서 화면을 새로 만듭니다. 이전에 선택한 값을 유지하려면 앱에서 그 값을 저장하고 복원해야 합니다.

다음 글에서는 프로젝트에서 코드를 생성하고 빌드해 실행하는 과정을 살펴봅니다. 읽어 주셔서 감사합니다.

[이전 · 04](extkbldr-04.md) · [앱 목차](extkbldr.md) · [다음 · 06](extkbldr-06.md)
