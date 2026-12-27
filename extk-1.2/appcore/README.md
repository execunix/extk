# appcore

appcore는 [libec2](../libex2/CORE.md)의 이벤트 처리와 통신을 검증하는 콘솔 앱입니다.
자체 시험은 한 프로세스에서 실행합니다.
서버와 클라이언트를 따로 실행하면 다른 프로세스나 장치와 통신할 수 있습니다.
서버에 [appdemo](../docs/refdoc/ko/app/appdemo.md#appcore)를 연결하면 `libex2`로 만든
화면에서 송수신 건수와 왕복 시간을 확인할 수 있습니다.

[사용법](../docs/refdoc/ko/app/appcore.md) · [Manual](../docs/refdoc/en/app/appcore.md) ·
[상세 설계](SDD.md) · [TCP 왕복 코드 해설](../docs/refdoc/ko/app/appcore-01.md)

## 빌드와 자체 시험

Linux x86-64에서 `extk-1.2/`로 이동해 실행합니다.
C++17과 POSIX 스레드를 지원하는 GCC가 필요합니다.
`make appcore`는 앱과 코어 정적 라이브러리를 빌드합니다.

```sh
make test-appcore
```

Windows의 MSYS2 셸에서는 `extk-1.2/`에서 다음 명령을 실행합니다.
`CONF_SDK=MSYS64`는 MSYS2의 `/mingw64/bin/`에서 GCC와 빌드 도구를 선택합니다.

```sh
make CONF_SDK=MSYS64 test-appcore
```

MSYS2를 `C:\home\bin\msys64`에 설치했다면 PowerShell에서도 `extk-1.2/`에서
다음 명령으로 자체 시험과 통합 시험을 실행할 수 있습니다.

```powershell
& C:\home\bin\msys64\usr\bin\make.exe CONF_SDK=MSYS64 test-appcore-full
```

항목별 판정과 통계를 출력합니다.
Linux에서 12개 시험을 모두 통과하면 마지막 줄에 `SUMMARY pass=12 fail=0 skip=0`이 나옵니다.

| 항목 | 확인하는 동작 |
| --- | --- |
| `watch`, `callback`, `timer` | 이벤트와 큐 포화, 콜백 수명, 타이머 순서와 지연 |
| `post`, `batch` | 개별·일괄 게시 순서, 워커 배정과 완료 확인 |
| `stream`, `memory` | 분할 수신, 고정 버퍼 경계, 콜백 풀 고갈과 재사용 |
| `tcp`, `udp`, `local` | 프레임과 순번 검증, 누락 감지, TCP·로컬 소켓 재접속 |
| `fifo`, `serial` | 파이프와 직렬 포트의 요청·응답 |

`memory`에서 콜백 풀을 모두 사용하면 고갈 경고가 한 번 나올 수 있습니다.
Windows는 `local`과 가상 터미널을 사용하는 `serial` 자체 시험을 건너뜁니다.
서로 연결된 COM 포트가 있으면 Windows에서도 직렬 통신을 시험할 수 있습니다.
MSYS2에서 `make CONF_SDK=MSYS64 test-appcore-full`은 자체 시험에 이어
[TCP, UDP와 명명된 파이프](tests/win32.sh)로 클라이언트 두 개를 차례로 연결합니다.

| 환경 | 실행 파일 |
| --- | --- |
| Linux x86-64 | `out/dbg/appcore_linux_x64_a.bin` |
| Windows MINGW64 | `out/dbg/appcore_win32_x64_a.exe` |
| i.MX8 Linux | `out/dbg/appcore_linux_a64_a.bin` |

i.MX8용 실행 파일은 Linux 호스트의 별도 셸에서 `extk-1.2/`로 이동해 빌드합니다.

```sh
. /opt/fslc-xwayland/3.3/environment-setup-cortexa53-crypto-fslc-linux
make CONF_SDK=MX8 appcore
```

## 통신 시험

다음 예제는 Linux x86-64의 `extk-1.2/`에서 실행합니다.
첫 번째 터미널에서 서버를 시작합니다.

```sh
out/dbg/appcore_linux_x64_a.bin --server --port 5000
```

`READY tcp 5000`이 표시되면 두 번째 터미널에서 클라이언트를 실행합니다.
각 세션에서 100번 왕복한 뒤 한 번 재접속하므로 총 200건을 확인합니다.

```sh
out/dbg/appcore_linux_x64_a.bin --client 127.0.0.1:5000 --count 100 --reconnect 1
```

클라이언트가 종료된 뒤 같은 서버에 [appdemo](../docs/refdoc/ko/app/appdemo.md#appcore)를
연결하면 제목 위젯에 송수신 건수와 왕복 시간이 표시됩니다.

```sh
make CONF_X11=y appdemo
(cd appdemo && APPDEMO_CORE=127.0.0.1:5000 ../out/dbg/appdemo_x11_x64_exgl_a.bin)
```

서버는 Ctrl+C로 종료합니다.
다른 장치에서 연결할 때는 서버의 `--host`와 클라이언트 주소에 서버의 IP 주소를 지정합니다.

## 반복 시험과 회귀 검사

Linux x86-64의 `extk-1.2/`에서 실행합니다.
[설정 파일](appcore.ini)을 지정하면 명령줄에서 값을 덮어쓸 수 있습니다.
`--batch`는 한 줄에 한 명령씩 읽습니다.

```sh
out/dbg/appcore_linux_x64_a.bin --config appcore/appcore.ini --selftest tcp --count 20
printf 'timer start 10 100\npost batch 64 1000\n' | out/dbg/appcore_linux_x64_a.bin
make test-appcore-full
```

Linux에서 `make test-appcore-full`은 자체 시험에 이어 [통신과 장애 처리](tests/network.sh),
[파이프와 가상 직렬 포트](tests/device.sh), [부하와 명령 처리](tests/stress.sh)를 검사합니다.
Linux에서 Bash와 GNU coreutils가 필요합니다.
`socat`이 없으면 두 프로세스를 연결하는 가상 직렬 포트 시험만 건너뜁니다.
UDP는 본문과 동시 요청 수가 크면 커널 수신 큐에서 패킷이 유실될 수 있습니다.
이 경우 `--size`나 `--window`를 낮춰 결과를 비교하면 됩니다.
