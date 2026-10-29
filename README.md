# DALi Team Language Studio

`multi_language` 브랜치의 한 프로세스 다중 언어 통합 테스트 앱입니다.

- HOME: 960×1080 Window, 시스템 언어와 기본 Text Language
- BUXBY: 960×1080 Window, 초기 `ja-JP`
- Independent View: BUXBY 하단의 실제 Team View 멤버, 초기 `zh-CN`

현재 개발 SDK의 `Integration::*Impl::SetTextLanguage()`를 사용합니다.
Actor 언어 상속 기능은 사용하지 않습니다.

```bash
# 실제 DALi 렌더러 + 기존 호스트 Team 시뮬레이터
./tools/run-simulator.sh
```

SDK 기본 경로는 `$HOME/dali-env/opt`입니다. 다른 경로는 `DALI_SDK_PREFIX`,
빌드 디렉터리는 `TEAM_POC_BUILD_DIR`로 지정합니다. X11 데스크톱에서 실행합니다.
별도 런타임 라이브러리는 `TEAM_LANGUAGE_RUNTIME_PATH`로 지정할 수 있습니다.

방향키로 이동하고 Enter로 실행합니다. Language/Alias 버튼은 Enter로
편집에 들어간 뒤 방향키로 값을 바꾸고 Enter 또는 Escape로 끝냅니다.
Tab은 HOME → BUXBY → View → HOME을 순환합니다. Escape는 입력 편집에서
나오거나 Overview로 돌아갑니다. F10은 전체 종료입니다.

상단은 Overview / Fonts / Text Features 세 페이지입니다. Overview는 번역 UI와
고정 문자열, Fonts는 언어별 Fallback/Shaping, Text Features는 Sync/Async와
입력 기능을 비교합니다. Language를 바꾸면 해당 멤버가 소유한 모든 Text의
Language와 번역 UI가 갱신됩니다. Fixed Text는 문자열을 다시 설정하지 않으며,
InputField/InputEditor의 입력 내용·Cursor·Selection도 유지합니다.
Direction 버튼은 언어와 번역을 유지한 채 방향만 변경합니다.
HOME의 시스템 언어와 방향은 읽기 전용입니다.

Fonts에서는 400/500/600/700 Alias를 비교합니다. 타깃은
`SamsungOneUI_400/500/600/700`, 로컬은 기존 Product fixture의
`Product Regular/Medium/SemiBold/Bold`를 사용합니다. 별도의 FontWeight를
설정하지 않으며 본문·입력은 400, 버튼은 500, 강조는 600, 제목은 700입니다.
Fonts에서 선택한 비교용 Alias는 페이지를 벗어나면 400으로 돌아갑니다.

로컬 실행기는 기존 `FONTCONFIG_FILE`에 `tools/simulator/product-aliases.conf`를
추가한 설정을 빌드 디렉터리에 생성합니다. Noto Sans의 Regular/Medium/SemiBold/Bold
실제 face가 필요하며, 없는 경우 실행 전에 오류를 표시합니다. 기존 Product fixture를
사용하려면 아래 profile 방식이나 `FONTCONFIG_FILE`로 지정합니다. 이 설정은
현재 프로세스에만 적용되며 시스템 설정과 타깃 패키지에는 포함되지 않습니다.
언어별 fallback의 세부 굵기는 fixture에 설치된 글꼴에 따라 달라집니다.

BUXBY 공통 영역의 Restart View는 하단 Team View 멤버를 종료하고 다시 생성합니다.
새 VIEW는 초기 언어 `zh-CN`과 LTR로 시작합니다. HOME/BUXBY의 상태는 유지합니다.
종료와 시작을 기다리는 시간은 각각 약 10초로 제한합니다.

SDK·폰트 환경 변수를 JSON 파일로 관리하는 경우:

```bash
./tools/run-profile.py /path/to/environment.json
```

JSON은 환경 변수 이름과 문자열 값의 매핑입니다.

```bash
# 현재 언어 API와 DALi 3 Team 엔진이 함께 제공된 타깃 SDK가 필요합니다.
TEAM_TV_INPUTS=/path/to/validated-build-inputs \
TEAM_SDK_REPO=/path/to/matching-multilanguage-rpms \
./tools/build-tv.sh
```

타깃에는 현재 Text Language API를 제공하는 DALi 3 SDK와 호환되는 Team 엔진이 필요합니다.
시뮬레이터는 실제 DALi 렌더러와 호스트용 Team 런타임 대역을 사용합니다.
