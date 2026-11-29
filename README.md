# 탐험 일지 (Expedition Log)

**iPad(Apple M4)용 언리얼 엔진 5 오픈월드 탐험 게임**

20년 전 지도에 없는 섬으로 떠난 1차 원정대는 돌아오지 못했습니다. 플레이어는 2차 원정대의 기록관입니다.
섬의 생물, 광물, 유적, 기이한 현상을 **분석해 일지에 기록**하고, 야영지에서 **본부로 보고**하며 장비를 강화합니다.
각 지역을 지키는 **수호자(보스)** 를 쓰러뜨리고, 섬의 중심에 잠든 **고대의 감시자**를 물리친 뒤 **본부로 귀환해 최종 보고서를 제출**하면 게임이 끝납니다.

- 엔진: Unreal Engine 5.6 (C++ 프로젝트, `.uproject`의 `EngineAssociation`)
- 대상 기기: iPad Pro (M4), iPadOS 17 이상, 가로 화면 전용
- 목표 플레이 타임: 약 10시간 (아래 "플레이 타임 설계" 참고)
- 별도 에셋(.uasset/.umap) 없이 **모든 것이 C++ 코드로 생성**됩니다. 지형, 식생, 하늘, 몬스터, 보스, UI가 모두 코드로 만들어집니다.
  따라서 저장소를 받아 바로 빌드할 수 있습니다.

---

## 1. iPad에서 실행하는 방법

### 준비물
| 항목 | 내용 |
|---|---|
| Mac | Apple Silicon Mac 권장 (iOS 빌드는 macOS에서만 가능) |
| Xcode | UE 5.6이 요구하는 Xcode 버전 (Xcode 16 이상) |
| Unreal Engine | Epic Games Launcher에서 **5.6** 설치 (설치 옵션에서 **iOS** 타깃 플랫폼 체크) |
| Apple 개발자 계정 | 무료 계정도 기기 테스트 가능 (7일 서명), 유료 계정 권장 |
| iPad | iPad Pro M4, 개발자 모드 활성화 (설정 › 개인정보 보호 및 보안 › 개발자 모드) |

### 단계
1. 저장소를 클론하고 `ExpeditionLog.uproject`를 더블클릭합니다.
   "모듈을 다시 빌드할까요?"라고 물으면 **예**를 누릅니다. 첫 빌드는 몇 분 걸립니다.
   (또는 `.uproject` 우클릭 › *Generate Xcode Project* 후 Xcode에서 `ExpeditionLogEditor` 빌드)
2. 에디터에서 **Edit › Project Settings › Platforms › iOS**를 엽니다.
   - `Bundle Identifier`를 본인 것으로 바꿉니다. 예: `com.yourname.expeditionlog`
   - `IOS Team ID`를 입력하거나 *Automatic Signing*을 켭니다.
     (`Config/DefaultEngine.ini`의 `IOSTeamID=`에 직접 써도 됩니다.)
3. iPad를 USB-C로 Mac에 연결하고 "이 컴퓨터를 신뢰"를 누릅니다.
4. 에디터 툴바 **Platforms › iOS › (내 iPad)**를 선택하고 **Launch**를 누릅니다.
   쿠킹, 빌드, 설치, 실행이 자동으로 진행됩니다.
   또는 **Platforms › iOS › Package Project**로 `.ipa`를 만들고 Xcode › *Devices and Simulators*에서 설치합니다.
5. iPad에서 앱이 열리면 타이틀 화면에서 **새 탐험 시작**을 누릅니다.
   섬 생성에 수 초가 걸립니다(8 km × 8 km).

### Mac/PC에서 먼저 테스트하기
- 에디터에서 **Play › Standalone Game**으로 실행하면 키보드와 마우스로 플레이할 수 있습니다.
- 데스크톱에서 iPad와 같은 터치 UI로 테스트하려면 실행 인자에 `-touchui`를 추가합니다.
  (Editor Preferences › Play › Additional Launch Parameters) 마우스 드래그가 터치처럼 동작합니다.

---

## 2. 조작법

| 동작 | iPad (터치) | 키보드/마우스 | 게임패드 |
|---|---|---|---|
| 이동 | 화면 왼쪽을 드래그 (떠다니는 조이스틱) | WASD | 왼쪽 스틱 |
| 시점 | 화면 오른쪽을 드래그 | 마우스 | 오른쪽 스틱 |
| 공격 (3단 콤보, 자동 조준) | **공격** | 좌클릭 | X / □ |
| 회피 (무적 구르기) | **회피** | Ctrl / 우클릭 | B / ○ |
| 점프 | **점프** | Space | A / × |
| 달리기 | **달리기** (토글) | Shift (누르는 동안) | 왼쪽 스틱 누르기 |
| 분석 / 야영지 이용 | **분석** 길게 누르기 | E 길게 누르기 | Y / △ |
| 응급 키트 | **응급** | Q | 십자키 위 |
| 일지 | 오른쪽 위 **일지** | J / Tab | Menu |

---

## 3. 게임 구성

### 목표 흐름
1. 대상 **분석**: 빛나는 대상 가까이에서 분석 버튼을 길게 누르면 일지에 기록됩니다.
   화면 위쪽의 **탐지 신호**(●○)가 가장 가까운 미발견 대상을 알려 줍니다.
2. **보고**: 야영지에서 *보고서 제출*을 하면 기록 1건마다 연구 포인트를 받습니다.
   보고하지 않은 기록은 포인트가 되지 않습니다.
3. **강화**: 연구 포인트로 체력, 기력, 공격력, 분석기를 강화합니다. 분석기 Lv.2부터는 정밀 분석이 필요한 대상을 기록할 수 있습니다.
4. **수호자 해제**: 지역 일지를 8건 기록하면 그 지역 수호자의 봉인이 풀립니다.
5. **최종 보스**: 다섯 수호자를 모두 쓰러뜨리면 칼데라 중심의 **고대의 감시자**가 깨어납니다.
6. **귀환**: 감시자를 쓰러뜨린 뒤 **원정 본부**에서 *최종 보고서 제출 — 귀환*을 누르면 엔딩이 나옵니다.
   엔딩에서는 일지 완성도에 따라 칭호가 주어집니다.

### 지역 (8 km × 8 km 섬)
| 지역 | 특징 | 수호자 (보스) | 보스 패턴 |
|---|---|---|---|
| 소금바람 해안 (남쪽, 시작) | 모래사장, 야자수, 원정 본부 | 조수의 파수꾼 (거대 게) | 내려찍기, 돌진 |
| 속삭이는 숲 (서쪽) | 침엽수림, 발광 버섯 | 고목의 뿔사슴 | 돌진, 뿌리 폭발 장판, 내려찍기 |
| 붉은 협곡 (동쪽) | 계단식 메사, 협곡, 후두 바위 | 붉은 모래벌레 | 잠행 후 기습, 투사체 난사, 내려찍기 |
| 서리 고원 (북쪽) | 설산 능선, 얼음 기둥 | 서리 군주 | 투사체 난사, 내려찍기, 장판 |
| 잿불 칼데라 (중앙) | 화산 분화구, 용암, 흑요석 | 잿불 거신 → **고대의 감시자** (최종) | 전 패턴 + 격노 2페이즈 |

- **일지 76항목**: 지역마다 14건(식물, 동물, 광물, 유적, 지형, 현상)과 수호자 6건으로 구성됩니다.
  일부 항목은 **밤에만**, **한낮에만**, **분석기 Lv.2 이상**, **수호자 격파 후**에만 관찰할 수 있습니다.
- **몬스터 15종**: 지역마다 3종이며 야수, 갑각류, 원거리 정령, 골렘 유형이 있습니다. 밤에는 더 멀리서 플레이어를 감지합니다.
  처치한 몬스터는 시간이 지나면 다시 나타납니다.
- **야영지 6곳**: 본부와 지역별 야영지가 있습니다. 휴식(완전 회복, 응급 키트 보충), 보고서 제출, 강화, **빠른 이동**, 저장을 할 수 있습니다.
- **낮/밤**: 하루는 실제 24분이며, 해와 달이 움직이고 밤에는 랜턴이 켜집니다.
- **자동 저장**: 2분마다, 그리고 발견, 보스 격파, 야영지 방문 시 저장됩니다. 타이틀에서 *이어하기*를 누르면 저장한 위치에서 다시 시작합니다.

### 플레이 타임 설계 (약 10시간)
| 항목 | 예상 시간 |
|---|---|
| 일지 70건 탐색 및 분석 (항목당 이동·탐색 4~5분) | 약 5~6시간 |
| 지역 간 이동과 몬스터 전투 | 약 1.5시간 |
| 수호자 5 + 최종 보스 (재도전 포함) | 약 1.5시간 |
| 밤/낮 조건 대기, 귀환과 보고, 강화 | 약 1시간 |

> 위 시간은 콘텐츠 양으로 계산한 **설계 목표**이며 실제로 플레이해서 측정한 값이 아닙니다.
> `Source/ExpeditionLog/ExpData.cpp`(일지, 몬스터, 보스 수치)와
> `Config/DefaultGame.ini`(몬스터 밀도, 리스폰 시간)로 조절할 수 있습니다.

---

## 4. 그래픽 (M4 활용)

| 기능 | 설정 위치 |
|---|---|
| Lumen 전역 조명 + Lumen 반사 | `DefaultEngine.ini`, `ExpEnvironment.cpp` 포스트 프로세스 (품질 2.0) |
| Virtual Shadow Maps (이동형 태양/달 그림자) | `r.Shadow.Virtual.Enable=1` |
| TSR(Temporal Super Resolution) 업스케일링 | `r.AntiAliasingMethod=4`, 내부 해상도 80% → 네이티브 Retina 출력 |
| 물리 기반 대기(Sky Atmosphere) + 볼류메트릭 구름 + 볼류메트릭 안개 | `ExpEnvironment.cpp` |
| 실시간 스카이라이트 캡처, 동적 낮/밤 | `ExpEnvironment.cpp` |
| 지역별 분위기(안개 색과 밀도) 전환 | `AExpEnvironment::SetRegionMood` |
| 8 km 시야, 수십만 개 인스턴스 식생 (HISM) | `ExpWorldGenerator.cpp` |
| iOS Metal 데스크톱급 렌더러, 60fps 고정 | `IOSRuntimeSettings` (`bSupportsMetalMRT`, `FrameRateLock`) |
| Epic 품질 강제 적용 | `DefaultDeviceProfiles.ini` + 런타임 `ExpGameMode::ApplyGraphicsSettings` |

**성능 조절**: `Config/DefaultGame.ini`

```ini
[/Script/ExpeditionLog.ExpGameMode]
ScalabilityLevel=3     ; 4 = Cinematic (더 무거움), 2 = High (더 가벼움)
ScreenPercentage=80    ; 내부 렌더 해상도(%). 프레임이 부족하면 65~70으로 낮추세요.

[/Script/ExpeditionLog.ExpWorldGenerator]
ChunksPerSide=32       ; 지형 정밀도
QuadsPerChunk=40
FoliageDensityScale=1.0
```

### 실제 아트로 교체하기
현재 모든 형태는 엔진 기본 도형(큐브, 구, 원기둥, 원뿔)을 조합해 만든 **플레이스홀더**입니다.
렌더링 파이프라인은 최고 품질로 설정했지만, 화면의 사실감은 결국 에셋에서 나옵니다. 다음 순서로 교체하면 됩니다.
1. **Fab(구 Quixel Megascans)** 에서 무료 Nanite 에셋(바위, 나무, 지형 머티리얼)을 프로젝트에 추가합니다.
2. 지형 머티리얼은 `DefaultGame.ini`의 `TerrainMaterialOverride`에 지정합니다. 머티리얼에 `Color` 벡터 파라미터가 있으면 지역 색이 적용됩니다.
3. 나무와 바위는 `ExpWorldGenerator.cpp`의 `MakeFoliageTypes()`에서, 생물과 보스는 각 클래스의 `BuildVisual()`에서 메시만 바꾸면 됩니다.
   모든 메시는 `ExpShapes::Mesh()`를 거치므로 교체 지점이 한곳에 모여 있습니다.
4. 주인공은 `AExpCharacter::BuildVisual()`에서 스켈레탈 메시(예: MetaHuman, Manny)와 애니메이션 블루프린트로 교체할 수 있습니다.

---

## 5. 코드 구조

```
ExpeditionLog.uproject
Config/
  DefaultEngine.ini          렌더러(Lumen/VSM/TSR), iOS(iPad 전용, Metal, 60fps), 시작 맵/게임모드
  DefaultGame.ini            그래픽 프리셋, 월드 생성 파라미터, 패키징(쿠킹 경로)
  DefaultInput.ini           키보드/게임패드 매핑
  DefaultDeviceProfiles.ini  iOS 기기 프로파일 (Epic 품질)
Source/ExpeditionLog/
  ExpTypes.h / ExpData.cpp   콘텐츠 데이터: 일지 76항목, 지역 5, 몬스터 15, 보스 6, 야영지 6
  ExpWorld.h/.cpp            섬 지형 함수 (지역 블렌딩, 협곡 계단, 칼데라, 섬 경계)
  ExpWorldGenerator.*        지형 메시(병렬 생성), 바다, 식생 HISM, 발견물/야영지/보스/몬스터 배치
  ExpEnvironment.*           하늘, 태양, 달, 구름, 안개, Lumen 포스트 프로세스, 낮/밤
  ExpCharacter.*             탐험가: 이동, 콤보 공격, 회피, 분석기, 절차적 애니메이션
  ExpMonster.* / ExpBoss.*   몬스터 AI 상태머신 / 보스 패턴(내려찍기, 돌진, 난사, 장판, 잠행) + 봉인
  ExpHazards.*               보스 장판 공격(예고 원형), 투사체
  ExpDiscoverable.*          분석 대상 (카테고리별 외형)
  ExpCamp.*                  본부와 야영지
  ExpGameMode.*              진행 흐름, 목표 계산, 자동 저장, 그래픽 프리셋
  ExpGameInstance.* / ExpSaveGame.h   진행 상황, 강화, 저장 슬롯
  ExpPlayerController.*      화면 상태, 메뉴, 알림, 터치 입력 연결
  UI/SExpHUD.*               Slate UI 전체 (HUD, 일지, 야영지, 타이틀, 엔딩)
  UI/SExpTouchControls.*     가상 조이스틱과 카메라 드래그
```

---

## 6. 알아 둘 점

- 이 저장소는 언리얼 엔진이 없는 환경에서 작성했기 때문에 **아직 컴파일해 보지 않았습니다**.
  첫 빌드에서 엔진 버전 차이로 생기는 작은 컴파일 오류(함수 시그니처 등)가 나올 수 있습니다.
  오류 메시지를 알려 주시면 바로 수정하겠습니다.
- 다른 엔진 버전(5.4, 5.5 등)을 쓰는 경우 `.uproject`의 `EngineAssociation`을 바꾸거나 `.uproject` 우클릭 › *Switch Unreal Engine version*을 사용합니다.
- iOS에서 Lumen과 Virtual Shadow Maps가 실제로 켜지는지는 엔진 버전의 iOS 데스크톱 렌더러 지원 범위에 따라 다릅니다.
  지원되지 않으면 엔진이 모바일 디퍼드 렌더러(`r.Mobile.ShadingPath=1`)로 대신 렌더링하도록 대체 설정을 넣어 두었습니다.
- 사운드와 음악은 포함되어 있지 않습니다.
