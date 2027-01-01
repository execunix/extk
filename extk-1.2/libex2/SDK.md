# libec2 소스 SDK

[English](SDK.en.md)

## 소스 묶음 만들기

Python 3.8 이상을 설치한 환경에서 `extk-1.2/`로 이동합니다.

`make install`과 별도로 다음 명령을 실행해 `pkg/sdk/libec2.zip`을 만듭니다.

```sh
make sdk-core
```

같은 경로에 파일이 있으면 덮어씁니다.
`OUTDIR`를 지정하면 그 디렉터리에 `libec2.zip`을 만듭니다.
파일명까지 바꾸려면 `libex2/core_sdk.py`의 `--output`에 원하는 ZIP 경로를 지정합니다.

Linux와 Windows용 코어 소스, 빌드 규칙, 헤드리스 시험, 이 안내서와 영문판,
저장소의 `LICENSE`와 `LICENSE-MIT`를 담습니다.
GUI와 사전 빌드한 바이너리는 제외합니다.

`<excu2.h>`는 `<exmodule.h>`와 `<explat.h>`를 포함합니다.
`ExModule::init()`은 Main Watch를 등록하고 `ExModule::fini()`는 등록을 해제합니다.
Linux에서 `init()`은 비어 있지 않은 `pathname`을 로그용으로 복사해 `fini()`까지 보관합니다.
이 경로에는 `max_path` 제한을 적용하지 않으며 널 문자가 들어 있으면 등록에 실패합니다.
Linux에서 빈 뷰를 넘기거나 Windows에서 호출하면 실행 파일의 전체 경로를 사용합니다.

`ExModule::getName()`은 확장자를 포함한 실행 파일명을 반환합니다.
`ExModule::getPath()`는 실행 파일이 있는 디렉터리를 반환합니다.
`ExModule::getFullPath()`는 파일명을 포함한 전체 경로를 반환합니다.
세 함수는 모두 `std::string_view`를 값으로 반환하며 등록 전에도 호출할 수 있습니다.
처음 조회에 성공하면 전체 경로를 캐시에 저장합니다.
반환한 뷰는 등록 해제 뒤에도 유효합니다.
디렉터리 뷰의 끝에는 널 문자가 없으므로 길이를 함께 사용합니다.

`ExModule::max_path`는 종료 널 문자를 포함한 경로 버퍼의 크기로 512바이트입니다.
Linux의 원본 경로나 Windows에서 UTF-8로 변환한 경로가 511바이트를 넘으면 조회에 실패합니다.
조회에 실패하면 세 함수 모두 빈 뷰를 반환하고 다음 호출에서 다시 조회합니다.

`ExPath::currentDirectory()`는 현재 작업 디렉터리를 조회합니다.
`ExPath::join()`은 플랫폼의 경로 구분자에 맞춰 경로를 결합합니다.

배포 전에 `REVIEW.json`에서 파일별 SHA-256과 소스의 SPDX 표시를 대조하고,
저작권과 기여 권한, 실제로 링크한 라이브러리의 배포 조건을 검토해주세요.
SPDX 목록이 비어 있으면 파일의 고지와 적용 조건을 별도로 확인합니다.
코어와 빌드 규칙은 MPL-2.0(`LICENSE`), `appdemo`에서 가져온 시험은 MIT(`LICENSE-MIT`)입니다.
이 목록은 권리 확인이나 별도의 이용 허가를 대신하지 않습니다.

## 압축을 푼 뒤

`libec2/`에서 GNU Make와 C++17 컴파일러로 빌드합니다.
Linux x86-64에서 다음 명령은 정적 라이브러리 `out/rel/libec2_linux_x64.a`를 만들고
코어 시험 네 개를 실행합니다.

```sh
make -C libex2 -f core.mk RELEASE_BUILD=y all test
```

Windows에서는 MSYS2 MINGW64 셸과 POSIX 스레드를 지원하는 MinGW-w64 컴파일러를 사용합니다.
결과 파일은 `out/rel/libec2_win32_x64.a`입니다.

```sh
make -C libex2 -f core.mk CONF_SDK=MSYS64 RELEASE_BUILD=y all test
```

묶음의 `libex2/excu/exthread.h`는 `ExThread`, `ExEvCnt`, `ExMutex`와 `ExAutoLock`을 제공합니다.
콘솔용 `ExWatch`는 워치를 깨우는 신호를 `ExEvCnt`에 누적합니다.
GUI 메시지와 모달 루프, 위젯 이벤트는 SDK에서 제외합니다.

앱은 `<excu2.h>`를 포함하고 모든 소스에 `-std=c++17 -DEX_CORE_ONLY -Ilibex2/excu`를 적용합니다.
정적 라이브러리 뒤에 `-pthread`를 붙입니다.
Windows에서는 컴파일할 때 `-DWIN32`를 지정하고 링크할 때 `-lws2_32`를 추가합니다.
64비트 원자 연산을 잠금 없이 지원하는 대상이 필요합니다.
Linux에서 `-DIOMUX_PPOLL`을 사용하면 라이브러리와 앱에 같은 옵션을 적용해주세요.
