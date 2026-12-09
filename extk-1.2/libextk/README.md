# libextk

`libextk`는 `libex2`의 위젯·그리기 기반 위에서 동작하는 C++17 UI 정적 라이브러리입니다. XML 화면을 앱에서 직접 읽거나 C++ 코드로 생성해 사용할 수 있습니다. 화면을 편집하고 미리 보는 GUI와 명령줄 도구는 별도 프로그램인 [extkbldr](../extkbldr/README.md)에서 제공합니다.

버튼, 목록, 슬라이더 등 표준 위젯은 부모 기준 좌표와 앵커로 배치합니다. 위젯마다 한 곳에 정의한 속성·이벤트 목록을 XML 검증, 위젯 생성, 빌더 속성 편집, 코드 생성에서 함께 사용합니다. 전체 목록은 [위젯 레퍼런스](../extkbldr/WIDGETS.md)에서 확인할 수 있습니다.

## 빌드

### Linux

저장소 루트에서 아래 명령을 실행합니다. 개발 패키지는 [저장소의 Linux 빌드 안내](../../README.md#빌드-linux)를 참고하세요.

```sh
cd extk-1.2
make CONF_X11=y -j"$(nproc)"
```

Linux x86-64에서는 `out/libextk_x11_x64.a`와 의존 라이브러리 `out/libex2_x11_x64.a`가 생성됩니다. 앱 소스에 `<et.h>`를 포함하고 `libextk`, `libex2`를 헤더 검색 경로에 추가합니다. X11 앱은 `-DCONF_X11`로 컴파일하고 오브젝트 파일 뒤에 `libextk`, `libex2`, 시스템 라이브러리 순서로 링크합니다.

`CONF_X11=y`를 생략하면 프레임버퍼용 아카이브(`out/libextk_fb0_x64.a`)가 생성됩니다. 이 빌드에서 `EtHost`는 `Headless` 모드로만 열 수 있습니다. XML 검증과 화면의 오프스크린 렌더링은 가능하지만 `EtHost`가 프레임버퍼에 창을 직접 표시하지는 않습니다.

### Windows

[Visual Studio 솔루션](../build-vs2026/extk-1.2-vs2026.sln)에서 `libextk`를 x64 Debug 또는 Release로 빌드하면 `libextk.lib`가 생성됩니다. 앱에서 `libextk.lib`, `libex2.lib`와 필요한 의존 라이브러리를 링크합니다. C++17, `/utf-8`, `WIN32` 설정의 예는 [extkbldr 프로젝트](../build-vs2026/extkbldr/extkbldr.vcxproj)를 참고하세요.

## 첫 화면 띄우기

다음 두 파일을 `extk-1.2/out/hello.xml`과 `extk-1.2/out/hello.cpp`로 저장합니다. XML의 `onClick`에 적은 이름을 `EtDoc::bind()`로 C++ 함수에 연결합니다.

```xml
<Screen w="640" h="360">
  <Resources>
    <Font id="body" file="../appdemo/res/font/NanumGothic.ttf" default="true"/>
  </Resources>
  <Label x="24" y="24" w="260" h="36" text="Hello, libextk!"/>
  <Button id="done" x="468" y="292" w="148" h="44"
          anchor="right,bottom" text="Close" onClick="doneClicked"/>
</Screen>
```

```cpp
#include <et.h>
#include <cstdio>

int main(int argc, char* argv[]) {
    EtHost host(argc, argv);
    if (!host.open("Hello libextk", 640, 360, EtHost::Resizable)) {
        return host.finish(1);
    }

    EtDoc doc;
    if (!doc.load("out/hello.xml", host.window())) {
        std::fputs(doc.report().c_str(), stderr);
        return host.finish(1);
    }
    doc.bind("doneClicked", [&host](EtWidget&, int32) { host.quit(); });
    return host.run();
}
```

빌드를 마친 Linux x86-64 X11 환경에서 `extk-1.2`를 기준으로 컴파일하고 실행합니다. 링크 옵션을 얻는 데 `pkg-config`가 필요합니다.

```sh
c++ -std=c++17 -DCONF_X11 -Ilibextk -Ilibex2 out/hello.cpp \
    out/libextk_x11_x64.a out/libex2_x11_x64.a \
    $(pkg-config --libs x11 cairo freetype2 libpng libjpeg) -pthread -lm \
    -o out/hello
./out/hello
```

창의 크기를 바꿔도 `Close` 버튼은 오른쪽과 아래쪽 간격을 유지합니다. 이 예제는 실행할 때 `out/hello.xml`을 읽으므로 화면만 바꿨다면 C++를 다시 컴파일할 필요가 없습니다. 위젯에 접근하려면 `doc.find("done")` 또는 `doc.get<EtButton>("done")`을 사용합니다.

## 화면을 앱에 넣는 방법

| 방식 | 사용하는 API 또는 도구 |
| --- | --- |
| 화면 하나를 실행 시 읽기 | `EtDoc::load()`로 `<Screen>`을 읽고 위젯을 생성합니다. 위젯을 만들지 않고 문서만 검사할 때는 `EtModel::parseFile()`과 `report()`를 사용합니다. |
| 화면을 C++ 코드로 생성 | `EtCodegen` 또는 `extkbldr gen`을 사용합니다. 생성되는 `*_ui.h/.cpp`와 사용자 콜백을 구현하는 파일은 분리됩니다. [코드 생성 안내](../extkbldr/README.md#생성-코드-사용) |
| 시작 화면과 대화상자 묶기 | `EtProject::load()`로 `<Project>`를 검증하고 `EtProjectView::build()`로 현재 창에 표시합니다. [설정 예제](../extkbldr/ui/settings-project/settings-demo.xml) |

프로젝트에는 시작 `Window` 하나와 `Dialog` 하나 이상을 선언합니다. `onClick` 링크로 대화상자를 열고 닫을 수 있으며, 한 번에 하나가 같은 네이티브 창 안에 모달로 표시됩니다. 화면 파일 경로는 프로젝트 XML을 기준으로, 폰트·이미지 경로는 각 화면 XML을 기준으로 해석합니다. 모듈별 리소스는 서로 격리됩니다.

`EtProjectView`를 표시하는 동안 원본 `EtProject`를 유지하고 수정하지 않습니다. 크기를 바꿀 수 있는 창에서는 `host.onResize`에서 `view.resize(w, h)`를 호출합니다. 프로젝트 링크에 연결된 위젯의 `onClick`에는 별도 핸들러를 지정할 수 없습니다. 그 외 일반 콜백은 `view.onModule`에서 `doc.bind()`로 연결합니다.

프로젝트가 아닌 여러 `EtDoc` 화면을 동시에 유지한다면, 각각 `EtModel`로 파싱한 뒤 `buildIsolated()`를 사용해 리소스를 분리할 수 있습니다. 일반 `load()`와 `build()`는 공유 리소스 레지스트리를 사용합니다. 설정 예제는 프로젝트 뷰를 호스트 창 전체에 붙입니다. 뷰를 하위 패널에 붙이는 경우, 모달 배경은 부모들에 의해 잘리고 실제로 보이는 프로젝트 영역 안에서만 포인터 입력을 차단합니다.

`EtProject::save()`는 화면과 매니페스트의 새 내용을 모두 준비한 뒤 교체합니다. 뒤쪽 파일의 교체에 실패하면 이미 바꾼 파일을 원본으로 복원합니다. 파일 시스템이 복원도 거부하면 오류와 복구에 필요한 경로를 확인해야 합니다. 여러 파일을 한 번에 기록하는 작업이므로 프로세스나 시스템이 갑자기 종료된 경우까지 원자적 저장을 보장하지는 않습니다.

Linux X11에서 프로젝트 예제를 독립 앱으로 만들려면 [extkbldr 빌드 및 실행](../extkbldr/README.md#빌드-및-실행-linux-x11)을 참고하세요.

## 주요 헤더

| 헤더 | 역할 |
| --- | --- |
| [`et.h`](et.h) | 아래 API를 한 번에 포함하는 통합 헤더 |
| [`etcore.h`](etcore.h), [`etwidget.h`](etwidget.h) | 위젯 클래스 및 속성 레지스트리, 리소스, 테마, 표준 위젯 |
| [`etxml.h`](etxml.h), [`etdoc.h`](etdoc.h) | XML 읽기·쓰기, 화면 검증과 런타임 위젯 생성 |
| [`etproject.h`](etproject.h), [`etprojectview.h`](etprojectview.h) | 프로젝트 검증과 모달 대화상자 실행 |
| [`etcodegen.h`](etcodegen.h) | 단일 화면의 C++ 코드 생성 |
| [`ethost.h`](ethost.h), [`etplat.h`](etplat.h) | X11·Win32 창과 이벤트 루프, 파일·경로 등 플랫폼 기능 |

## X11 화면 반영

`EtHost`의 X11 백엔드는 변경 영역을 화면 밖의 서버 Pixmap에 올린 뒤 `XCopyArea` 한 번으로 창에 복사합니다. 큰 `XPutImage` 요청이 여러 조각으로 나뉘더라도 전송 도중의 일부만 창에 보이지 않습니다. 창이 다시 노출되거나 크기가 바뀌면 전체 프레임을 올립니다. `appdemo`의 자체 `LcdOut` 경로와 Win32 백엔드는 이 변경의 대상이 아닙니다.

## 검증과 지원 범위

`extk-1.2`에서 아래 명령을 실행합니다. 첫 번째는 디스플레이 없이 XML 검증, 렌더링, 생성 코드, 위젯 및 프로젝트 회귀 테스트를 수행합니다. 두 번째는 실제 X11 창·`Screen`·캔버스의 크기 변경과 고정 창의 이벤트 설정을 확인합니다. 세 번째는 전체 프레임 업로드를 위아래로 나누고 중간과 완료 후의 창 픽셀을 비교하고, Xlib이 소켓에서 미리 읽어 큐에 둔 키 이벤트를 다른 X 입력 없이 처리하는지 확인합니다. X11 테스트는 `DISPLAY`가 설정된 세션에서 실행하며, 테스트 창은 다른 창에 가려지지 않아야 합니다. 크기 변경 테스트는 창 관리자가 요청을 허용해야 합니다.

```sh
make -C extkbldr CONF_X11=y test
make -C extkbldr CONF_X11=y test-x11
make -C libextk CONF_X11=y test-x11
```

XML 로더는 UI 문서에 필요한 부분만 지원하며 DTD와 네임스페이스를 해석하지 않습니다. 레이아웃은 좌표와 앵커 기반이며 표준 위젯에 일반 텍스트 입력란은 없습니다. 프로젝트는 네이티브 다중 창과 `Menu` 모듈을 지원하지 않습니다.

라이선스는 각 소스 파일 헤더의 SPDX 표기(`GPL-2.0+`)를 참고하세요.
