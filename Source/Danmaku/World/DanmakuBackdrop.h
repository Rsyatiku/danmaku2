#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DanmakuBackdrop.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class USceneComponent;

/**
 * 参考画像のようなサイバー風の背景・フィールドを手続き生成するアクター。
 *
 * - 床の緑ワイヤーフレームグリッド
 * - 画面を斜めに横切るオレンジ/赤の発光ライン
 * - 赤い六角形ドット群
 *
 * すべて InstancedStaticMesh で描画するためドローコールは数個。
 * 色・本数・サイズは Details から調整できる。
 */
UCLASS()
class DANMAKU_API ADanmakuBackdrop : public AActor
{
	GENERATED_BODY()

public:
	ADanmakuBackdrop();
	virtual void BeginPlay() override;

	/** 発光に使う Unlit マテリアル（Color パラメータを持つ）。未設定なら M_GlowUnlit を読み込む。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop|Material")
	TObjectPtr<UMaterialInterface> GlowMaterial;

	/** 配置パターンのシード（同じ値なら同じ見た目）。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop")
	int32 Seed = 12345;

	// ==== 床グリッド ====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop|Grid")
	bool bFloorGrid = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop|Grid")
	float GridSpacing = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop|Grid")
	float GridExtent = 4000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop|Grid")
	float GridLineThickness = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop|Grid")
	float GridZ = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop|Grid")
	FLinearColor GridColor = FLinearColor(0.05f, 2.5f, 0.4f, 1.0f);

	// ==== 光線 ====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop|Beams")
	int32 BeamCount = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop|Beams")
	float BeamLength = 16000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop|Beams")
	float BeamMinHeight = 150.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop|Beams")
	float BeamMaxHeight = 900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop|Beams")
	float BeamMinThickness = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop|Beams")
	float BeamMaxThickness = 16.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop|Beams")
	FLinearColor BeamColorA = FLinearColor(6.0f, 0.35f, 0.05f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop|Beams")
	FLinearColor BeamColorB = FLinearColor(4.0f, 0.02f, 0.02f, 1.0f);

	// ==== 六角ドット ====
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop|Dots")
	int32 DotClusterCount = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop|Dots")
	float DotSpacing = 70.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop|Dots")
	float DotMinRadius = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop|Dots")
	float DotMaxRadius = 9.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop|Dots")
	FLinearColor DotColorA = FLinearColor(4.0f, 0.05f, 0.02f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop|Dots")
	FLinearColor DotColorB = FLinearColor(5.0f, 0.5f, 0.05f, 1.0f);

protected:
	void BuildFloorGrid();
	void BuildBeams();
	void BuildDotClusters();
	void ApplyGlow(UInstancedStaticMeshComponent* ISM, const FLinearColor& Color);

	UPROPERTY(VisibleAnywhere, Category = "Backdrop")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Backdrop")
	TObjectPtr<UInstancedStaticMeshComponent> GridISM;

	UPROPERTY(VisibleAnywhere, Category = "Backdrop")
	TObjectPtr<UInstancedStaticMeshComponent> BeamISM_A;

	UPROPERTY(VisibleAnywhere, Category = "Backdrop")
	TObjectPtr<UInstancedStaticMeshComponent> BeamISM_B;

	UPROPERTY(VisibleAnywhere, Category = "Backdrop")
	TObjectPtr<UInstancedStaticMeshComponent> DotISM_A;

	UPROPERTY(VisibleAnywhere, Category = "Backdrop")
	TObjectPtr<UInstancedStaticMeshComponent> DotISM_B;

	FRandomStream Random;
};
