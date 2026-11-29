#include "ExpTypes.h"

namespace
{
	FText T(const TCHAR* S) { return FText::FromString(FString(S)); }

	int32 PointsFor(EExpCategory C)
	{
		switch (C)
		{
		case EExpCategory::Flora: return 1;
		case EExpCategory::Fauna: return 2;
		case EExpCategory::Mineral: return 2;
		case EExpCategory::Ruin: return 2;
		case EExpCategory::Landmark: return 3;
		case EExpCategory::Phenomenon: return 3;
		case EExpCategory::Boss: return 6;
		}
		return 1;
	}

	float ScanTimeFor(EExpCategory C)
	{
		switch (C)
		{
		case EExpCategory::Flora: return 2.5f;
		case EExpCategory::Fauna: return 3.5f;
		case EExpCategory::Mineral: return 4.f;
		case EExpCategory::Ruin: return 4.f;
		case EExpCategory::Landmark: return 6.f;
		case EExpCategory::Phenomenon: return 5.f;
		default: return 3.f;
		}
	}

	TArray<FExpJournalDef> BuildJournal()
	{
		TArray<FExpJournalDef> J;
		auto Add = [&J](const TCHAR* Id, EExpRegion R, EExpCategory C, const TCHAR* Title, const TCHAR* Body,
			EExpScanCondition Cond = EExpScanCondition::None)
		{
			FExpJournalDef D;
			D.Id = FName(Id);
			D.Region = R;
			D.Category = C;
			D.Title = T(Title);
			D.Body = T(Body);
			D.ScanTime = ScanTimeFor(C);
			D.Condition = Cond;
			D.ResearchPoints = PointsFor(C);
			J.Add(D);
		};

		using C = EExpCategory;
		using K = EExpScanCondition;

		// ---------------- 소금바람 해안 ----------------
		const EExpRegion S = EExpRegion::Shore;
		Add(TEXT("S01"), S, C::Flora, TEXT("소금꽃 갈대"), TEXT("염분을 결정으로 뿜어내는 갈대. 바람이 불면 미세한 소금 결정이 햇빛에 반짝인다."));
		Add(TEXT("S02"), S, C::Flora, TEXT("조수 이끼"), TEXT("썰물 때만 드러나는 바위에 붙은 붉은 이끼. 건조해지면 스스로 몸을 말아 포자를 보호한다."));
		Add(TEXT("S03"), S, C::Flora, TEXT("달빛 해초"), TEXT("밤이 되면 푸르게 발광하는 해초. 빛의 주기가 조수 간만과 정확히 일치한다."), K::NightOnly);
		Add(TEXT("S04"), S, C::Fauna, TEXT("껍질등 게"), TEXT("등껍질에 조개를 붙여 위장하는 게. 붙인 조개의 종류로 서열을 정하는 듯하다."));
		Add(TEXT("S05"), S, C::Fauna, TEXT("바람잡이 갈매기"), TEXT("날개 깃이 비정상적으로 길다. 섬 상공의 상승기류를 타고 며칠씩 내려오지 않는다."));
		Add(TEXT("S06"), S, C::Fauna, TEXT("모래숨 도마뱀"), TEXT("모래 속에서 숨을 쉬는 도마뱀. 비늘 사이에 작은 공기주머니가 있다."));
		Add(TEXT("S07"), S, C::Mineral, TEXT("해안 유리석"), TEXT("번개가 모래를 녹여 만든 유리. 이 섬에 낙뢰가 비정상적으로 잦다는 증거다."));
		Add(TEXT("S08"), S, C::Mineral, TEXT("청동빛 자철석"), TEXT("강한 자성을 띤 광물. 나침반이 이 근처에서 미친 듯이 돈다. 섬 중심을 향해 자기장이 휘어 있다."), K::ScannerMk2);
		Add(TEXT("S09"), S, C::Ruin, TEXT("부서진 등대"), TEXT("섬에 문명이 있었다는 첫 증거. 석재 표면의 문자는 알려진 어떤 언어와도 맞지 않는다."));
		Add(TEXT("S10"), S, C::Ruin, TEXT("1차 원정대의 텐트"), TEXT("20년 전 실종된 1차 원정대의 흔적. 찢어진 일지 한 장: \"불빛을 따라가지 마라.\""));
		Add(TEXT("S11"), S, C::Ruin, TEXT("조수 제단"), TEXT("썰물 때 드러나는 원형 제단. 중앙의 홈이 정확히 칼데라 방향을 가리킨다."));
		Add(TEXT("S12"), S, C::Landmark, TEXT("거대한 뼈 아치"), TEXT("거대한 생물의 갈비뼈가 해변에 아치를 이루고 있다. 크기로 볼 때 고래가 아니다."));
		Add(TEXT("S13"), S, C::Phenomenon, TEXT("노래하는 파도"), TEXT("바위 틈을 지나는 파도가 일정한 음정을 낸다. 그 음계가 유적 문자의 배열과 일치한다."));
		Add(TEXT("S14"), S, C::Phenomenon, TEXT("해무 속 그림자"), TEXT("파수꾼이 쓰러진 뒤 해무 속에서 사람 형체의 그림자가 보인다. 1차 원정대일까?"), K::AfterRegionBoss);

		// ---------------- 속삭이는 숲 ----------------
		const EExpRegion F = EExpRegion::Forest;
		Add(TEXT("F01"), F, C::Flora, TEXT("등불버섯"), TEXT("밤에 은은한 녹색 빛을 내는 버섯. 떠다니는 포자가 길을 밝혀 준다."), K::NightOnly);
		Add(TEXT("F02"), F, C::Flora, TEXT("속삭임 고사리"), TEXT("바람이 없어도 잎이 떨린다. 가까이 귀를 대면 낮은 웅웅거림이 들린다."));
		Add(TEXT("F03"), F, C::Flora, TEXT("천년 고목"), TEXT("직경이 12m가 넘는 고목. 나이테 대신 결정질 층이 자라고 있다."));
		Add(TEXT("F04"), F, C::Fauna, TEXT("이끼등 사슴"), TEXT("등에 이끼 정원을 키우는 작은 사슴. 이끼와 공생하는 것으로 보인다."));
		Add(TEXT("F05"), F, C::Fauna, TEXT("가시깃 올빼미"), TEXT("깃털 끝이 바늘처럼 단단하다. 밤에만 사냥에 나선다."), K::NightOnly);
		Add(TEXT("F06"), F, C::Fauna, TEXT("실잣는 거미"), TEXT("숲 전체에 은빛 실을 걸어 둔다. 실은 진동으로 정보를 전달하는 그물망처럼 작동한다."));
		Add(TEXT("F07"), F, C::Mineral, TEXT("호박 속 곤충"), TEXT("호박 속에 갇힌 곤충. 현존하는 어떤 종과도 다르며 날개가 여섯 장이다."));
		Add(TEXT("F08"), F, C::Mineral, TEXT("공명 수정"), TEXT("두드리면 몇 분간 울리는 수정. 숲의 웅웅거림의 근원일지도 모른다."), K::ScannerMk2);
		Add(TEXT("F09"), F, C::Ruin, TEXT("이끼 덮인 석상"), TEXT("얼굴이 지워진 석상. 손에 든 원반에 이 섬의 지도가 새겨져 있다."));
		Add(TEXT("F10"), F, C::Ruin, TEXT("뿌리에 삼켜진 문"), TEXT("거대한 뿌리가 감싼 석문. 문 너머는 흙으로 막혀 있다."));
		Add(TEXT("F11"), F, C::Ruin, TEXT("1차 원정대의 표식"), TEXT("나무에 새겨진 화살표와 날짜. 원정대는 북쪽 고원으로 향했다."));
		Add(TEXT("F12"), F, C::Landmark, TEXT("균사의 심장"), TEXT("숲 중앙의 거대한 균사 덩어리. 숲 전체가 하나의 생물처럼 맥동한다."));
		Add(TEXT("F13"), F, C::Phenomenon, TEXT("공중의 포자 강"), TEXT("공중을 흐르는 포자의 강. 정해진 경로를 따라 칼데라 쪽으로 이동한다."));
		Add(TEXT("F14"), F, C::Phenomenon, TEXT("멈춘 속삭임"), TEXT("뿔사슴이 쓰러지자 숲의 웅웅거림이 멈췄다. 숲이 무언가를 기다리고 있다."), K::AfterRegionBoss);

		// ---------------- 붉은 협곡 ----------------
		const EExpRegion Cn = EExpRegion::Canyon;
		Add(TEXT("C01"), Cn, C::Flora, TEXT("바위피 선인장"), TEXT("붉은 수액을 품은 선인장. 수액은 공기에 닿으면 금속처럼 굳는다."));
		Add(TEXT("C02"), Cn, C::Flora, TEXT("바람 씨앗"), TEXT("솜털 날개를 가진 씨앗. 협곡의 바람을 타고 수 킬로미터를 날아간다."));
		Add(TEXT("C03"), Cn, C::Flora, TEXT("한낮 이끼"), TEXT("협곡 그늘에만 자라는 은색 이끼. 해가 높이 뜬 한낮에만 잎을 연다."), K::DayOnly);
		Add(TEXT("C04"), Cn, C::Fauna, TEXT("절벽 염소"), TEXT("수직 절벽을 걸어 오르는 염소. 발굽에 흡착판 같은 구조가 있다."));
		Add(TEXT("C05"), Cn, C::Fauna, TEXT("모래 물고기"), TEXT("모래 속을 헤엄치는 물고기. 지느러미가 삽처럼 변형되었다."));
		Add(TEXT("C06"), Cn, C::Fauna, TEXT("붉은 매"), TEXT("협곡 꼭대기에 둥지를 튼다. 둥지에 금속 조각을 모으는 습성이 있다."));
		Add(TEXT("C07"), Cn, C::Mineral, TEXT("줄무늬 사암"), TEXT("수천 겹의 지층. 층마다 색이 달라, 섬이 여러 번 불탔다는 기록이 된다."));
		Add(TEXT("C08"), Cn, C::Mineral, TEXT("혈석"), TEXT("붉게 맥동하는 광석. 칼데라에서 흘러온 에너지가 응축된 것으로 보인다."), K::ScannerMk2);
		Add(TEXT("C09"), Cn, C::Ruin, TEXT("절벽 주거지"), TEXT("절벽을 파서 만든 주거지. 수백 명이 살았던 흔적이 있다."));
		Add(TEXT("C10"), Cn, C::Ruin, TEXT("별자리 벽화"), TEXT("밤에만 빛나는 안료로 그린 벽화. 별자리 배치가 지금과 다르다. 수천 년 전의 하늘이다."), K::NightOnly);
		Add(TEXT("C11"), Cn, C::Ruin, TEXT("녹슨 수로"), TEXT("협곡을 가로지르는 금속 수로. 이 문명은 금속 가공 기술을 가지고 있었다."));
		Add(TEXT("C12"), Cn, C::Landmark, TEXT("바람의 탑"), TEXT("협곡 한가운데 솟은 돌기둥. 구멍 사이로 바람이 지나며 거대한 피리 소리를 낸다."));
		Add(TEXT("C13"), Cn, C::Phenomenon, TEXT("모래 폭포"), TEXT("절벽에서 끝없이 쏟아지는 모래. 그런데 아래에는 전혀 쌓이지 않는다."));
		Add(TEXT("C14"), Cn, C::Phenomenon, TEXT("벌레의 길"), TEXT("모래벌레가 남긴 터널. 터널은 모두 칼데라를 향해 뻗어 있다."), K::AfterRegionBoss);

		// ---------------- 서리 고원 ----------------
		const EExpRegion R = EExpRegion::Frost;
		Add(TEXT("R01"), R, C::Flora, TEXT("서리 장미"), TEXT("얼음 결정으로 된 꽃잎을 가진 꽃. 손의 온기에도 녹지 않는다."));
		Add(TEXT("R02"), R, C::Flora, TEXT("눈 아래 덩굴"), TEXT("만년설 아래로 뻗은 덩굴. 덩굴 속에는 따뜻한 수액이 흐른다."));
		Add(TEXT("R03"), R, C::Fauna, TEXT("얼음여우"), TEXT("꼬리로 눈 위의 발자국을 지우는 여우. 영리하고 호기심이 많다."));
		Add(TEXT("R04"), R, C::Fauna, TEXT("빙하 거북"), TEXT("등껍질에 얼음 결정이 자라는 거북. 수백 년을 사는 것으로 보인다."));
		Add(TEXT("R05"), R, C::Fauna, TEXT("오로라 나방"), TEXT("오로라가 뜨는 밤에만 날아오른다. 날개 비늘이 빛을 굴절시킨다."), K::NightOnly);
		Add(TEXT("R06"), R, C::Fauna, TEXT("서리 까마귀"), TEXT("얼음 위에 문양을 그리는 까마귀. 그 문양이 유적 문자와 닮았다."));
		Add(TEXT("R07"), R, C::Mineral, TEXT("영구 얼음"), TEXT("수만 년 전의 공기가 갇힌 얼음. 공기 성분이 지금과 다르다."));
		Add(TEXT("R08"), R, C::Mineral, TEXT("하늘빛 결정"), TEXT("빛을 저장했다가 밤에 방출하는 결정. 고대 문명의 조명 원료였을 것이다."), K::ScannerMk2);
		Add(TEXT("R09"), R, C::Ruin, TEXT("얼어붙은 관측소"), TEXT("하늘을 관측하던 원형 건물. 천장의 구멍이 북극성을 향한다."));
		Add(TEXT("R10"), R, C::Ruin, TEXT("1차 원정대장의 일지"), TEXT("\"우리는 감시자를 깨웠다. 칼데라에 가까이 가지 마라. 돌아갈 수 없다면, 적어도 기록은 남겨라.\""));
		Add(TEXT("R11"), R, C::Ruin, TEXT("눈 속의 계단"), TEXT("산 정상으로 이어지는 계단. 계단 끝에는 아무것도 없다."));
		Add(TEXT("R12"), R, C::Landmark, TEXT("서리의 탑"), TEXT("고원 정상의 얼음 탑. 내부는 비어 있고 벽 전체에 이름이 새겨져 있다."));
		Add(TEXT("R13"), R, C::Phenomenon, TEXT("칼데라의 오로라"), TEXT("고원 위로 춤추는 오로라. 이상하게도 칼데라 방향에서 시작된다."), K::NightOnly);
		Add(TEXT("R14"), R, C::Phenomenon, TEXT("떨어지는 눈송이"), TEXT("서리 군주가 쓰러지자 공중에 멈춰 있던 눈송이들이 비로소 땅으로 떨어졌다."), K::AfterRegionBoss);

		// ---------------- 잿불 칼데라 ----------------
		const EExpRegion Kd = EExpRegion::Caldera;
		Add(TEXT("K01"), Kd, C::Flora, TEXT("잿빛 고사리"), TEXT("화산재 속에서 자라는 고사리. 잎이 열을 흡수해 은은한 빛을 낸다."));
		Add(TEXT("K02"), Kd, C::Flora, TEXT("불꽃 이끼"), TEXT("용암의 열기로 자라는 이끼. 밤에는 숯불처럼 붉게 빛난다."), K::NightOnly);
		Add(TEXT("K03"), Kd, C::Fauna, TEXT("용암 도롱뇽"), TEXT("용암 속을 헤엄치는 도롱뇽. 피부가 세라믹처럼 단단하다."));
		Add(TEXT("K04"), Kd, C::Fauna, TEXT("재날개 박쥐"), TEXT("화산재 구름 속을 나는 박쥐. 초음파로 용암류를 감지한다."));
		Add(TEXT("K05"), Kd, C::Fauna, TEXT("돌껍질 딱정벌레"), TEXT("흑요석 조각을 등에 붙인다. 칼데라의 열을 견디는 방법이다."));
		Add(TEXT("K06"), Kd, C::Mineral, TEXT("문자가 비치는 흑요석"), TEXT("화산 유리. 깨진 단면에 문자가 비친다. 누군가 의도적으로 새긴 것이다."));
		Add(TEXT("K07"), Kd, C::Mineral, TEXT("심장석"), TEXT("칼데라 깊은 곳에서 맥동하는 광석. 섬 전체의 에너지가 이곳으로 모인다."), K::ScannerMk2);
		Add(TEXT("K08"), Kd, C::Ruin, TEXT("용암 제련소"), TEXT("고대인의 제련 시설. 섬의 금속 유물들이 이곳에서 만들어졌다."));
		Add(TEXT("K09"), Kd, C::Ruin, TEXT("감시자의 문"), TEXT("칼데라 내부로 향하는 거대한 문. 문 위에 눈 모양의 문양이 있다."));
		Add(TEXT("K10"), Kd, C::Ruin, TEXT("마지막 벽화"), TEXT("문명의 마지막 모습. 사람들이 배를 타고 섬을 떠나고, 감시자만 홀로 남는다."));
		Add(TEXT("K11"), Kd, C::Ruin, TEXT("1차 원정대의 마지막 캠프"), TEXT("꺼진 모닥불과 쓰다 만 일지. \"본부에 이 기록이 닿기를.\""));
		Add(TEXT("K12"), Kd, C::Landmark, TEXT("불의 고리"), TEXT("칼데라를 둘러싼 거대한 분화구 벽. 섬의 모든 길은 결국 이곳으로 이어진다."));
		Add(TEXT("K13"), Kd, C::Phenomenon, TEXT("역류하는 연기"), TEXT("연기가 하늘로 오르지 않고 칼데라 중심으로 빨려 들어간다."));
		Add(TEXT("K14"), Kd, C::Phenomenon, TEXT("심장 박동"), TEXT("거신이 쓰러진 뒤, 용암의 맥동이 감시자의 심장 박동과 일치한다는 것을 깨달았다."), K::AfterRegionBoss);

		// ---------------- 보스 기록 (격파 시 자동 기록) ----------------
		Add(TEXT("B_Tide"), S, C::Boss, TEXT("조수의 파수꾼"), TEXT("해안을 지키던 거대한 갑각 생물. 등껍질에 고대 문자가 새겨져 있다. 자연의 생물이 아니라 만들어진 존재다."));
		Add(TEXT("B_Elder"), F, C::Boss, TEXT("고목의 뿔사슴"), TEXT("숲의 의지가 깃든 거대한 사슴. 뿔에서 균사가 자라고 있었다."));
		Add(TEXT("B_Burrow"), Cn, C::Boss, TEXT("붉은 모래벌레"), TEXT("협곡 아래를 누비던 거대한 벌레. 체내에서 혈석 덩어리가 발견되었다."));
		Add(TEXT("B_Rime"), R, C::Boss, TEXT("서리 군주"), TEXT("고원의 얼음으로 이루어진 거인. 핵 속에 1차 원정대의 나침반이 박혀 있었다."));
		Add(TEXT("B_Ember"), Kd, C::Boss, TEXT("잿불 거신"), TEXT("칼데라의 불을 지키던 거신. 다섯 수호자는 모두 감시자의 일부였다."));
		Add(TEXT("B_Warden"), Kd, C::Boss, TEXT("고대의 감시자"), TEXT("섬을 떠난 이들이 남긴 최후의 수호자. 그것은 섬을 지키는 것이 아니라, 섬의 기억을 지키고 있었다. 이제 그 기억은 이 일지에 있다."));

		return J;
	}

	TArray<FExpRegionDef> BuildRegions()
	{
		TArray<FExpRegionDef> Out;
		Out.SetNum(ExpRegionCount);

		FExpRegionDef& S = Out[(int32)EExpRegion::Shore];
		S.Name = T(TEXT("소금바람 해안"));
		S.Subtitle = T(TEXT("원정대 상륙 지점"));
		S.Center = FVector2D(0.f, -290000.f);
		S.Ground = FLinearColor(0.62f, 0.55f, 0.36f);
		S.GroundAlt = FLinearColor(0.26f, 0.40f, 0.14f);
		S.Cliff = FLinearColor(0.36f, 0.34f, 0.31f);
		S.Foliage = FLinearColor(0.18f, 0.42f, 0.12f);
		S.Accent = FLinearColor(0.3f, 0.9f, 1.f);
		S.FogColor = FLinearColor(0.55f, 0.7f, 0.85f);
		S.FogDensity = 0.012f;
		S.Level = 1;

		FExpRegionDef& F = Out[(int32)EExpRegion::Forest];
		F.Name = T(TEXT("속삭이는 숲"));
		F.Subtitle = T(TEXT("빛나는 균사가 뒤덮은 고목의 숲"));
		F.Center = FVector2D(-250000.f, -40000.f);
		F.Ground = FLinearColor(0.11f, 0.28f, 0.07f);
		F.GroundAlt = FLinearColor(0.19f, 0.34f, 0.09f);
		F.Cliff = FLinearColor(0.25f, 0.24f, 0.2f);
		F.Foliage = FLinearColor(0.05f, 0.2f, 0.05f);
		F.Accent = FLinearColor(0.4f, 1.f, 0.5f);
		F.FogColor = FLinearColor(0.45f, 0.6f, 0.45f);
		F.FogDensity = 0.03f;
		F.Level = 2;

		FExpRegionDef& C = Out[(int32)EExpRegion::Canyon];
		C.Name = T(TEXT("붉은 협곡"));
		C.Subtitle = T(TEXT("바람이 깎아낸 계단식 대지"));
		C.Center = FVector2D(250000.f, -30000.f);
		C.Ground = FLinearColor(0.62f, 0.31f, 0.15f);
		C.GroundAlt = FLinearColor(0.66f, 0.44f, 0.26f);
		C.Cliff = FLinearColor(0.45f, 0.17f, 0.09f);
		C.Foliage = FLinearColor(0.33f, 0.38f, 0.14f);
		C.Accent = FLinearColor(1.f, 0.5f, 0.2f);
		C.FogColor = FLinearColor(0.85f, 0.6f, 0.4f);
		C.FogDensity = 0.01f;
		C.Level = 3;

		FExpRegionDef& R = Out[(int32)EExpRegion::Frost];
		R.Name = T(TEXT("서리 고원"));
		R.Subtitle = T(TEXT("만년설 아래 잠든 고대의 탑"));
		R.Center = FVector2D(0.f, 270000.f);
		R.Ground = FLinearColor(0.85f, 0.88f, 0.93f);
		R.GroundAlt = FLinearColor(0.7f, 0.76f, 0.84f);
		R.Cliff = FLinearColor(0.3f, 0.32f, 0.36f);
		R.Foliage = FLinearColor(0.08f, 0.18f, 0.13f);
		R.Accent = FLinearColor(0.5f, 0.8f, 1.f);
		R.FogColor = FLinearColor(0.8f, 0.85f, 0.95f);
		R.FogDensity = 0.025f;
		R.Level = 4;

		FExpRegionDef& K = Out[(int32)EExpRegion::Caldera];
		K.Name = T(TEXT("잿불 칼데라"));
		K.Subtitle = T(TEXT("섬의 심장, 꺼지지 않는 불"));
		K.Center = FVector2D(0.f, 30000.f);
		K.Ground = FLinearColor(0.17f, 0.15f, 0.14f);
		K.GroundAlt = FLinearColor(0.07f, 0.06f, 0.06f);
		K.Cliff = FLinearColor(0.1f, 0.08f, 0.08f);
		K.Foliage = FLinearColor(0.12f, 0.1f, 0.09f);
		K.Accent = FLinearColor(1.f, 0.35f, 0.1f);
		K.FogColor = FLinearColor(0.6f, 0.3f, 0.2f);
		K.FogDensity = 0.035f;
		K.Level = 5;

		return Out;
	}

	FExpMonsterDef MakeMonster(const TCHAR* Name, FLinearColor Color, FLinearColor Eye, uint8 Style, float Scale,
		float Health, float Damage, float Speed, float Aggro, float Range, float Cooldown, bool bRanged, int32 Level)
	{
		FExpMonsterDef M;
		M.Name = T(Name);
		M.Color = Color;
		M.EyeColor = Eye;
		M.Style = Style;
		M.Scale = Scale;
		const float HealthMul = 1.f + 0.35f * (Level - 1);
		const float DamageMul = 1.f + 0.3f * (Level - 1);
		M.Health = Health * HealthMul;
		M.Damage = Damage * DamageMul;
		M.Speed = Speed;
		M.Aggro = Aggro;
		M.AttackRange = Range;
		M.Cooldown = Cooldown;
		M.bRanged = bRanged;
		return M;
	}

	TArray<TArray<FExpMonsterDef>> BuildMonsters()
	{
		TArray<TArray<FExpMonsterDef>> Out;
		Out.SetNum(ExpRegionCount);
		const FLinearColor Red(1.f, 0.15f, 0.05f);
		const FLinearColor Cyan(0.2f, 0.9f, 1.f);
		const FLinearColor Yellow(1.f, 0.85f, 0.2f);

		Out[0].Add(MakeMonster(TEXT("갯바위 게"), FLinearColor(0.55f, 0.2f, 0.12f), Yellow, 1, 1.0f, 55, 7, 380, 1800, 160, 1.5f, false, 1));
		Out[0].Add(MakeMonster(TEXT("소금 해파리"), FLinearColor(0.6f, 0.8f, 0.9f), Cyan, 2, 0.9f, 40, 8, 300, 2600, 1800, 2.4f, true, 1));
		Out[0].Add(MakeMonster(TEXT("해안 약탈자"), FLinearColor(0.35f, 0.3f, 0.25f), Red, 0, 1.2f, 80, 10, 480, 2200, 180, 1.7f, false, 1));

		Out[1].Add(MakeMonster(TEXT("덩굴 늑대"), FLinearColor(0.12f, 0.22f, 0.1f), Yellow, 0, 1.1f, 70, 9, 560, 2400, 180, 1.4f, false, 2));
		Out[1].Add(MakeMonster(TEXT("포자 정령"), FLinearColor(0.4f, 0.9f, 0.4f), FLinearColor(0.7f, 1.f, 0.3f), 2, 1.0f, 50, 9, 320, 2800, 2000, 2.2f, true, 2));
		Out[1].Add(MakeMonster(TEXT("이끼 골렘"), FLinearColor(0.2f, 0.3f, 0.15f), FLinearColor(0.5f, 1.f, 0.4f), 3, 1.5f, 160, 16, 300, 1800, 240, 2.4f, false, 2));

		Out[2].Add(MakeMonster(TEXT("협곡 전갈"), FLinearColor(0.5f, 0.2f, 0.08f), Red, 1, 1.2f, 70, 11, 450, 2000, 180, 1.4f, false, 3));
		Out[2].Add(MakeMonster(TEXT("모래 늑대"), FLinearColor(0.6f, 0.45f, 0.28f), Yellow, 0, 1.1f, 75, 10, 600, 2600, 180, 1.3f, false, 3));
		Out[2].Add(MakeMonster(TEXT("사암 골렘"), FLinearColor(0.55f, 0.28f, 0.16f), FLinearColor(1.f, 0.5f, 0.1f), 3, 1.6f, 170, 18, 300, 1800, 260, 2.4f, false, 3));

		Out[3].Add(MakeMonster(TEXT("서리 늑대"), FLinearColor(0.8f, 0.85f, 0.9f), Cyan, 0, 1.2f, 80, 11, 620, 2800, 180, 1.3f, false, 4));
		Out[3].Add(MakeMonster(TEXT("얼음 정령"), FLinearColor(0.6f, 0.85f, 1.f), Cyan, 2, 1.0f, 60, 11, 340, 3000, 2000, 2.0f, true, 4));
		Out[3].Add(MakeMonster(TEXT("빙하 골렘"), FLinearColor(0.55f, 0.7f, 0.85f), Cyan, 3, 1.7f, 180, 20, 300, 1800, 260, 2.4f, false, 4));

		Out[4].Add(MakeMonster(TEXT("잿불 도마뱀"), FLinearColor(0.15f, 0.1f, 0.08f), FLinearColor(1.f, 0.4f, 0.05f), 1, 1.2f, 80, 12, 520, 2200, 180, 1.3f, false, 5));
		Out[4].Add(MakeMonster(TEXT("불꽃 정령"), FLinearColor(1.f, 0.4f, 0.1f), FLinearColor(1.f, 0.8f, 0.2f), 2, 1.0f, 60, 12, 360, 3000, 2100, 1.9f, true, 5));
		Out[4].Add(MakeMonster(TEXT("흑요석 골렘"), FLinearColor(0.05f, 0.04f, 0.05f), FLinearColor(1.f, 0.3f, 0.05f), 3, 1.8f, 190, 22, 320, 1900, 270, 2.3f, false, 5));
		return Out;
	}

	TArray<FExpBossDef> BuildBosses()
	{
		TArray<FExpBossDef> B;
		auto Add = [&B](const TCHAR* Id, EExpRegion R, const TCHAR* Name, const TCHAR* Title, FLinearColor Color, FLinearColor Glow,
			float Scale, float Health, float Damage, float Speed, uint8 Patterns, uint8 Style, FVector2D Loc, bool bFinal)
		{
			FExpBossDef D;
			D.Id = FName(Id);
			D.Region = R;
			D.Name = T(Name);
			D.Title = T(Title);
			D.Color = Color;
			D.Glow = Glow;
			D.Scale = Scale;
			D.Health = Health;
			D.Damage = Damage;
			D.Speed = Speed;
			D.Patterns = Patterns;
			D.Style = Style;
			D.Location = Loc;
			D.bFinal = bFinal;
			B.Add(D);
		};
		using namespace ExpPattern;
		Add(TEXT("B_Tide"), EExpRegion::Shore, TEXT("조수의 파수꾼"), TEXT("해안의 수호자"),
			FLinearColor(0.55f, 0.18f, 0.12f), FLinearColor(0.3f, 0.9f, 1.f), 3.0f, 900, 18, 520, Slam | Charge, 0, FVector2D(-150000.f, -300000.f), false);
		Add(TEXT("B_Elder"), EExpRegion::Forest, TEXT("고목의 뿔사슴"), TEXT("숲의 의지"),
			FLinearColor(0.2f, 0.25f, 0.12f), FLinearColor(0.4f, 1.f, 0.5f), 3.4f, 1400, 22, 650, Charge | Ring | Slam, 1, FVector2D(-310000.f, 60000.f), false);
		Add(TEXT("B_Burrow"), EExpRegion::Canyon, TEXT("붉은 모래벌레"), TEXT("협곡을 삼키는 자"),
			FLinearColor(0.6f, 0.2f, 0.1f), FLinearColor(1.f, 0.4f, 0.1f), 3.6f, 1800, 26, 600, Burrow | Volley | Slam, 2, FVector2D(310000.f, 80000.f), false);
		Add(TEXT("B_Rime"), EExpRegion::Frost, TEXT("서리 군주"), TEXT("만년설의 왕"),
			FLinearColor(0.6f, 0.75f, 0.9f), FLinearColor(0.5f, 0.85f, 1.f), 4.0f, 2300, 30, 480, Volley | Slam | Ring, 3, FVector2D(-80000.f, 300000.f), false);
		Add(TEXT("B_Ember"), EExpRegion::Caldera, TEXT("잿불 거신"), TEXT("꺼지지 않는 불"),
			FLinearColor(0.08f, 0.06f, 0.06f), FLinearColor(1.f, 0.35f, 0.05f), 4.4f, 2900, 34, 520, Slam | Charge | Volley | Ring, 4, FVector2D(0.f, 110000.f), false);
		Add(TEXT("B_Warden"), EExpRegion::Caldera, TEXT("고대의 감시자"), TEXT("섬의 기억을 지키는 자"),
			FLinearColor(0.75f, 0.7f, 0.55f), FLinearColor(1.f, 0.85f, 0.4f), 4.0f, 3800, 36, 560, Slam | Charge | Volley | Ring | Burrow, 5, FVector2D(0.f, 30000.f), true);
		return B;
	}

	TArray<FExpCampDef> BuildCamps()
	{
		TArray<FExpCampDef> Out;
		auto Add = [&Out](const TCHAR* Id, const TCHAR* Name, EExpRegion R, FVector2D Loc, bool bMain)
		{
			FExpCampDef D;
			D.Id = FName(Id);
			D.Name = T(Name);
			D.Region = R;
			D.Location = Loc;
			D.bMain = bMain;
			Out.Add(D);
		};
		Add(TEXT("HQ"), TEXT("원정 본부"), EExpRegion::Shore, FVector2D(0.f, -330000.f), true);
		Add(TEXT("CampShore"), TEXT("등대 야영지"), EExpRegion::Shore, FVector2D(130000.f, -240000.f), false);
		Add(TEXT("CampForest"), TEXT("고목 야영지"), EExpRegion::Forest, FVector2D(-200000.f, -20000.f), false);
		Add(TEXT("CampCanyon"), TEXT("협곡 야영지"), EExpRegion::Canyon, FVector2D(200000.f, -50000.f), false);
		Add(TEXT("CampFrost"), TEXT("고원 야영지"), EExpRegion::Frost, FVector2D(30000.f, 220000.f), false);
		Add(TEXT("CampCaldera"), TEXT("칼데라 전초기지"), EExpRegion::Caldera, FVector2D(0.f, -40000.f), false);
		return Out;
	}
}

namespace ExpData
{
	const TArray<FExpJournalDef>& Journal()
	{
		static const TArray<FExpJournalDef> Data = BuildJournal();
		return Data;
	}

	int32 FindEntryIndex(FName Id)
	{
		const TArray<FExpJournalDef>& J = Journal();
		for (int32 i = 0; i < J.Num(); ++i)
		{
			if (J[i].Id == Id)
			{
				return i;
			}
		}
		return INDEX_NONE;
	}

	const FExpJournalDef* FindEntry(FName Id)
	{
		const int32 Index = FindEntryIndex(Id);
		return Index != INDEX_NONE ? &Journal()[Index] : nullptr;
	}

	const FExpRegionDef& Region(EExpRegion R)
	{
		static const TArray<FExpRegionDef> Data = BuildRegions();
		return Data[FMath::Clamp((int32)R, 0, ExpRegionCount - 1)];
	}

	const TArray<FExpMonsterDef>& MonstersFor(EExpRegion R)
	{
		static const TArray<TArray<FExpMonsterDef>> Data = BuildMonsters();
		return Data[FMath::Clamp((int32)R, 0, ExpRegionCount - 1)];
	}

	const TArray<FExpBossDef>& Bosses()
	{
		static const TArray<FExpBossDef> Data = BuildBosses();
		return Data;
	}

	const FExpBossDef* FindBoss(FName Id)
	{
		for (const FExpBossDef& B : Bosses())
		{
			if (B.Id == Id)
			{
				return &B;
			}
		}
		return nullptr;
	}

	const FExpBossDef* RegionBoss(EExpRegion R)
	{
		for (const FExpBossDef& B : Bosses())
		{
			if (B.Region == R && !B.bFinal)
			{
				return &B;
			}
		}
		return nullptr;
	}

	const FExpBossDef* FinalBoss()
	{
		for (const FExpBossDef& B : Bosses())
		{
			if (B.bFinal)
			{
				return &B;
			}
		}
		return nullptr;
	}

	const TArray<FExpCampDef>& Camps()
	{
		static const TArray<FExpCampDef> Data = BuildCamps();
		return Data;
	}

	const FExpCampDef* FindCamp(FName Id)
	{
		for (const FExpCampDef& C : Camps())
		{
			if (C.Id == Id)
			{
				return &C;
			}
		}
		return nullptr;
	}

	const FExpCampDef& MainBase()
	{
		for (const FExpCampDef& C : Camps())
		{
			if (C.bMain)
			{
				return C;
			}
		}
		return Camps()[0];
	}

	FText CategoryName(EExpCategory C)
	{
		switch (C)
		{
		case EExpCategory::Flora: return T(TEXT("식물"));
		case EExpCategory::Fauna: return T(TEXT("동물"));
		case EExpCategory::Mineral: return T(TEXT("광물"));
		case EExpCategory::Ruin: return T(TEXT("유적"));
		case EExpCategory::Landmark: return T(TEXT("지형"));
		case EExpCategory::Phenomenon: return T(TEXT("현상"));
		case EExpCategory::Boss: return T(TEXT("수호자"));
		}
		return FText::GetEmpty();
	}

	FText ConditionName(EExpScanCondition C)
	{
		switch (C)
		{
		case EExpScanCondition::NightOnly: return T(TEXT("밤에만 관찰 가능"));
		case EExpScanCondition::DayOnly: return T(TEXT("한낮에만 관찰 가능"));
		case EExpScanCondition::ScannerMk2: return T(TEXT("분석기 Lv.2 이상 필요"));
		case EExpScanCondition::AfterRegionBoss: return T(TEXT("지역 수호자 격파 후 관찰 가능"));
		default: return FText::GetEmpty();
		}
	}

	int32 RegionEntryCount(EExpRegion R)
	{
		int32 Count = 0;
		for (const FExpJournalDef& D : Journal())
		{
			if (D.Region == R && D.Category != EExpCategory::Boss)
			{
				++Count;
			}
		}
		return Count;
	}

	int32 TotalEntryCount()
	{
		return Journal().Num();
	}
}
