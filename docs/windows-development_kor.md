# Windows 빌드 환경 및 개발 이력

이 문서는 CANgaroo의 Windows 빌드 환경, 설정 과정, 실행 확인 범위와 앞으로 추가할 기능을 관리한다. 환경이나 기능이 바뀌면 관련 절차와 검증 결과를 함께 갱신한다.

- 최초 작성: 2026-11-08
- 마지막 갱신: 2026-12-11
- 작업 저장소: `E:\MyWorkspaces\CANgaroo`
- 현재 브랜치: `develop` (최초 작업 브랜치 `build/qt-20261108`은 `master`에서 생성)
- 빌드 대상: Windows x64 / Qt 6.12.0 / MinGW / Release
- 언어: 한국어 | [English](windows-development_eng.md)

## 1. 현재 상태

| 항목 | 상태 | 근거 및 범위 |
| --- | --- | --- |
| 작업 브랜치 및 원격 등록 | 완료 | `develop` 생성, `origin/develop` 추적 및 초기 환경 커밋 푸시 완료 |
| Qt Serial Port / Serial Bus | 완료 | 사용자 설치 후 두 모듈 파일 확인 |
| pybind11 설치 | 완료 | 프로젝트 `.deps/python`에 3.1.0 설치, MinGW Python에서 import 확인 |
| Python 개발 파일 연결 | 완료 | Qt 도구에 포함된 Python 3.9 헤더와 import library 사용 |
| Release 컴파일 및 링크 | 완료 | `cangaroo.exe` 생성, 빌드 로그에서 오류 없음 확인 |
| Qt 및 Python 런타임 배치 | 완료 | windeployqt 실행, Python DLL 및 표준 라이브러리 복사 |
| 실행 프로세스 확인 | 부분 확인 | 숨김 실행 후 15초 시점에 프로세스 응답 확인 |
| 화면 표시 및 정상 종료 | 미검증 | GUI를 직접 조작해 확인하지 않음 |
| Python 스크립트 기능 | 미검증 | 앱 내부에서 스크립트 실행 확인 필요 |
| CAN / LIN 하드웨어 통신 | 미검증 | 실제 장비를 연결한 송수신 검증 필요 |
| 기능 단위 / 모의 API 테스트 | 통과 | CandleTimingTest 4/4, VectorTimingTest 9/9 (초기화/정리 포함); 전체 기존 테스트는 미실행 |
| Vector / Candlelight 80% | 구현 완료 | nominal sample point 선택 및 실제 설정 경로 구현; 실장비 검증 대기 |

컴파일 성공과 기능 검증 완료는 별도로 기록한다. 최초 테스트 프로세스가 일반 조회에서 보이지 않아 종료된 것으로 추정했으나, 이후 권한이 있는 조회에서 숨김 테스트 프로세스가 남아 있음을 확인하고 종료했다. 프로세스 응답만으로 정상 GUI 구동을 단정하지 않는다. 사용자는 기존 EXE 종료를 알렸으며, 이후 기본 이름으로 재빌드를 완료했다.

## 2. 설치 환경과 경로

| 구성 요소 | 버전 / 경로 | 용도 |
| --- | --- | --- |
| Qt | `E:\Qt\6.12.0\mingw_64` | 앱 빌드 및 Qt 런타임 |
| MinGW | GCC 13.1.0 / `E:\Qt\Tools\mingw1310_64` | C/C++ 컴파일 및 링크 |
| qmake | `E:\Qt\6.12.0\mingw_64\bin\qmake.exe` | Makefile 생성 |
| make | `E:\Qt\Tools\mingw1310_64\bin\mingw32-make.exe` | 병렬 빌드 |
| 빌드용 Python | 3.9.10 / `E:\Qt\Tools\mingw1310_64\opt\bin\python3.exe` | MinGW용 Python 연동 |
| Python 헤더 | `E:\Qt\Tools\mingw1310_64\opt\include\python3.9` | `Python.h` 등 |
| Python import library | `E:\Qt\Tools\mingw1310_64\opt\lib\libpython3.9.dll.a` | MinGW 링크 |
| Python 런타임 | `E:\Qt\Tools\mingw1310_64\opt\bin\libpython3.9.dll` | 실행 시 필요 |
| 패키지 설치용 Python | `C:\Users\hanun\AppData\Local\Programs\Python\Python315\python.exe` | pip를 통한 pybind11 다운로드 및 설치 |
| pybind11 | 3.1.0 / `.deps\python\pybind11` | C++ / Python 바인딩 헤더 |

패키지 설치에 사용한 Python 3.15와 앱에 연결한 Python 3.9는 역할이 다르다. 현재 앱은 Python 3.9에 링크되어 있다. Python 버전을 바꾸려면 헤더, 링크 라이브러리, DLL, 표준 라이브러리를 같은 버전과 아키텍처로 맞추고 재빌드한다.

Qt 모듈은 Core, Gui, Widgets, Xml, Charts, Svg, SerialPort, SerialBus, Network 및 OpenGL 관련 모듈을 사용한다. 선택 하드웨어 SDK인 PEAK, Kvaser, ZsCanFd는 이번 빌드에서 활성화하지 않았다. Vector와 TinyCAN은 프로젝트의 기본 설정에 포함되지만 실제 사용에는 별도 장치 드라이버가 필요할 수 있다.

## 3. 진행한 설정과 문제 해결

| 문제 | 적용한 조치 | 남은 사항 |
| --- | --- | --- |
| Qt Serial Port / Serial Bus 누락 | 사용자가 Qt 모듈 추가 설치 | Qt 업데이트 후 재확인 |
| pybind11 누락 | pip `--target`으로 최초 build 폴더에 설치한 뒤 `.deps/python/`으로 이동 | 다른 PC에서 다시 설치 필요 |
| `python3-embed development package not found` | 로컬 qmake 인자로 pkg-config 연동을 해제하고 Python include / library 직접 지정 | 범용 Windows 빌드 설정은 추후 정리 가능 |
| qmake의 Python include 자동 탐지에서 `SyntaxError` | pybind11 include 경로를 qmake 인자로 직접 추가 | 원래 탐지 구문은 수정하지 않아 메시지가 남을 수 있음 |
| Cygwin sh / test 선택으로 빌드 실패 | 빌드 프로세스의 PATH를 Qt, MinGW, Windows 경로로 제한 | 시스템 PATH 자체는 변경하지 않음 |
| Candle 드라이버 `_snwprintf` 컴파일 오류 | `DEFINES+=STRSAFE_NO_DEPRECATE` 적용 | 기존 API 허용을 위한 호환성 옵션이며 소스 개선은 별도 검토 |
| EXE 폴더에 런타임 DLL 누락 | windeployqt 및 Python 런타임 복사 | 깨끗한 Windows 환경에서 실행 검증 필요 |

초기 환경 구성 단계에서는 앱 소스 및 `.pro` 파일을 수정하지 않았다. 이후 FEAT-001 구현에서 Vector/Candlelight 소스, Vector qmake 구성 및 테스트 프로젝트를 수정했다.

## 4. 재현 절차

아래 명령은 현재 PC의 경로를 기준으로 PowerShell에서 실행한다. 다른 PC에서는 Qt, MinGW, Python, 저장소 경로를 조정한다. 각 단계가 실패하면 다음 단계로 진행하지 않고 로그를 확인한다.

### 4.1 브랜치와 의존성 확인

```powershell
Set-Location E:\MyWorkspaces\CANgaroo
git status --short --branch
& E:\Qt\6.12.0\mingw_64\bin\qmake.exe -v
Get-ChildItem E:\Qt\6.12.0\mingw_64\modules -Filter '*Serial*'
```

현재 개발 브랜치는 `develop`이며 앞으로 기능 추가도 이 브랜치에 반영할 예정이다. 기능별 작업과 검증 근거를 아래 이력에 기록한다.

### 4.2 pybind11 설치

```powershell
.\scripts\windows\install-deps.ps1 -PythonExe 'C:\Users\hanun\AppData\Local\Programs\Python\Python315\python.exe'
```

MinGW에 포함된 Python에는 pip가 없어서 별도 Python의 pip로 헤더 패키지를 설치했다. 재설치 시 기존 대상 폴더 상태를 확인한다.

### 4.3 빌드

현재 PC에서는 로컬 스크립트를 실행할 수 있다.

```powershell
& E:\MyWorkspaces\CANgaroo\scripts\windows\build-qt.ps1
```

스크립트는 `scripts/windows/`에 두어 Git으로 관리한다(초기 환경 커밋 `04d5b59`에 포함). 의존성은 `.deps/python/`, 결과물은 `build/`에 분리한다. 두 경로 모두 Git에서 제외하며, build 폴더만 삭제할 때는 의존성이 유지된다. 새 clone이나 .deps 삭제 후에는 4.2절의 설치가 필요하다. 스크립트는 빌드 디렉터리를 자동 생성한다. 아래 명령으로도 동일한 설정을 재현할 수 있다.

```powershell
$env:PATH = 'E:\Qt\6.12.0\mingw_64\bin;E:\Qt\Tools\mingw1310_64\bin;E:\Qt\Tools\mingw1310_64\opt\bin;C:\Windows\System32;C:\Windows'
$env:PYTHONPATH = 'E:\MyWorkspaces\CANgaroo\.deps\python'
New-Item -ItemType Directory -Force E:\MyWorkspaces\CANgaroo\build\qt-mingw-release\src | Out-Null
Set-Location E:\MyWorkspaces\CANgaroo\build\qt-mingw-release\src

& E:\Qt\6.12.0\mingw_64\bin\qmake.exe E:\MyWorkspaces\CANgaroo\src\src.pro `
    'CONFIG+=release' 'CONFIG+=c++20' 'CONFIG-=debug_and_release' `
    -after 'CONFIG-=link_pkgconfig' 'PKGCONFIG=' `
    'INCLUDEPATH+=E:/Qt/Tools/mingw1310_64/opt/include/python3.9' `
    'INCLUDEPATH+=E:/MyWorkspaces/CANgaroo/.deps/python/pybind11/include' `
    'LIBS+=E:/Qt/Tools/mingw1310_64/opt/lib/libpython3.9.dll.a' `
    'DEFINES+=STRSAFE_NO_DEPRECATE'
if ($LASTEXITCODE -ne 0) { throw 'qmake failed' }

& E:\Qt\Tools\mingw1310_64\bin\mingw32-make.exe -j8
if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
```

이번에는 `src/src.pro`를 직접 빌드했다. 루트의 `cangaroo.pro`를 통한 테스트 포함 빌드는 검증하지 않았다. 환경 변수 변경은 해당 PowerShell 프로세스에만 적용된다.

### 4.4 로컬 실행 파일 준비

권장 명령: 저장소 루트에서 `.\scripts\windows\copy-runtime.ps1` 실행. 실행 중인 앱은 먼저 종료한다. 이 스크립트는 19절에 설명되어 있으며, 아래 명령은 초기 수동 설정의 참고 기록이다.

```powershell
$env:PATH = 'E:\Qt\6.12.0\mingw_64\bin;E:\Qt\Tools\mingw1310_64\bin;' + $env:PATH
$binDir = 'E:\MyWorkspaces\CANgaroo\build\qt-mingw-release\bin'

& E:\Qt\6.12.0\mingw_64\bin\windeployqt.exe --release --no-translations "$binDir\cangaroo.exe"
if ($LASTEXITCODE -ne 0) { throw 'Qt deployment failed' }
Copy-Item E:\Qt\Tools\mingw1310_64\opt\bin\libpython3.9.dll $binDir -Force
New-Item -ItemType Directory -Force "$binDir\lib" | Out-Null
Copy-Item E:\Qt\Tools\mingw1310_64\opt\lib\python3.9 "$binDir\lib" -Recurse -Force
```

`bin` 폴더 전체를 유지한다. EXE만 복사하면 Qt DLL, MinGW 런타임, 플랫폼 플러그인, Python DLL이 누락된다. 앱은 `lib/python3.9/os.py`를 기준으로 함께 배치된 Python 홈을 탐색한다.

windeployqt 실행 시 Direct3D 12 관련 `dxcompiler.dll`, `dxil.dll` 탐색 경고가 있었다. 해당 기능 사용 시 영향은 미검증이다. 번역 파일은 `--no-translations`로 배포 대상에서 제외했다.

## 5. 결과물과 로그

| 항목 | 저장소 기준 경로 |
| --- | --- |
| 실행 파일 | `build/qt-mingw-release/bin/cangaroo.exe` |
| 재빌드 스크립트 | `scripts/windows/build-qt.ps1` |
| pybind11 설치 위치 | `.deps/python/` |
| 최초 컴파일 로그 | `build/qt-mingw-release/src/build.log` |
| 호환성 옵션 적용 후 빌드 로그 | `build/rebuild.log` |
| 실행 확인 stderr | `build/startup-error.log` |
| 실행 확인 stdout | `build/startup-output.log` |
| 80% 기능 최종 빌드 로그 | `build/sample-point-final-build.log` |
| 기본 EXE 재빌드 로그 | `build/sample-point-standard-build.log` |
| Candle 테스트 결과 | `build/tests/candle-timing-results.txt` |
| Vector 테스트 결과 | `build/tests/vector-timing-results.txt` |

로그는 로컬 참고 자료이며 다음 실행에서 덮어쓸 수 있다. 중요한 실패나 배포 검증 결과는 아래 이력에 요약해 남긴다.

## 6. 다음 확인 및 개선 항목

- [ ] 일반 실행으로 메인 창 표시, 메뉴 동작, 정상 종료 확인
- [ ] Python 창에서 기본 스크립트 실행 및 표준 라이브러리 import 확인
- [ ] 가상 CAN 또는 실제 어댑터를 이용한 송수신 및 로깅 확인
- [ ] DBC / LDF 로딩과 Trace / Graph 기본 동작 확인
- [ ] Qt가 설치되지 않은 Windows PC에서 `bin` 폴더 실행 확인
- [x] 새 Candle / Vector 기능 테스트 개별 빌드 및 실행
- [ ] Windows 전체 기존 단위 테스트 실행
- [x] 빌드 스크립트에 저장소 자동 탐지와 Qt/MinGW 경로 및 Jobs 매개변수 추가
- [ ] Python 3.9 고정 경로 일반화 및 배포 자동화 검토
- [ ] Windows Python 자동 탐지와 pkg-config 의존 방식 개선 검토
- [ ] Candle 드라이버의 deprecated 함수 교체 검토

위 항목은 후보 작업이며, 완료되기 전에는 기능이 검증된 것으로 표시하지 않는다.

## 7. 기능 추가 현황

새 기능마다 한 행을 추가하고 상세 기록은 다음 절의 양식을 복사한다.

| ID | 기능 / 작업 | 상태 | 브랜치 | 검증 결과 | 상세 기록 |
| --- | --- | --- | --- | --- | --- |
| ENV-001 | Windows Qt 빌드 환경 구성 | 빌드 완료 / 기능 검증 대기 | `build/qt-20261108` | Release 링크 성공, 실행 프로세스 부분 확인 | 본 문서 1~5절 |
| FEAT-001 | Vector / Candlelight nominal sample point 80% | 구현 / 장비 검증 대기 | `develop` | 계산 및 모의 XL API 테스트, Release 빌드 | [상세 기록](can-sample-point.md) |

상태 예시: 계획, 진행 중, 검증 대기, 완료, 보류. 기능 완료 시 관련 검증 근거를 기록한다.

## 8. 기능 추가 기록 템플릿

### FEAT-XXX: 기능명

- 작성일 / 갱신일: YYYY-MM-DD / YYYY-MM-DD
- 상태: 계획
- 작업 브랜치:
- 관련 이슈 / 커밋:
- 목적과 사용자 시나리오:
- 구현 범위:
- 변경 파일:
- 환경 / 의존성 변경:
- UI / 설정 / 저장 형식 변경:
- 하드웨어 또는 드라이버 요구사항:
- 기존 기능에 미치는 영향:

#### 구현 항목

- [ ] 요구사항 및 완료 기준 확정
- [ ] 구현
- [ ] 필요한 문서 갱신
- [ ] 검증 및 결과 기록

#### 검증 기록

| 날짜 | 환경 / 장비 | 절차 또는 명령 | 기대 결과 | 실제 결과 | 판정 / 로그 |
| --- | --- | --- | --- | --- | --- |
| YYYY-MM-DD | | | | | 미실행 |

#### 알려진 문제 및 후속 작업

- 문제 / 재현 조건:
- 영향 범위:
- 임시 대응:
- 후속 작업:

#### 되돌리기

- 코드 되돌리기 방법:
- 설정 / 데이터 호환성 주의사항:

## 9. 환경 및 개발 변경 이력

| 날짜 | ID | 변경 내용 | 검증 결과 / 남은 사항 |
| --- | --- | --- | --- |
| 2026-11-08 | ENV-001 | 새 브랜치 생성, Qt 모듈 확인, pybind11 설치, MinGW Python 연결, 빌드 호환성 옵션 적용 | Release EXE 생성 |
| 2026-11-08 | ENV-001 | Qt / MinGW 런타임, Python DLL 및 표준 라이브러리 배치 | 실행 후 15초 시점 프로세스 응답 확인; GUI와 기능 미검증 |
| 2026-11-08 | ENV-001 | 재빌드 스크립트를 `scripts/windows/`로 이동, 빌드 디렉터리 자동 생성 추가 | build 폴더 삭제 시 스크립트 유지; 의존성은 현재 .deps로 분리 |
| 2026-11-08 | DOC-001 | 빌드 절차와 기능 이력 템플릿 작성 | 실행 확인 범위와 후속 검증 항목 명시 |

## 10. 참고

- [프로젝트 README](../README.md)
- [메인 qmake 프로젝트](../cangaroo.pro)
- [앱 qmake 프로젝트](../src/src.pro)
- [Python 연동 구현](../src/core/PythonEngine.cpp)
- [테스트 프로젝트](../tests/tests.pro)


## 11. 의존성 디렉터리 분리 (2026-11-08)

- `.deps/python/`: pybind11 실제 설치 파일. 기존 `build/python-deps`에서 이동. Git 제외.
- `scripts/windows/requirements.txt`: 버전 고정 파일. Git 관리 대상.
- `scripts/windows/install-deps.ps1`: 의존성 설치 및 복원. Git 관리 대상.
- `scripts/windows/build-qt.ps1`: 저장소 경로를 자동 탐지하며 `-QtDir`, `-MinGWDir`, `-Jobs`로 도구 경로와 병렬 작업 수 지정 가능. Python 링크 버전은 현재 3.9로 고정.
- Qt에 포함된 Python 개발 파일은 기존 Qt 설치 위치를 유지한다. 배포용 Python DLL/표준 라이브러리는 여전히 빌드 결과물 옆에 복사한다.
- `build/` 전체 삭제 후에는 빌드와 런타임 배포를 다시 수행한다. `.deps/`도 `git clean -fdx`에는 삭제되므로 아래 명령으로 복원한다.

```powershell
# 저장소 루트에서 실행. pip가 설치된 Python 경로를 지정한다.
.\scripts\windows\install-deps.ps1 -PythonExe 'C:\Users\hanun\AppData\Local\Programs\Python\Python315\python.exe'
.\scripts\windows\build-qt.ps1
```

설치 스크립트의 `--upgrade`는 버전 고정 파일에 명시된 버전으로 설치 디렉터리를 갱신한다. 패키지 삭제/추가 시에는 버전 고정 파일과 본 문서의 환경 및 변경 이력을 함께 갱신한다.

## 12. Git 상태 및 80% 기능 진행 내역

### 12.1 저장소와 커밋

- 원격 `origin` (fetch/push): `git@github.com:ungkyu/CANgaroo.git`
- GitHub: https://github.com/ungkyu/CANgaroo
- 현재 브랜치 / upstream: `develop` / `origin/develop`
- 초기 환경 커밋: `04d5b59` — `build: add Windows Qt build scripts and dependency setup`
- 위 커밋에 `.gitignore`, 최초 한국어 문서, 빌드/설치 스크립트, requirements 파일을 포함하여 푸시했다.
- 작성자 정보는 이 저장소 로컬 설정에 적용했다: `ungkyu.han <hanungkyu@gmail.com>`.
- 후속 변경 묶음: 80% 기능, 테스트 및 한·영 문서 분리. 커밋 제목: `feat: add 80% CAN sample point support and bilingual docs`. 실제 커밋 ID와 원격 동기화 상태는 Git에서 확인한다.
- 기존 문서 `windows-development.md`는 `windows-development_kor.md`로 이름을 변경했다. 영어본은 `windows-development_eng.md`이다. 두 문서는 함께 갱신한다.

### 12.2 FEAT-001: nominal sample point 80%

- Vector: nominal 목록에 80.0% 추가. Qt v6.12.0 백엔드를 앱 내부에 포함하여 확장했다. 설치된 Qt 플러그인은 그대로 유지한다.
- Classic CAN은 `xlCanSetChannelParams`, CAN FD는 `xlCanFdSetConfiguration`으로 선택한 타이밍을 채널 활성화 전에 전달한다. 이후 bitrate 재적용으로 sample point를 덮어쓰지 않는다.
- 초기화 권한 부족, XL API 오류, 정확하게 표현할 수 없는 FD 타이밍은 연결 실패로 처리한다.
- Vector FD data 5/10 Mbps는 80 MHz 기준 16/8 TQ여서 정확한 80%가 불가능하므로 87.5%를 표시한다. 예전 설정에서 해당 data 조합을 80%로 저장했다면 다시 선택해야 한다.
- FD nominal 800 kbps / 87.5%처럼 기존 목록에 있어도 정수 TQ로 표현할 수 없는 조합은 오류로 처리한다.
- Candlelight / gs_usb: 장치 capability의 BRP 범위·증가 단위, TSEG1/TSEG2 제한에 맞춰 기존 bit period를 유지하는 정확한 80% nominal 타이밍만 추가한다.
- 저장 설정을 GUI 없이 적용할 때도 Candle 타이밍을 계산한다. Candle FD data 테이블은 변경하지 않았다.
- 170 MHz / 500 kbps와 48 MHz / 800 kbps는 80% 계산이 가능하다. 48 MHz / 500 kbps는 96 clock cycles라 정확한 80%를 만들 수 없어 표시하지 않는다.
- 상세 구현 및 장비 검증 체크리스트: [80% 기능 기록](can-sample-point.md).

### 12.3 변경 파일 그룹

| 그룹 | 주요 경로 | 역할 |
| --- | --- | --- |
| 초기 환경 (커밋 완료) | `.gitignore`, `scripts/windows/*.ps1`, `scripts/windows/requirements.txt` | 의존성 분리, 버전 고정, 설치 및 빌드 |
| Candlelight | `src/driver/CandleApiDriver/CandleApiInterface.*`, `CandleApiTiming.*` | 장치 제한을 반영한 80% 계산, 목록 및 실제 적용 |
| Vector | `src/driver/VectorDriver/VectorInterface.*`, `VectorDriver.cpp`, `VectorDriver.pri`, `VectorTiming.h` | UI 선택값 전달, 백엔드 통합, 정수 TQ 계산 |
| Qt 기반 Vector 백엔드 | `src/driver/VectorDriver/qtvectorcan/` | XL 설정 확장; 원본 출처·변경 내역·라이선스는 해당 README에 기록 |
| 테스트 | `tests/candle_timing/`, `tests/vector_timing/`, `tests/tests.pro` | 계산 및 모의 XL API 검증; Candle 테스트는 Windows에서 등록 |
| 문서 | `docs/windows-development_kor.md`, `docs/windows-development_eng.md`, `docs/can-sample-point.md` | 진행 현황, 재현 절차, 기능 상세 기록 |

### 12.4 검증과 결과물

- CandleTimingTest: 4 passed / 0 failed. VectorTimingTest: 9 passed / 0 failed. 합계에는 Qt Test 초기화/정리 항목도 포함된다.
- Vector 테스트는 모의 XL API를 사용한다. 설정 전달, 권한 부족 및 API 오류 시 활성화 방지, 타이밍 덮어쓰기 방지, FD 정수 TQ와 segment 범위를 확인했다.
- 테스트 실행 파일: `build/tests/candle_timing_test.exe`, `build/tests/vector_timing_test.exe`.
- 새 테스트는 각 `tests/<name>/<name>.pro`를 qmake와 mingw32-make로 빌드했다. 실행 시 Qt/MinGW의 bin을 PATH에 포함한다.
- 기존 `cangaroo.exe`가 실행 중이어서 임시로 `cangaroo-samplepoint80.exe`를 생성했다.
- 사용자 앱 종료 및 남아 있던 숨김 테스트 프로세스 종료 후 `scripts/windows/build-qt.ps1`로 기본 `cangaroo.exe`의 컴파일/링크를 완료했다.
- 최신 기본 EXE: `build/qt-mingw-release/bin/cangaroo.exe` (2026-11-08 18:30 KST 빌드 확인).
- 실제 GUI에서 새 항목 선택·설정 저장/복원 및 Vector/Candlelight 장비 송수신은 아직 검증하지 않았다.

### 12.5 추가 이력

| 날짜 | ID | 변경 내용 | 상태 |
| --- | --- | --- | --- |
| 2026-11-08 | ENV-002 | pybind11을 `.deps/python/`으로 분리, 버전 고정 및 설치 스크립트 추가 | 초기 환경 커밋에 포함 |
| 2026-11-08 | GIT-001 | `develop` 생성, 작성자 로컬 설정, `04d5b59` 커밋 및 원격 푸시 | 완료 |
| 2026-11-08 | FEAT-001 | Vector / Candlelight nominal 80% 구현, 테스트 추가 | 빌드·테스트 완료, 장비 검증 대기 |
| 2026-11-08 | BUILD-002 | 임시 EXE 생성 후 기본 `cangaroo.exe`로 재빌드 | 완료 |
| 2026-11-08 | DOC-002 | 한국어 문서 이름에 `_kor` 추가, 누락 내역 보완, `_eng` 영어본 생성 | 기능 변경과 함께 Git 관리 |
## 13. FEAT-002: DBC 메시지 주기로 Tx Generator 등록 (2026-11-08)

- DBC 메시지별 `BA_ "GenMsgCycleTime" BO_ <ID> <ms>;`를 읽어 interval 초기값으로 등록한다.
- 메시지별 값이 없으면 DBC의 `BA_DEF_DEF_ "GenMsgCycleTime" <ms>;` 기본값을 사용한다. 둘 다 없으면 **0 ms**로 등록한다.
- 명시적인 메시지 값이 기본값보다 우선하며, 명시적인 0도 유지한다. 음수, 소수 및 int 범위를 넘는 메시지 주기는 0으로 처리한다.
- DBC 메시지 모델에 주기를 보관하고 데이터베이스 갱신 시에도 복사한다. 확장 CAN ID의 DBC 메시지 속성도 지원한다.
- DBC에서 새로 등록하는 메시지는 더 이상 고정 100 ms를 사용하지 않는다. 이미 송신 목록에 등록된 메시지의 사용자가 설정한 interval이나 저장된 interval은 자동으로 덮어쓰지 않는다.
- Interval 입력창에서 0을 허용하고 최대값을 int 범위(2,147,483,647 ms)로 확장하여 큰 DBC 주기를 선택 시 잘라내지 않는다.
- **0 ms는 주기 미정 / 반복 송신 없음**이다. 0을 1 ms로 바꾸어 자동 송신하지 않으며, 반복 송신 시작을 거부한다. 송신 중 interval을 0으로 바꾸면 그 메시지의 반복 송신을 중지한다. Send Once는 유지한다.
- 수동 메시지 추가는 기존처럼 Interval 입력값을 사용하며 최초 기본값은 100 ms이다.
- DBC 파서 테스트: 37 passed / 0 failed (초기화/정리 포함). 누락, 명시 값, 기본값 및 우선순위, 0, 음수, 소수, overflow, 다른 메시지/잘못된 scope, 큰 주기, 확장 ID, 데이터베이스 갱신을 확인했다.
- 테스트 결과: `build/tests/dbc-cycle-time-results.txt`. 앱 빌드 로그: `build/dbc-cycle-time-build.log`.
- 실제 GUI 조작 및 CAN 장비 주기 송신 검증은 별도로 필요하다. 커밋 제목: `feat: initialize Tx intervals from DBC cycle times`. 실제 커밋 ID와 원격 동기화 상태는 Git에서 확인한다.
- 앱 Release 컴파일/링크 완료: 기본 `build/qt-mingw-release/bin/cangaroo.exe`에 FEAT-002 반영.

## 14. FEAT-003: Tx Generator 검색 및 중복 제거 (2026-11-08)

- 송신 목록 상단에 검색창을 추가했다. 이름, 16진수/10진수 CAN ID, 인터페이스를 대소문자 구분 없이 검색한다. 공백으로 구분한 검색어는 모두 일치해야 한다(서로 다른 열에 있어도 가능).
- 검색은 표시만 변경하며 숨겨진 메시지의 송신은 계속된다. 목록 추가/재구성 및 행 갱신 후에도 검색 조건을 유지한다.
- 필터로 숨겨진 행은 선택 해제하고 숨겨진 현재 행도 해제한다. 전체 선택은 보이는 행만 선택하여 일괄 송신/수정/삭제 대상에 숨은 행이 남지 않도록 했다.
- 기존 Available Messages(왼쪽 DBC 목록) 검색도 목록을 다시 채운 뒤 적용하며 숨은 선택을 해제한다.
- `Remove Duplicates` 버튼은 필터와 관계없이 송신 목록 전체를 확인한다.
- 중복 기준: **동일 인터페이스 + CAN ID + Standard/Extended + Classic/FD + BRS + RTR + payload(길이 포함) + interval**. 같은 ID여도 채널/데이터/주기가 다르면 유지한다.
- 표시 이름과 RUN/STOP 상태는 중복 키에 포함하지 않는다. 첫 번째 등록 항목의 설정과 상태를 유지하고 이후 중복 행을 제거한다. 미연결 인터페이스는 저장된 이름도 구분한다.
- 제거 결과 창에 총 제거 행 수와 각 행의 원래 행 번호, 메시지 이름, CAN ID, 인터페이스, interval, payload, 송신 중이었는지를 표시한다. 처음 8행을 요약하고 전체 목록은 Details에서 볼 수 있다. 중복이 없을 때도 결과를 알린다.
- 제거 직후 송신 스케줄을 갱신한다. 송신 중인 중복 행을 제거하면 해당 행의 이후 반복 송신이 중단된다. 기존에 드라이버로 넘긴 프레임은 회수하지 않는다.
- 주요 파일: `TxGeneratorWindow.cpp/.h/.ui/.pri`, `TxGeneratorListUtils.h`, `tests/tx_generator_list/`, `tests/tests.pro`.
- TxGeneratorListTest: 4 passed / 0 failed (초기화/정리 포함). 공백/대소문자/여러 검색어/ID 검색과 인터페이스·프레임 형식·payload·주기가 다른 설정을 유지하는 중복 키를 검증했다.
- 테스트 결과: `build/tests/tx-generator-list-results.txt`. 앱 빌드 로그: `build/tx-generator-list-build.log`.
- GUI에서 실제 버튼 조작과 장비 송신 동작은 미검증. 커밋 제목: `feat: add Tx Generator search and duplicate removal`. 실제 커밋 ID와 원격 동기화 상태는 Git에서 확인한다.
- 기본 `cangaroo.exe` Release 빌드/링크 완료. 최초 출력 파일 접근 거부 후 재시도하여 생성했다.

## 15. FEAT-004: 별도 실시간 메시지 편집 창 (2026-11-08)

### 사용 방법과 반영 시점

- 기존 메시지 행 더블클릭 → 편집 → OK/Cancel 방식은 유지한다.
- 오른쪽 송신 목록에서 메시지를 선택하고 상단의 **Live Edit** 버튼을 누르면 별도 비모달 창을 연다. 여러 항목을 선택하면 메시지마다 창을 열 수 있다.
- 같은 항목은 창을 중복 생성하지 않고 기존 창을 앞으로 표시한다. 같은 CAN ID라도 별도로 등록한 행은 각각 독립적으로 편집한다.
- 신호값과 데이터 바이트는 셀 편집을 Enter 또는 다른 셀 선택으로 확정하면 송신 목록에 즉시 반영한다. 별도 OK는 없다. interval은 스핀 버튼 또는 유효한 숫자 입력 확정 시 반영한다.
- 송신 중지 상태에서는 값/주기만 변경하고 프레임을 보내거나 RUN을 자동으로 시작하지 않는다.
- 반복 송신 중에는 다음 예약 송신부터 최신 데이터를 사용한다. 주기 변경은 기존 스케줄러로 전달하며 추가 즉시 송신을 만들지 않는다.
- interval 0은 해당 메시지의 반복 송신을 중지한다. 이후 양수로 바꾸어도 자동 재시작하지 않으며 기존 RUN 버튼으로 시작해야 한다.
- 새 창의 Close 또는 창 닫기는 이미 반영한 값을 유지하고 현재 송신 상태를 바꾸지 않는다.
- 새 창에서는 데이터·신호값·주기만 편집한다. ID, DLC, Standard/Extended, RTR/FD/BRS, 인터페이스는 표시만 하며 기존 편집 창에서 변경한다.

### 동기화와 수명 관리

- 목록에서 주기/송신 상태 변경, 기존 OK 편집 반영, 데이터 랜덤 변경 등을 열려 있는 창에 동기화한다. 상태/주기만 바뀔 때 데이터 셀 편집기를 불필요하게 재생성하지 않는다.
- 행 번호 대신 런타임 UUID로 메시지를 찾는다. 앞 행이 삭제되거나 목록이 재구성되어도 다른 메시지로 연결되지 않는다.
- 메시지 제거/중복 제거 시 대상 메시지의 Live Edit 창을 닫는다. 프로젝트 로드, 설정 변경, Generator 객체 삭제 시에도 창을 정리한다.
- 새 live 모드에 한해 잘못된 hex 바이트나 비유한 신호값을 게시하지 않는다. 기존 RawTx 편집 모드는 유지한다.

### 구현 및 검증

- 신규 파일: `TxLiveEditDialog.h/.cpp`, `TxLiveEditUtils.h`, `tests/tx_live_edit/`.
- 연동 변경: `TxGeneratorWindow.h/.cpp/.ui/.pri`, `RawTxWindow.h/.cpp`, `tests/tests.pro`.
- TxLiveEditTest: 5 passed / 0 failed (초기화/정리 포함). payload 변경 시 ID/길이/인터페이스/프레임 형식 유지, 중지 상태의 양수 interval 변경 시 비송신 유지, 송신 중 주기 변경과 0ms 정지 후 자동 재시작 방지를 검증했다.
- 테스트 결과: `build/tests/tx-live-edit-results.txt`. 앱 빌드 로그: `build/tx-live-edit-build.log`.
- 기본 `build/qt-mingw-release/bin/cangaroo.exe` Release 컴파일/링크 완료.
- GUI에서 여러 창을 열어 값 변경·목록 제거를 조작하는 검증과 실제 장비 주기 송신 검증은 미실행이다.
- 커밋 제목: `feat: add separate live editors for Tx Generator messages`. 실제 커밋 ID와 원격 동기화 상태는 Git에서 확인한다.

## 16. FEAT-005: Available Messages의 Signal List 탭 (2026-11-08)

- 탭 순서: **Message List → Signal List → Layout View**. 기존 메시지 검색 및 Layout View는 유지한다.
- Signal List에서 현재 선택한 인터페이스에 연결된 DBC의 신호를 표시한다. 열은 Signal, Message, CAN ID, DBC이다.
- 신호 이름으로 해당 신호가 포함된 CAN 메시지 이름과 ID를 확인한다. 메시지 이름, 16진수/10진수 ID, DBC 이름 검색도 지원한다. 대소문자를 구분하지 않으며 공백으로 구분한 모든 검색어가 일치해야 한다.
- 신호를 선택하고 기존 **Add DBC Message** 버튼을 누르거나 신호 행을 더블클릭하면 해당 신호의 부모 CAN 메시지를 오른쪽 송신 목록에 추가한다.
- 여러 신호를 선택할 수 있다. 같은 메시지의 신호를 여러 개 선택해 한 번 추가하는 경우 부모 메시지는 한 번만 추가한다. 서로 다른 DBC의 메시지 정의는 별개로 유지한다.
- 이미 오른쪽에 있는 메시지에 대한 반복 추가는 기존 동작대로 허용한다. 필요하면 Remove Duplicates 기능을 사용한다.
- 새 메시지의 interval은 기존처럼 DBC GenMsgCycleTime 및 기본값을 사용하고, 정의가 없으면 0이다. 추가만으로 송신을 시작하지 않는다.
- 탭을 바꾸면 해당 탭의 선택을 기준으로 추가 버튼을 활성화한다. 검색으로 숨긴 신호의 선택과 현재 행을 해제하며, 인터페이스/DBC 재구성 시에도 검색어를 유지한다.
- 주요 파일: `TxSignalListWidget.h/.cpp`, `TxGeneratorWindow.h/.cpp/.ui/.pri`, `tests/tx_signal_list/`, `tests/tests.pro`.
- TxSignalListTest: 5 passed / 0 failed (초기화/정리 포함). Qt offscreen 위젯 테스트로 신호 이름에 따른 부모 메시지 검색, 동일 이름 신호의 서로 다른 메시지 표시, 다중 신호 선택의 부모 메시지 중복 제거, 검색 유지/선택 해제, 확장 ID 표시, 더블클릭 추가 요청을 검증했다.
- 테스트 결과: `build/tests/tx-signal-list-results.txt`. 앱 빌드 로그: `build/tx-signal-list-build.log`.
- offscreen 플랫폼의 폰트/size hint 경고가 있었으나 테스트는 통과했다. 실제 앱 전체 흐름의 수동 GUI 및 하드웨어 송신 검증은 별도 필요하다.
- 커밋 제목: `feat: add signal lookup and source licensing notices`. 실제 커밋 ID와 원격 동기화 상태는 Git에서 확인한다.
- 기본 cangaroo.exe Release 빌드/링크 완료. DBC 목록 교체 중 선택 신호를 차단하여 이전 DBC 선택을 참조하지 않도록 보완했다.

## 17. 소스 공개용 라이선스 고지 정리 (2026-11-08)

- 유지관리자의 방침: 이 fork의 소스·테스트·스크립트·문서만 공개하며 EXE/DLL/SDK 배포는 계획하지 않는다.
- 원본 LICENSE, 저작권, 구성요소별 SPDX 선택지를 보존했다. 루트 라이선스의 일괄 교체는 하지 않았다.
- 새 앱·테스트·빌드 코드에 GPL-2.0-or-later 식별자를 추가하고, 수정한 파일에 날짜와 변경 이력 안내를 추가했다.
- Vector README의 GPLv2-only 선택 문구를 정정하고, 오픈소스 Qt Charts 결합 구성에는 Qt가 제공한 GPLv3 대안을 선택하도록 명시했다.
- `LICENSES/`에 GPLv2/GPLv3/LGPLv3 전문을 추가하고 `THIRD_PARTY_NOTICES.md`, `docs/licensing_kor.md`, `docs/licensing_eng.md` 및 README 안내를 작성했다.
- 업체 독점 드라이버 조합과 펌웨어 전체의 권리 검토가 완료되었다고 선언하지 않는다. 상세 검토 범위와 미확인 사항은 라이선스 문서를 따른다.
- 동작 변경은 없으며 고지, 주석, 문서만 추가했다. 기존 Signal List 기능과 함께 `feat: add signal lookup and source licensing notices` 변경 묶음으로 관리한다. 실제 커밋 ID와 원격 동기화 상태는 Git에서 확인한다.

## 18. FEAT-006: CAN nominal 80% + CAN FD data 75% 조합 (2026-11-09)

- Candlelight / gs_usb 및 Vector의 FD 데이터 구간 sample point에 75.0% 선택을 추가했다. Nominal sample point와 기존 FD 선택지는 유지한다.
- Candlelight: 기존 FD bitrate의 실제 bit period를 유지하고 정확한 75%를 만드는 BRP/TSEG를 계산해 `_fdTimings`에 추가한다. GUI 프리셋과 저장 설정을 실제 USB로 적용하는 경로가 같은 테이블을 사용한다.
- Candle 계산은 기존 FD 테이블의 보수적인 제한(TSEG1≤31, TSEG2≤16, BRP≤32)을 사용한다. 장치별 FD capability 추가 조회를 구현한 것은 아니므로 실제 장치 적용은 검증이 필요하다.
- 160MHz의 기존 FD rate 1/2/4/5/8Mbps는 75% 계산이 가능하다. 80MHz는 1/2/4/5Mbps, 48MHz는 1/2/3/4Mbps가 가능하다. 16MHz의 기존 75% 항목은 중복하지 않는다.
- 170MHz의 기존 FD rate 1/2/5/10Mbps와 125MHz의 기존 1/2.5/5Mbps는 정확한 75%를 만들 수 없어 항목을 추가하지 않는다. 80MHz 8Mbps도 정확한 75%가 불가능하다.
- Vector: FD data 0.5/1/2/4/5/10Mbps에 75% 선택을 추가하고 XL 백엔드의 data sample point 설정에 750을 허용한다. 기존 nominal 허용값은 변경하지 않는다. XL API의 data TSEG 설정에 실제 75%를 전달한다.
- Vector 8Mbps는 80MHz clock에서 10 TQ여서 75%를 정확히 표현할 수 없으므로 표시하지 않는다. 저장 설정에서 해당 불가능 조합을 요청해도 채널 활성화 전에 실패한다.
- 테스트: CandleTimingTest 22 passed / 0 failed, VectorTimingTest 16 passed / 0 failed (초기화/정리 포함). 정확한 비율, bit period 유지, FD segment 제한, XL 모의 API 전달 및 불가능 조합 거부를 검증했다.
- 테스트 결과: `build/tests/candle_timing-fd75-results.txt`, `build/tests/vector_timing-fd75-results.txt`. 앱 빌드 로그: `build/fd75-build.log`.
- 실제 GUI 수동 조작 및 CAN 장비 송수신은 미검증이다. 커밋 제목: `feat: support 80% nominal and 75% CAN FD data sample points`. 실제 커밋 ID와 원격 동기화 상태는 Git에서 확인한다.
- 기본 `build/qt-mingw-release/bin/cangaroo.exe` Release 컴파일/링크 완료.

- 요청한 설정 조합은 **CAN Nominal sample point 80.0% + CAN FD Data sample point 75.0%**이다. 예: nominal 500kbps / 80%, data 2Mbps / 75%.
- Vector 모의 XL API 테스트는 nominal=800, data=750을 동시에 설정하여 검증했다. Candlelight는 기존 nominal 80% 타이밍과 새 FD data 75% 타이밍을 조합하며, 양쪽 타이밍을 모두 구현할 수 있는 장치 클럭·bitrate 조합에서만 사용할 수 있다.

## 19. BUILD-003: 로컬 실행용 런타임 복사 스크립트 (2026-11-09)

- `scripts/windows/copy-runtime.ps1` 추가. 빌드는 기존 `build-qt.ps1`, 로컬 실행 파일 준비는 복사 스크립트로 분리한다.
- 기본 대상: `build/qt-mingw-release/bin/cangaroo.exe` 옆. Qt의 windeployqt로 Release DLL·플러그인·컴파일러 런타임을 복사하고, MinGW opt의 Python 3.9 DLL·확장 의존 DLL과 표준 라이브러리를 배치한다.
- `-QtDir`, `-MinGWDir`, `-ExePath` 옵션으로 설치 경로 및 대상 EXE 변경 가능. 저장소 위치는 자동 탐지한다.
- 입력 파일과 핵심 출력 파일을 확인하고 실패 시 오류를 반환한다. 표준 라이브러리는 robocopy로 병합하며 대상 파일 삭제/정리는 하지 않는다. PATH는 실행 후 복원한다.
- 설치된 Python 구성에 있는 모듈을 복사하는 작업이며, 설치 자체에 없는 확장 모듈을 새로 제공하지 않는다. 현재 키트의 `_ssl` 부재도 복사로 해결되는 것은 아니다. Tcl/Tk 리소스 등 선택 기능은 별도 검증이 필요하다.
- Vector XL 등 업체 드라이버/SDK는 복사하지 않는다. 로컬 실행 준비용이며 EXE/DLL을 Git에 올리거나 외부 배포하는 기능은 없다.

```powershell
# 저장소 루트에서 순서대로 실행
.\scripts\windows\build-qt.ps1
.\scripts\windows\copy-runtime.ps1

# EXE를 다른 폴더에 놓은 경우
.\scripts\windows\copy-runtime.ps1 -ExePath '.\build\local-run\cangaroo.exe'
```

- 검증: EXE만 있는 `build/runtime-smoke/`에서 실행 파일·Qt DLL·qwindows 플러그인·MinGW/Python 런타임 생성 확인. 기본 bin에서도 적용 완료.
- 복사한 Python 인터프리터를 테스트 폴더에서 최소 PATH로 실행해 해당 폴더의 표준 라이브러리 및 json/encodings/math/zlib 로딩 확인. 실제 CAN 장비 동작은 이번 검증 범위가 아니다.
- 로그: `build/runtime-copy-smoke.log`, `build/runtime-copy.log`. 테스트용 Python EXE와 복사 결과는 build 아래에만 두어 Git에서 제외한다.
- 커밋 제목: `build: add Windows runtime copy script`. 실제 커밋 ID와 원격 동기화 상태는 Git에서 확인한다.

## 20. FEAT-007: 여러 CAN 메시지의 선택 신호 통합 편집 (2026-11-10)

- 기존 메시지별 Live Edit 및 더블클릭 OK/Cancel 편집은 유지한다. 송신 목록 아래의 **Signal Panel** 버튼으로 하나의 비모달 통합 창을 연다.
- 왼쪽에는 오른쪽 송신 목록에 이미 등록된 DBC 메시지의 신호를 나열한다. 신호/메시지/ID/인터페이스 검색 후 여러 항목을 선택하고 **Add Selected Signals**로 오른쪽 표에 등록한다. 더블클릭 추가도 가능하다.
- 표에는 메시지 이름과 등록 행 번호, CAN ID, 인터페이스, 신호 이름, 값, 단위, 주기, 송신 상태를 표시한다. 원하는 신호만 추가하며 같은 메시지의 같은 신호는 중복 등록하지 않는다.
- Value 셀을 Enter 또는 포커스 이동으로 확정하면 해당 신호 비트만 현재 메시지에 반영한다. 다른 신호 비트, 메시지 ID/형식/인터페이스, 주기, 송신 상태는 유지한다.
- 중지된 메시지는 값만 바꾸며 자동 송신/RUN을 시작하지 않는다. 송신 중인 메시지는 기존 스케줄의 다음 송신부터 새 값을 사용한다. 패널에는 직접 송신/시작 버튼을 두지 않는다.
- 기존 Live Edit, OK 편집, Randomize Data, 주기 및 RUN/STOP 변경도 패널 표시와 동기화한다. 동일 ID나 이름으로 등록된 서로 다른 행은 UUID로 구분하여 다른 메시지를 수정하지 않는다.
- **Remove from Panel**은 표시 신호만 제거한다. 원래 CAN 메시지나 송신은 유지한다. 원래 메시지가 송신 목록에서 삭제되면 그 행에 연결된 패널 신호도 정리한다.
- 창 닫기/재열기 시 현재 세션의 선택을 유지한다. 프로젝트 재로드, 설정 변경, Generator 객체 삭제 때는 초기화한다. 선택 신호 구성의 프로젝트 저장/복원은 이번 범위에 포함하지 않는다.
- 잘못된 숫자, 비유한 값, DBC 범위/비트 표현 범위를 넘는 값, 현재 비활성 멀티플렉스 신호 및 RTR의 신호 편집을 거부한다. 변경한 물리값이 정수 raw 값으로 양자화되면 실제 반영값을 다시 표시한다.
- 신규 파일: `TxSignalPanel.h/.cpp`, `tests/tx_signal_panel/`. 연동 파일: `TxGeneratorWindow.h/.cpp/.ui/.pri`, `tests/tests.pro`.
- TxSignalPanelTest: 6 passed / 0 failed (초기화/정리 포함). 다중 메시지/동일 ID 구분, 일부 신호 비트 수정, 다른 비트 보존, 송신 상태/주기 보존, 중복 pin 방지, 숨긴 선택 정리, pin 제거와 메시지 삭제 구분, 닫기/재열기, 원본 제거와 지연 갱신, signed/scaling/64-bit 범위, 멀티플렉스 활성화를 Qt offscreen으로 검증했다.
- 테스트 로그: `build/tests/tx-signal-panel-results.txt`. 앱 빌드 로그: `build/tx-signal-panel-build.log`. offscreen 폰트/size hint 경고는 있었으며 실제 장비 송신과 전체 앱 수동 GUI 검증은 별도로 필요하다.
- 커밋 제목: `feat: add multi-message live signal panel`. 실제 커밋 ID와 원격 동기화 상태는 Git에서 확인한다.
- 기본 `build/qt-mingw-release/bin/cangaroo.exe` Release 컴파일/링크 완료.

## 21. FEAT-008: BLF 파일 Replay 지원 (2026-12-10)

- Replay의 Load 파일 선택 목록에 Vector BLF (`*.blf`)를 추가했다. 로딩 후 BLF의 CAN1/CAN2 등 채널을 송신 인터페이스에 매핑하고 Play를 누른다. 기존 속도 조절, RX/TX 필터, 반복 재생, 측정 연동 Autoplay 설정을 사용한다.
- 파일을 여는 동작만으로 송신하지 않는다. Play 또는 기존 Autoplay의 측정 시작 시점부터 재생한다. 실제 송신에는 열린 인터페이스와 올바른 CAN/CAN FD 설정이 필요하다. 오류 프레임은 읽어서 표시하지만 기존 Replay 정책에 따라 장치로 송신하지 않는다.
- 별도 Python 런타임 패키지 없이 C++ `BlfReader`로 읽는다. 비압축 및 zlib 압축 컨테이너, 컨테이너 경계를 넘는 객체, 객체 헤더 v1/v2와 10µs/ns 타임스탬프를 지원한다.
- CAN_MESSAGE(1), CAN_MESSAGE2(86), CAN_ERROR_EXT(73), CAN_FD_MESSAGE(100), CAN_FD_MESSAGE_64(101)를 지원한다. 표준/확장 ID, RTR, RX/TX, FD/BRS/ESI, 최대 64바이트 데이터 및 원본 1-based 채널을 유지한다. 타임스탬프는 파일 시작 기준 상대 시간으로 읽고 마이크로초 단위로 변환하며 시간순으로 안정 정렬한다.
- CAN 이외의 이벤트는 건너뛴다. 모든 BLF 객체/압축 방식의 지원을 의미하지 않는다. 잘린 파일, 잘못된 크기/압축/DLC 등은 오류를 표시하고 부분 데이터 재생을 막는다. 객체·컨테이너당 64MiB 상한을 적용한다. 전체 메시지는 기존 Replay처럼 메모리에 보관하므로 대용량 파일의 메모리 사용은 별도 고려가 필요하다.
- zlib 헤더/링크 라이브러리가 빌드 의존성으로 추가됐다. 현재 MinGW 키트의 zlib 1.2.13으로 빌드되며 추가 zlib DLL 의존성은 발생하지 않았다. README, THIRD_PARTY_NOTICES 및 LICENSES/Zlib.txt에 관련 내용을 추가했다. EXE 배포 정책은 변경하지 않는다.
- python-can 4.6.1은 형식 참고 및 테스트 파일 생성에만 사용했다. `.deps/blf-test` 설치 패키지는 Git 제외이며 앱 실행에는 필요하지 않다. 생성 스크립트와 합성 BLF fixture는 tests/blf_reader에 보관한다.
- BlfReaderTest: 7 passed / 0 failed (초기화·종료 포함). 외부 python-can 생성 파일, 비압축/압축, 다중 채널, FD, RTR, 오류, 컨테이너 분할, 시간 단위, 잘못된 입력을 검증했다. 결과: `build/tests/blf-reader-results.txt`.
- 표준 Release EXE 빌드 완료: `build/qt-mingw-release/bin/cangaroo.exe`; 로그: `build/blf-replay-build.log`. 사용자 실파일, 전체 GUI 수동 조작 및 실장비 송신 검증은 아직 수행하지 않았다.
- 커밋 제목: `feat: add BLF trace replay support`. 실제 커밋 ID 및 원격 반영 여부는 Git 이력으로 확인한다.
- 빌드 로그에는 기존 src.pro의 Windows pybind11 경로 자동 조회 명령에서 Python SyntaxError가 출력된다. build-qt.ps1이 pybind11/Python include 경로와 링크 라이브러리를 명시적으로 제공하므로 qmake 및 make는 종료 코드 0으로 완료됐다. 해당 자동 조회 명령의 정리는 이번 BLF 변경 범위에 포함하지 않았다.

## 22. SYNC-001: 포크 원본 최신 코드 rebase 검증 (2026-12-10)

- BLF 기능은 원래 develop의 `77ee534` (`feat: add BLF trace replay support`)로 커밋·push했다.
- GitHub 포크 parent인 `https://github.com/Schildkroet/CANgaroo.git`를 upstream remote로 등록했다. 최상위 조상 HubertD/cangaroo 대신 직접 포크한 저장소를 동기화 대상으로 사용했다.
- 조회 시 upstream/master 최신 커밋은 `f77bfb6` (2026-12-08)이며, 기존 develop의 공통 조상 `7be6596` 이후 원본 커밋 36개와 우리 커밋 10개가 갈라져 있었다.
- 기존 로컬·원격 develop을 보존하고 별도 `integration/upstream-20261210` 브랜치에서 우리 커밋 10개를 upstream/master 위로 rebase했다. 버전 0.7.3, Hardware 대화상자, Python interpreter 공유, 드라이버 수정 및 144MHz Candle 타이밍 등 원본 변경이 포함된다.
- 충돌 해결: tests/tests.pro의 원본 드라이버/Python 테스트와 기존 fork 테스트를 모두 유지했다. DbcParser.h/.cpp에서는 명시적 ProtocolType 우선 규칙/J1939 기본값과 GenMsgCycleTime 기본값·메시지별 주기를 함께 처리했다. 두 종류 속성이 섞이고 선언 순서가 바뀌는 회귀 테스트를 추가했다.
- 원본의 Windows pybind11 자동 경로 조회 수정도 포함되어 이전 BLF 빌드에서 기록한 Python SyntaxError가 이 통합 브랜치에서는 더 이상 발생하지 않았다.
- rebase 결과는 검토용 별도 브랜치에 보관한다. 공개된 develop의 커밋 ID를 교체하는 force push는 수행하지 않았다. integration 브랜치에 전환한 상태에서 생성된 build 산출물은 통합 코드 기준이다.
- 통합 Release 빌드 성공(종료 코드 0), 로그: `build/upstream-rebase-build.log`. DBC 39, Candle timing 22, Vector timing 16, Tx Generator list 4, Live Edit 5, Signal List 5, Signal Panel 6, BLF 7, Python engine 6개 통과(각 테스트의 초기화·종료 포함). 결과: `build/tests/rebase-*-results.txt`. Qt deprecated 경고와 offscreen 환경 경고는 남아 있으며 실장비 통신·전체 GUI 수동 검증은 수행하지 않았다.
- 원본 CandleDriverTest 가상 gs_usb 장치 테스트도 287 passed / 0 failed. 전체 10개 테스트 실행 파일에서 총 397 passed / 0 failed(초기화·종료 포함). 결과: `build/tests/rebase-candle_driver-results.txt`. 검증 결과와 추가 회귀 테스트는 `test: validate upstream rebase integration`으로 커밋하고 integration/upstream-20261210에 push한다.

## 23. FIX-001: Candlelight 버스 사용량 표시 (2026-12-10)

- 작업 브랜치: `integration/upstream-20261210`. CandleApiInterface의 관측된 RX와 내용이 일치하는 TX echo에서만 Bits 및 버스 점유시간을 누적하도록 수정했다. 기존에는 CAN 프레임을 수신해도 누적 비트를 갱신하지 않아 Load가 0%로 남을 수 있었다.
- USB 쓰기 요청 직후에는 집계하지 않는다. 실패한 쓰기, echo가 없는 전송, 매칭되지 않은 echo 및 오류/overflow 알림은 정상 프레임 사용량에 추가하지 않는다. 동일 TX를 send와 echo에서 중복 집계하지 않는다.
- CAN FD+BRS는 arbitration과 ACK/EOF 등을 명목 bitrate로, 나머지 추정 데이터 구간을 실제 적용된 FD data bitrate로 환산한다. FD 속도 자동 선택도 반영한다. BRS가 없으면 전체를 명목 bitrate로 계산한다. RTR은 요청한 DLC를 실제 데이터 바이트로 더하지 않는다.
- 사용량은 프레임 오버헤드와 stuffing을 근사한 참고값이다. 어댑터가 보고하지 않는 오류/재전송이나 USB 수신 손실은 포함할 수 없다. 펌웨어의 TX echo가 실제 ACK 이전에 나올 수도 있어 물리 버스의 실측 점유율을 보장하지 않는다.
- CAN Bus Interface Status의 Load (%)는 약 500ms 단위 점유시간 증분으로 계산하고 0~100% 범위를 사용한다. 해당 점유시간을 제공하지 않는 다른 드라이버는 기존 계산을 유지한다. Graph의 별도 Bus Load 계산은 이번 변경 대상이 아니다.
- 새 측정/open 및 Clear 통계에서 누적 비트·점유시간을 초기화한다. Clear 후 비교 기준을 재설정하고 카운터 감소 시 unsigned 차감으로 100%가 표시되는 것을 방지했다. 기본 송신 주기·타이밍·TX error 집계 동작은 변경하지 않았다.

### TX error에 대한 문의 확인

- 현재 TX error는 CAN 컨트롤러의 TEC 값이 아니다. `sendMessage`의 공유 USB write 잠금 200ms 초과, USB 전송 실패(프레임 쓰기 대기 제한 150ms 포함), TX echo 대기열 256개 초과에서 증가한다. 숫자만으로 세 원인을 분리할 수 없고 현재 기본 로그에도 이 분기별 원인 기록이 없다.
- 메시지를 하나씩 추가하거나 주기를 늘려 발생 조건을 비교한다. Trace에서 ACK/Bit/Stuff/CRC/BusOff 오류와 RX Overrun이 같은 시점에 증가하는지 확인한다. 단, 펌웨어의 오류 보고 지원에 따라 오류 프레임이 없을 수도 있다.
- 별도 수신 장치로 실제 송신 수신 여부를 비교한다. ACK 가능한 상대 노드, 양쪽 nominal/data bitrate·sample point, 종단/배선, USB 직결·케이블 조건을 확인한다. 특정 USB2CANFDV2 펌웨어 버전의 원인으로 확정하지 않는다.
- 이 문의를 위한 원인별 로그/진단 기능 추가는 수행하지 않았다.
- 참고: https://github.com/candle-usb/candleLight_fw/blob/master/README.md (echo 제한), https://docs.kernel.org/networking/can.html (오류 프레임/버스 상태).
- 검증: CandleDriverTest 289 passed / 0 failed(초기화·종료 포함). RX/TX 단일 집계, echo 없는 전송/실패/오류 제외, RTR, FD BRS 속도 분리·자동 선택, 통계 reset/open 및 사용량 상한/카운터 감소를 검증했다. 결과: `build/tests/candle-bus-load-results.txt`. 표준 Release EXE 빌드 성공(종료 코드 0), 로그: `build/candle-bus-load-build.log`. 실제 USB2CANFDV2 장치·전체 GUI 수동 검증은 수행하지 않았다. 커밋 제목: `fix: report Candlelight bus load with CAN FD rate correction`. 원격 브랜치: `integration/upstream-20261210`. 실제 커밋 ID와 push 상태는 Git 이력으로 확인한다.

## 24. FIX-002: 체크한 인터페이스만 실행용 목록에 표시 (2026-12-11)

- 작업 브랜치: `integration/upstream-20261210`. 설정에서 체크 해제한 인터페이스 및 설정에 등록하지 않은 검색 장치를 CAN 인터페이스 현황과 실행용 인터페이스 선택에서 제외한다.
- MeasurementSetup::getEnabledBusInterfaces()로 활성 ID 목록을 제공한다. 설정 순서를 유지하고 중복 ID와 InvalidBusInterfaceId를 제외한다. 같은 장치가 여러 네트워크에서 참조되면 체크된 참조가 하나 이상 있을 때 활성 장치로 본다.
- 현황 창: 활성·존재하는 장치만 표시하고 활성 항목만 사용량 기준 bitrate에 반영한다. 설정 적용/프로젝트 변경 후 즉시 목록을 재구성하고, 모두 해제하면 비운다. 측정 정지 중에는 주기적 장치 통계 조회를 시작하지 않는다.
- Tx Generator, RawTx 메시지 편집, Replay 출력 매핑, Gateway의 Source/Destination 콤보에 체크된 장치만 표시한다. 설정 변경 신호로 이미 열린 창의 목록도 갱신한다.
- 선택이 유효하면 유지한다. 선택한 장치가 해제되면 Tx Generator/RawTx/Gateway는 선택을 비우고, Replay는 Trace only로 돌아간다. 다른 활성 인터페이스로 송신 대상을 자동 변경하지 않는다. 빈 Tx Generator 선택으로 DBC/Manual 메시지를 추가해 interface ID 0을 사용하는 문제도 방지한다.
- 기존 송신 메시지는 삭제하지 않는다. Gateway의 체크 해제된 저장 대상은 원래 ID/이름을 유지하여 저장하고 재체크 시 원래 선택으로 복구한다.
- 설정의 장치 추가/선택 및 Hardware 장치 검색 목록은 유지한다. 체크 해제된 장치를 다시 설정할 수 있어야 하므로 Backend의 전체 검색 목록 자체를 필터하지 않는다. 과거 Trace의 인터페이스 필터 및 Graph 신호 목록은 이 실행용 콤보 변경 대상이 아니다.
- EnabledInterfacesTest: 9 passed / 0 failed(초기화·종료 포함). 실제 위젯을 Qt offscreen 환경에서 가상 인터페이스와 연결하여 현황/Tx Generator/RawTx/Replay/Gateway, 체크 전환·모두 해제·미등록 장치·중복/잘못된 ID·재선택·암묵적 대상 변경 방지·Gateway 저장 대상을 검증했다. 결과: `build/tests/enabled-interfaces-results.txt`.
- 테스트 Backend는 장비와 BusTrace를 생성하지 않아 Gateway 연결 경고가 있고, offscreen 글꼴 경고도 발생했다. 실제 송신 및 전체 앱 GUI 수동 검증은 수행하지 않았다.
- 표준 Release EXE 빌드 성공(종료 코드 0). 로그: `build/enabled-interfaces-build.log`. 커밋 제목: `fix: hide unchecked interfaces from runtime selections`. 원격 브랜치: `integration/upstream-20261210`. 실제 커밋 ID와 push 상태는 Git 이력으로 확인한다.
