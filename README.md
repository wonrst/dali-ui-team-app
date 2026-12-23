# DALi Team 다국어 예제

한 프로세스에서 시스템 언어와 멤버별 앱 언어를 함께 사용하는 Tizen 예제입니다.

## AppFW 멤버 유형

| AppFW 공식 명칭 | C++ 기반 클래스 | 역할 | 이 예제의 클래스 |
| --- | --- | --- | --- |
| UI Member | `TeamUIApplication` | 자체 Window를 가집니다. | [`MainMember`](src/main-member.cpp), [`WindowMember`](src/window-member.cpp) |
| View Member | `TeamViewApplication` | 다른 멤버의 Window에 View를 표시합니다. | [`ViewMember`](src/view-member.cpp) |
| Service Member | `TeamServiceApplication` | 화면 없이 백그라운드 작업을 수행합니다. | 사용하지 않음 |

`WindowMember`는 이 예제에서 별도의 Window를 담당하는 클래스 이름입니다. `MainMember`와 `WindowMember` 모두 **UI Member**입니다.

## 멤버별 언어 설정

- **MainMember**의 Window는 화면 왼쪽에 있습니다. 메인 영역은 시스템 언어를 따르며, AppFW의 `OnLanguageChanged()`에서 `dgettext()`로 번역을 갱신합니다.
- **ViewMember**는 Main Window의 아래쪽에 표시됩니다. `ChangeLanguage()`에서 선택한 언어와 배치 방향을 `GetDefaultView()`에 설정합니다.
- **WindowMember**는 화면 오른쪽에 별도의 Window를 띄웁니다. `ChangeLanguage()`에서 선택한 언어와 배치 방향을 `GetDefaultWindow().GetRootLayer()`에 설정합니다.

`ViewMember`와 `WindowMember`는 각각 `TeamLocale`로 번역하며 초기 언어는 영어(`en_US.UTF-8`)입니다.
[po/](po/)에는 멤버별로 영어, 한국어, 아랍어 번역이 있습니다.
