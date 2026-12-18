<img src="icon.png" width="64" align="left" alt="">

# R Memo for Haiku OS

[English](README.md)

데스크톱에 붙여두는 메모입니다. 메모 하나가 테두리 없는 창이고, 창이 스스로 자기 모습을 그립니다 — 색지, 위쪽 헤더 띠, 오른쪽 아래 접힌 모서리.

![Haiku 데스크톱에 붙은 메모 세 개](screenshots/notes.png)

## 요구 사항

Haiku (x86 또는 x86_64). 크로스 컴파일러가 필요 없으니 실행할 기기에서 그대로 빌드하시면 됩니다.

arm64에서도 빌드되어 동작합니다. Haiku 키트만 사용하므로 그 밖의 의존성이 없어 크로스 컴파일로 만들었습니다.

## pkgman으로 설치

| Haiku | 명령 |
| --- | --- |
| 32비트 x86 (x86_gcc2) | `pkgman add-repo https://pkgman.rainygirl.com/x86_gcc2`<br>`pkgman install rmemo` |
| x86_64 | `pkgman add-repo https://pkgman.rainygirl.com/x86_64`<br>`pkgman install rmemo` |
| arm64 | `pkgman add-repo http://pkgman.rainygirl.com/arm64`<br>`pkgman install rmemo` |

설치 후 Deskbar -> Applications에서 **R Memo**를 실행하세요.

`pkgman add-repo`가 `Operation not supported`로 실패하면 그 이미지의 네트워크 킷에 TLS가 없는 것입니다. 주소의 `https://`를 `http://`로 바꿔 쓰세요.

또는 명령 한 줄로 설치할 수도 있습니다. 아키텍처에 맞는 저장소를 알아서 고릅니다([설명](https://github.com/rainygirl/renkuos-rappmarket/blob/main/README.ko.md)):

```sh
curl -fsSL https://raw.githubusercontent.com/rainygirl/renkuos-rappmarket/main/install.sh | sh -s -- rmemo
```

## 소스에서 설치

```sh
./install.sh
```

R Memo와 Deskbar 항목(`RMemoTray`)을 컴파일해 `~/config/non-packaged/apps/`에 넣고, R Memo를 **Deskbar → Applications** 메뉴와 **바탕화면** 양쪽에 링크합니다.

```sh
./install.sh --build-only   # 빌드만 하고 설치하지 않음
./install.sh --uninstall    # 제거
```

## 사용법

- **헤더가 이동 손잡이입니다.** 아무 데나 잡고 끌면 됩니다.
- **접힌 모서리가 크기 조절 손잡이입니다.** 당기면 크기가 바뀝니다.
- **왼쪽 동그라미를 누르면 색상 메뉴**가 나옵니다 (7색).
- **`+` 는 새 메모**를 만듭니다. 현재 메모의 오른쪽 아래로 조금씩 어긋나게 놓입니다.
- **`×` 는 메모를 버립니다.** 내용이 적혀 있으면 먼저 물어봅니다.
- **마지막 메모를 닫으면 앱이 종료**되고, 저장된 메모가 없는 상태로 실행하면 빈 메모 하나가 열립니다.
- **색상 메뉴**(또는 헤더를 오른쪽 클릭)에는 **메모 검색…** 과 **Deskbar에 표시** 도 있습니다.

## 검색

![검색 창과, 일치하는 부분이 선택된 메모](screenshots/search.png)

- 아무 메모에서나 **Alt-F** 를 누르면 검색 창이 열립니다. 입력하는 대로 메모 목록이 좁혀지며, 모든 메모의 본문 전체를 찾습니다. 각 줄에는 메모의 첫 줄과 일치하는 부분이 있는 줄이 보입니다.
- 어느 문자든 대소문자를 구분하지 않습니다(`éclair` 로 `ÉCLAIR`, `жёлтый` 로 `Жёлтый` 를 찾습니다). 한국어·일본어·중국어도 입력한 그대로 찾습니다.
- **↑ ↓** 로 목록을 옮겨 다니고, **Return**(또는 더블 클릭)을 누르면 그 메모가 앞으로 나오면서 일치하는 부분이 선택됩니다. 메모에서 **Alt-G** 를 누르면 다음 일치 부분이 선택됩니다. 메모에서 글자를 선택한 채 Alt-F 를 누르면 그 글자로 검색합니다.
- **Escape** 로 검색 창을 닫습니다.

## Deskbar 항목

![Deskbar 항목과 그 메뉴](screenshots/deskbar.png)

색상 메뉴의 **Deskbar에 표시** 를 켜면 Deskbar 트레이에 작은 메모 아이콘이 생깁니다. 직접 켜기 전에는 나타나지 않습니다.

- **누르면 새 메모가 열립니다.** R Memo가 실행 중이면 새 메모만 열고, 아니면 R Memo를 새 메모와 함께 실행합니다. 두 개가 동시에 실행되는 일은 없습니다.
- **오른쪽 클릭하면 메뉴가 열립니다:** 새 메모, 메모 검색…, Deskbar에서 제거.
- 이 설정은 `~/config/settings/RMemo/tray` 에 저장되고, 재시동 후에도 항목이 그대로 돌아옵니다. 터미널에서는 R Memo 옆에 있는 `RMemoTray` 로 추가하고 `RMemoTray --remove` 로 뺄 수 있습니다.

메모는 종료할 때 `~/config/settings/RMemo/notes` 에 저장되고, 다음 실행에서 내용·위치·크기·색상이 그대로 복원됩니다.

메뉴, 검색 창, Deskbar 항목, 확인 대화상자, 버튼 툴팁은 시스템 언어를 따릅니다: 한국어, 영어, 일본어, 중국어 간체·번체, 러시아어, 터키어, 인도네시아어, 폴란드어, 헝가리어, 독일어, 프랑스어, 이탈리아어, 스페인어, 베트남어.

## 라이선스

MIT

## AI 사용 고지

R Memo의 일부는 AI 코딩 도구(Anthropic Claude)의 도움을 받아 개발했습니다.
모든 코드는 작성자가 검토하고 테스트했습니다.
