# ExStream 통신 계층의 설계와 추가 과정

[English](en/15_ExStream_Design.md)

[개발 노트 목록](README.md) · [ExStream API](../refdoc/ko/api/ExStream.md) · [ExIoHandle API](../refdoc/ko/api/ExIoHandle.md) · [ExIoOverlap API](../refdoc/ko/api/ExIoOverlap.md) · [이어지는 글: ExGate 설계](16_ExGate_Design.md) · [22편 · 통합 설계](22_Integrated_Design.md)

2026-12-24 · `dev-test`의 `0767241`에 커밋하지 않은 작업 트리 기준 · Linux x86-64 호스트에서 시험했습니다.

> **현재 API와의 차이** · 본문은 기능을 추가한 순서대로 당시의 구현과 제약을 설명합니다. 현재는 [prepareBuffers()](../refdoc/ko/api/ExStream.md#preparebuffers)로 입출력 원형 버퍼의 용량을 정하거나 호출자가 준비한 배열을 연결할 수 있습니다. 호출 형식과 오류 처리는 [ExStream API](../refdoc/ko/api/ExStream.md)에서 확인하면 됩니다.
>
> `setWaitTimeout()`은 입출력이 없는 시간을 감시합니다. `setExpireTime()`은 입출력 대기 시간과 별도로 유효 기간을 설정합니다. 앱은 수신 데이터를 검증한 뒤에만 `refresh()`를 호출해 유효 기간을 갱신합니다. 갱신하지 않으면 송수신 중에도 `Expired` 이벤트가 반복됩니다. 유효 기간을 0으로 지정하면 만료 검사를 끕니다. Windows 소켓은 활성화한 입출력 방향에 맞춰 알림을 갱신합니다. 가득 찬 입력 버퍼에서 데이터를 읽어 공간을 확보하면 수신을 재개할 수 있습니다.

> 현재 [exstream.h](../../libex2/excu/exstream.h)는 시간 초과 오류를 `EX_TIMEDOUT`으로 정의합니다. [exstream.cpp](../../libex2/excu/exstream.cpp)에서 `ERROR_SEM_TIMEOUT`과 `WSAETIMEDOUT`을 이 값으로 변환합니다. `ExIoEvent::Expired`는 앱에서 정한 유효 기간의 만료를 알리는 이벤트입니다.

libex2에 통신 계층 `ExStream`, `ExSocket`, `ExSerial`, `ExIoOverlap`을 추가한 과정을 기록합니다. 먼저 Linux에서 구현한 뒤 이름과 공통 인터페이스를 정리하고 고정 원형 버퍼와 framer를 추가했습니다. 같은 날 Windows 구현을 마치고 유실 알림, 재진입 방어, 대기 타이머를 추가한 뒤 Overlapped 엔진을 분리했습니다. 이 과정에서 만든 단일 수신자 구조는 [ExGate 설계](16_ExGate_Design.md)로 이어집니다.

**초기 설계 결론** — 통신 계층은 기존 `ExWatch`와 수명 관리 기능(`ExLife`, `ExLink`)을 사용합니다. 스트림을 처음 열 때 64 KiB 원형 버퍼를 한 번 할당합니다. OS가 이 버퍼에 입력 데이터를 직접 쓰고 framer 콜백이 패킷 경계를 정합니다. 버린 데이터는 `Dropped`로 알리고, 대기 시간은 실제 전송이 있을 때 마감 시각만 기록하는 지연 방식으로 셉니다. Windows 코드는 `#ifdef WIN32`로 넣고, overlapped 상태 머신은 OS 호출과 분리해 Linux에서 가짜 포트로 시험합니다.

---
## 목차

- [1. 설계 방향](#1-설계-방향)
    - [1.1. 통신 계층 검토](#11-통신-계층-검토)
    - [1.2. 임베디드 성능 기준](#12-임베디드-성능-기준)
- [2. 구현 과정](#2-구현-과정)
    - [2.1. 첫 구현: ExStream과 ExSocket](#21-첫-구현-exstream과-exsocket)
    - [2.2. 이름과 타입 정리](#22-이름과-타입-정리)
    - [2.3. ExSerial 분리와 ExStream 공통 인터페이스](#23-exserial-분리와-exstream-공통-인터페이스)
    - [2.4. 고정 원형 버퍼와 framer](#24-고정-원형-버퍼와-framer)
    - [2.5. Windows 구현과 교체 가능한 프로시저](#25-windows-구현과-교체-가능한-프로시저)
    - [2.6. 데이터 유실 알림과 framer 재진입 방어](#26-데이터-유실-알림과-framer-재진입-방어)
    - [2.7. 전송 기준 대기 타이머](#27-전송-기준-대기-타이머)
    - [2.8. Overlapped 엔진 분리](#28-overlapped-엔진-분리)
- [3. 현재 구조](#3-현재-구조)
    - [3.1. 저장소와 송신 한도](#31-저장소와-송신-한도)
    - [3.2. 읽기 재개와 콜백 이후의 수명](#32-읽기-재개와-콜백-이후의-수명)
- [4. 남은 과제](#4-남은-과제)

---
## 1. 설계 방향

### 1.1. 통신 계층 검토

네트워크 등 통신 기능을 `ExBind` 계열로 묶는 방안을 검토했습니다. 기존 `ExWatch`와 수명 관리 기능을 활용하되 먼저 이름과 스레드별 책임을 정하기로 했습니다.

- **이름:** 소켓 API의 `bind(2)`와 충돌하므로 `ExBind`를 피하고 `ExStream`, `ExSocket`으로 정했습니다. 수명 관리 클래스 `ExLink`의 파일 이름도 같은 이유로 `exlink.h`를 유지했습니다.
- **이미 있는 기반:** 입출력 준비 알림(`ExWatch::ioAdd()`), 전용 스레드로 쓸 수 있는 `ExWatch`, 수명 토큰을 붙여 GUI 스레드로 보내는 `ExPostMessage()`, 시간 제한용 `ExTimer`, 구독과 해제용 `ExLink`가 있었습니다.
- **쟁점:** 스레드 경계, Linux의 준비(readiness) 방식과 Windows의 완료(overlapped) 방식 차이, `WaitForMultipleObjects`의 64개 제한, 쓰기 버퍼의 상한과 역압, 블로킹 함수인 `getaddrinfo`입니다.
- **계층안:** fd를 소유하고 워치 등록을 수명에 묶는 `ExIoHandle`, 바이트 스트림 공통 인터페이스 `ExStream`, 메시지 경계를 나누는 상위 계층으로 나누었습니다. i.MX 같은 장치를 생각하면 TCP보다 직렬 통신과 IPC가 먼저 필요하다고 보았습니다.
- **외부 라이브러리:** asio나 libuv는 자체 이벤트 루프를 가져 `ExWatch`와 합치는 비용이 크므로 쓰지 않았습니다.

### 1.2. 임베디드 성능 기준

| 기준 | 적용 결과 |
| --- | --- |
| 힙은 열 때만 사용합니다. | 입력은 처음 열 때 한 번 할당한 64 KiB 원형 버퍼에 받습니다. 데이터그램마다 버퍼를 늘리던 첫 구현을 바꿨습니다. |
| 데이터 경로의 복사를 줄입니다. | `tmemfifo::tail_span()`으로 원형 버퍼의 빈 구간을 OS에 넘겨 직접 받습니다. |
| 이벤트마다 드는 비용을 줄입니다. | 데이터를 전송할 때 대기 타이머의 마감 시각만 기록합니다. 이벤트가 발생할 때마다 타이머를 목록에 다시 넣거나 워치를 잠그지 않습니다. |
| 메모리 상한을 둡니다. | 입력이 한도에 이르면 읽기를 멈추고, 출력이 한도를 넘으면 `ENOBUFS`로 거부합니다. |
| 잠금 없이 한 스레드에서 사용합니다. | 핸들 하나는 워치 하나에 속합니다. 핸들 열기, 쓰기, 닫기와 소멸은 그 워치의 스레드에서만 처리합니다. |
| 타입 검사는 연결할 때만 합니다. | [ExIoHandle::link()](../../libex2/excu/exstream.h#L96)와 `linkFramer()`는 타입을 지운 콜백을 저장하고, 연결할 때 `static_assert`로 콜백의 첫 인자를 확인합니다. 이 방식은 [ExGate의 약한 타입 검사](16_ExGate_Design.md#11-약한-타입-검사)로 이어졌습니다. |

---
## 2. 구현 과정

| 단계 | 결정과 변경 |
| --- | --- |
| 첫 구현 | `ExStream`과 관련 타입(`ExIoHandle`, `ExSerial`), `ExSocket`과 관련 타입(`ExSockAddr`, `ExServer`, `ExDatagram`)을 Linux에서 구현했습니다. |
| 이름 정리 | `ExOsFd` → `ExIoFd`, `ExLifetime` → `ExLife`, `ExWeakLifetime` → `ExWeakLife`로 바꿨습니다. |
| 공통 인터페이스 | `ExSerial`을 `exserial.h`로 옮기고 `ExDatagram`도 `ExStream`을 상속해, 수신자 하나가 세 클래스를 모두 받게 했습니다. |
| 버퍼와 framer | 입력을 고정 원형 버퍼로 바꾸고 패킷 경계를 framer 콜백이 정하게 했습니다. |
| Windows | `#ifdef WIN32`로 overlapped I/O와 `WSAEventSelect`를 구현하고, 입출력·대기 프로시저를 교체할 수 있게 했습니다. |
| 방어 | 버린 데이터를 `Dropped`로 알리고, framer 안의 읽기를 막고, 참고용 `ExIoFifo`를 추가했습니다. |
| 대기 타이머 | 실제 전송을 기준으로 시간을 세고 타이머 재시작을 지연시켰습니다. |
| 엔진 분리 | Windows overlapped 상태 머신을 `ExIoOverlap`으로 분리하고 Linux에서 가짜 포트로 시험했습니다. |

### 2.1. 첫 구현: ExStream과 ExSocket

[exstream.h](../../libex2/excu/exstream.h)와 [exsocket.h](../../libex2/excu/exsocket.h)를 libex2에 추가했습니다. 수신자는 `link()`로 하나만 연결하고 [ExIoEvent](../../libex2/excu/exstream.h#L28)로 `Opened`, `Readable`, `Drained`, `Closed`, `Failed`를 받습니다.

- **설계 규칙:** 핸들 하나는 워치 하나에 속하며, 그 워치의 스레드에서 열고, 쓰고, 닫고, 소멸시킵니다. 이벤트는 나중에 끝나는 작업에만 보내고, 바로 실패한 호출은 `false`와 `getError()`로 알립니다. 수신자가 콜백 안에서 핸들을 지워도 안전합니다.
- **역압:** 입력이 한도에 이르면 읽기를 멈추고, 출력이 한도를 넘으면 `ENOBUFS`로 거부합니다. `flushAndClose()`는 남은 출력을 보낸 뒤 닫습니다.
- **소켓:** `ExSockAddr::parse()`는 숫자 주소만 받고, 블로킹인 `resolve()`는 주석으로 경고합니다. `send(MSG_NOSIGNAL)`로 SIGPIPE를 막고, 수신자가 받아 가지 않은 연결은 거부합니다. 그대로 두면 워치가 계속 깨어나기 때문입니다.
- **테스트로 찾은 문제:** 처음 등록할 때 감시할 이벤트가 0으로 등록되었고, tty에서 `VMIN=0`이면 non-blocking 읽기가 0을 반환해 EOF로 오인했습니다. 둘 다 고쳤습니다.
- **느슨한 타입 검사:** `link()`는 콜백의 첫 인자가 `ExIoHandle` 파생이기만 하면 통과해서, `ExServer`에 `ExStream*`을 받는 메서드를 연결해도 컴파일되었습니다. 테스트를 작성하다 실제로 이 실수를 했습니다. 나중에 `ExGateOf`에서 연결할 때의 타입 검사를 강화한 배경입니다.

### 2.2. 이름과 타입 정리

| 변경 | 이유 |
| --- | --- |
| `ExOsFd` → `ExIoFd`, `ExIoFdNone` 추가 | 이 타입을 받는 API가 `ioAdd()`, `ioMod()`, `ioDel()`과 `ExIoHandle`이라 I/O 계열 이름이 맞습니다. "핸들 없음" 값(Linux `-1`, Windows `nullptr`)을 [excompat.h](../../libex2/excu/excompat.h#L42-L49)에 한 번만 정의했습니다. |
| `ExIoHandle`은 `ExIoFd`를 상속하지 않고 멤버로 가집니다. | `ExIoFd`는 소유하지 않는 값이고 `ExIoHandle`은 fd를 소유하고 닫습니다. 상속하면 슬라이싱으로 fd가 빠져나가 핸들이 모르게 등록이 풀릴 수 있습니다. |
| 암시적 `operator ExIoFd()`를 두지 않습니다. | `::close(stream)`, `watch->ioDel(stream)`, `if (stream)`이 컴파일되어 워치 등록과 닫기의 불변 조건이 깨집니다. `getHandle()`로 명시적으로 꺼냅니다. |
| `ExLifetime` → `ExLife`, `ExWeakLifetime` → `ExWeakLife` | 약한 쪽 이름이 공개 API 매개변수에 53곳 쓰여 길이가 부담이었습니다. `shared_ptr`/`weak_ptr`처럼 같은 어근에 접두어만 다르게 맞췄습니다. `Lifespan`은 길이가 줄지 않고 기간의 길이를 뜻해 택하지 않았습니다. |

### 2.3. ExSerial 분리와 ExStream 공통 인터페이스

`ExSerial`을 [exserial.h](../../libex2/excu/exserial.h)로 옮기고 `exstream.h`에는 `ExIoHandle`, `ExIoEvent`, `ExStream`만 남겼습니다. `ExDatagram`도 `ExStream`을 상속하게 바꿔, `ExStream*`을 받는 수신자 하나로 `ExSerial`, `ExSocket`, `ExDatagram`을 모두 처리할 수 있게 했습니다.

변경을 검토하면서 데이터그램 쪽 문제를 찾았습니다. 입력 한도를 바이트로만 세서 빈 데이터그램 10,000개가 모두 버퍼에 쌓였고, 1바이트 데이터그램도 레코드마다 주소와 deque 항목이 붙어 64 KiB 한도에서 약 9 MB를 썼습니다. 데이터그램 하나를 받을 때마다 64 KiB를 0으로 채우는 비용도 있었습니다. 이 두 문제는 다음 절의 고정 원형 버퍼로 함께 해결했습니다.

### 2.4. 고정 원형 버퍼와 framer

- **입력 버퍼:** 입력을 `tmemfifo<uint8, 64 KiB>` 고정 원형 버퍼에 보관하고 스트림을 처음 열 때 한 번 할당합니다. 레코드 deque와 송신자 큐를 없앴습니다. `tail_span()`과 `commit()`으로 OS가 원형 버퍼의 빈 구간에 직접 쓰게 했습니다.
- **framer:** [linkFramer()](../../libex2/excu/exstream.h#L333)로 연결한 콜백이 [ExIoPacket](../../libex2/excu/exstream.h#L46)의 `available`을 보고 `peek()`으로 버퍼를 살핀 뒤, 앞의 잡음을 건너뛸 `skip`과 패킷 길이 `length`를 정합니다. `length`가 0이면 입력을 더 기다립니다. 완성된 패킷마다 `Readable`이 오고, 그 안에서는 읽기가 패킷 끝까지만 동작합니다.
- **데이터그램:** 데이터그램 하나를 받으면 즉시 패킷으로 나눠 전달하고 남은 부분은 버리므로 이벤트 사이에 버퍼에 남는 데이터가 없습니다. framer가 없으면 입력을 버리고 `exassert`를 출력합니다.
- **단일 수신자 구조:** 수신자와 framer가 수명 검사와 `Ex_Remove` 처리를 공유하도록 `ExIoHandle::Slot`으로 정리했습니다. 이것이 [ExSlot과 ExGate](16_ExGate_Design.md#21-exiohandle의-slot에서-exslot으로)의 출발점입니다.

당시 검토에서 가장 큰 위험은 Windows의 입출력 방식이었습니다. `readSome()`과 `writeSome()`은 읽기나 쓰기가 가능한 시점에 동작하지만 Windows의 직렬 포트와 파이프는 보통 요청을 제출한 뒤 완료 통지를 받습니다. 입력이 올 때마다 프레이머가 버퍼 전체를 다시 훑는 비용과 스트림을 닫지 않는 오류를 수신자에게 알리지 않는 문제도 확인했습니다.

### 2.5. Windows 구현과 교체 가능한 프로시저

Linux의 동작을 유지하면서 Windows도 지원하도록 Windows 전용 코드를 `#ifdef WIN32`로 구분했습니다.

- **파일·파이프·직렬 포트:** overlapped I/O를 씁니다. 읽기와 쓰기를 하나씩 진행하고 각각 16 KiB 스테이징 버퍼를 둡니다. `ExSerial`은 DCB와 COMMTIMEOUTS를 설정합니다.
- **소켓:** `WSAEventSelect`의 네트워크 이벤트를 EPOLL 비트로 바꿔 Linux와 같은 경로로 처리합니다. Winsock 오류는 errno 값으로 바꿉니다.
- **교체 가능한 프로시저:** 가상 함수 `onIo()` 재정의 대신, 파생 클래스가 [setIoProc()](../../libex2/excu/exstream.h#L148)으로 입출력 프로시저를, [setWaitProc()](../../libex2/excu/exstream.h#L153)으로 대기 프로시저를 언제든 교체합니다. `ExStream`의 기본 프로시저는 `onReady()`(준비 방식)와 `onOverlapped()`(완료 방식)로 나뉘며, 파생 클래스는 자기 프로시저에서 이 함수들을 불러 버퍼링을 그대로 쓸 수 있습니다.
- **대기 타이머:** [setWaitTimeout()](../../libex2/excu/exstream.h#L123)으로 지정한 시간 동안 이벤트가 없으면 대기 프로시저가 `ExIoEvent::Timeout`을 보냅니다.
- **ExSlot:** 이 작업에서 `ExIoHandle::Slot`을 `ExSlot`으로 바꿔 `exlink.h`로 옮겼습니다.

### 2.6. 데이터 유실 알림과 framer 재진입 방어

Windows 구현을 검토하면서 세 가지 위험을 확인했습니다. 수신자는 입력이 유실돼도 알 수 없었습니다. Windows 코드가 `exstream.cpp` 1,171줄 중 절반가량을 차지했지만 이 경로는 아직 실행해보지 못했습니다. 먼저 입력 유실과 재진입 문제를 고쳤습니다.

| 변경 | 내용 |
| --- | --- |
| `ExIoEvent::Dropped` | 스트림이 데이터를 버리면 `size`에 바이트 수, `error`에 이유를 담아 알립니다. 한도보다 긴 패킷은 `EMSGSIZE`, framer가 나누지 못한 데이터그램의 나머지는 `EBADMSG`, framer가 없는 데이터그램은 `ENOMSG`, 큐에 있다가 거부된 데이터그램은 OS의 errno입니다. |
| framer 재진입 방어 | framer 안에서 `read()`, `readAll()`, `skip()`을 부르면 아무것도 꺼내지 않고 `EBUSY`를 남깁니다. `close()`는 framer가 반환한 뒤에 처리합니다. 전에는 framer 안의 `read()`가 버퍼를 소비해 바로 뒤의 `skip` 계산이 어긋났습니다. |
| [ExIoFifo](../../libex2/excu/exstream.h#L530) | 실사용과 코드 참고를 위해 `ExStream` 바로 뒤에 추가했습니다. 같은 이름으로 Linux에서는 `/tmp/<name>` FIFO를, Windows에서는 `\\.\pipe\<name>` 명명된 파이프를 씁니다. 핸들을 직접 열어 `begin()`에 넘기고, 연결을 기다리는 동안만 자체 프로시저를 쓰는 파생 스트림의 본보기입니다. |

### 2.7. 전송 기준 대기 타이머

처음에는 워치에 이벤트가 올 때마다 대기 타이머를 다시 시작했습니다. Windows에서는 스트림이 스스로 이벤트를 깨우기만 해도, Linux에서는 `EPOLLOUT`만 와도 대기 시간을 처음부터 다시 쟀습니다. 또 `ExTimer::start()`가 워치를 잠그고 타이머를 목록에서 지웠다가 다시 넣으므로 고속 직렬 통신이나 UDP에서는 이벤트마다 O(log n) 비용이 들었습니다.

- **기준:** 이제 OS에서 읽거나 쓴 데이터, 완료된 연결, 서버로 들어온 연결, `sendTo()` 성공만 활동으로 셉니다. 상대가 계속 보내도 수신자가 가득 찬 버퍼를 비우지 않으면 멈춘 것으로 보고 `Timeout`을 보냅니다.
- **지연 재시작:** 전송이 일어나면 [touch()](../../libex2/excu/exstream.h#L161)가 마감 시각만 기록합니다. 타임아웃을 켰을 때 시계를 한 번 읽는 비용뿐이고, 꺼져 있으면 비용이 없습니다. 타이머가 마감 전에 깨어나면 남은 시간만큼 다시 잠들고, 마감이 지났으면 다음 주기를 먼저 건 뒤 대기 프로시저를 부르므로 그 안에서 스트림을 파괴해도 안전합니다.
- **확인:** 30 ms 주기로 330 ms 동안 유휴 상태를 만들고 횟수를 출력해 5번 실행했을 때 매번 이상적인 값인 11회가 나왔습니다. 테스트에는 3~12회 범위로 남겼습니다.

### 2.8. Overlapped 엔진 분리

Windows 코드가 `ExStream`에 섞여 있어 Linux에서는 시험할 방법이 없었습니다. overlapped 상태 머신을 [exoverlap.h](../../libex2/excu/exoverlap.h)로 분리했습니다.

- **[ExIoOverlap](../../libex2/excu/exoverlap.h#L24):** 스테이징 버퍼, 오프셋, 짧은 쓰기의 나머지, 0바이트 읽기 재시도, 취소 대기를 담은 상태 머신입니다. OS 객체가 없어 모든 플랫폼에서 컴파일됩니다.
- **Port 인터페이스:** 시작, 완료 확인, 결과, 취소, 이벤트 설정과 리셋, 대기를 정의합니다. Windows용 구현은 [ExIoOverlapWin32](../../libex2/excu/exoverlap.h#L116)이고, Linux 테스트는 가짜 포트를 씁니다.
- **찾아서 고친 버그:** 콜백 밖에서 `write()`를 부르면 이미 끝난 읽기 결과를 거둔 직후 `WriteFile`이 공유 이벤트를 리셋해 워치가 깨어나지 않았습니다. 엔진이 이런 결과를 기억해 두었다가 다음 작업을 시작할 때 이벤트를 다시 설정합니다. 이 수정을 되돌리면 [overlap 테스트](../../libex2/exux/tests/overlap.cpp)가 실패하는 것도 확인했습니다.
- **tmemfifo 정리:** 함께 검토한 원형 버퍼에는 함수별 주석과 `is_trivially_copyable` 검사를 넣었습니다. 단일 원소 `push`와 `pull`은 성능을 위해 assert만 하고, 버퍼 상태 검사는 호출자의 의무로 문서화했습니다.

---
## 3. 현재 구조

| 계층 | 맡는 일 | 확장 방법 |
| --- | --- | --- |
| [ExIoHandle](../../libex2/excu/exstream.h#L72) | 워치 등록, 대기 타이머, 수신자 게이트 | `setIoProc()`, `setWaitProc()`, `touch()` |
| [ExStream](../../libex2/excu/exstream.h#L256) | 원형 입력 버퍼, 출력 큐, framer, `Dropped` 알림 | `onReady()`, `onOverlapped()`를 부르는 프로시저, `readSome()`·`writeSome()` 재정의 |
| `ExSerial`, `ExSocket`, `ExDatagram`, `ExIoFifo` | 장치·소켓·파이프별 열기와 설정 | `ExStream`을 상속합니다. `ExServer`는 `ExIoHandle`을 직접 상속합니다. |
| `ExIoOverlap`, `ExIoOverlapWin32` | Windows 완료 방식의 상태 머신과 OS 호출 | Port를 바꿔 시험합니다. |

수신자와 framer는 처음에 `ExIoHandle::Slot`, 이어서 `ExSlot`이었고, 지금은 [ExGate](16_ExGate_Design.md)입니다.

### 3.1. 저장소와 송신 한도

`libec2`와 `libex2`는 [같은 스트림 구현](../../libex2/excu/exstream.cpp)을 빌드합니다. 입력이 남지 않은 유휴 상태에서 [`prepareBuffers()`](../../libex2/excu/exstream.h#L360-L370)에 용량을 넘기면 스트림이 저장소를 확보하고, `Buffers`를 넘기면 호출자의 배열을 빌립니다. 빌린 배열은 닫았다가 다시 열어도 유지되므로 교체하거나 스트림을 소멸시킬 때까지 유효해야 합니다. 준비가 실패하면 기존 버퍼와 통계를 유지합니다.

| 확인할 상황 | 동작 |
| --- | --- |
| 출력이 밀릴 때 | [`write()`](../../libex2/excu/exstream.cpp#L853-L914)는 설정한 큐 한도를 초과하면 `false`와 `ENOBUFS`를 돌려주고 `outputOverflows()`를 늘립니다. `peakPending()`은 최대 대기 바이트 수, `peakRecords()`는 최대 대기 데이터그램 수입니다. |
| 한 번에 내보낼 양 | [출력 처리](../../libex2/excu/exstream.cpp#L1060-L1135)는 한 번에 최대 64 KiB, 최대 64회의 쓰기 시도까지 처리합니다. 다음 데이터그램 전체가 남은 바이트 한도를 넘으면 다음 차례로 미룹니다. |
| UDP 송신 대상이 바뀔 때 | [`ExDatagram`](../../libex2/excu/exsocket.h#L94-L130)은 큐에 넣을 때 길이와 목적지를 함께 저장합니다. `setPeer()`는 이후 `write()`에만 영향을 줍니다. `sendTo()`는 큐를 거치지 않습니다. 길이 0인 데이터그램도 한 칸을 쓰므로 `pendingRecords()`를 확인합니다. |

### 3.2. 읽기 재개와 콜백 이후의 수명

Windows의 [소켓 알림](../../libex2/excu/exstream.cpp#L263-L298)은 읽기·쓰기 방향이 바뀌면 `WSAEventSelect`를 갱신하고 활성 방향을 다시 확인합니다. 파일·파이프·직렬 포트의 [완료 방식](../../libex2/excu/exstream.cpp#L1235-L1250)에서는 입력 버퍼가 차면 읽기 요청을 멈춥니다. 수신자가 나중에 `read()`나 `skip()`으로 공간을 확보해도 다시 읽을 수 있도록 이벤트를 설정합니다.

[`ExIoHandle::emit()`](../../libex2/excu/exstream.cpp#L337-L341)은 콜백에서 돌아오면 게이트가 살아 있는지와 핸들의 등록 번호가 같은지를 확인합니다. 콜백에서 스트림을 닫고 같은 파일 디스크립터 번호로 다시 열어도 이전 연결의 EOF를 새 연결에 적용하지 않습니다. [패킷 전달](../../libex2/excu/exstream.cpp#L1148-L1221) 중 예외가 나면 스트림이 살아 있을 때만 framer의 지연 종료 요청이나 현재 패킷에서 읽지 않은 나머지를 정리합니다.

[고정 버퍼 시험](../../appdemo/tests/stream_fixed.cpp)은 데이터그램별 목적지와 출력 한도를, [스트림 시험](../../libex2/exux/tests/stream.cpp#L171-L245)은 파일 디스크립터 재사용과 콜백 예외를 확인합니다.

---
## 4. 남은 과제

| 과제 | 내용 |
| --- | --- |
| 내장 framer | 줄, 길이 접두, 시작·종료 바이트(`0x02`, `0x03`), SLIP framer는 사용자마다 같은 코드를 반복하게 되므로 후보로 남았습니다. framer가 입력마다 버퍼를 처음부터 다시 훑는 비용도 아직 그대로입니다. |
| 스트림 기능 | `shutdownWrite()`(반쪽 닫기), `pauseInput()`/`resumeInput()`, 복사 없는 읽기 span이 후보입니다. |
| 데이터그램 수신 | `setPeer()`는 수신할 데이터그램의 발신자를 제한하지 않습니다. 특정 발신자만 허용하려면 `getSender()`로 주소를 확인합니다. |
| 상위 기능 | 요청과 응답을 연결하는 [공용 프로토콜](../../appcore/src/protocol.h)은 앱에서 사용합니다. 자동 재연결, 비동기 이름 조회와 다른 스레드에서 쓰기는 스트림 계층의 검토 과제입니다. |
| Windows 실기 검증 | 당시에는 MinGW로 Windows 코드를 교차 컴파일해 빌드 여부만 확인했습니다. `WSAEventSelect`를 다시 등록해 레벨 트리거처럼 동작하는지 실제 Windows에서 확인해야 합니다. `ExIoFifo`의 명명된 파이프 동작과 워치당 핸들 수 제한도 확인 대상입니다. [현재 구현](../refdoc/ko/api/ExWatch.md#init)은 코어에서 최대 64칸, 모달 루프를 허용한 워치에서 최대 63칸을 확보하고 각각 한 칸을 깨우기에 씁니다. 스트림이 많아지면 IOCP 백엔드를 검토합니다. |
